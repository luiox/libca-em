#include "aes.h"
#include <em_base/debug.h>
#include <string.h>

// ---- AES 常量表 ----

/// @brief FIPS-197 S 盒
static const u8 g_aes_sbox[256] = {
    0x63, 0x7c, 0x77, 0x7b, 0xf2, 0x6b, 0x6f, 0xc5, 0x30, 0x01, 0x67, 0x2b, 0xfe, 0xd7, 0xab, 0x76,
    0xca, 0x82, 0xc9, 0x7d, 0xfa, 0x59, 0x47, 0xf0, 0xad, 0xd4, 0xa2, 0xaf, 0x9c, 0xa4, 0x72, 0xc0,
    0xb7, 0xfd, 0x93, 0x26, 0x36, 0x3f, 0xf7, 0xcc, 0x34, 0xa5, 0xe5, 0xf1, 0x71, 0xd8, 0x31, 0x15,
    0x04, 0xc7, 0x23, 0xc3, 0x18, 0x96, 0x05, 0x9a, 0x07, 0x12, 0x80, 0xe2, 0xeb, 0x27, 0xb2, 0x75,
    0x09, 0x83, 0x2c, 0x1a, 0x1b, 0x6e, 0x5a, 0xa0, 0x52, 0x3b, 0xd6, 0xb3, 0x29, 0xe3, 0x2f, 0x84,
    0x53, 0xd1, 0x00, 0xed, 0x20, 0xfc, 0xb1, 0x5b, 0x6a, 0xcb, 0xbe, 0x39, 0x4a, 0x4c, 0x58, 0xcf,
    0xd0, 0xef, 0xaa, 0xfb, 0x43, 0x4d, 0x33, 0x85, 0x45, 0xf9, 0x02, 0x7f, 0x50, 0x3c, 0x9f, 0xa8,
    0x51, 0xa3, 0x40, 0x8f, 0x92, 0x9d, 0x38, 0xf5, 0xbc, 0xb6, 0xda, 0x21, 0x10, 0xff, 0xf3, 0xd2,
    0xcd, 0x0c, 0x13, 0xec, 0x5f, 0x97, 0x44, 0x17, 0xc4, 0xa7, 0x7e, 0x3d, 0x64, 0x5d, 0x19, 0x73,
    0x60, 0x81, 0x4f, 0xdc, 0x22, 0x2a, 0x90, 0x88, 0x46, 0xee, 0xb8, 0x14, 0xde, 0x5e, 0x0b, 0xdb,
    0xe0, 0x32, 0x3a, 0x0a, 0x49, 0x06, 0x24, 0x5c, 0xc2, 0xd3, 0xac, 0x62, 0x91, 0x95, 0xe4, 0x79,
    0xe7, 0xc8, 0x37, 0x6d, 0x8d, 0xd5, 0x4e, 0xa9, 0x6c, 0x56, 0xf4, 0xea, 0x65, 0x7a, 0xae, 0x08,
    0xba, 0x78, 0x25, 0x2e, 0x1c, 0xa6, 0xb4, 0xc6, 0xe8, 0xdd, 0x74, 0x1f, 0x4b, 0xbd, 0x8b, 0x8a,
    0x70, 0x3e, 0xb5, 0x66, 0x48, 0x03, 0xf6, 0x0e, 0x61, 0x35, 0x57, 0xb9, 0x86, 0xc1, 0x1d, 0x9e,
    0xe1, 0xf8, 0x98, 0x11, 0x69, 0xd9, 0x8e, 0x94, 0x9b, 0x1e, 0x87, 0xe9, 0xce, 0x55, 0x28, 0xdf,
    0x8c, 0xa1, 0x89, 0x0d, 0xbf, 0xe6, 0x42, 0x68, 0x41, 0x99, 0x2d, 0x0f, 0xb0, 0x54, 0xbb, 0x16
};

