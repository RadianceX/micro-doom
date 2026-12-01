/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Tests of SHA-1 (sha1.c), the AES counter PRNG (aes_prng.c) and memory files (memio.c).
 *
 * Expected values come from outside the engine: Python's hashlib for SHA-1 and
 * `openssl enc -aes-128-ecb -nopad` for the PRNG blocks.
 */

#include <string.h>

#include "aes_prng.h"
#include "memio.h"
#include "sha1.h"
#include "unity.h"
#include "z_zone.h"

void setUp(void)
{
    Z_Init();
}

void tearDown(void)
{
}

static void digest_of(const char *text, sha1_digest_t digest)
{
    sha1_context_t context;
    SHA1_Init(&context);
    SHA1_Update(&context, (const byte *)text, strlen(text));
    SHA1_Final(digest, &context);
}

static void test_sha1_of_the_empty_string(void)
{
    static const byte expected[20] = {0xda, 0x39, 0xa3, 0xee, 0x5e, 0x6b, 0x4b, 0x0d, 0x32, 0x55,
                                      0xbf, 0xef, 0x95, 0x60, 0x18, 0x90, 0xaf, 0xd8, 0x07, 0x09};
    sha1_digest_t digest;

    digest_of("", digest);

    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, digest, 20);
}

static void test_sha1_of_abc(void)
{
    static const byte expected[20] = {0xa9, 0x99, 0x3e, 0x36, 0x47, 0x06, 0x81, 0x6a, 0xba, 0x3e,
                                      0x25, 0x71, 0x78, 0x50, 0xc2, 0x6c, 0x9c, 0xd0, 0xd8, 0x9d};
    sha1_digest_t digest;

    digest_of("abc", digest);

    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, digest, 20);
}

static void test_sha1_of_a_two_block_message(void)
{
    static const byte expected[20] = {0x84, 0x98, 0x3e, 0x44, 0x1c, 0x3b, 0xd2, 0x6e, 0xba, 0xae,
                                      0x4a, 0xa1, 0xf9, 0x51, 0x29, 0xe5, 0xe5, 0x46, 0x70, 0xf1};
    sha1_digest_t digest;

    digest_of("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", digest);

    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, digest, 20);
}

static void test_sha1_is_the_same_for_one_update_or_many(void)
{
    static const byte expected[20] = {0x29, 0x1e, 0x9a, 0x6c, 0x66, 0x99, 0x49, 0x49, 0xb5, 0x7b,
                                      0xa5, 0xe6, 0x50, 0x36, 0x1e, 0x98, 0xfc, 0x36, 0xb1, 0xba};
    byte message[1000];
    sha1_context_t context;
    sha1_digest_t digest;
    (void)memset(message, 'a', sizeof(message));

    SHA1_Init(&context);
    for (size_t offset = 0u; offset < sizeof(message); offset += 7u)
    {
        const size_t chunk = ((sizeof(message) - offset) < 7u) ? (sizeof(message) - offset) : 7u;
        SHA1_Update(&context, &message[offset], chunk);
    }
    SHA1_Final(digest, &context);

    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, digest, 20);
}

static void test_sha1_update_int32_hashes_big_endian_bytes(void)
{
    static const byte expected[20] = {0x9b, 0xce, 0x73, 0xd0, 0xc8, 0xb9, 0xec, 0xa4, 0xf2, 0x41,
                                      0x54, 0xf3, 0xbd, 0x3b, 0x8a, 0xa4, 0x73, 0xb1, 0xc3, 0xa9};
    sha1_context_t context;
    sha1_digest_t digest;

    SHA1_Init(&context);
    SHA1_UpdateInt32(&context, 0x12345678u);
    SHA1_Final(digest, &context);

    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, digest, 20);
}

static void test_sha1_update_string_includes_the_terminator(void)
{
    static const byte expected[20] = {0xe2, 0x61, 0x11, 0xd2, 0x98, 0xd2, 0x6f, 0x3d, 0x0e, 0xd9,
                                      0x9f, 0xd8, 0x1c, 0xc1, 0x3e, 0xec, 0xf1, 0x28, 0xad, 0x24};
    char text[] = "hello";
    sha1_context_t context;
    sha1_digest_t digest;

    SHA1_Init(&context);
    SHA1_UpdateString(&context, text);
    SHA1_Final(digest, &context);

    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, digest, 20);
}

