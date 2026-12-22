---
version: 1.1
update: 
2026-02-28 - 完成第一版的使用文档编写
2026-12-22 - 新增 AES 分组密码与 AES-CMAC 章节
---

## em_crypto 使用文档

em_crypto 模块提供加密编码相关的工具函数，包括加密器抽象、Base64 编解码、AES 分组密码与 AES-CMAC 消息认证码。

---

## 模块组成

| 组件 | 文件 | 说明 |
|------|------|------|
| 加密器抽象 | `crypto.h/c` | 统一的加密器接口（null、xor） |
| Base64 编解码 | `base64.h/c` | 标准 Base64 编码/解码 |
| AES 分组密码 | `aes.h/c` | AES-128/192/256 单块与 CBC 模式（无填充） |
| AES-CMAC | `aes_cmac.h/c` | RFC 4493 / SP 800-38B 消息认证码 |

---

## Base64 编解码

### 功能说明

Base64 是一种将二进制数据编码为可打印 ASCII 字符的编码方式，常用于：
- 邮件传输
- URL 安全传输
- 配置文件存储
- 数据序列化

**编码规则**：
- 每 3 字节编码为 4 个 Base64 字符
- 不足 3 字节时用 `=` 填充
- 字符集：`A-Z`、`a-z`、`0-9`、`+`、`/`

### API 概览

```c
usize base64_encode_len(usize input_len);                     // 计算编码后长度
usize base64_encode(const u8 *input, usize input_len, char *output);  // 编码
usize base64_decode_len(const char *input, usize input_len);  // 计算解码后长度
usize base64_decode(const char *input, usize input_len, u8 *output);   // 解码
```

### 使用示例

#### 1. 基本编码

```c
#include "base64.h"

void encode_example(void) {
    u8 data[] = "Hello, World!";
    char output[64];
    
    usize len = base64_encode(data, sizeof(data) - 1, output);
    // output = "SGVsbG8sIFdvcmxkIQ=="
    // len = 20
}
```

#### 2. 基本解码

```c
#include "base64.h"

void decode_example(void) {
    const char *encoded = "SGVsbG8sIFdvcmxkIQ==";
    u8 output[32];
    
    usize len = base64_decode(encoded, 20, output);
    // output = "Hello, World!"
    // len = 13
}
```

#### 3. 缓冲区大小计算

```c
#include "base64.h"

void buffer_size_example(void) {
    u8 data[] = {0x01, 0x02, 0x03, 0x04, 0x05};
    
    // 编码：需要 base64_encode_len(input_len) + 1 字节（含 null 终止符）
    usize enc_buf_size = base64_encode_len(sizeof(data)) + 1;
    char encoded[enc_buf_size];
    base64_encode(data, sizeof(data), encoded);
    
    // 解码：需要 base64_decode_len(input, input_len) 字节
    usize dec_buf_size = base64_decode_len(encoded, strlen(encoded));
    u8 decoded[dec_buf_size];
    usize dec_len = base64_decode(encoded, strlen(encoded), decoded);
}
```

#### 4. 二进制数据编解码

```c
#include "base64.h"

void binary_example(void) {
    // 任意二进制数据
    u8 binary[] = {0x00, 0xFF, 0xAB, 0xCD, 0x12, 0x34};
    
    char encoded[32];
    usize enc_len = base64_encode(binary, sizeof(binary), encoded);
    
    u8 decoded[32];
    usize dec_len = base64_decode(encoded, enc_len, decoded);
    
    // 验证编解码一致性
    if (dec_len == sizeof(binary) && memcmp(binary, decoded, dec_len) == 0) {
        // 编解码成功
    }
}
```

### 错误处理

| 函数 | 返回值 | 说明 |
|------|--------|------|
| `base64_encode` | `0` | 输入指针为 NULL |
| `base64_encode` | `>0` | 成功，返回编码长度 |
| `base64_decode` | `0` | 输入指针为 NULL、长度非法或包含非法字符 |
| `base64_decode` | `>0` | 成功，返回解码长度 |

### 常见错误

1. **输出缓冲区不足**

```c
// 错误：缓冲区太小
char output[4];
base64_encode(data, 10, output);  // 需要 16 字节

// 正确
usize needed = base64_encode_len(10) + 1;  // 16 + 1
char output[needed];
```

2. **输入长度非法**

```c
// 错误：Base64 编码长度必须是 4 的倍数
base64_decode("Zm9vYmF", 7, output);  // 返回 0

// 正确
base64_decode("Zm9vYmFy", 8, output);  // 返回 6
```

3. **包含非法字符**

```c
// 错误：包含非法字符
base64_decode("Zm*v", 4, output);  // 返回 0，'*' 不是有效字符
```

