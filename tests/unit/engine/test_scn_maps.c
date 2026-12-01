/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Scenario tests that play each shareware map: line specials, pickups, weapons, monsters.
 */

#include <stdbool.h>
#include <stdint.h>

#include "d_player.h"
#include "doom/d_main.h"
#include "doom/doomstat.h"
#include "doom/p_local.h"
#include "doom/p_mobj.h"
#include "doom/p_spec.h"
#include "doom/r_state.h"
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

#define SKILL_NOT_TOO_ROUGH (1)
#define WALK_TICS           (600u)
#define BATCH_LINES         (1u)
/* A line that starts effects in more sectors than this would exhaust the 64 KB zone or the
   30 platform slots on its own; the game never triggers such lines all at once. */
#define MAX_TAGGED_SECTORS (6u)
#define BATCH_TICS         (150)

static int current_map;

/** @brief Sum of floor and ceiling heights of every sector, to see that something moved. */
static int64_t total_sector_heights(void)
{
    int64_t total = 0;
    for (cardinal_t i = 0u; i < numsectors; ++i)
    {
        total += sector_floorheight(&sectors[i]);
        total += sector_ceilingheight(&sectors[i]);
    }
    return total;
}

/** @brief Number of lines with a special in the current map. */
static unsigned count_special_lines(void)
{
    unsigned count = 0u;
    line_t *line = lines;
    for (cardinal_t i = 0u; i < numlines; ++i, line += line_next_step(line))
    {
        count += (line_special(line) != 0) ? 1u : 0u;
    }
    return count;
}

/** @brief The exit specials: normal and secret exit, as a switch or by walking over the line. */
static bool is_exit_special(int special)
{
    return (special == 11) || (special == 51) || (special == 52) || (special == 124);
}

/** @brief Number of sectors that a line's tag points at (0 for an untagged line). */
static unsigned tagged_sector_count(line_t *line)
{
    unsigned count = 0u;
    if (line_tag(line) != 0)
    {
        for (int sector = P_FindSectorFromLineTag(line, -1); sector >= 0;
             sector = P_FindSectorFromLineTag(line, sector))
        {
            ++count;
        }
    }
    return count;
}

/**
 * @brief Fire special lines number @p first to @p first + @p count - 1 the way the game does:
 *        cross, use and shoot, then let the effects run.
 *
 * @param      first Index among the lines that have a special.
 * @param      count Number of lines.
 * @return true if any sector height differed from the start at some sample.
 */
static bool trigger_special_lines(unsigned first, unsigned count)
{
    mobj_t *player = players[consoleplayer].mo;
    const int64_t heights_before = total_sector_heights();
    bool moved = false;
    unsigned special_index = 0u;
    line_t *line = lines;
    for (cardinal_t i = 0u; i < numlines; ++i, line += line_next_step(line))
    {
        if (line_special(line) == 0)
        {
            continue;
        }
        if ((special_index >= first) && (special_index < (first + count)) &&
            (tagged_sector_count(line) <= MAX_TAGGED_SECTORS) &&
            !is_exit_special(line_special(line)))
        {
            /* The engine passes the line's offset in the compressed line array, not its number. */
            P_CrossSpecialLine((int)(line - lines), 0, player);
            (void)P_UseSpecialLine(player, line, 0);
            P_ShootSpecialLine(player, line);
        }
        ++special_index;
    }
    for (int t = 0; t < BATCH_TICS; t += 10)
    {
        scn_tics(10u);
        moved = moved || (total_sector_heights() != heights_before);
    }
    return moved;
}

/** @brief Touch every pickup of the map. */
static unsigned touch_all_pickups(void)
{
    enum
    {
        MAX_PICKUPS = 512
    };
    mobj_t *pickups[MAX_PICKUPS];
    unsigned count = 0u;
    mobj_t *player = players[consoleplayer].mo;

    /* Collect first: touching a pickup removes it from the thinker list being walked. */
    for (thinker_t *thinker = thinker_next(&thinkercap);
         (thinker != &thinkercap) && (count < MAX_PICKUPS); thinker = thinker_next(thinker))
    {
        if (thinker->function == ThinkF_P_MobjThinker)
        {
            mobj_t *mobj = (mobj_t *)thinker;
            if ((mobj->flags & MF_SPECIAL) != 0)
            {
                pickups[count++] = mobj;
            }
        }
    }
    for (unsigned i = 0u; i < count; ++i)
    {
        P_TouchSpecialThing(pickups[i], player);
    }
    return count;
}

