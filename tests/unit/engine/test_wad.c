/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Tests of lump lookup (w_wad.c), the file layer (w_file.c) and the memory-mapped
 *        image class of the platform (wad_file.c), on the shareware doom1.whx.
 */

#include <string.h>

#include "doom_platform.h"
#include "host_board.h"
#include "host_isolate.h"
#include "unity.h"
#include "w_file.h"
#include "w_wad.h"
#include "z_zone.h"

void setUp(void)
{
    Z_Init();
}

/** @brief Map the real image and add it, like the engine does at start-up. */
static wad_file_t *open_image(void)
{
    TEST_ASSERT_TRUE(MD_EnableImageMemoryMap());
    return W_AddFile("doom1.whx");
}

void tearDown(void)
{
}

static void get_num_thunk(void *arg)
{
    *(int *)arg = W_GetNumForName("NOSUCH");
}

static void length_thunk(void *arg)
{
    *(int *)arg = W_LumpLength((lumpindex_t)numlumps);
}

static void test_the_image_opens_and_lists_its_lumps(void)
{
    wad_file_t *file = open_image();

    TEST_ASSERT_NOT_NULL(file);
    TEST_ASSERT_EQUAL_STRING("<QSPI WHX>", file->path);
    TEST_ASSERT_EQUAL_UINT(1264u, numlumps);
}

static void test_the_first_bytes_of_the_image_are_the_whx_magic(void)
{
    wad_file_t *file = open_image();
    char magic[4];

    TEST_ASSERT_EQUAL_size_t(4u, W_Read(file, 0u, magic, sizeof(magic)));

    TEST_ASSERT_EQUAL_MEMORY("IWHX", magic, 4);
    W_CloseFile(file);
}

static void test_lumps_are_found_by_name_ignoring_case(void)
{
    (void)open_image();

    TEST_ASSERT_EQUAL_INT(0, W_CheckNumForName("PLAYPAL"));
    TEST_ASSERT_EQUAL_INT(0, W_CheckNumForName("playpal"));
    TEST_ASSERT_EQUAL_INT(1, W_CheckNumForName("COLORMAP"));
    TEST_ASSERT_EQUAL_INT(3, W_CheckNumForName("demo1"));
    TEST_ASSERT_EQUAL_INT(-1, W_CheckNumForName("NOSUCH"));
    TEST_ASSERT_EQUAL_INT(0, W_GetNumForName("PLAYPAL"));
}

static void test_lump_names_hash_the_same_in_either_case(void)
{
    TEST_ASSERT_EQUAL_UINT(W_LumpNameHash("PLAYPAL"), W_LumpNameHash("playpal"));
    TEST_ASSERT_NOT_EQUAL(W_LumpNameHash("PLAYPAL"), W_LumpNameHash("COLORMAP"));
}

static void test_lump_lengths(void)
{
    (void)open_image();

    TEST_ASSERT_EQUAL_INT(768, W_LumpLength(W_GetNumForName("PLAYPAL")));
    /* 34 colormaps of 256 bytes. */
    TEST_ASSERT_EQUAL_INT(34 * 256, W_LumpLength(W_GetNumForName("COLORMAP")));
    /* The three demo lumps of the shareware image. */
    TEST_ASSERT_EQUAL_INT(5134, W_LumpLength(W_GetNumForName("demo1")));
    TEST_ASSERT_EQUAL_INT(3557, W_LumpLength(W_GetNumForName("demo2")));
    TEST_ASSERT_EQUAL_INT(1989, W_LumpLength(W_GetNumForName("demo3")));
    /* A level marker has no data. */
    TEST_ASSERT_EQUAL_INT(0, W_LumpLength(W_GetNumForName("E1M1")));
}

static void test_read_lump_copies_what_cache_lump_points_at(void)
{
    (void)open_image();
    const lumpindex_t lump = W_GetNumForName("PLAYPAL");
    byte copy[768];

    W_ReadLump(lump, copy);
    const byte *cached = W_CacheLumpName("PLAYPAL", PU_STATIC);

    TEST_ASSERT_EQUAL_MEMORY(copy, cached, sizeof(copy));
    TEST_ASSERT_TRUE((uintptr_t)cached >= (uintptr_t)DOOM_WAD_XIP_ADDRESS);
    TEST_ASSERT_EQUAL_PTR(cached, W_CacheLumpNum(lump, PU_STATIC));
    /* The first color of PLAYPAL is black. */
    TEST_ASSERT_EQUAL_HEX8(0, cached[0]);
    TEST_ASSERT_EQUAL_HEX8(0, cached[1]);
    TEST_ASSERT_EQUAL_HEX8(0, cached[2]);
}

static void test_an_unknown_lump_name_is_an_error(void)
{
    (void)open_image();
    int result = 0;

    TEST_ASSERT_TRUE(host_catch_i_error(get_num_thunk, &result));

    TEST_ASSERT_NOT_NULL(strstr(host_last_error(), "W_GetNumForName: NOSUCH not found!"));
}

static void test_a_lump_number_past_the_end_is_an_error(void)
{
    (void)open_image();
    int result = 0;

    TEST_ASSERT_TRUE(host_catch_i_error(length_thunk, &result));

    TEST_ASSERT_NOT_NULL(strstr(host_last_error(), "W_LumpLength: 1264 >= numlumps"));
}

static void add_file_thunk(void *arg)
{
    *(wad_file_t **)arg = W_AddFile("doom1.whx");
}

static void test_an_image_without_the_magic_is_an_error(void)
{
    wad_file_t *file = NULL;
    host_board_set_image_missing(true);
    TEST_ASSERT_TRUE(MD_EnableImageMemoryMap());

    TEST_ASSERT_TRUE(host_catch_i_error(add_file_thunk, &file));

    TEST_ASSERT_NOT_NULL(strstr(host_last_error(), "QSPI WHX missing at 0x40000000"));
    TEST_ASSERT_NULL(file);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_the_image_opens_and_lists_its_lumps);
    RUN_TEST_ISOLATED(test_the_first_bytes_of_the_image_are_the_whx_magic);
    RUN_TEST_ISOLATED(test_lumps_are_found_by_name_ignoring_case);
    RUN_TEST_ISOLATED(test_lump_names_hash_the_same_in_either_case);
    RUN_TEST_ISOLATED(test_lump_lengths);
    RUN_TEST_ISOLATED(test_read_lump_copies_what_cache_lump_points_at);
    RUN_TEST_ISOLATED(test_an_unknown_lump_name_is_an_error);
    RUN_TEST_ISOLATED(test_a_lump_number_past_the_end_is_an_error);
    RUN_TEST_ISOLATED(test_an_image_without_the_magic_is_an_error);
    return UNITY_END();
}
