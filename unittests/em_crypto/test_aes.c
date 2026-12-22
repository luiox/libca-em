/* AES-128/192/256 单元测试：FIPS-197 与 SP 800-38A 标准向量 */
#include "aes.h"
#include <string.h>
#include <em_test/test.h>

static u8 _aes_hex_nibble(char c)
{
    return (u8)((c >= 'a') ? (c - 'a' + 10) : (c - '0'));
}

static void _aes_hex(const char* s, u8* out, usize n)
{
    for (usize i = 0; i < n; ++i) {
        out[i] = (u8)((_aes_hex_nibble(s[2 * i]) << 4) | _aes_hex_nibble(s[2 * i + 1]));
    }
}

/* ===== FIPS-197 附录 C 单块向量 ===== */

TEST_CASE(aes_fips197_encrypt_128)
{
    u8 key[16], pt[16], expect[16], out[16];
    aes_ctx_t ctx;
    _aes_hex("000102030405060708090a0b0c0d0e0f", key, 16);
    _aes_hex("00112233445566778899aabbccddeeff", pt, 16);
    _aes_hex("69c4e0d86a7b0430d8cdb78070b4c55a", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_init(&ctx, key, AES_KEY_LEN_128));
    aes_encrypt_block(&ctx, pt, out);
    TEST_ASSERT_EQUAL_MEMORY(expect, out, 16);
}

TEST_CASE(aes_fips197_decrypt_128)
{
    u8 key[16], ct[16], expect[16], out[16];
    aes_ctx_t ctx;
    _aes_hex("000102030405060708090a0b0c0d0e0f", key, 16);
    _aes_hex("69c4e0d86a7b0430d8cdb78070b4c55a", ct, 16);
    _aes_hex("00112233445566778899aabbccddeeff", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_init(&ctx, key, AES_KEY_LEN_128));
    aes_decrypt_block(&ctx, ct, out);
    TEST_ASSERT_EQUAL_MEMORY(expect, out, 16);
}

TEST_CASE(aes_fips197_encrypt_192)
{
    u8 key[24], pt[16], expect[16], out[16];
    aes_ctx_t ctx;
    _aes_hex("000102030405060708090a0b0c0d0e0f1011121314151617", key, 24);
    _aes_hex("00112233445566778899aabbccddeeff", pt, 16);
    _aes_hex("dda97ca4864cdfe06eaf70a0ec0d7191", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_init(&ctx, key, AES_KEY_LEN_192));
    aes_encrypt_block(&ctx, pt, out);
    TEST_ASSERT_EQUAL_MEMORY(expect, out, 16);
}

TEST_CASE(aes_fips197_decrypt_192)
{
    u8 key[24], ct[16], expect[16], out[16];
    aes_ctx_t ctx;
    _aes_hex("000102030405060708090a0b0c0d0e0f1011121314151617", key, 24);
    _aes_hex("dda97ca4864cdfe06eaf70a0ec0d7191", ct, 16);
    _aes_hex("00112233445566778899aabbccddeeff", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_init(&ctx, key, AES_KEY_LEN_192));
    aes_decrypt_block(&ctx, ct, out);
    TEST_ASSERT_EQUAL_MEMORY(expect, out, 16);
}

TEST_CASE(aes_fips197_encrypt_256)
{
    u8 key[32], pt[16], expect[16], out[16];
    aes_ctx_t ctx;
    _aes_hex("000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f", key, 32);
    _aes_hex("00112233445566778899aabbccddeeff", pt, 16);
    _aes_hex("8ea2b7ca516745bfeafc49904b496089", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_init(&ctx, key, AES_KEY_LEN_256));
    aes_encrypt_block(&ctx, pt, out);
    TEST_ASSERT_EQUAL_MEMORY(expect, out, 16);
}

TEST_CASE(aes_fips197_decrypt_256)
{
    u8 key[32], ct[16], expect[16], out[16];
    aes_ctx_t ctx;
    _aes_hex("000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f", key, 32);
    _aes_hex("8ea2b7ca516745bfeafc49904b496089", ct, 16);
    _aes_hex("00112233445566778899aabbccddeeff", expect, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_init(&ctx, key, AES_KEY_LEN_256));
    aes_decrypt_block(&ctx, ct, out);
    TEST_ASSERT_EQUAL_MEMORY(expect, out, 16);
}

