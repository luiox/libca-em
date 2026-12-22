/* AES-CMAC 单元测试：RFC 4493 / NIST SP 800-38B 标准向量与流式/错误路径 */
#include "aes_cmac.h"
#include <string.h>
#include <em_test/test.h>

static u8 _cmac_hex_nibble(char c)
{
    return (u8)((c >= 'a') ? (c - 'a' + 10) : (c - '0'));
}

static void _cmac_hex(const char* s, u8* out, usize n)
{
    for (usize i = 0; i < n; ++i) {
        out[i] = (u8)((_cmac_hex_nibble(s[2 * i]) << 4) | _cmac_hex_nibble(s[2 * i + 1]));
    }
}

/* RFC 4493 测试消息 M（64 字节），各用例按需取前 n 字节 */
static void _cmac_load_msg(u8* msg, usize n)
{
    static const char* const m_hex = "6bc1bee22e409f96e93d7e117393172a"
                                     "ae2d8a571e03ac9c9eb76fac45af8e51"
                                     "30c81c46a35ce411e5fbc1191a0a52ef"
                                     "f69f2445df4f9b17ad2b417be66c3710";
    _cmac_hex(m_hex, msg, n);
}

/* ===== AES-128（RFC 4493 第 4 节） ===== */

TEST_CASE(aes_cmac128_empty)
{
    u8 key[16], mac[16], expect[16];
    _cmac_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    _cmac_hex("bb1d6929e95937287fa37d129b756746", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_cmac(key, 16, NULL, 0, mac));
    TEST_ASSERT_EQUAL_MEMORY(expect, mac, 16);
}

TEST_CASE(aes_cmac128_one_block)
{
    u8 key[16], msg[16], mac[16], expect[16];
    _cmac_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    _cmac_load_msg(msg, 16);
    _cmac_hex("070a16b46b4d4144f79bdd9dd04a287c", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_cmac(key, 16, msg, 16, mac));
    TEST_ASSERT_EQUAL_MEMORY(expect, mac, 16);
}

TEST_CASE(aes_cmac128_40bytes)
{
    u8 key[16], msg[40], mac[16], expect[16];
    _cmac_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    _cmac_load_msg(msg, 40);
    _cmac_hex("dfa66747de9ae63030ca32611497c827", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_cmac(key, 16, msg, 40, mac));
    TEST_ASSERT_EQUAL_MEMORY(expect, mac, 16);
}

TEST_CASE(aes_cmac128_64bytes)
{
    u8 key[16], msg[64], mac[16], expect[16];
    _cmac_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    _cmac_load_msg(msg, 64);
    _cmac_hex("51f0bebf7e3b9d92fc49741779363cfe", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_cmac(key, 16, msg, 64, mac));
    TEST_ASSERT_EQUAL_MEMORY(expect, mac, 16);
}

/* ===== 边界长度（不完整尾块 1 字节 / 整块后多 1 字节） ===== */

TEST_CASE(aes_cmac128_1byte)
{
    u8 key[16], msg[1], mac[16], expect[16];
    _cmac_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    _cmac_load_msg(msg, 1);
    _cmac_hex("8e48c3c1d9f1c17c295c7aefd232bb14", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_cmac(key, 16, msg, 1, mac));
    TEST_ASSERT_EQUAL_MEMORY(expect, mac, 16);
}

TEST_CASE(aes_cmac128_17bytes)
{
    u8 key[16], msg[17], mac[16], expect[16];
    _cmac_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    _cmac_load_msg(msg, 17);
    _cmac_hex("bc72cc168ec5a1434dcdb20bc1a2c2a4", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_cmac(key, 16, msg, 17, mac));
    TEST_ASSERT_EQUAL_MEMORY(expect, mac, 16);
}

/* ===== AES-192（NIST SP 800-38B 向量，OpenSSL 交叉验证） ===== */

TEST_CASE(aes_cmac192_empty)
{
    u8 key[24], mac[16], expect[16];
    _cmac_hex("8e73b0f7da0e6452c810f32b809079e562f8ead2522c6b7b", key, 24);
    _cmac_hex("d17ddf46adaacde531cac483de7a9367", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_cmac(key, 24, NULL, 0, mac));
    TEST_ASSERT_EQUAL_MEMORY(expect, mac, 16);
}