---

## AES 分组密码

### 功能说明

`aes.h/c` 实现 FIPS-197 AES 分组密码：

- 密钥长度 16 / 24 / 32 字节（AES-128 / AES-192 / AES-256）；
- 单块 ECB 加解密（`aes_encrypt_block` / `aes_decrypt_block`）；
- CBC 模式加解密（无填充，输入长度必须是 16 的整数倍，填充/去填充由调用方负责，如 PKCS#7）；
- 纯 C99 静态实现：上下文由调用方分配，无动态内存；同一份轮密钥同时支持加解密。

### 上下文与常量

| 宏 / 类型 | 值 / 说明 |
|-----------|-----------|
| `AES_BLOCK_SIZE` | 16，分组长度（字节） |
| `AES_KEY_LEN_128/192/256` | 16 / 24 / 32，密钥长度（字节） |
| `AES_RK_SIZE` | `16 * (14 + 1)` = 240，轮密钥缓冲大小 |
| `aes_ctx_t` | 上下文，含轮密钥 `rk` 与轮数 `nr`（约 244 字节） |

### API 概览

```c
i32  aes_init(aes_ctx_t* ctx, const u8* key, usize key_len);
void aes_encrypt_block(const aes_ctx_t* ctx, const u8 in[16], u8 out[16]);
void aes_decrypt_block(const aes_ctx_t* ctx, const u8 in[16], u8 out[16]);
i32  aes_cbc_encrypt(const aes_ctx_t* ctx, const u8 iv[16], const u8* in, usize len, u8* out);
i32  aes_cbc_decrypt(const aes_ctx_t* ctx, const u8 iv[16], const u8* in, usize len, u8* out);
```

`in` 与 `out` 允许指向同一缓冲区（原地加解密）。

### 使用示例

```c
#include <em_crypto/aes.h>

void aes_example(void) {
    const u8 key[16] = {0x2b,0x7e,0x15,0x16,0x28,0xae,0xd2,0xa6,
                        0xab,0xf7,0x15,0x88,0x09,0xcf,0x4f,0x3c};
    const u8 iv[16]  = {0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,
                        0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f};
    u8 data[32] = { /* 16 字节整数倍明文 */ };
    aes_ctx_t ctx;

    if (aes_init(&ctx, key, sizeof(key)) != 0) return;

    // 原地 CBC 加密 / 解密
    aes_cbc_encrypt(&ctx, iv, data, sizeof(data), data);
    aes_cbc_decrypt(&ctx, iv, data, sizeof(data), data);

    // 使用完毕后清零上下文中的密钥材料
    memset(&ctx, 0, sizeof(ctx));
}
```

### 错误处理

| 函数 | 返回值 | 说明 |
|------|--------|------|
| `aes_init` | `0` / `-1` | 参数为空或密钥长度不是 16/24/32 字节返回 -1 |
| `aes_cbc_encrypt` / `aes_cbc_decrypt` | `0` / `-1` | 参数为空或 `len` 非 16 整数倍返回 -1；`len == 0` 返回 0 且不写输出 |

---

## AES-CMAC

### 功能说明

`aes_cmac.h/c` 按 RFC 4493 / NIST SP 800-38B 实现 AES-CMAC 消息认证码：

- 密钥长度 16 / 24 / 32 字节，输出固定 16 字节标签；
- 支持空消息与任意长度消息，支持分片 `update`；
- 提供一次性接口 `aes_cmac()`、流式上下文接口、常数时间校验 `aes_cmac_verify()`。

### 上下文与常量

| 宏 / 类型 | 值 / 说明 |
|-----------|-----------|
| `AES_CMAC_MAC_SIZE` | 16，标签长度（字节） |
| `aes_cmac_ctx_t` | 流式上下文，含 AES 上下文、子密钥 K1/K2、状态与分组缓冲 |

### API 概览

```c
i32 aes_cmac_init(aes_cmac_ctx_t* ctx, const u8* key, usize key_len);
i32 aes_cmac_update(aes_cmac_ctx_t* ctx, const u8* data, usize len);
i32 aes_cmac_final(aes_cmac_ctx_t* ctx, u8 mac[16]);
i32 aes_cmac(const u8* key, usize key_len, const u8* msg, usize msg_len, u8 mac[16]);
i32 aes_cmac_verify(const u8* mac, const u8* expected);
```

### 使用示例

