/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Scenario tests of the video glue (engine/platform/video.c): where frames are laid out
 *        on the panel, what is cleared when the layout changes, gamma, and the frame dump.
 */

#include <stdint.h>
#include <string.h>

#include "doom/doomstat.h"
#include "doom/g_game.h"
#include "doom_platform.h"
#include "host_board.h"
#include "host_isolate.h"
#include "i_video.h"
#include "scenario.h"
#include "unity.h"

void setUp(void)
{
}
void tearDown(void)
{
}

#define LEVEL_TOP   (12u)  /* (240 - (184 + 32)) / 2 */
#define LEVEL_ROWS  (216u) /* 184 view rows and 32 status bar rows */
#define SCREEN_TOP  (20u)  /* (240 - 200) / 2 */
#define SCREEN_ROWS (200u)
#define PANEL_ROWS  (240u)
#define ROW_BYTES   ((size_t)DOOM_PLATFORM_FRAME_WIDTH * 3u)

/** @brief Number of non-black bytes in panel rows [first, first + count). */
static size_t lit_bytes(unsigned first, unsigned count)
{
    const uint8_t *panel = host_panel_rgb() + ((size_t)first * ROW_BYTES);
    size_t lit = 0u;
    for (size_t i = 0u; i < ((size_t)count * ROW_BYTES); ++i)
    {
        lit += (panel[i] != 0u) ? 1u : 0u;
    }
    return lit;
}

/** @brief Sum of all color bytes in panel rows [first, first + count). */
static uint64_t brightness(unsigned first, unsigned count)
{
    const uint8_t *panel = host_panel_rgb() + ((size_t)first * ROW_BYTES);
    uint64_t sum = 0u;
    for (size_t i = 0u; i < ((size_t)count * ROW_BYTES); ++i)
    {
        sum += panel[i];
    }
    return sum;
}

static bool in_intermission(void)
{
    return gamestate == GS_INTERMISSION;
}

static void script_a_level_frame_is_centered_with_black_above_and_below(void)
{
    scn_start_level(1, 1, 1);
    scn_tics(10u);

    TEST_ASSERT_EQUAL_size_t(0u, lit_bytes(0u, LEVEL_TOP));
    TEST_ASSERT_EQUAL_size_t(
        0u, lit_bytes(LEVEL_TOP + LEVEL_ROWS, PANEL_ROWS - LEVEL_TOP - LEVEL_ROWS));
    TEST_ASSERT_GREATER_THAN_size_t(1000u, lit_bytes(LEVEL_TOP, 184u));
    TEST_ASSERT_GREATER_THAN_size_t(1000u, lit_bytes(LEVEL_TOP + 184u, 32u));
}

static void test_a_level_frame_is_centered_with_black_above_and_below(void)
{
    scn_run(script_a_level_frame_is_centered_with_black_above_and_below);
}

static void script_other_screens_use_the_shorter_centered_layout(void)
{
    scn_frames(30u); /* the title screen */

    TEST_ASSERT_EQUAL_size_t(0u, lit_bytes(0u, SCREEN_TOP));
    TEST_ASSERT_EQUAL_size_t(
        0u, lit_bytes(SCREEN_TOP + SCREEN_ROWS, PANEL_ROWS - SCREEN_TOP - SCREEN_ROWS));
    TEST_ASSERT_GREATER_THAN_size_t(1000u, lit_bytes(SCREEN_TOP, SCREEN_ROWS));
}

static void test_other_screens_use_the_shorter_centered_layout(void)
{
    scn_run(script_other_screens_use_the_shorter_centered_layout);
}