TEST_CASE(aes_cmac192_one_block)
{
    u8 key[24], msg[16], mac[16], expect[16];
    _cmac_hex("8e73b0f7da0e6452c810f32b809079e562f8ead2522c6b7b", key, 24);
    _cmac_load_msg(msg, 16);
    _cmac_hex("9e99a7bf31e710900662f65e617c5184", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_cmac(key, 24, msg, 16, mac));
    TEST_ASSERT_EQUAL_MEMORY(expect, mac, 16);
}

TEST_CASE(aes_cmac192_40bytes)
{
    u8 key[24], msg[40], mac[16], expect[16];
    _cmac_hex("8e73b0f7da0e6452c810f32b809079e562f8ead2522c6b7b", key, 24);
    _cmac_load_msg(msg, 40);
    _cmac_hex("8a1de5be2eb31aad089a82e6ee908b0e", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_cmac(key, 24, msg, 40, mac));
    TEST_ASSERT_EQUAL_MEMORY(expect, mac, 16);
}

TEST_CASE(aes_cmac192_64bytes)
{
    u8 key[24], msg[64], mac[16], expect[16];
    _cmac_hex("8e73b0f7da0e6452c810f32b809079e562f8ead2522c6b7b", key, 24);
    _cmac_load_msg(msg, 64);
    _cmac_hex("a1d5df0eed790f794d77589659f39a11", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_cmac(key, 24, msg, 64, mac));
    TEST_ASSERT_EQUAL_MEMORY(expect, mac, 16);
}

/* ===== AES-256（NIST SP 800-38B 向量，OpenSSL 交叉验证） ===== */

TEST_CASE(aes_cmac256_empty)
{
    u8 key[32], mac[16], expect[16];
    _cmac_hex("603deb1015ca71be2b73aef0857d77811f352c073b6108d72d9810a30914dff4", key, 32);
    _cmac_hex("028962f61b7bf89efc6b551f4667d983", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_cmac(key, 32, NULL, 0, mac));
    TEST_ASSERT_EQUAL_MEMORY(expect, mac, 16);
}

TEST_CASE(aes_cmac256_1byte)
{
    u8 key[32], msg[1], mac[16], expect[16];
    _cmac_hex("603deb1015ca71be2b73aef0857d77811f352c073b6108d72d9810a30914dff4", key, 32);
    _cmac_load_msg(msg, 1);
    _cmac_hex("8f14c42a5ef673d1f1b9b47a613bedba", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_cmac(key, 32, msg, 1, mac));
    TEST_ASSERT_EQUAL_MEMORY(expect, mac, 16);
}

TEST_CASE(aes_cmac256_one_block)
{
    u8 key[32], msg[16], mac[16], expect[16];
    _cmac_hex("603deb1015ca71be2b73aef0857d77811f352c073b6108d72d9810a30914dff4", key, 32);
    _cmac_load_msg(msg, 16);
    _cmac_hex("28a7023f452e8f82bd4bf28d8c37c35c", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_cmac(key, 32, msg, 16, mac));
    TEST_ASSERT_EQUAL_MEMORY(expect, mac, 16);
}

TEST_CASE(aes_cmac256_64bytes)
{
    u8 key[32], msg[64], mac[16], expect[16];
    _cmac_hex("603deb1015ca71be2b73aef0857d77811f352c073b6108d72d9810a30914dff4", key, 32);
    _cmac_load_msg(msg, 64);
    _cmac_hex("e1992190549f6ed5696a2c056c315410", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_cmac(key, 32, msg, 64, mac));
    TEST_ASSERT_EQUAL_MEMORY(expect, mac, 16);
}

/* ===== 流式分片 ===== */