TEST_CASE(aes_encrypt_block_inplace)
{
    u8 key[16], buf[16], expect[16], pt[16];
    aes_ctx_t ctx;
    _aes_hex("000102030405060708090a0b0c0d0e0f", key, 16);
    _aes_hex("00112233445566778899aabbccddeeff", pt, 16);
    _aes_hex("69c4e0d86a7b0430d8cdb78070b4c55a", expect, 16);
    memcpy(buf, pt, 16);

    TEST_ASSERT_EQUAL_INT(0, aes_init(&ctx, key, AES_KEY_LEN_128));
    aes_encrypt_block(&ctx, buf, buf);
    TEST_ASSERT_EQUAL_MEMORY(expect, buf, 16);
    aes_decrypt_block(&ctx, buf, buf);
    TEST_ASSERT_EQUAL_MEMORY(pt, buf, 16);
}

/* ===== CBC 模式（SP 800-38A F.2.1/F.2.3/F.2.5） ===== */

static const char* const k_cbc_pt = "6bc1bee22e409f96e93d7e117393172a"
                                   "ae2d8a571e03ac9c9eb76fac45af8e51"
                                   "30c81c46a35ce411e5fbc1191a0a52ef"
                                   "f69f2445df4f9b17ad2b417be66c3710";
static const char* const k_cbc_iv = "000102030405060708090a0b0c0d0e0f";

TEST_CASE(aes_cbc_encrypt_128)
{
    u8 key[16], iv[16], pt[64], expect[64], out[64];
    aes_ctx_t ctx;
    _aes_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    _aes_hex(k_cbc_iv, iv, 16);
    _aes_hex(k_cbc_pt, pt, 64);
    _aes_hex("7649abac8119b246cee98e9b12e9197d"
             "5086cb9b507219ee95db113a917678b2"
             "73bed6b8e3c1743b7116e69e22229516"
             "3ff1caa1681fac09120eca307586e1a7", expect, 64);

    TEST_ASSERT_EQUAL_INT(0, aes_init(&ctx, key, AES_KEY_LEN_128));
    TEST_ASSERT_EQUAL_INT(0, aes_cbc_encrypt(&ctx, iv, pt, 64, out));
    TEST_ASSERT_EQUAL_MEMORY(expect, out, 64);
}

TEST_CASE(aes_cbc_decrypt_128)
{
    u8 key[16], iv[16], ct[64], expect[64], out[64];
    aes_ctx_t ctx;
    _aes_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    _aes_hex(k_cbc_iv, iv, 16);
    _aes_hex("7649abac8119b246cee98e9b12e9197d"
             "5086cb9b507219ee95db113a917678b2"
             "73bed6b8e3c1743b7116e69e22229516"
             "3ff1caa1681fac09120eca307586e1a7", ct, 64);
    _aes_hex(k_cbc_pt, expect, 64);

    TEST_ASSERT_EQUAL_INT(0, aes_init(&ctx, key, AES_KEY_LEN_128));
    TEST_ASSERT_EQUAL_INT(0, aes_cbc_decrypt(&ctx, iv, ct, 64, out));
    TEST_ASSERT_EQUAL_MEMORY(expect, out, 64);
}

TEST_CASE(aes_cbc_encrypt_192)
{
    u8 key[24], iv[16], pt[64], expect[64], out[64];
    aes_ctx_t ctx;
    _aes_hex("8e73b0f7da0e6452c810f32b809079e562f8ead2522c6b7b", key, 24);
    _aes_hex(k_cbc_iv, iv, 16);
    _aes_hex(k_cbc_pt, pt, 64);
    _aes_hex("4f021db243bc633d7178183a9fa071e8"
             "b4d9ada9ad7dedf4e5e738763f69145a"
             "571b242012fb7ae07fa9baac3df102e0"
             "08b0e27988598881d920a9e64f5615cd", expect, 64);

    TEST_ASSERT_EQUAL_INT(0, aes_init(&ctx, key, AES_KEY_LEN_192));
    TEST_ASSERT_EQUAL_INT(0, aes_cbc_encrypt(&ctx, iv, pt, 64, out));
    TEST_ASSERT_EQUAL_MEMORY(expect, out, 64);
}

