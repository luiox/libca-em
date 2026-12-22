///
/// @file aes_cmac.h
/// @author Canrad
/// @brief AES-CMAC 消息认证码（RFC 4493 / NIST SP 800-38B）
/// @version 0.1
/// @date 2026-12-22
///
/// @copyright Copyright (c) 2026
///
#ifndef LIBCA_EM_CRYPTO_AES_CMAC_H
#define LIBCA_EM_CRYPTO_AES_CMAC_H

#include <em_base/datatype.h>
#include "aes.h"

/// @brief AES-CMAC 输出标签长度（字节）
#define AES_CMAC_MAC_SIZE AES_BLOCK_SIZE

///
/// @brief AES-CMAC 上下文（由调用者静态分配，支持分片喂数据）
///
/// 先 `aes_cmac_init`，再可多次 `aes_cmac_update`，最后 `aes_cmac_final` 输出标签。
/// `aes_cmac_final` 会清零上下文中全部密钥材料。
typedef struct aes_cmac_ctx {
    aes_ctx_t aes;                        ///< AES 轮密钥
    u8        k1[AES_BLOCK_SIZE];         ///< 子密钥 K1
    u8        k2[AES_BLOCK_SIZE];         ///< 子密钥 K2
    u8        x[AES_BLOCK_SIZE];          ///< 中间状态
    u8        buf[AES_BLOCK_SIZE];        ///< 未处理完的分组缓冲
    usize     buf_len;                    ///< 缓冲内字节数（0..AES_BLOCK_SIZE）
} aes_cmac_ctx_t;

///
/// @brief 初始化 AES-CMAC 上下文并派生子密钥 K1/K2
///
/// @param ctx 上下文指针，不能为空
/// @param key 密钥指针，长度 16 / 24 / 32 字节
/// @param key_len 密钥长度（字节）
/// @return 0 成功；-1 参数非法
i32 aes_cmac_init(aes_cmac_ctx_t* ctx, const u8* key, usize key_len);

///
/// @brief 追加消息数据（可多次调用，支持任意长度与任意分片）
///
/// @param ctx 已初始化的上下文
/// @param data 输入数据，`len` 为 0 时可为 NULL
/// @param len 输入长度（字节）
/// @return 0 成功；-1 参数非法
i32 aes_cmac_update(aes_cmac_ctx_t* ctx, const u8* data, usize len);

///
/// @brief 结束计算并输出 16 字节 MAC
///
/// 完成后上下文中的密钥材料被清零，不可继续 update/final，需重新 init。
///
/// @param ctx 已初始化的上下文
/// @param mac 输出缓冲区（16 字节）
/// @return 0 成功；-1 参数非法
i32 aes_cmac_final(aes_cmac_ctx_t* ctx, u8 mac[AES_CMAC_MAC_SIZE]);

///
/// @brief 一次性计算 AES-CMAC（空消息合法，输出 16 字节 MAC）
///
/// @param key 密钥指针，长度 16 / 24 / 32 字节
/// @param key_len 密钥长度（字节）
/// @param msg 消息指针，`msg_len` 为 0 时可为 NULL
/// @param msg_len 消息长度（字节）
/// @param mac 输出缓冲区（16 字节）
/// @return 0 成功；-1 参数非法
i32 aes_cmac(const u8* key, usize key_len, const u8* msg, usize msg_len, u8 mac[AES_CMAC_MAC_SIZE]);

///
/// @brief 常数时间比较 MAC（校验认证标签时使用）
///
/// @param mac 计算得到的 MAC（16 字节）
/// @param expected 期望的 MAC（16 字节）
/// @return 0 相等；-1 不等或参数为空
i32 aes_cmac_verify(const u8* mac, const u8* expected);

#endif // !LIBCA_EM_CRYPTO_AES_CMAC_H