TEST_CASE(aes_cmac_stream_chunks)
{
    u8 key[16], msg[40], mac[16], expect[16];
    aes_cmac_ctx_t ctx;
    _cmac_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    _cmac_load_msg(msg, 40);
    _cmac_hex("dfa66747de9ae63030ca32611497c827", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_cmac_init(&ctx, key, 16));
    TEST_ASSERT_EQUAL_INT(0, aes_cmac_update(&ctx, msg, 1));
    TEST_ASSERT_EQUAL_INT(0, aes_cmac_update(&ctx, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, aes_cmac_update(&ctx, msg + 1, 15));
    TEST_ASSERT_EQUAL_INT(0, aes_cmac_update(&ctx, msg + 16, 24));
    TEST_ASSERT_EQUAL_INT(0, aes_cmac_final(&ctx, mac));
    TEST_ASSERT_EQUAL_MEMORY(expect, mac, 16);
}

TEST_CASE(aes_cmac_stream_bytewise_17bytes)
{
    u8 key[16], msg[17], mac[16], expect[16];
    aes_cmac_ctx_t ctx;
    _cmac_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    _cmac_load_msg(msg, 17);
    _cmac_hex("bc72cc168ec5a1434dcdb20bc1a2c2a4", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_cmac_init(&ctx, key, 16));
    for (usize i = 0; i < 17; ++i) {
        TEST_ASSERT_EQUAL_INT(0, aes_cmac_update(&ctx, msg + i, 1));
    }
    TEST_ASSERT_EQUAL_INT(0, aes_cmac_final(&ctx, mac));
    TEST_ASSERT_EQUAL_MEMORY(expect, mac, 16);
}

TEST_CASE(aes_cmac_final_wipes_ctx)
{
    u8 key[16], msg[16], mac[16];
    aes_cmac_ctx_t ctx;
    const u8* raw = (const u8*)&ctx;
    u8 any = 0;

    _cmac_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    _cmac_load_msg(msg, 16);
    TEST_ASSERT_EQUAL_INT(0, aes_cmac_init(&ctx, key, 16));
    TEST_ASSERT_EQUAL_INT(0, aes_cmac_update(&ctx, msg, 16));
    TEST_ASSERT_EQUAL_INT(0, aes_cmac_final(&ctx, mac));

    for (usize i = 0; i < sizeof(ctx); ++i) any |= raw[i];
    TEST_ASSERT_EQUAL_UINT(0, any);
}

/* ===== 校验与错误路径 ===== */

TEST_CASE(aes_cmac_verify)
{
    u8 key[16], mac[16], expect[16];
    _cmac_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    _cmac_hex("bb1d6929e95937287fa37d129b756746", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_cmac(key, 16, NULL, 0, mac));
    TEST_ASSERT_EQUAL_INT(0, aes_cmac_verify(mac, expect));

    mac[15] ^= 0x01;
    TEST_ASSERT_EQUAL_INT(-1, aes_cmac_verify(mac, expect));
    TEST_ASSERT_EQUAL_INT(-1, aes_cmac_verify(NULL, expect));
    TEST_ASSERT_EQUAL_INT(-1, aes_cmac_verify(mac, NULL));
}

TEST_CASE(aes_cmac_invalid_args)
{
    u8 key[32], mac[16], data[16];
    aes_cmac_ctx_t ctx;
    memset(key, 0, sizeof(key));
    memset(data, 0, sizeof(data));

    TEST_ASSERT_EQUAL_INT(-1, aes_cmac_init(NULL, key, 16));
    TEST_ASSERT_EQUAL_INT(-1, aes_cmac_init(&ctx, NULL, 16));
    TEST_ASSERT_EQUAL_INT(-1, aes_cmac_init(&ctx, key, 0));
    TEST_ASSERT_EQUAL_INT(-1, aes_cmac_init(&ctx, key, 17));
    TEST_ASSERT_EQUAL_INT(-1, aes_cmac(NULL, 16, data, 16, mac));
    TEST_ASSERT_EQUAL_INT(-1, aes_cmac(key, 16, data, 16, NULL));
    TEST_ASSERT_EQUAL_INT(-1, aes_cmac(key, 17, data, 16, mac));
}

TEST_CASE(aes_cmac_update_final_invalid_args)
{
    u8 key[16], mac[16];
    aes_cmac_ctx_t ctx;
    _cmac_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);

    TEST_ASSERT_EQUAL_INT(-1, aes_cmac_update(NULL, key, 16));
    TEST_ASSERT_EQUAL_INT(-1, aes_cmac_update(&ctx, NULL, 16));

    TEST_ASSERT_EQUAL_INT(0, aes_cmac_init(&ctx, key, 16));
    TEST_ASSERT_EQUAL_INT(0, aes_cmac_update(&ctx, NULL, 0));
    TEST_ASSERT_EQUAL_INT(-1, aes_cmac_final(&ctx, NULL));
}