/// @brief FIPS-197 逆 S 盒
static const u8 g_aes_inv_sbox[256] = {
    0x52, 0x09, 0x6a, 0xd5, 0x30, 0x36, 0xa5, 0x38, 0xbf, 0x40, 0xa3, 0x9e, 0x81, 0xf3, 0xd7, 0xfb,
    0x7c, 0xe3, 0x39, 0x82, 0x9b, 0x2f, 0xff, 0x87, 0x34, 0x8e, 0x43, 0x44, 0xc4, 0xde, 0xe9, 0xcb,
    0x54, 0x7b, 0x94, 0x32, 0xa6, 0xc2, 0x23, 0x3d, 0xee, 0x4c, 0x95, 0x0b, 0x42, 0xfa, 0xc3, 0x4e,
    0x08, 0x2e, 0xa1, 0x66, 0x28, 0xd9, 0x24, 0xb2, 0x76, 0x5b, 0xa2, 0x49, 0x6d, 0x8b, 0xd1, 0x25,
    0x72, 0xf8, 0xf6, 0x64, 0x86, 0x68, 0x98, 0x16, 0xd4, 0xa4, 0x5c, 0xcc, 0x5d, 0x65, 0xb6, 0x92,
    0x6c, 0x70, 0x48, 0x50, 0xfd, 0xed, 0xb9, 0xda, 0x5e, 0x15, 0x46, 0x57, 0xa7, 0x8d, 0x9d, 0x84,
    0x90, 0xd8, 0xab, 0x00, 0x8c, 0xbc, 0xd3, 0x0a, 0xf7, 0xe4, 0x58, 0x05, 0xb8, 0xb3, 0x45, 0x06,
    0xd0, 0x2c, 0x1e, 0x8f, 0xca, 0x3f, 0x0f, 0x02, 0xc1, 0xaf, 0xbd, 0x03, 0x01, 0x13, 0x8a, 0x6b,
    0x3a, 0x91, 0x11, 0x41, 0x4f, 0x67, 0xdc, 0xea, 0x97, 0xf2, 0xcf, 0xce, 0xf0, 0xb4, 0xe6, 0x73,
    0x96, 0xac, 0x74, 0x22, 0xe7, 0xad, 0x35, 0x85, 0xe2, 0xf9, 0x37, 0xe8, 0x1c, 0x75, 0xdf, 0x6e,
    0x47, 0xf1, 0x1a, 0x71, 0x1d, 0x29, 0xc5, 0x89, 0x6f, 0xb7, 0x62, 0x0e, 0xaa, 0x18, 0xbe, 0x1b,
    0xfc, 0x56, 0x3e, 0x4b, 0xc6, 0xd2, 0x79, 0x20, 0x9a, 0xdb, 0xc0, 0xfe, 0x78, 0xcd, 0x5a, 0xf4,
    0x1f, 0xdd, 0xa8, 0x33, 0x88, 0x07, 0xc7, 0x31, 0xb1, 0x12, 0x10, 0x59, 0x27, 0x80, 0xec, 0x5f,
    0x60, 0x51, 0x7f, 0xa9, 0x19, 0xb5, 0x4a, 0x0d, 0x2d, 0xe5, 0x7a, 0x9f, 0x93, 0xc9, 0x9c, 0xef,
    0xa0, 0xe0, 0x3b, 0x4d, 0xae, 0x2a, 0xf5, 0xb0, 0xc8, 0xeb, 0xbb, 0x3c, 0x83, 0x53, 0x99, 0x61,
    0x17, 0x2b, 0x04, 0x7e, 0xba, 0x77, 0xd6, 0x26, 0xe1, 0x69, 0x14, 0x63, 0x55, 0x21, 0x0c, 0x7d
};

// ---- GF(2^8) 运算与内部工具 ----

static u8 _aes_xtime(u8 v)
{
    return (u8)((v << 1) ^ ((v & 0x80u) ? 0x1bu : 0x00u));
}

