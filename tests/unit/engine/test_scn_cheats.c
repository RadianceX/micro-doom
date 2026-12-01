/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Scenario tests of the cheat codes typed in a level.
 */

#include "d_player.h"
#include "doom/doomstat.h"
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

static void script_god_mode_and_noclip_toggle(void)
{
    scn_start_level(1, 1, 1);

    scn_type("iddqd");
    TEST_ASSERT_NOT_EQUAL(0, PLAYER.cheats & CF_GODMODE);
    scn_type("iddqd");
    TEST_ASSERT_EQUAL_INT(0, PLAYER.cheats & CF_GODMODE);

    scn_type("idspispopd");
    TEST_ASSERT_NOT_EQUAL(0, PLAYER.cheats & CF_NOCLIP);
    scn_type("idspispopd");
    TEST_ASSERT_EQUAL_INT(0, PLAYER.cheats & CF_NOCLIP);
}

static void test_god_mode_and_noclip_toggle(void)
{
    scn_run(script_god_mode_and_noclip_toggle);
}

static void script_ammo_and_key_cheats_give_what_they_say(void)
{
    scn_start_level(1, 1, 1);

    scn_type("idfa");
    TEST_ASSERT_EQUAL_INT(200, PLAYER.armorpoints);
    TEST_ASSERT_TRUE(PLAYER.weaponowned[wp_plasma]);
    TEST_ASSERT_GREATER_THAN_INT(100, PLAYER.ammo[am_clip]);
    TEST_ASSERT_FALSE(PLAYER.cards[it_bluecard]);

    scn_type("idkfa");
    TEST_ASSERT_TRUE(PLAYER.cards[it_bluecard]);
    TEST_ASSERT_TRUE(PLAYER.cards[it_redskull]);
    TEST_ASSERT_TRUE(PLAYER.weaponowned[wp_bfg]);
}

static void test_ammo_and_key_cheats_give_what_they_say(void)
{
    scn_run(script_ammo_and_key_cheats_give_what_they_say);
}

static void script_behold_cheats_toggle_the_power_ups(void)
{
    scn_start_level(1, 1, 1);

    scn_type("idbeholdv");
    TEST_ASSERT_NOT_EQUAL(0, PLAYER.powers[pw_invulnerability]);
    scn_type("idbeholds");
    TEST_ASSERT_NOT_EQUAL(0, PLAYER.powers[pw_strength]);
    scn_type("idbeholdi");
    TEST_ASSERT_NOT_EQUAL(0, PLAYER.powers[pw_invisibility]);
    scn_type("idbeholdr");
    TEST_ASSERT_NOT_EQUAL(0, PLAYER.powers[pw_ironfeet]);
    scn_type("idbeholda");
    TEST_ASSERT_NOT_EQUAL(0, PLAYER.powers[pw_allmap]);
    scn_type("idbeholdl");
    TEST_ASSERT_NOT_EQUAL(0, PLAYER.powers[pw_infrared]);
    scn_type("idbehold"); /* the menu text */
}

static void test_behold_cheats_toggle_the_power_ups(void)
{
    scn_run(script_behold_cheats_toggle_the_power_ups);
}

static void script_choppers_and_position_and_music_cheats(void)
{
    scn_start_level(1, 1, 1);

    scn_type("idchoppers");
    TEST_ASSERT_TRUE(PLAYER.weaponowned[wp_chainsaw]);
    scn_type("idmypos");
    scn_tics(10u);

    TEST_ASSERT_EQUAL_INT(GS_LEVEL, gamestate);
}

static void test_choppers_and_position_and_music_cheats(void)
{
    scn_run(script_choppers_and_position_and_music_cheats);
}

static void script_a_music_cheat_for_a_missing_track_is_ignored(void)
{
    scn_start_level(1, 1, 1);

    /* This game image has no d_runnin lump; the cheat used to end the game with W_GetNumForName. */
    scn_type("idmus01");
    scn_tics(10u);

    TEST_ASSERT_EQUAL_INT(GS_LEVEL, gamestate);
}

static void test_a_music_cheat_for_a_missing_track_is_ignored(void)
{
    scn_run(script_a_music_cheat_for_a_missing_track_is_ignored);
}

static bool on_map_three(void)
{
    return (gamestate == GS_LEVEL) && (gamemap == 3) && (leveltime > 1);
}

static void script_the_level_warp_cheat_changes_the_map(void)
{
    scn_start_level(1, 1, 1);

    scn_type("idclev13"); /* episode 1, map 3 */
    scn_wait_until(on_map_three, 200u);

    TEST_ASSERT_EQUAL_INT(1, gameepisode);
    TEST_ASSERT_EQUAL_INT(3, gamemap);
}

static void test_the_level_warp_cheat_changes_the_map(void)
{
    scn_run(script_the_level_warp_cheat_changes_the_map);
}

static void script_the_detail_toggle_and_view_size_keys(void)
{
    scn_start_level(1, 1, 1);

    scn_key('-', 3u);
    scn_key('=', 3u);
    scn_key(KEY_F5, 1u);
    scn_tics(5u);

    TEST_ASSERT_EQUAL_INT(GS_LEVEL, gamestate);
}

static void test_the_detail_toggle_and_view_size_keys(void)
{
    scn_run(script_the_detail_toggle_and_view_size_keys);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_god_mode_and_noclip_toggle);
    RUN_TEST_ISOLATED(test_ammo_and_key_cheats_give_what_they_say);
    RUN_TEST_ISOLATED(test_behold_cheats_toggle_the_power_ups);
    RUN_TEST_ISOLATED(test_choppers_and_position_and_music_cheats);
    RUN_TEST_ISOLATED(test_a_music_cheat_for_a_missing_track_is_ignored);
    RUN_TEST_ISOLATED(test_the_level_warp_cheat_changes_the_map);
    RUN_TEST_ISOLATED(test_the_detail_toggle_and_view_size_keys);
    return UNITY_END();
}