```c
#include <em_crypto/aes_cmac.h>

void cmac_example(void) {
    const u8 key[16] = {0x2b,0x7e,0x15,0x16,0x28,0xae,0xd2,0xa6,
                        0xab,0xf7,0x15,0x88,0x09,0xcf,0x4f,0x3c};
    const u8 msg[] = "Hello CMAC";
    u8 mac[16];

    // 一次性计算（空消息合法：msg=NULL, msg_len=0）
    if (aes_cmac(key, sizeof(key), msg, sizeof(msg) - 1, mac) != 0) return;

    // 分片计算
    aes_cmac_ctx_t ctx;
    aes_cmac_init(&ctx, key, sizeof(key));
    aes_cmac_update(&ctx, msg, 5);
    aes_cmac_update(&ctx, msg + 5, sizeof(msg) - 1 - 5);
    aes_cmac_final(&ctx, mac);
}
```

校验接收到的标签：

```c
if (aes_cmac_verify(received_mac, expected_mac) == 0) {
    // 认证通过
}
```

### 错误处理

| 函数 | 返回值 | 说明 |
|------|--------|------|
| `aes_cmac_init` / `aes_cmac_update` / `aes_cmac_final` | `0` / `-1` | 参数为空或密钥长度非法返回 -1；`update` 长度为 0 恒返回 0（`data` 可为 NULL） |
| `aes_cmac` | `0` / `-1` | 参数为空或密钥长度非法返回 -1 |
| `aes_cmac_verify` | `0` / `-1` | 标签相等返回 0，不等或指针为空返回 -1 |

---

## 加密器抽象

### 设计理念

加密器采用 **操作表 + 上下文** 的设计模式：
- `crypto_ops_t`：操作函数表（单例），定义 `init/encrypt/decrypt/destroy`
- 上下文：由用户分配和持有，存储加密器状态

这种设计允许：
- 静态分配所有资源（无动态内存）
- 多实例并发使用
- 统一的加密器接口

### 可用加密器

| 加密器 | 操作表获取 | 上下文类型 | 说明 |
|--------|-----------|-----------|------|
| Null | `crypto_ops_get_null()` | `crypto_null_ctx_t` | 空加密，原样拷贝 |
| XOR | `crypto_ops_get_xor()` | `crypto_xor_ctx_t` | 简单异或加密 |

### 使用示例

#### 1. Null 加密器

```c
#include "crypto.h"

void null_crypto_example(void) {
    crypto_null_ctx_t ctx;
    crypto_null_ctx_init(&ctx);
    
    crypto_ops_t* ops = crypto_ops_get_null();
    ops->init(&ctx);
    
    u8 plaintext[] = "Hello";
    u8 ciphertext[16];
    u8 decrypted[16];
    
    // 加密（实际上是拷贝）
    i32 enc_len = ops->encrypt(&ctx, plaintext, 5, ciphertext, sizeof(ciphertext));
    // enc_len = 5, ciphertext = "Hello"
    
    // 解密
    i32 dec_len = ops->decrypt(&ctx, ciphertext, enc_len, decrypted, sizeof(decrypted));
    // dec_len = 5, decrypted = "Hello"
    
    ops->destroy(&ctx);
}
```

#### 2. XOR 加密器

```c
#include "crypto.h"

void xor_crypto_example(void) {
    u8 key[] = {0xAA, 0xBB, 0xCC};
    
    crypto_xor_ctx_t ctx;
    crypto_xor_ctx_init(&ctx, key, sizeof(key));
    
    crypto_ops_t* ops = crypto_ops_get_xor();
    ops->init(&ctx);
    
    u8 plaintext[] = "Hello World!";
    u8 ciphertext[16];
    u8 decrypted[16];
    
    // 加密
    i32 enc_len = ops->encrypt(&ctx, plaintext, 12, ciphertext, sizeof(ciphertext));
    
    // 解密
    i32 dec_len = ops->decrypt(&ctx, ciphertext, enc_len, decrypted, sizeof(decrypted));
    
    // decrypted 应该等于 plaintext
    
    ops->destroy(&ctx);
}
```

---

## 注意事项

1. **密钥生命周期**：XOR 加密器不复制密钥，用户必须保证密钥缓冲区在使用期间有效
2. **缓冲区大小**：编解码前务必计算所需缓冲区大小，避免溢出
3. **输出缓冲区**：`base64_encode` 会在输出末尾添加 null 终止符
4. **AES 填充**：`aes_cbc_*` 不做 PKCS#7 填充与去填充，明文长度需由调用方补齐到 16 字节整数倍
5. **敏感数据清零**：`aes_ctx_t` 含轮密钥，使用结束后请自行 `memset` 清零；`aes_cmac_final` 会自动清零其上下文
6. **侧信道说明**：AES 为查表软件参考实现，不承诺恒定时间/抗缓存侧信道防护，高安全场景请评估是否需要硬件加密引擎

---

## 依赖

- `em_base`（datatype.h, debug.h）