static u8 _aes_gmul(u8 a, u8 b)
{
    u8 r = 0;
    while (b != 0) {
        if ((b & 0x01u) != 0) r ^= a;
        a = _aes_xtime(a);
        b >>= 1;
    }
    return r;
}

/// @brief 擦除栈上的中间数据，避免被优化掉
static void _aes_wipe(void* p, usize n)
{
    volatile u8* v = (volatile u8*)p;
    while (n-- > 0) *v++ = 0;
}

static u32 _aes_load_be32(const u8* p)
{
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | (u32)p[3];
}

static void _aes_store_be32(u8* p, u32 v)
{
    p[0] = (u8)(v >> 24);
    p[1] = (u8)(v >> 16);
    p[2] = (u8)(v >> 8);
    p[3] = (u8)v;
}

static u32 _aes_sub_word(u32 w)
{
    return ((u32)g_aes_sbox[(w >> 24) & 0xffu] << 24) | ((u32)g_aes_sbox[(w >> 16) & 0xffu] << 16) |
           ((u32)g_aes_sbox[(w >> 8) & 0xffu] << 8) | (u32)g_aes_sbox[w & 0xffu];
}

static u32 _aes_rot_word(u32 w)
{
    return (w << 8) | (w >> 24);
}

// ---- 轮变换 ----

static void _aes_add_round_key(u8 st[AES_BLOCK_SIZE], const u8* rk)
{
    for (usize i = 0; i < AES_BLOCK_SIZE; ++i) st[i] ^= rk[i];
}

static void _aes_sub_bytes(u8 st[AES_BLOCK_SIZE])
{
    for (usize i = 0; i < AES_BLOCK_SIZE; ++i) st[i] = g_aes_sbox[st[i]];
}

static void _aes_inv_sub_bytes(u8 st[AES_BLOCK_SIZE])
{
    for (usize i = 0; i < AES_BLOCK_SIZE; ++i) st[i] = g_aes_inv_sbox[st[i]];
}

static void _aes_shift_rows(u8 st[AES_BLOCK_SIZE])
{
    u8 t;
    // 行 1 左移 1
    t = st[1]; st[1] = st[5]; st[5] = st[9]; st[9] = st[13]; st[13] = t;
    // 行 2 左移 2
    t = st[2]; st[2] = st[10]; st[10] = t;
    t = st[6]; st[6] = st[14]; st[14] = t;
    // 行 3 左移 3
    t = st[15]; st[15] = st[11]; st[11] = st[7]; st[7] = st[3]; st[3] = t;
}

static void _aes_inv_shift_rows(u8 st[AES_BLOCK_SIZE])
{
    u8 t;
    // 行 1 右移 1
    t = st[13]; st[13] = st[9]; st[9] = st[5]; st[5] = st[1]; st[1] = t;
    // 行 2 右移 2
    t = st[2]; st[2] = st[10]; st[10] = t;
    t = st[6]; st[6] = st[14]; st[14] = t;
    // 行 3 右移 3
    t = st[3]; st[3] = st[7]; st[7] = st[11]; st[11] = st[15]; st[15] = t;
}

static void _aes_mix_columns(u8 st[AES_BLOCK_SIZE])
{
    for (usize c = 0; c < 4; ++c) {
        u8* col = st + 4 * c;
        const u8 a0 = col[0], a1 = col[1], a2 = col[2], a3 = col[3];
        col[0] = (u8)(_aes_gmul(a0, 2) ^ _aes_gmul(a1, 3) ^ a2 ^ a3);
        col[1] = (u8)(a0 ^ _aes_gmul(a1, 2) ^ _aes_gmul(a2, 3) ^ a3);
        col[2] = (u8)(a0 ^ a1 ^ _aes_gmul(a2, 2) ^ _aes_gmul(a3, 3));
        col[3] = (u8)(_aes_gmul(a0, 3) ^ a1 ^ a2 ^ _aes_gmul(a3, 2));
    }
}

