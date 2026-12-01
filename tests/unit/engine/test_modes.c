/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Tests of the game mode tables (d_mode.c), IWAD naming (d_iwad.c) and the event queue
 *        (d_event.c).
 */

#include <string.h>

#include "d_event.h"
#include "d_iwad.h"
#include "d_mode.h"
#include "unity.h"

/** @brief Fewer than the queue size (8 with DOOM_SMALL), so the queue wraps over three rounds. */
#define EVENTS_PER_ROUND (7)

void setUp(void)
{
}
void tearDown(void)
{
}

static void test_valid_game_modes_for_doom_only_builds(void)
{
    TEST_ASSERT_TRUE(D_ValidGameMode(doom, shareware));
    TEST_ASSERT_TRUE(D_ValidGameMode(doom, registered));
    TEST_ASSERT_TRUE(D_ValidGameMode(doom, retail));
    TEST_ASSERT_TRUE(D_ValidGameMode(doom2, commercial));
    TEST_ASSERT_TRUE(D_ValidGameMode(pack_tnt, commercial));
    TEST_ASSERT_TRUE(D_ValidGameMode(pack_plut, commercial));
    TEST_ASSERT_FALSE(D_ValidGameMode(doom, commercial));
    TEST_ASSERT_FALSE(D_ValidGameMode(doom2, shareware));
    TEST_ASSERT_FALSE(D_ValidGameMode(mission_none, indetermined));
}

static void test_episode_and_map_limits(void)
{
    /* Shareware Doom: episode 1 only, maps 1 to 9. */
    TEST_ASSERT_TRUE(D_ValidEpisodeMap(doom, shareware, 1, 1));
    TEST_ASSERT_TRUE(D_ValidEpisodeMap(doom, shareware, 1, 9));
    TEST_ASSERT_FALSE(D_ValidEpisodeMap(doom, shareware, 1, 10));
    TEST_ASSERT_FALSE(D_ValidEpisodeMap(doom, shareware, 2, 1));
    TEST_ASSERT_FALSE(D_ValidEpisodeMap(doom, shareware, 0, 1));
    TEST_ASSERT_FALSE(D_ValidEpisodeMap(doom, shareware, 1, 0));
    TEST_ASSERT_TRUE(D_ValidEpisodeMap(doom, retail, 4, 9));
    TEST_ASSERT_TRUE(D_ValidEpisodeMap(doom2, commercial, 1, 32));
    TEST_ASSERT_FALSE(D_ValidEpisodeMap(doom2, commercial, 1, 33));
    TEST_ASSERT_FALSE(D_ValidEpisodeMap(doom, commercial, 1, 1));
}

static void test_episode_counts(void)
{
    TEST_ASSERT_EQUAL_INT(1, D_GetNumEpisodes(doom, shareware));
    TEST_ASSERT_EQUAL_INT(3, D_GetNumEpisodes(doom, registered));
    TEST_ASSERT_EQUAL_INT(4, D_GetNumEpisodes(doom, retail));
    TEST_ASSERT_EQUAL_INT(1, D_GetNumEpisodes(doom2, commercial));
    TEST_ASSERT_EQUAL_INT(0, D_GetNumEpisodes(mission_none, indetermined));
}

static void test_game_versions_follow_the_base_mission(void)
{
    TEST_ASSERT_TRUE(D_ValidGameVersion(doom, exe_doom_1_9));
    TEST_ASSERT_TRUE(D_ValidGameVersion(doom2, exe_final));
    TEST_ASSERT_TRUE(D_ValidGameVersion(pack_tnt, exe_ultimate));
    TEST_ASSERT_FALSE(D_ValidGameVersion(doom, exe_doom_1_2));
    TEST_ASSERT_FALSE(D_ValidGameVersion(mission_none, exe_doom_1_9));
}

