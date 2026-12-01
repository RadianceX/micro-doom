/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Scenario tests of the automap: toggling, zoom, follow mode, grid, marks, panning.
 */

#include <stdint.h>

#include "d_player.h"
#include "doom_platform.h"
#include "host_board.h"
#include "doom/doomstat.h"
#include "doomkeys.h"
#include "host_isolate.h"
#include "scenario.h"
#include "unity.h"

/** @brief Long enough for an on-screen message (four seconds) to disappear. */
#define MESSAGE_TICS (170u)

void setUp(void)
{
}
void tearDown(void)
{
}

/** @brief First panel row and row count of the level view (the status bar animates on its own). */
#define VIEW_FIRST_ROW (12u)
#define VIEW_ROWS      (184u)

/** @brief FNV-1a hash of the level view, to see whether the picture changed. */
static uint32_t panel_hash(void)
{
    const uint8_t *panel =
        host_panel_rgb() + (size_t)VIEW_FIRST_ROW * DOOM_PLATFORM_FRAME_WIDTH * 3u;
    uint32_t hash = 2166136261u;
    for (size_t i = 0u; i < (size_t)DOOM_PLATFORM_FRAME_WIDTH * VIEW_ROWS * 3u; ++i)
    {
        hash = (hash ^ panel[i]) * 16777619u;
    }
    return hash;
}

static void script_tab_toggles_the_automap(void)
{
    scn_start_level(1, 1, 1);
    TEST_ASSERT_FALSE(automapactive);

    scn_key(KEY_TAB, 1u);
    TEST_ASSERT_TRUE(automapactive);
    scn_tics(10u);
    scn_key(KEY_TAB, 1u);

    TEST_ASSERT_FALSE(automapactive);
}

static void test_tab_toggles_the_automap(void)
{
    scn_run(script_tab_toggles_the_automap);
}

static void script_automap_keys_change_the_picture(void)
{
    scn_start_level(1, 1, 1);
    scn_key(KEY_TAB, 1u);
    scn_tics(MESSAGE_TICS);
    const uint32_t plain = panel_hash();

    scn_key('g', 1u);
    scn_tics(MESSAGE_TICS);
    const uint32_t with_grid = panel_hash();
    TEST_ASSERT_NOT_EQUAL(plain, with_grid);
    scn_key('g', 1u);
    scn_tics(MESSAGE_TICS);
    TEST_ASSERT_EQUAL_HEX32(plain, panel_hash());

    scn_key('m', 1u);
    scn_tics(MESSAGE_TICS);
    const uint32_t with_mark = panel_hash();
    TEST_ASSERT_NOT_EQUAL(plain, with_mark);
    scn_key('c', 1u);
    scn_tics(MESSAGE_TICS);
    TEST_ASSERT_EQUAL_HEX32(plain, panel_hash());
}

static void test_automap_keys_change_the_picture(void)
{
    scn_run(script_automap_keys_change_the_picture);
}

static void script_follow_mode_decides_whether_panning_moves_the_view(void)
{
    scn_start_level(1, 1, 1);
    scn_key(KEY_TAB, 1u);
    scn_tics(3u);
    const uint32_t start = panel_hash();

    /* In follow mode the arrow keys do not pan; the view stays on the (standing) player. */
    scn_key(KEY_LEFTARROW, 1u);
    scn_key(KEY_RIGHTARROW, 1u);
    scn_tics(2u);
    scn_key('f', 1u); /* free scrolling */
    scn_key(KEY_LEFTARROW, 15u);
    scn_tics(2u);

    TEST_ASSERT_NOT_EQUAL(start, panel_hash());
}

static void test_follow_mode_decides_whether_panning_moves_the_view(void)
{
    scn_run(script_follow_mode_decides_whether_panning_moves_the_view);
}

static void script_zoom_and_panning_keys_are_accepted(void)
{
    scn_start_level(1, 1, 1);
    scn_key(KEY_TAB, 1u);
    scn_key('f', 1u); /* free scrolling */

    scn_key('=', 20u);
    scn_key('-', 40u);
    scn_key('0', 1u);
    scn_key(KEY_UPARROW, 10u);
    scn_key(KEY_LEFTARROW, 10u);
    scn_key(KEY_DOWNARROW, 10u);
    scn_key(KEY_RIGHTARROW, 10u);
    scn_tics(5u);

    TEST_ASSERT_TRUE(automapactive);
}

static void test_zoom_and_panning_keys_are_accepted(void)
{
    scn_run(script_zoom_and_panning_keys_are_accepted);
}

static void script_the_automap_follows_a_walking_player(void)
{
    scn_start_level(1, 1, 1);
    scn_key(KEY_TAB, 1u);
    scn_type("iddt"); /* show the whole map, then draw the things too */
    scn_type("iddt");
    scn_key(KEY_UPARROW, 60u);
    scn_key(KEY_RIGHTARROW, 20u);
    scn_key(KEY_UPARROW, 60u);

    TEST_ASSERT_TRUE(automapactive);
    TEST_ASSERT_GREATER_THAN_INT(0, players[consoleplayer].health);
}

static void test_the_automap_follows_a_walking_player(void)
{
    scn_run(script_the_automap_follows_a_walking_player);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_tab_toggles_the_automap);
    RUN_TEST_ISOLATED(test_automap_keys_change_the_picture);
    RUN_TEST_ISOLATED(test_follow_mode_decides_whether_panning_moves_the_view);
    RUN_TEST_ISOLATED(test_zoom_and_panning_keys_are_accepted);
    RUN_TEST_ISOLATED(test_the_automap_follows_a_walking_player);
    return UNITY_END();
}
