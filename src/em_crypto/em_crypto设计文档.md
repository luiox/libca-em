---
version: 1.0
update: 2026-12-22
---

# em_crypto 设计文档

## 1. 核心思想

`em_crypto` 为裸机/RTOS 嵌入式环境提供**零动态内存、调用方分配上下文**的密码学基础组件：

- 对称分组密码 AES-128/192/256（FIPS-197），提供单块与 CBC 模式；
- 消息认证码 AES-CMAC（RFC 4493 / NIST SP 800-38B）；
- 轻量加密器抽象 `crypto_ops_t`（null/xor 参考实现）；
- Base64 编解码。

设计目标：纯 C99、无外部依赖、可裁剪、上下文大小固定且可静态分配。

## 2. 实现细节

### 2.1 数据结构

```c
// aes.h
typedef struct aes_ctx {
    u8  rk[AES_RK_SIZE];   // 15 * 16 = 240 字节轮密钥上限
    u32 nr;                // 轮数：10 / 12 / 14
} aes_ctx_t;               // 约 244 字节

// aes_cmac.h
typedef struct aes_cmac_ctx {
    aes_ctx_t aes;                    // 轮密钥
    u8 k1[AES_BLOCK_SIZE];            // 子密钥 K1
    u8 k2[AES_BLOCK_SIZE];            // 子密钥 K2
    u8 x[AES_BLOCK_SIZE];             // 中间状态（最后一次 AES 输出）
    u8 buf[AES_BLOCK_SIZE];           // 未处理完的分组缓冲
    usize buf_len;                    // 缓冲内字节数 0..16
} aes_cmac_ctx_t;                     // 约 312~320 字节（随 usize 对齐）
```

### 2.2 关键接口

| 接口 | 说明 |
|------|------|
| `aes_init` | 校验密钥长度（16/24/32），执行 FIPS-197 KeyExpansion，写入 `rk` 与 `nr` |
| `aes_encrypt_block` / `aes_decrypt_block` | 单分组 Cipher / InvCipher，支持 `in == out` 原地 |
| `aes_cbc_encrypt` / `aes_cbc_decrypt` | CBC 链式模式，无填充，支持原地，`iv` 只读 |
| `aes_cmac_init` / `update` / `final` | CMAC 流式接口 |
| `aes_cmac` | 一次性 CMAC 封装 |
| `aes_cmac_verify` | 常数时间逐字节比较标签 |

### 2.3 内存/数据布局

- 分组状态按 FIPS-197 列主序线性化：`state[r + 4*c]` 对应输入第 `4*c + r` 字节。
- 轮密钥以字节数组 `rk[16 * (nr + 1)]` 存放，与状态字节顺序一致，AddRoundKey 直接逐字节异或。
- 所有中间数据（轮密钥扩展字数组、状态副本、CMAC 子密钥与状态）在函数返回前用 `volatile` 指针循环清零（`_aes_wipe` / `_cmac_wipe`）。

## 3. 算法/流程设计

### 3.1 AES 轮变换

- S 盒 / 逆 S 盒为 256 字节常量表；
- `MixColumns` / `InvMixColumns` 使用 GF(2^8) 乘 `xtime` 朴素倍加实现（`gmul(a, b)` 循环移位异或）；
- 解密直接使用 `InvCipher` 流程并复用加密轮密钥（`AddRoundKey → InvShiftRows → InvSubBytes → AddRoundKey → InvMixColumns`），不额外存储逆密钥表，节省上下文空间。

### 3.2 AES-CBC

```
C_0 = IV
C_i = E_K(P_i ^ C_{i-1})
P_i = D_K(C_i) ^ C_{i-1}
```

`len` 必须为 16 的整数倍；`len == 0` 直接返回成功。加密/解密均使用局部 `feedback` 缓冲，因此 `in == out` 安全。

### 3.3 AES-CMAC（RFC 4493）

1. `L = AES_K(0^128)`，`K1 = dbl(L)`，`K2 = dbl(K1)`，其中 `dbl` 为 128 位大端左移 1 位，溢出时末字节异或 `0x87`；
2. 中间完整分组：`X = AES_K(X ^ M_i)`；`update` 在缓冲已满且仍有后续数据时才处理该分组，保证最后一块始终保留在 `buf` 中；
3. `final`：
   - `buf_len == 16`（完整尾块）：`T = AES_K(X ^ buf ^ K1)`；
   - `buf_len < 16`（含空消息）：`buf` 追加 `0x80 0x00...` 后 `T = AES_K(X ^ buf ^ K2)`；
4. 输出 `T` 后清零整个上下文。

## 4. 架构设计

### 4.1 架构概览

```
em_crypto
├── crypto.h/c      加密器抽象（crypto_ops_t：null / xor）
├── base64.h/c      Base64 编解码
├── aes.h/c         AES 分组密码（ECB 单块 + CBC）
└── aes_cmac.h/c    AES-CMAC（依赖 aes.h/c）
```

`aes_cmac.c` 通过 `aes_init` / `aes_encrypt_block` 复用 AES，不重复实现轮函数。

### 4.2 接口/回调机制

`crypto_ops_t`（init/encrypt/decrypt/destroy）为流式轻量加密器抽象，当前提供 null 与 xor 两个单例；AES 以独立强类型 API 提供，未接入该操作表（块密码与流式语义不同）。

### 4.3 扩展点设计

- 后续可增加 AES-CTR（可直接适配 `crypto_ops_t` 任意长度语义）与 AES-GCM/CCM；
- `aes_ctx_t` 可替换为硬件 AES 外设驱动实现，保持接口不变；
- 侧信道加固（bitsliced S 盒 / 掩码）可作为可选编译配置，不影响默认参考实现。

## 5. 性能考虑

### 5.1 性能指标

| 项 | 复杂度 | 说明 |
|----|--------|------|
| `aes_init` | O(Nr) | 仅与轮数相关 |
| 单块加解密 | O(Nr) | `gmul` 朴素实现，速度为参考级 |
| CBC 加解密 | O(len) | 逐块处理，原地零额外内存 |
| CMAC | O(msg_len) | 每 16 字节一次 AES，流式常数内存 |

### 5.2 优化策略

- 解密复用加密轮密钥，上下文减少 240 字节；
- `MixColumns` 可后续替换为 xtime 展开或 T-table（以空间换时间）；
- 受限 MCU 可按需仅编入 `aes.c`（不编 `aes_cmac.c`）。

## 6. 平台/编译器适配

### 6.1 支持的平台

| 平台/编译器 | 状态 |
|-------------|------|
| Windows MSVC x64/x86/arm64 | CI 覆盖构建与单测 |
| Linux GCC x64/i386/aarch64 | CI 覆盖构建与单测 |
| 裸机/交叉工具链（arm-none-eabi 等） | 纯 C99、无动态内存、无平台 API 调用，仅依赖 `<string.h>` |

### 6.2 特殊处理说明

- 不使用 `malloc`/`free`，所有上下文由调用方分配；
- 擦除密钥材料使用 `volatile u8*` 写入，避免被优化器消除；
- 字节序无关：密钥扩展与分组状态均按显式大端字节序读写。