static void script_leaving_a_level_blacks_out_the_rows_only_it_covered(void)
{
    scn_start_level(1, 1, 1);
    scn_tics(10u);
    TEST_ASSERT_GREATER_THAN_size_t(100u, lit_bytes(LEVEL_TOP, SCREEN_TOP - LEVEL_TOP));

    G_ExitLevel();
    scn_wait_until(in_intermission, 200u);
    scn_tics(10u);

    /* The intermission screen starts at row 20; rows 12..19 and 220..227 held the level. */
    TEST_ASSERT_EQUAL_size_t(0u, lit_bytes(LEVEL_TOP, SCREEN_TOP - LEVEL_TOP));
    TEST_ASSERT_EQUAL_size_t(
        0u, lit_bytes(SCREEN_TOP + SCREEN_ROWS, LEVEL_TOP + LEVEL_ROWS - SCREEN_TOP - SCREEN_ROWS));
    TEST_ASSERT_GREATER_THAN_size_t(1000u, lit_bytes(SCREEN_TOP, SCREEN_ROWS));
}

static void test_leaving_a_level_blacks_out_the_rows_only_it_covered(void)
{
    scn_run(script_leaving_a_level_blacks_out_the_rows_only_it_covered);
}

static void script_the_gamma_level_brightens_the_picture(void)
{
    scn_frames(30u);
    usegamma = 0;
    scn_frames(3u);
    const uint64_t plain = brightness(SCREEN_TOP, SCREEN_ROWS);

    usegamma = 2;
    scn_frames(3u);
    const uint64_t gamma_two = brightness(SCREEN_TOP, SCREEN_ROWS);
    usegamma = 4;
    scn_frames(3u);
    const uint64_t gamma_four = brightness(SCREEN_TOP, SCREEN_ROWS);
    usegamma = 9; /* out of range: no correction */
    scn_frames(3u);
    const uint64_t out_of_range = brightness(SCREEN_TOP, SCREEN_ROWS);

    TEST_ASSERT_GREATER_THAN_UINT64(plain, gamma_two);
    TEST_ASSERT_GREATER_THAN_UINT64(gamma_two, gamma_four);
    TEST_ASSERT_EQUAL_UINT64(plain, out_of_range);
}

static void test_the_gamma_level_brightens_the_picture(void)
{
    scn_run(script_the_gamma_level_brightens_the_picture);
}

static void script_read_screen_copies_the_view_buffer(void)
{
    scn_start_level(1, 1, 1);
    scn_tics(5u);
    static pixel_t copy[SCREENWIDTH * LEVEL_VIEWHEIGHT];

    I_ReadScreen(copy);

    TEST_ASSERT_EQUAL_MEMORY(I_VideoBuffer, copy, sizeof(copy));
    I_ReadScreen(NULL); /* a null destination is ignored */
}

static void test_read_screen_copies_the_view_buffer(void)
{
    scn_run(script_read_screen_copies_the_view_buffer);
}

static void script_a_benchmark_dump_request_sends_the_level_frame(void)
{
    scn_frames(5u);
    doom_input_t request = {.uart_timedemo = true, .uart_timedemo_dump_tic = 3u};
    host_set_input(&request);
    scn_frames(1u);
    host_set_input(NULL);

    for (unsigned i = 0u; (i < 60u) && !host_dump_requested(); ++i)
    {
        scn_frames(1u);
    }

    uint32_t view_rows = 0u;
    uint32_t tail_rows = 0u;
    host_last_dump_rows(&view_rows, &tail_rows);
    TEST_ASSERT_TRUE(host_dump_requested());
    TEST_ASSERT_EQUAL_UINT32(184u, view_rows);
    TEST_ASSERT_EQUAL_UINT32(32u, tail_rows);
}

static void test_a_benchmark_dump_request_sends_the_level_frame(void)
{
    scn_run(script_a_benchmark_dump_request_sends_the_level_frame);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_a_level_frame_is_centered_with_black_above_and_below);
    RUN_TEST_ISOLATED(test_other_screens_use_the_shorter_centered_layout);
    RUN_TEST_ISOLATED(test_leaving_a_level_blacks_out_the_rows_only_it_covered);
    RUN_TEST_ISOLATED(test_the_gamma_level_brightens_the_picture);
    RUN_TEST_ISOLATED(test_read_screen_copies_the_view_buffer);
    RUN_TEST_ISOLATED(test_a_benchmark_dump_request_sends_the_level_frame);
    return UNITY_END();
}