static void _aes_inv_mix_columns(u8 st[AES_BLOCK_SIZE])
{
    for (usize c = 0; c < 4; ++c) {
        u8* col = st + 4 * c;
        const u8 a0 = col[0], a1 = col[1], a2 = col[2], a3 = col[3];
        col[0] = (u8)(_aes_gmul(a0, 14) ^ _aes_gmul(a1, 11) ^ _aes_gmul(a2, 13) ^ _aes_gmul(a3, 9));
        col[1] = (u8)(_aes_gmul(a0, 9) ^ _aes_gmul(a1, 14) ^ _aes_gmul(a2, 11) ^ _aes_gmul(a3, 13));
        col[2] = (u8)(_aes_gmul(a0, 13) ^ _aes_gmul(a1, 9) ^ _aes_gmul(a2, 14) ^ _aes_gmul(a3, 11));
        col[3] = (u8)(_aes_gmul(a0, 11) ^ _aes_gmul(a1, 13) ^ _aes_gmul(a2, 9) ^ _aes_gmul(a3, 14));
    }
}

// FIPS-197 Cipher：state 按列主序线性化，state[r + 4*c] 对应输入第 (4*c + r) 字节
static void _aes_cipher(const u8* rk, u32 nr, const u8 in[AES_BLOCK_SIZE], u8 out[AES_BLOCK_SIZE])
{
    u8 st[AES_BLOCK_SIZE];
    memcpy(st, in, AES_BLOCK_SIZE);

    _aes_add_round_key(st, rk);
    for (u32 round = 1; round < nr; ++round) {
        _aes_sub_bytes(st);
        _aes_shift_rows(st);
        _aes_mix_columns(st);
        _aes_add_round_key(st, rk + AES_BLOCK_SIZE * round);
    }
    _aes_sub_bytes(st);
    _aes_shift_rows(st);
    _aes_add_round_key(st, rk + AES_BLOCK_SIZE * nr);

    memcpy(out, st, AES_BLOCK_SIZE);
    _aes_wipe(st, sizeof(st));
}

// FIPS-197 InvCipher：复用加密轮密钥（等效逆密码，无额外逆密钥表）
static void _aes_inv_cipher(const u8* rk, u32 nr, const u8 in[AES_BLOCK_SIZE], u8 out[AES_BLOCK_SIZE])
{
    u8 st[AES_BLOCK_SIZE];
    memcpy(st, in, AES_BLOCK_SIZE);

    _aes_add_round_key(st, rk + AES_BLOCK_SIZE * nr);
    for (u32 round = nr - 1; round >= 1; --round) {
        _aes_inv_shift_rows(st);
        _aes_inv_sub_bytes(st);
        _aes_add_round_key(st, rk + AES_BLOCK_SIZE * round);
        _aes_inv_mix_columns(st);
    }
    _aes_inv_shift_rows(st);
    _aes_inv_sub_bytes(st);
    _aes_add_round_key(st, rk);

    memcpy(out, st, AES_BLOCK_SIZE);
    _aes_wipe(st, sizeof(st));
}

// ---- 公开接口 ----

i32 aes_init(aes_ctx_t* ctx, const u8* key, usize key_len)
{
    u32 w[4 * (AES_MAX_ROUNDS + 1)];
    usize nk, nr, total;
    u8 rcon = 0x01u;

    param_check(ctx != NULL);
    param_check(key != NULL);
    if (ctx == NULL || key == NULL) return -1;
    if (key_len != AES_KEY_LEN_128 && key_len != AES_KEY_LEN_192 && key_len != AES_KEY_LEN_256) return -1;

    nk = key_len / 4;
    nr = nk + 6;
    total = 4 * (nr + 1);

    for (usize i = 0; i < nk; ++i) w[i] = _aes_load_be32(key + 4 * i);
    for (usize i = nk; i < total; ++i) {
        u32 t = w[i - 1];
        if (i % nk == 0) {
            t = _aes_sub_word(_aes_rot_word(t)) ^ ((u32)rcon << 24);
            rcon = _aes_xtime(rcon);
        } else if (nk > 6 && (i % nk) == 4) {
            t = _aes_sub_word(t);
        }
        w[i] = w[i - nk] ^ t;
    }

    ctx->nr = (u32)nr;
    for (usize i = 0; i < total; ++i) _aes_store_be32(ctx->rk + 4 * i, w[i]);

    _aes_wipe(w, sizeof(w));
    return 0;
}