/** @brief Walk, turn and shoot with a fixed pseudo-random pattern while monsters wake up. */
static void wander_and_shoot(unsigned tics)
{
    static const int moves[] = {KEY_UPARROW,    KEY_UPARROW, KEY_LEFTARROW, KEY_UPARROW,
                                KEY_RIGHTARROW, ',',         '.',           KEY_DOWNARROW};
    uint32_t seed = 12345u;
    scn_key_down(KEY_RCTRL);
    for (unsigned done = 0u; done < tics; done += 10u)
    {
        seed = (seed * 1103515245u) + 12345u;
        const int key = moves[(seed >> 16) % (sizeof(moves) / sizeof(moves[0]))];
        scn_key_down(key);
        scn_tics(10u);
        scn_key_up(key);
        if ((seed >> 8) % 4u == 0u)
        {
            scn_key(' ', 2u);
        }
    }
    scn_key_up(KEY_RCTRL);
}

static void script_play_map(void)
{
    bool moved = false;
    unsigned specials = 0u;

    /* The level is reloaded for every batch of lines: the 64 KB zone and the platform table
       hold only what one natural trigger needs, not every special of a map at once. */
    for (unsigned first = 0u; (first == 0u) || (first < specials); first += BATCH_LINES)
    {
        scn_start_level(SKILL_NOT_TOO_ROUGH, 1, current_map);
        scn_type("iddqd");
        scn_type("idkfa");
        TEST_ASSERT_NOT_EQUAL(0, players[consoleplayer].cheats & CF_GODMODE);
        TEST_ASSERT_TRUE(players[consoleplayer].weaponowned[wp_chaingun]);
        specials = count_special_lines();
        if (first == 0u)
        {
            TEST_ASSERT_GREATER_THAN_UINT(0u, touch_all_pickups());
        }
        moved = trigger_special_lines(first, BATCH_LINES) || moved;
        scn_tics(5u); /* an exit that is already requested takes a few tics to show */
        if ((gamestate != GS_LEVEL) || (gameaction != ga_nothing))
        {
            break; /* a line or a boss death ended the level (E1M8 goes to the finale) */
        }
    }

    TEST_ASSERT_GREATER_THAN_UINT(0u, specials);
    TEST_ASSERT_TRUE_MESSAGE(moved, "no sector moved after triggering the special lines");
    if ((gamestate == GS_LEVEL) && (gameaction == ga_nothing))
    {
        wander_and_shoot(WALK_TICS);
        TEST_ASSERT_GREATER_THAN_INT(0, players[consoleplayer].health);
    }
}

#define MAP_TEST(map)                     \
    static void test_play_map_##map(void) \
    {                                     \
        current_map = (map);              \
        scn_run(script_play_map);         \
    }

MAP_TEST(1)
MAP_TEST(2)
MAP_TEST(3)
MAP_TEST(4)
MAP_TEST(5)
MAP_TEST(6)
MAP_TEST(7)
MAP_TEST(8)
MAP_TEST(9)

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_play_map_1);
    RUN_TEST_ISOLATED(test_play_map_2);
    RUN_TEST_ISOLATED(test_play_map_3);
    RUN_TEST_ISOLATED(test_play_map_4);
    RUN_TEST_ISOLATED(test_play_map_5);
    RUN_TEST_ISOLATED(test_play_map_6);
    RUN_TEST_ISOLATED(test_play_map_7);
    RUN_TEST_ISOLATED(test_play_map_8);
    RUN_TEST_ISOLATED(test_play_map_9);
    return UNITY_END();
}
