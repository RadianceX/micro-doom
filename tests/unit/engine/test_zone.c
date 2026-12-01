/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Tests of the zone allocator (z_zone.c) on the platform's 64 KB zone.
 */

#include <stdint.h>
#include <string.h>

#include "host_board.h"
#include "unity.h"
#include "z_zone.h"

#define ZONE_BYTES (64u * 1024u)

void setUp(void)
{
    Z_Init();
}

void tearDown(void)
{
}

/** @brief Argument block for host_catch_i_error(). */
typedef struct
{
    int size;
    int tag;
    void **user;
    void *result;
} malloc_args_t;

static void malloc_thunk(void *arg)
{
    malloc_args_t *args = arg;
    args->result = Z_Malloc(args->size, args->tag, args->user);
}

static void change_tag_thunk(void *arg)
{
    Z_ChangeTag(arg, PU_CACHE);
}

static void dump_heap_thunk(void *arg)
{
    (void)arg;
    Z_DumpHeap(PU_STATIC, PU_CACHE);
}

static void test_a_fresh_zone_is_one_big_free_block(void)
{
    TEST_ASSERT_EQUAL_UINT32(ZONE_BYTES, Z_ZoneSize());
    TEST_ASSERT_GREATER_THAN_INT(ZONE_BYTES - 128, Z_FreeMemory());
    TEST_ASSERT_LESS_THAN_INT(ZONE_BYTES, Z_FreeMemory());
}

static void test_malloc_then_free_restores_the_free_memory(void)
{
    const int before = Z_FreeMemory();
    uint8_t *block = Z_Malloc(100, PU_STATIC, NULL);

    TEST_ASSERT_NOT_NULL(block);
    TEST_ASSERT_LESS_OR_EQUAL_INT(before - 100, Z_FreeMemory());
    (void)memset(block, 0xAB, 100);
    Z_Free(block);
    TEST_ASSERT_EQUAL_INT(before, Z_FreeMemory());
}

static void test_blocks_are_aligned_and_do_not_overlap(void)
{
    uint8_t *first = Z_Malloc(5, PU_STATIC, NULL);
    uint8_t *second = Z_Malloc(33, PU_STATIC, NULL);
    uint8_t *third = Z_Malloc(1, PU_STATIC, NULL);

    TEST_ASSERT_EQUAL_UINT(0u, (uintptr_t)first & 3u);
    TEST_ASSERT_EQUAL_UINT(0u, (uintptr_t)second & 3u);
    TEST_ASSERT_EQUAL_UINT(0u, (uintptr_t)third & 3u);
    (void)memset(first, 1, 5);
    (void)memset(second, 2, 33);
    (void)memset(third, 3, 1);
    for (size_t i = 0u; i < 5u; ++i)
    {
        TEST_ASSERT_EQUAL_UINT8(1, first[i]);
    }
    for (size_t i = 0u; i < 33u; ++i)
    {
        TEST_ASSERT_EQUAL_UINT8(2, second[i]);
    }
    TEST_ASSERT_EQUAL_UINT8(3, third[0]);
}

static void test_the_first_twelve_bytes_of_a_new_block_are_zero(void)
{
    uint32_t *block = Z_Malloc(64, PU_STATIC, NULL);
    (void)memset(block, 0xFF, 64);
    Z_Free(block);

    uint32_t *again = Z_Malloc(64, PU_STATIC, NULL);

    TEST_ASSERT_EQUAL_UINT32(0u, again[0]);
    TEST_ASSERT_EQUAL_UINT32(0u, again[1]);
    TEST_ASSERT_EQUAL_UINT32(0u, again[2]);
}

static void test_the_user_pointer_follows_the_block(void)
{
    void *user = NULL;
    void *block = Z_Malloc(64, PU_LEVEL, &user);

    TEST_ASSERT_EQUAL_PTR(block, user);
    Z_Free(block);
    TEST_ASSERT_NULL(user);
}

static void test_change_user_moves_the_owner(void)
{
    void *first_user = NULL;
    void *second_user = NULL;
    void *block = Z_Malloc(64, PU_LEVEL, &first_user);

    Z_ChangeUser(block, &second_user);

    TEST_ASSERT_EQUAL_PTR(block, second_user);
    Z_Free(block);
    TEST_ASSERT_NULL(second_user);
    TEST_ASSERT_EQUAL_PTR(block, first_user);
}

static void test_free_tags_frees_only_the_range(void)
{
    void *level_user = NULL;
    void *special_user = NULL;
    void *static_block = Z_Malloc(32, PU_STATIC, NULL);
    (void)Z_Malloc(32, PU_LEVEL, &level_user);
    (void)Z_Malloc(32, PU_LEVSPEC, &special_user);
    TEST_ASSERT_NOT_NULL(level_user);

    Z_FreeTags(PU_LEVEL, PU_LEVSPEC);

    TEST_ASSERT_NULL(level_user);
    TEST_ASSERT_NULL(special_user);
    (void)memset(static_block, 0x55, 32);
    TEST_ASSERT_EQUAL_UINT8(0x55, ((uint8_t *)static_block)[31]);
}

