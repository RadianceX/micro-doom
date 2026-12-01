/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Scenario tests of the game flow: leaving a level, the intermission, the finale,
 *        dying and respawning.
 */

#include "d_player.h"
#include "doom/doomstat.h"
#include "doom/g_game.h"
#include "doom/m_menu.h"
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

#define PLAYER (players[consoleplayer])

static bool in_intermission(void)
{
    return gamestate == GS_INTERMISSION;
}

static bool in_finale(void)
{
    return gamestate == GS_FINALE;
}

/** @brief Press the keys that skip intermission screens until the next level is running. */
static void skip_intermission(int next_map)
{
    for (unsigned i = 0u; (i < 60u) && ((gamestate == GS_INTERMISSION) || (gamemap != next_map));
         ++i)
    {
        scn_key(' ', 3u); /* the intermission looks at the players' use and fire buttons */
        scn_tics(20u);
        if ((gamestate == GS_LEVEL) && (gamemap == next_map) && (leveltime > 1))
        {
            return;
        }
    }
}

static void script_leaving_a_level_shows_the_intermission_then_the_next_map(void)
{
    scn_start_level(1, 1, 1);
    scn_type("iddqd");

    G_ExitLevel();
    scn_wait_until(in_intermission, 200u);
    scn_tics(120u); /* the counters count up */
    skip_intermission(2);

    TEST_ASSERT_EQUAL_INT(GS_LEVEL, gamestate);
    TEST_ASSERT_EQUAL_INT(2, gamemap);
}

static void test_leaving_a_level_shows_the_intermission_then_the_next_map(void)
{
    scn_run(script_leaving_a_level_shows_the_intermission_then_the_next_map);
}

static void script_the_secret_exit_leads_to_the_secret_map(void)
{
    scn_start_level(1, 1, 1);

    G_SecretExitLevel();
    scn_wait_until(in_intermission, 200u);
    scn_tics(60u);
    skip_intermission(9);

    TEST_ASSERT_EQUAL_INT(GS_LEVEL, gamestate);
    TEST_ASSERT_EQUAL_INT(9, gamemap);
}

static void test_the_secret_exit_leads_to_the_secret_map(void)
{
    scn_run(script_the_secret_exit_leads_to_the_secret_map);
}

static void script_finishing_the_episode_shows_the_finale(void)
{
    scn_start_level(1, 1, 8);

    G_ExitLevel(); /* the last map of an episode goes straight to the finale */
    scn_wait_until(in_finale, 200u);

    scn_tics(1200u); /* the end text types out, then the picture shows */
    TEST_ASSERT_EQUAL_INT(GS_FINALE, gamestate);
    scn_key(KEY_ESCAPE, 1u);
    TEST_ASSERT_TRUE(menuactive);
}

static void test_finishing_the_episode_shows_the_finale(void)
{
    scn_run(script_finishing_the_episode_shows_the_finale);
}

static bool player_is_dead(void)
{
    return PLAYER.playerstate == PST_DEAD;
}

static void script_dying_and_using_respawns_the_player(void)
{
    scn_start_level(1, 1, 1);
    TEST_ASSERT_EQUAL_INT(PST_LIVE, PLAYER.playerstate);

    P_DamageMobj(PLAYER.mo, NULL, NULL, 1000);
    scn_wait_until(player_is_dead, 50u);
    scn_tics(70u); /* the death animation and the view settling on the floor */
    scn_key(' ', 3u);
    scn_tics(40u);

    TEST_ASSERT_EQUAL_INT(GS_LEVEL, gamestate);
    TEST_ASSERT_EQUAL_INT(PST_LIVE, PLAYER.playerstate);
    TEST_ASSERT_EQUAL_INT(100, PLAYER.health);
}

static void test_dying_and_using_respawns_the_player(void)
{
    scn_run(script_dying_and_using_respawns_the_player);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_leaving_a_level_shows_the_intermission_then_the_next_map);
    RUN_TEST_ISOLATED(test_the_secret_exit_leads_to_the_secret_map);
    RUN_TEST_ISOLATED(test_finishing_the_episode_shows_the_finale);
    RUN_TEST_ISOLATED(test_dying_and_using_respawns_the_player);
    return UNITY_END();
}
