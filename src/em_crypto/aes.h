///
/// @file aes.h
/// @author Canrad
/// @brief AES-128/192/256 分组密码（FIPS-197），单块 ECB 与 CBC 模式
/// @version 0.1
/// @date 2026-12-22
///
/// @copyright Copyright (c) 2026
///
#ifndef LIBCA_EM_CRYPTO_AES_H
#define LIBCA_EM_CRYPTO_AES_H

#include <em_base/datatype.h>

/// @brief AES 分组长度（字节）
#define AES_BLOCK_SIZE 16
/// @brief AES-128 密钥长度（字节）
#define AES_KEY_LEN_128 16
/// @brief AES-192 密钥长度（字节）
#define AES_KEY_LEN_192 24
/// @brief AES-256 密钥长度（字节）
#define AES_KEY_LEN_256 32
/// @brief AES 最大轮数（AES-256）
#define AES_MAX_ROUNDS 14
/// @brief 轮密钥缓冲区大小：16 * (AES_MAX_ROUNDS + 1)
#define AES_RK_SIZE (AES_BLOCK_SIZE * (AES_MAX_ROUNDS + 1))

///
/// @brief AES 上下文（由调用者静态分配，不涉及动态内存）
///
/// 同一份轮密钥同时支持 `aes_encrypt_block` 与 `aes_decrypt_block`。
/// 上下文含密钥派生数据，使用完毕后建议由调用者清零。
typedef struct aes_ctx {
    u8  rk[AES_RK_SIZE]; ///< 轮密钥：按 FIPS-197 顺序存放的 Nr+1 个分组
    u32 nr;              ///< 轮数：AES-128=10、AES-192=12、AES-256=14
} aes_ctx_t;

///
/// @brief 初始化 AES 上下文并完成密钥扩展
///
/// @param ctx 上下文指针，不能为空
/// @param key 密钥指针，不能为空
/// @param key_len 密钥长度：16 / 24 / 32 字节（AES-128/192/256）
/// @return 0 成功；-1 参数非法
i32 aes_init(aes_ctx_t* ctx, const u8* key, usize key_len);

///
/// @brief 加密单个 16 字节分组（AES ECB 单块）
///
/// @param ctx 已通过 `aes_init` 初始化的上下文
/// @param in 明文字分组（16 字节），可与 `out` 相同
/// @param out 密文分组（16 字节）
void aes_encrypt_block(const aes_ctx_t* ctx, const u8 in[AES_BLOCK_SIZE], u8 out[AES_BLOCK_SIZE]);

///
/// @brief 解密单个 16 字节分组（AES ECB 单块）
///
/// @param ctx 已通过 `aes_init` 初始化的上下文
/// @param in 密文分组（16 字节），可与 `out` 相同
/// @param out 明文分组（16 字节）
void aes_decrypt_block(const aes_ctx_t* ctx, const u8 in[AES_BLOCK_SIZE], u8 out[AES_BLOCK_SIZE]);

///
/// @brief AES-CBC 加密（无填充，长度必须是 16 的整数倍）
///
/// @param ctx 已通过 `aes_init` 初始化的上下文
/// @param iv 初始向量（16 字节），不会被修改
/// @param in 明文缓冲区，长度 `len`，允许与 `out` 指向同一缓冲区
/// @param len 明文字节数，必须是 AES_BLOCK_SIZE 的整数倍
/// @param out 密文缓冲区，长度 `len`
/// @return 0 成功；-1 参数为空或长度非法
i32 aes_cbc_encrypt(const aes_ctx_t* ctx, const u8 iv[AES_BLOCK_SIZE], const u8* in, usize len, u8* out);

///
/// @brief AES-CBC 解密（无填充，长度必须是 16 的整数倍）
///
/// @param ctx 已通过 `aes_init` 初始化的上下文
/// @param iv 初始向量（16 字节），不会被修改
/// @param in 密文缓冲区，长度 `len`，允许与 `out` 指向同一缓冲区
/// @param len 密文字节数，必须是 AES_BLOCK_SIZE 的整数倍
/// @param out 明文缓冲区，长度 `len`
/// @return 0 成功；-1 参数为空或长度非法
i32 aes_cbc_decrypt(const aes_ctx_t* ctx, const u8 iv[AES_BLOCK_SIZE], const u8* in, usize len, u8* out);

#endif // !LIBCA_EM_CRYPTO_AES_H