TEST_CASE(aes_cbc_decrypt_192)
{
    u8 key[24], iv[16], ct[64], expect[64], out[64];
    aes_ctx_t ctx;
    _aes_hex("8e73b0f7da0e6452c810f32b809079e562f8ead2522c6b7b", key, 24);
    _aes_hex(k_cbc_iv, iv, 16);
    _aes_hex("4f021db243bc633d7178183a9fa071e8"
             "b4d9ada9ad7dedf4e5e738763f69145a"
             "571b242012fb7ae07fa9baac3df102e0"
             "08b0e27988598881d920a9e64f5615cd", ct, 64);
    _aes_hex(k_cbc_pt, expect, 64);

    TEST_ASSERT_EQUAL_INT(0, aes_init(&ctx, key, AES_KEY_LEN_192));
    TEST_ASSERT_EQUAL_INT(0, aes_cbc_decrypt(&ctx, iv, ct, 64, out));
    TEST_ASSERT_EQUAL_MEMORY(expect, out, 64);
}

TEST_CASE(aes_cbc_encrypt_256)
{
    u8 key[32], iv[16], pt[64], expect[64], out[64];
    aes_ctx_t ctx;
    _aes_hex("603deb1015ca71be2b73aef0857d77811f352c073b6108d72d9810a30914dff4", key, 32);
    _aes_hex(k_cbc_iv, iv, 16);
    _aes_hex(k_cbc_pt, pt, 64);
    _aes_hex("f58c4c04d6e5f1ba779eabfb5f7bfbd6"
             "9cfc4e967edb808d679f777bc6702c7d"
             "39f23369a9d9bacfa530e26304231461"
             "b2eb05e2c39be9fcda6c19078c6a9d1b", expect, 64);

    TEST_ASSERT_EQUAL_INT(0, aes_init(&ctx, key, AES_KEY_LEN_256));
    TEST_ASSERT_EQUAL_INT(0, aes_cbc_encrypt(&ctx, iv, pt, 64, out));
    TEST_ASSERT_EQUAL_MEMORY(expect, out, 64);
}

TEST_CASE(aes_cbc_decrypt_256)
{
    u8 key[32], iv[16], ct[64], expect[64], out[64];
    aes_ctx_t ctx;
    _aes_hex("603deb1015ca71be2b73aef0857d77811f352c073b6108d72d9810a30914dff4", key, 32);
    _aes_hex(k_cbc_iv, iv, 16);
    _aes_hex("f58c4c04d6e5f1ba779eabfb5f7bfbd6"
             "9cfc4e967edb808d679f777bc6702c7d"
             "39f23369a9d9bacfa530e26304231461"
             "b2eb05e2c39be9fcda6c19078c6a9d1b", ct, 64);
    _aes_hex(k_cbc_pt, expect, 64);

    TEST_ASSERT_EQUAL_INT(0, aes_init(&ctx, key, AES_KEY_LEN_256));
    TEST_ASSERT_EQUAL_INT(0, aes_cbc_decrypt(&ctx, iv, ct, 64, out));
    TEST_ASSERT_EQUAL_MEMORY(expect, out, 64);
}

TEST_CASE(aes_cbc_inplace_roundtrip)
{
    u8 key[16], iv[16], pt[32], expect_ct[32], buf[32];
    aes_ctx_t ctx;
    _aes_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    _aes_hex(k_cbc_iv, iv, 16);
    _aes_hex(k_cbc_pt, pt, 32);
    _aes_hex("7649abac8119b246cee98e9b12e9197d"
             "5086cb9b507219ee95db113a917678b2", expect_ct, 32);
    memcpy(buf, pt, 32);

    TEST_ASSERT_EQUAL_INT(0, aes_init(&ctx, key, AES_KEY_LEN_128));
    TEST_ASSERT_EQUAL_INT(0, aes_cbc_encrypt(&ctx, iv, buf, 32, buf));
    TEST_ASSERT_EQUAL_MEMORY(expect_ct, buf, 32);
    TEST_ASSERT_EQUAL_INT(0, aes_cbc_decrypt(&ctx, iv, buf, 32, buf));
    TEST_ASSERT_EQUAL_MEMORY(pt, buf, 32);
}