static void test_prng_produces_the_aes_counter_stream(void)
{
    /* AES-128 (key 00 01 .. 0f) of the little-endian counter blocks 0..3, 4..7, 8..11. */
    static const unsigned int expected[12] = {0x82625d61u, 0xbe3b4d26u, 0xe827481eu, 0x39b23067u,
                                              0xc67f2badu, 0xeac61895u, 0x1a263f7au, 0xfa51bebcu,
                                              0x2cd9f2ecu, 0xd386cf08u, 0xff94e774u, 0x29d1b5c5u};
    prng_seed_t seed;
    for (unsigned int i = 0u; i < sizeof(seed); ++i)
    {
        seed[i] = (byte)i;
    }

    PRNG_Start(seed);
    for (unsigned int i = 0u; i < 12u; ++i)
    {
        TEST_ASSERT_EQUAL_HEX32(expected[i], PRNG_Random());
    }
}

static void test_prng_restarts_from_the_beginning_and_stops_at_zero(void)
{
    prng_seed_t seed = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};

    PRNG_Start(seed);
    const unsigned int first = PRNG_Random();
    (void)PRNG_Random();
    PRNG_Start(seed);
    TEST_ASSERT_EQUAL_HEX32(first, PRNG_Random());
    PRNG_Stop();
    TEST_ASSERT_EQUAL_UINT(0u, PRNG_Random());
}

static void test_prng_depends_on_the_seed(void)
{
    prng_seed_t seed_a = {0};
    prng_seed_t seed_b = {0};
    seed_b[15] = 1;

    PRNG_Start(seed_a);
    const unsigned int a = PRNG_Random();
    PRNG_Start(seed_b);
    const unsigned int b = PRNG_Random();

    TEST_ASSERT_NOT_EQUAL(a, b);
}

static void test_memory_file_read_returns_whole_items_only(void)
{
    static const byte data[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    byte out[10];
    MEMFILE *file = mem_fopen_read(data, sizeof(data));

    TEST_ASSERT_EQUAL_size_t(2u, mem_fread(out, 4u, 2u, file));
    TEST_ASSERT_EQUAL_HEX8_ARRAY(data, out, 8);
    TEST_ASSERT_EQUAL_INT(8, mem_ftell(file));
    /* Two bytes are left: not enough for one four-byte item. */
    TEST_ASSERT_EQUAL_size_t(0u, mem_fread(out, 4u, 1u, file));
    TEST_ASSERT_EQUAL_size_t(2u, mem_fread(out, 1u, 5u, file));
    TEST_ASSERT_EQUAL_HEX8(8, out[0]);
    TEST_ASSERT_EQUAL_HEX8(9, out[1]);
    mem_fclose(file);
}

static void test_memory_file_write_grows_and_reads_back(void)
{
    byte chunk[300];
    for (size_t i = 0u; i < sizeof(chunk); ++i)
    {
        chunk[i] = (byte)(i * 7u);
    }
    MEMFILE *file = mem_fopen_write();

    for (int i = 0; i < 10; ++i)
    {
        TEST_ASSERT_EQUAL_size_t(1u, mem_fwrite(chunk, sizeof(chunk), 1u, file));
    }
    void *buffer = NULL;
    size_t length = 0u;
    mem_get_buf(file, &buffer, &length);

    TEST_ASSERT_EQUAL_size_t(3000u, length);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(chunk, (byte *)buffer + 2700, sizeof(chunk));
    TEST_ASSERT_EQUAL_INT(3000, mem_ftell(file));
    mem_fclose(file);
}

static void test_memory_file_modes_are_enforced(void)
{
    byte byte_value = 1;
    MEMFILE *reader = mem_fopen_read(&byte_value, 1u);
    MEMFILE *writer = mem_fopen_write();

    TEST_ASSERT_EQUAL_size_t((size_t)-1, mem_fwrite(&byte_value, 1u, 1u, reader));
    TEST_ASSERT_EQUAL_size_t((size_t)-1, mem_fread(&byte_value, 1u, 1u, writer));
    mem_fclose(reader);
    mem_fclose(writer);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_sha1_of_the_empty_string);
    RUN_TEST(test_sha1_of_abc);
    RUN_TEST(test_sha1_of_a_two_block_message);
    RUN_TEST(test_sha1_is_the_same_for_one_update_or_many);
    RUN_TEST(test_sha1_update_int32_hashes_big_endian_bytes);
    RUN_TEST(test_sha1_update_string_includes_the_terminator);
    RUN_TEST(test_prng_produces_the_aes_counter_stream);
    RUN_TEST(test_prng_restarts_from_the_beginning_and_stops_at_zero);
    RUN_TEST(test_prng_depends_on_the_seed);
    RUN_TEST(test_memory_file_read_returns_whole_items_only);
    RUN_TEST(test_memory_file_write_grows_and_reads_back);
    RUN_TEST(test_memory_file_modes_are_enforced);
    return UNITY_END();
}