void aes_encrypt_block(const aes_ctx_t* ctx, const u8 in[AES_BLOCK_SIZE], u8 out[AES_BLOCK_SIZE])
{
    param_check(ctx != NULL);
    param_check(in != NULL);
    param_check(out != NULL);
    if (ctx == NULL || in == NULL || out == NULL) return;
    _aes_cipher(ctx->rk, ctx->nr, in, out);
}

void aes_decrypt_block(const aes_ctx_t* ctx, const u8 in[AES_BLOCK_SIZE], u8 out[AES_BLOCK_SIZE])
{
    param_check(ctx != NULL);
    param_check(in != NULL);
    param_check(out != NULL);
    if (ctx == NULL || in == NULL || out == NULL) return;
    _aes_inv_cipher(ctx->rk, ctx->nr, in, out);
}

i32 aes_cbc_encrypt(const aes_ctx_t* ctx, const u8 iv[AES_BLOCK_SIZE], const u8* in, usize len, u8* out)
{
    u8 feedback[AES_BLOCK_SIZE];
    u8 block[AES_BLOCK_SIZE];

    param_check(ctx != NULL);
    param_check(iv != NULL);
    param_check(in != NULL);
    param_check(out != NULL);
    if (ctx == NULL || iv == NULL || in == NULL || out == NULL) return -1;
    if (len == 0) return 0;
    if ((len % AES_BLOCK_SIZE) != 0) return -1;

    memcpy(feedback, iv, AES_BLOCK_SIZE);
    for (usize off = 0; off < len; off += AES_BLOCK_SIZE) {
        for (usize i = 0; i < AES_BLOCK_SIZE; ++i) block[i] = (u8)(in[off + i] ^ feedback[i]);
        _aes_cipher(ctx->rk, ctx->nr, block, feedback);
        memcpy(out + off, feedback, AES_BLOCK_SIZE);
    }

    _aes_wipe(feedback, sizeof(feedback));
    _aes_wipe(block, sizeof(block));
    return 0;
}

i32 aes_cbc_decrypt(const aes_ctx_t* ctx, const u8 iv[AES_BLOCK_SIZE], const u8* in, usize len, u8* out)
{
    u8 feedback[AES_BLOCK_SIZE];
    u8 cipher[AES_BLOCK_SIZE];
    u8 block[AES_BLOCK_SIZE];

    param_check(ctx != NULL);
    param_check(iv != NULL);
    param_check(in != NULL);
    param_check(out != NULL);
    if (ctx == NULL || iv == NULL || in == NULL || out == NULL) return -1;
    if (len == 0) return 0;
    if ((len % AES_BLOCK_SIZE) != 0) return -1;

    memcpy(feedback, iv, AES_BLOCK_SIZE);
    for (usize off = 0; off < len; off += AES_BLOCK_SIZE) {
        memcpy(cipher, in + off, AES_BLOCK_SIZE);
        _aes_inv_cipher(ctx->rk, ctx->nr, cipher, block);
        for (usize i = 0; i < AES_BLOCK_SIZE; ++i) block[i] ^= feedback[i];
        memcpy(out + off, block, AES_BLOCK_SIZE);
        memcpy(feedback, cipher, AES_BLOCK_SIZE);
    }

    _aes_wipe(feedback, sizeof(feedback));
    _aes_wipe(cipher, sizeof(cipher));
    _aes_wipe(block, sizeof(block));
    return 0;
}