TEST_CASE(aes_cbc_zero_len)
{
    u8 key[16], iv[16], out[16];
    aes_ctx_t ctx;
    memset(iv, 0, sizeof(iv));
    memset(out, 0x5a, sizeof(out));
    _aes_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    TEST_ASSERT_EQUAL_INT(0, aes_init(&ctx, key, AES_KEY_LEN_128));
    TEST_ASSERT_EQUAL_INT(0, aes_cbc_encrypt(&ctx, iv, out, 0, out));
    TEST_ASSERT_EQUAL_INT(0, aes_cbc_decrypt(&ctx, iv, out, 0, out));
    TEST_ASSERT_EQUAL_INT(0x5a, out[0]);
}

TEST_CASE(aes_cbc_bad_len)
{
    u8 key[16], iv[16], buf[64];
    aes_ctx_t ctx;
    _aes_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    memset(iv, 0, sizeof(iv));
    memset(buf, 0, sizeof(buf));
    TEST_ASSERT_EQUAL_INT(0, aes_init(&ctx, key, AES_KEY_LEN_128));

    TEST_ASSERT_EQUAL_INT(-1, aes_cbc_encrypt(&ctx, iv, buf, 1, buf));
    TEST_ASSERT_EQUAL_INT(-1, aes_cbc_encrypt(&ctx, iv, buf, 15, buf));
    TEST_ASSERT_EQUAL_INT(-1, aes_cbc_encrypt(&ctx, iv, buf, 17, buf));
    TEST_ASSERT_EQUAL_INT(-1, aes_cbc_decrypt(&ctx, iv, buf, 1, buf));
    TEST_ASSERT_EQUAL_INT(-1, aes_cbc_decrypt(&ctx, iv, buf, 15, buf));
    TEST_ASSERT_EQUAL_INT(-1, aes_cbc_decrypt(&ctx, iv, buf, 17, buf));
}

TEST_CASE(aes_cbc_null_args)
{
    u8 key[16], iv[16], buf[16];
    aes_ctx_t ctx;
    _aes_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    memset(iv, 0, sizeof(iv));
    memset(buf, 0, sizeof(buf));
    TEST_ASSERT_EQUAL_INT(0, aes_init(&ctx, key, AES_KEY_LEN_128));

    TEST_ASSERT_EQUAL_INT(-1, aes_cbc_encrypt(NULL, iv, buf, 16, buf));
    TEST_ASSERT_EQUAL_INT(-1, aes_cbc_encrypt(&ctx, NULL, buf, 16, buf));
    TEST_ASSERT_EQUAL_INT(-1, aes_cbc_encrypt(&ctx, iv, NULL, 16, buf));
    TEST_ASSERT_EQUAL_INT(-1, aes_cbc_encrypt(&ctx, iv, buf, 16, NULL));
    TEST_ASSERT_EQUAL_INT(-1, aes_cbc_decrypt(NULL, iv, buf, 16, buf));
    TEST_ASSERT_EQUAL_INT(-1, aes_cbc_decrypt(&ctx, NULL, buf, 16, buf));
    TEST_ASSERT_EQUAL_INT(-1, aes_cbc_decrypt(&ctx, iv, NULL, 16, buf));
    TEST_ASSERT_EQUAL_INT(-1, aes_cbc_decrypt(&ctx, iv, buf, 16, NULL));
}

TEST_CASE(aes_init_invalid_args)
{
    u8 key[32];
    aes_ctx_t ctx;
    memset(key, 0, sizeof(key));

    TEST_ASSERT_EQUAL_INT(-1, aes_init(NULL, key, AES_KEY_LEN_128));
    TEST_ASSERT_EQUAL_INT(-1, aes_init(&ctx, NULL, AES_KEY_LEN_128));
    TEST_ASSERT_EQUAL_INT(-1, aes_init(&ctx, key, 0));
    TEST_ASSERT_EQUAL_INT(-1, aes_init(&ctx, key, 1));
    TEST_ASSERT_EQUAL_INT(-1, aes_init(&ctx, key, 15));
    TEST_ASSERT_EQUAL_INT(-1, aes_init(&ctx, key, 17));
    TEST_ASSERT_EQUAL_INT(-1, aes_init(&ctx, key, 23));
    TEST_ASSERT_EQUAL_INT(-1, aes_init(&ctx, key, 25));
    TEST_ASSERT_EQUAL_INT(-1, aes_init(&ctx, key, 31));
    TEST_ASSERT_EQUAL_INT(-1, aes_init(&ctx, key, 33));
}
