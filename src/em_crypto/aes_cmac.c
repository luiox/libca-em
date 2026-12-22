#include "aes_cmac.h"
#include <em_base/debug.h>
#include <string.h>

/// @brief 擦除栈上的中间数据，避免被优化掉
static void _cmac_wipe(void* p, usize n)
{
    volatile u8* v = (volatile u8*)p;
    while (n-- > 0) *v++ = 0;
}

/// @brief RFC 4493 subkey generation 的左移 1 位（128 位大端），溢出时异或 Rb=0x87
static void _cmac_double(const u8 in[AES_BLOCK_SIZE], u8 out[AES_BLOCK_SIZE])
{
    u8 carry = 0;
    for (usize i = AES_BLOCK_SIZE; i > 0; --i) {
        u8 b = in[i - 1];
        out[i - 1] = (u8)((b << 1) | carry);
        carry = (u8)(b >> 7);
    }
    if (carry != 0) out[AES_BLOCK_SIZE - 1] ^= 0x87u;
}

/// @brief 处理一个完整中间分组：X = AES_K(X ^ block)
static void _cmac_process_block(aes_cmac_ctx_t* ctx, const u8 block[AES_BLOCK_SIZE])
{
    u8 blk[AES_BLOCK_SIZE];
    for (usize i = 0; i < AES_BLOCK_SIZE; ++i) blk[i] = (u8)(ctx->x[i] ^ block[i]);
    aes_encrypt_block(&ctx->aes, blk, ctx->x);
    _cmac_wipe(blk, sizeof(blk));
}

i32 aes_cmac_init(aes_cmac_ctx_t* ctx, const u8* key, usize key_len)
{
    u8 zero[AES_BLOCK_SIZE];
    u8 l[AES_BLOCK_SIZE];

    param_check(ctx != NULL);
    param_check(key != NULL);
    if (ctx == NULL || key == NULL) return -1;

    memset(ctx, 0, sizeof(*ctx));
    if (aes_init(&ctx->aes, key, key_len) != 0) return -1;

    // L = AES_K(0^128)，K1 = dbl(L)，K2 = dbl(K1)
    memset(zero, 0, sizeof(zero));
    aes_encrypt_block(&ctx->aes, zero, l);
    _cmac_double(l, ctx->k1);
    _cmac_double(ctx->k1, ctx->k2);
    _cmac_wipe(l, sizeof(l));
    return 0;
}

i32 aes_cmac_update(aes_cmac_ctx_t* ctx, const u8* data, usize len)
{
    param_check(ctx != NULL);
    if (ctx == NULL) return -1;
    if (len == 0) return 0;
    if (data == NULL) return -1;

    while (len > 0) {
        usize take;
        // 缓冲已满且还有后续数据：该分组不是最后一块，按中间分组处理
        if (ctx->buf_len == AES_BLOCK_SIZE) {
            _cmac_process_block(ctx, ctx->buf);
            ctx->buf_len = 0;
        }
        take = AES_BLOCK_SIZE - ctx->buf_len;
        if (take > len) take = len;
        memcpy(ctx->buf + ctx->buf_len, data, take);
        ctx->buf_len += take;
        data += take;
        len -= take;
    }
    return 0;
}

i32 aes_cmac_final(aes_cmac_ctx_t* ctx, u8 mac[AES_CMAC_MAC_SIZE])
{
    u8 last[AES_BLOCK_SIZE];

    param_check(ctx != NULL);
    param_check(mac != NULL);
    if (ctx == NULL || mac == NULL) return -1;

    if (ctx->buf_len == AES_BLOCK_SIZE) {
        // 完整尾块：M_last ^ K1
        for (usize i = 0; i < AES_BLOCK_SIZE; ++i) {
            last[i] = (u8)(ctx->x[i] ^ ctx->buf[i] ^ ctx->k1[i]);
        }
    } else {
        // 不完整尾块（含空消息）：填充 0x80 0x00... 后 ^ K2
        ctx->buf[ctx->buf_len] = 0x80u;
        if (ctx->buf_len + 1 < AES_BLOCK_SIZE) {
            memset(ctx->buf + ctx->buf_len + 1, 0, AES_BLOCK_SIZE - ctx->buf_len - 1);
        }
        for (usize i = 0; i < AES_BLOCK_SIZE; ++i) {
            last[i] = (u8)(ctx->x[i] ^ ctx->buf[i] ^ ctx->k2[i]);
        }
    }

    aes_encrypt_block(&ctx->aes, last, mac);

    _cmac_wipe(last, sizeof(last));
    _cmac_wipe(ctx, sizeof(*ctx));
    return 0;
}

i32 aes_cmac(const u8* key, usize key_len, const u8* msg, usize msg_len, u8 mac[AES_CMAC_MAC_SIZE])
{
    aes_cmac_ctx_t ctx;
    i32 ret;

    param_check(mac != NULL);
    if (mac == NULL) return -1;

    ret = aes_cmac_init(&ctx, key, key_len);
    if (ret != 0) return ret;
    if (aes_cmac_update(&ctx, msg, msg_len) != 0) {
        _cmac_wipe(&ctx, sizeof(ctx));
        return -1;
    }
    return aes_cmac_final(&ctx, mac);
}

i32 aes_cmac_verify(const u8* mac, const u8* expected)
{
    u8 diff = 0;

    param_check(mac != NULL);
    param_check(expected != NULL);
    if (mac == NULL || expected == NULL) return -1;

    // 常数时间逐字节比较，不提前返回
    for (usize i = 0; i < AES_CMAC_MAC_SIZE; ++i) diff |= (u8)(mac[i] ^ expected[i]);
    return (diff == 0) ? 0 : -1;
}