static void test_only_doom_uses_episode_maps(void)
{
    TEST_ASSERT_TRUE(D_IsEpisodeMap(doom));
    TEST_ASSERT_FALSE(D_IsEpisodeMap(doom2));
    TEST_ASSERT_FALSE(D_IsEpisodeMap(pack_tnt));
    TEST_ASSERT_FALSE(D_IsEpisodeMap(pack_plut));
    TEST_ASSERT_FALSE(D_IsEpisodeMap(mission_none));
}

static void test_mission_and_mode_names(void)
{
    TEST_ASSERT_EQUAL_STRING("doom", D_GameMissionString(doom));
    TEST_ASSERT_EQUAL_STRING("doom2", D_GameMissionString(doom2));
    TEST_ASSERT_EQUAL_STRING("tnt", D_GameMissionString(pack_tnt));
    TEST_ASSERT_EQUAL_STRING("plutonia", D_GameMissionString(pack_plut));
    TEST_ASSERT_EQUAL_STRING("none", D_GameMissionString(mission_none));
    TEST_ASSERT_EQUAL_STRING("shareware", D_GameModeString(shareware));
    TEST_ASSERT_EQUAL_STRING("registered", D_GameModeString(registered));
    TEST_ASSERT_EQUAL_STRING("commercial", D_GameModeString(commercial));
    TEST_ASSERT_EQUAL_STRING("retail", D_GameModeString(retail));
    TEST_ASSERT_EQUAL_STRING("unknown", D_GameModeString(indetermined));
}

static void test_iwad_names_map_to_missions_ignoring_case(void)
{
    TEST_ASSERT_EQUAL_INT(doom, IdentifyIWADByName("doom1.wad"));
    TEST_ASSERT_EQUAL_INT(doom, IdentifyIWADByName("DOOM.WAD"));
    TEST_ASSERT_EQUAL_INT(doom2, IdentifyIWADByName("doom2.wad"));
    TEST_ASSERT_EQUAL_INT(pack_tnt, IdentifyIWADByName("tnt.wad"));
    TEST_ASSERT_EQUAL_INT(pack_plut, IdentifyIWADByName("plutonia.wad"));
    TEST_ASSERT_EQUAL_INT(mission_none, IdentifyIWADByName("unknown.wad"));
}

static void test_suggested_game_names(void)
{
    TEST_ASSERT_EQUAL_STRING("Doom II", D_SuggestGameName(doom2, commercial));
    TEST_ASSERT_NOT_EQUAL(0, strlen(D_SuggestGameName(doom, shareware)));
    TEST_ASSERT_EQUAL_STRING("Unknown game?", D_SuggestGameName(mission_none, indetermined));
}

static void test_events_come_out_in_order_and_the_queue_wraps(void)
{
    TEST_ASSERT_NULL(D_PopEvent());
    for (int round = 0; round < 3; ++round)
    {
        for (int i = 0; i < EVENTS_PER_ROUND; ++i)
        {
            event_t event = {.type = ev_keydown, .data1 = (round * 100) + i};
            D_PostEvent(&event);
        }
        for (int i = 0; i < EVENTS_PER_ROUND; ++i)
        {
            event_t *popped = D_PopEvent();
            TEST_ASSERT_NOT_NULL(popped);
            TEST_ASSERT_EQUAL_INT((round * 100) + i, popped->data1);
        }
        TEST_ASSERT_NULL(D_PopEvent());
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_valid_game_modes_for_doom_only_builds);
    RUN_TEST(test_episode_and_map_limits);
    RUN_TEST(test_episode_counts);
    RUN_TEST(test_game_versions_follow_the_base_mission);
    RUN_TEST(test_only_doom_uses_episode_maps);
    RUN_TEST(test_mission_and_mode_names);
    RUN_TEST(test_iwad_names_map_to_missions_ignoring_case);
    RUN_TEST(test_suggested_game_names);
    RUN_TEST(test_events_come_out_in_order_and_the_queue_wraps);
    return UNITY_END();
}
