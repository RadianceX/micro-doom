/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Scenario tests: starting a level, moving, cheats.
 */

#include "d_player.h"
#include "doom/doomstat.h"
#include "doom/p_local.h"
#include "doomkeys.h"
#include "host_isolate.h"
#include "scenario.h"
#include "unity.h"

void setUp(void)
{
}
void tearDown(void)
{
}

static void script_a_level_starts_with_a_full_health_player(void)
{
    scn_start_level(2, 1, 1);

    TEST_ASSERT_EQUAL_INT(GS_LEVEL, gamestate);
    TEST_ASSERT_NOT_NULL(players[consoleplayer].mo);
    TEST_ASSERT_EQUAL_INT(100, players[consoleplayer].health);
    TEST_ASSERT_EQUAL_INT(PST_LIVE, players[consoleplayer].playerstate);
    TEST_ASSERT_EQUAL_INT(1, gameepisode);
    TEST_ASSERT_EQUAL_INT(1, gamemap);
}

static void test_a_level_starts_with_a_full_health_player(void)
{
    scn_run(script_a_level_starts_with_a_full_health_player);
}

static void script_walking_forward_moves_the_player(void)
{
    scn_start_level(2, 1, 1);
    const int x_before = players[consoleplayer].mo->xy.x;
    const int y_before = players[consoleplayer].mo->xy.y;

    scn_key(KEY_UPARROW, 35);

    TEST_ASSERT_TRUE((players[consoleplayer].mo->xy.x != x_before) ||
                     (players[consoleplayer].mo->xy.y != y_before));
}

static void test_walking_forward_moves_the_player(void)
{
    scn_run(script_walking_forward_moves_the_player);
}

static void script_god_mode_cheat_sets_the_flag(void)
{
    scn_start_level(2, 1, 1);
    TEST_ASSERT_EQUAL_INT(0, players[consoleplayer].cheats & CF_GODMODE);

    scn_type("iddqd");

    TEST_ASSERT_NOT_EQUAL(0, players[consoleplayer].cheats & CF_GODMODE);
}

static void test_the_god_mode_cheat_sets_the_flag(void)
{
    scn_run(script_god_mode_cheat_sets_the_flag);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_a_level_starts_with_a_full_health_player);
    RUN_TEST_ISOLATED(test_walking_forward_moves_the_player);
    RUN_TEST_ISOLATED(test_the_god_mode_cheat_sets_the_flag);
    return UNITY_END();
}