static void test_cache_blocks_are_reclaimed_when_memory_runs_out(void)
{
    void *users[40] = {0};
    int allocated = 0;
    while ((allocated < 40) && (Z_FreeMemory() > 2000))
    {
        (void)Z_Malloc(1000, PU_CACHE, &users[allocated]);
        ++allocated;
    }
    TEST_ASSERT_GREATER_THAN_INT(20, allocated);
    TEST_ASSERT_NOT_NULL(users[0]);

    void *big = Z_Malloc(30000, PU_STATIC, NULL);

    TEST_ASSERT_NOT_NULL(big);
    int purged = 0;
    for (int i = 0; i < allocated; ++i)
    {
        purged += (users[i] == NULL) ? 1 : 0;
    }
    TEST_ASSERT_GREATER_THAN_INT(0, purged);
}

static void test_static_blocks_are_never_reclaimed(void)
{
    malloc_args_t args = {.size = 40000, .tag = PU_STATIC, .user = NULL, .result = NULL};
    void *first = Z_Malloc(40000, PU_STATIC, NULL);
    TEST_ASSERT_NOT_NULL(first);

    const bool failed = host_catch_i_error(malloc_thunk, &args);

    TEST_ASSERT_TRUE(failed);
    TEST_ASSERT_NOT_NULL(strstr(host_last_error(), "out of memory"));
}

static void test_a_purgable_block_needs_an_owner(void)
{
    malloc_args_t args = {.size = 16, .tag = PU_CACHE, .user = NULL, .result = NULL};

    TEST_ASSERT_TRUE(host_catch_i_error(malloc_thunk, &args));
    TEST_ASSERT_NOT_NULL(strstr(host_last_error(), "an owner is required for purgable blocks"));
}

static void test_change_tag_to_purgable_needs_an_owner(void)
{
    void *block = Z_Malloc(16, PU_STATIC, NULL);

    TEST_ASSERT_TRUE(host_catch_i_error(change_tag_thunk, block));
    TEST_ASSERT_NOT_NULL(strstr(host_last_error(), "an owner is required for purgable blocks"));
}

static void test_change_tag_between_static_tags_succeeds(void)
{
    const int before = Z_FreeMemory();
    void *block = Z_Malloc(16, PU_STATIC, NULL);
    TEST_ASSERT_LESS_THAN_INT(before, Z_FreeMemory());

    Z_ChangeTag(block, PU_LEVEL);
    Z_FreeTags(PU_STATIC, PU_STATIC);
    TEST_ASSERT_LESS_THAN_INT(before, Z_FreeMemory());
    Z_FreeTags(PU_LEVEL, PU_LEVEL);
    TEST_ASSERT_EQUAL_INT(before, Z_FreeMemory());
}

static void test_object_extra_byte_belongs_to_the_block(void)
{
    uint8_t *first = Z_Malloc(16, PU_STATIC, NULL);
    uint8_t *second = Z_Malloc(16, PU_STATIC, NULL);

    *Z_ObjectExtra(first) = 0x11;
    *Z_ObjectExtra(second) = 0x22;

    TEST_ASSERT_NOT_EQUAL(Z_ObjectExtra(first), Z_ObjectExtra(second));
    TEST_ASSERT_EQUAL_UINT8(0x11, *Z_ObjectExtra(first));
    TEST_ASSERT_EQUAL_UINT8(0x22, *Z_ObjectExtra(second));
}

static void test_a_consistent_heap_dumps_without_errors(void)
{
    (void)Z_Malloc(100, PU_STATIC, NULL);
    void *user = NULL;
    (void)Z_Malloc(200, PU_LEVEL, &user);

    Z_CheckHeap();
    TEST_ASSERT_FALSE(host_catch_i_error(dump_heap_thunk, NULL));

    TEST_ASSERT_NOT_NULL(strstr(host_output(), "zone size: 65536"));
    TEST_ASSERT_NULL(strstr(host_output(), "ERROR"));
    TEST_ASSERT_NOT_NULL(strstr(host_output(), "tag:  1"));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_a_fresh_zone_is_one_big_free_block);
    RUN_TEST(test_malloc_then_free_restores_the_free_memory);
    RUN_TEST(test_blocks_are_aligned_and_do_not_overlap);
    RUN_TEST(test_the_first_twelve_bytes_of_a_new_block_are_zero);
    RUN_TEST(test_the_user_pointer_follows_the_block);
    RUN_TEST(test_change_user_moves_the_owner);
    RUN_TEST(test_free_tags_frees_only_the_range);
    RUN_TEST(test_cache_blocks_are_reclaimed_when_memory_runs_out);
    RUN_TEST(test_static_blocks_are_never_reclaimed);
    RUN_TEST(test_a_purgable_block_needs_an_owner);
    RUN_TEST(test_change_tag_to_purgable_needs_an_owner);
    RUN_TEST(test_change_tag_between_static_tags_succeeds);
    RUN_TEST(test_object_extra_byte_belongs_to_the_block);
    RUN_TEST(test_a_consistent_heap_dumps_without_errors);
    return UNITY_END();
}
