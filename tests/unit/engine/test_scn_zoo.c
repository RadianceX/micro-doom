/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Scenario tests with every monster type of the game, spawned next to the player with
 *        rendering switched off (the shareware image has no sprites for most of them).
 */

#include <stdint.h>

#include "d_player.h"
#include "doom/d_main.h"
#include "doom/doomstat.h"
#include "doom/info.h"
#include "doom/p_local.h"
#include "doom/p_mobj.h"
#include "doom/p_spec.h"
#include "doom/r_defs.h"
#include "doom/r_state.h"
#include "doom/r_main.h"
#include "doomkeys.h"
#include "host_isolate.h"
#include "scenario.h"
#include "tables.h"
#include "unity.h"
#include "z_zone.h"

void setUp(void)
{
}
void tearDown(void)
{
}

#define PLAYER         (players[consoleplayer])
#define SPAWN_DISTANCE (80 * FRACUNIT)
#define LIFE_TICS      (70u)
#define MIN_FREE_ZONE  (5000)

/** @brief Monster types with their own behaviour, in the order of the info table. */
static const mobjtype_t zoo[] = {
    MT_POSSESSED, MT_SHOTGUY, MT_VILE, MT_UNDEAD,  MT_FATSO,  MT_CHAINGUY, MT_TROOP,
    MT_SERGEANT,  MT_SHADOWS, MT_HEAD, MT_BRUISER, MT_KNIGHT, MT_SKULL,    MT_SPIDER,
    MT_BABY,      MT_CYBORG,  MT_PAIN, MT_WOLFSS,  MT_BARREL,
};

/**
 * @brief Start a map with a god-mode player and turn rendering off.
 *
 * The engine draws one extra frame before it loads a level, so drawing stays on until the level
 * is running.
 *
 * @param map Map 1..9 of episode 1.
 */
static void start_without_drawing(int map)
{
    nodrawers = false;
    scn_start_level(1, 1, map);
    scn_type("iddqd");
    scn_type("idkfa");
    nodrawers = true;
}

/** @brief Spawn a monster of @p type near the player and wake it up. */
static mobj_t *spawn_next_to_player(mobjtype_t type, int direction)
{
    static const int offsets[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
    mobj_t *player = PLAYER.mo;
    const fixed_t x = player->xy.x + (offsets[direction][0] * SPAWN_DISTANCE);
    const fixed_t y = player->xy.y + (offsets[direction][1] * SPAWN_DISTANCE);
    mobj_t *monster = P_SpawnMobj(x, y, ONFLOORZ, type);
    if (!P_TeleportMove(monster, x, y))
    {
        P_RemoveMobj(monster);
        return NULL;
    }
    return monster;
}

/** @brief Let a monster fight the player for a while, then kill it with a heavy blow. */
static void live_and_die(mobjtype_t type)
{
    for (int direction = 0; direction < 4; ++direction)
    {
        if (Z_FreeMemory() < MIN_FREE_ZONE)
        {
            return;
        }
        mobj_t *monster = spawn_next_to_player(type, direction);
        if (monster == NULL)
        {
            continue;
        }
        monster->flags &= ~MF_AMBUSH;
        mobj_full(monster)->angle =
            R_PointToAngle2(monster->xy.x, monster->xy.y, PLAYER.mo->xy.x, PLAYER.mo->xy.y);
        P_SetMobjState(monster, mobjinfo[type].seestate);
        mobj_full(monster)->sp_target = mobj_to_shortptr(PLAYER.mo);

        /* The monster chases and attacks; the god-mode player shoots back and walks around. */
        scn_key_down(KEY_RCTRL);
        scn_tics(LIFE_TICS);
        scn_key_up(KEY_RCTRL);
        if ((monster->flags & MF_SHOOTABLE) != 0)
        {
            P_DamageMobj(monster, PLAYER.mo, PLAYER.mo, 10000);
        }
        scn_tics(60u); /* the death animation and what it spawns */
        return;
    }
}

static void script_every_monster_type_lives_and_dies(void)
{
    start_without_drawing(1);
    TEST_ASSERT_NOT_NULL(PLAYER.mo);

    for (size_t i = 0u; i < sizeof(zoo) / sizeof(zoo[0]); ++i)
    {
        live_and_die(zoo[i]);
        /* Keep the 64 KB zone from filling up with corpses: the next level load clears it. */
        if (Z_FreeMemory() < (MIN_FREE_ZONE * 2))
        {
            start_without_drawing(1);
        }
    }

    TEST_ASSERT_GREATER_THAN_INT(0, PLAYER.health);
    TEST_ASSERT_GREATER_THAN_INT(0, PLAYER.killcount);
}

static void test_every_monster_type_lives_and_dies(void)
{
    scn_run(script_every_monster_type_lives_and_dies);
}

/** @brief Number of map objects of @p type. */
static unsigned count_mobjs_of_type(mobjtype_t type)
{
    unsigned count = 0u;
    for (thinker_t *thinker = thinker_next(&thinkercap); thinker != &thinkercap;
         thinker = thinker_next(thinker))
    {
        if (((int)thinker->function == (int)ThinkF_P_MobjThinker) &&
            (((mobj_t *)thinker)->type == type))
        {
            ++count;
        }
    }
    return count;
}

/** @brief Sum of all floor heights, to see that a floor moved. */
static int64_t floor_height_sum(void)
{
    int64_t total = 0;
    for (cardinal_t i = 0u; i < numsectors; ++i)
    {
        total += sector_floorheight(&sectors[i]);
    }
    return total;
}

static void script_the_boss_brain_spits_cubes_and_dies(void)
{
    start_without_drawing(1);

    /* The targets the brain shoots at, a brain and a spitter. */
    mobj_t *target_a = spawn_next_to_player(MT_BOSSTARGET, 0);
    mobj_t *target_b = spawn_next_to_player(MT_BOSSTARGET, 2);
    TEST_ASSERT_NOT_NULL(target_a);
    TEST_ASSERT_NOT_NULL(target_b);
    mobj_t *brain = spawn_next_to_player(MT_BOSSBRAIN, 1);
    mobj_t *spitter = spawn_next_to_player(MT_BOSSSPIT, 3);
    TEST_ASSERT_NOT_NULL(brain);
    TEST_ASSERT_NOT_NULL(spitter);
    /* Wake the spitter the way sight would: its see state runs A_BrainAwake, then it spits. */
    P_SetMobjState(spitter, mobjinfo[MT_BOSSSPIT].seestate);

    unsigned most_cubes = 0u;
    for (unsigned t = 0u; t < 300u; t += 5u)
    {
        scn_tics(5u);
        const unsigned cubes =
            count_mobjs_of_type(MT_SPAWNSHOT) + count_mobjs_of_type(MT_SPAWNFIRE);
        most_cubes = (cubes > most_cubes) ? cubes : most_cubes;
    }
    TEST_ASSERT_GREATER_THAN_UINT_MESSAGE(0u, most_cubes, "the brain never spat a cube");

    TEST_ASSERT_NOT_EQUAL(0, brain->flags & MF_SHOOTABLE);
    P_DamageMobj(brain, PLAYER.mo, PLAYER.mo, 10000);
    scn_tics(300u);

    /* Killing the brain asks for the level to end; with drawing off the engine never takes the
       request (it wants one more drawn frame first), so check that it is pending. */
    TEST_ASSERT_EQUAL_INT(ga_completed, gameaction);
}

static void test_the_boss_brain_spits_cubes_and_dies(void)
{
    scn_run(script_the_boss_brain_spits_cubes_and_dies);
}

static void script_killing_both_barons_of_the_last_map_lowers_the_floor(void)
{
    start_without_drawing(8);
    unsigned barons = 0u;
    mobj_t *found[8];
    for (thinker_t *thinker = thinker_next(&thinkercap); (thinker != &thinkercap) && (barons < 8u);
         thinker = thinker_next(thinker))
    {
        if (thinker->function == ThinkF_P_MobjThinker)
        {
            mobj_t *mobj = (mobj_t *)thinker;
            if (mobj->type == MT_BRUISER)
            {
                found[barons++] = mobj;
            }
        }
    }
    TEST_ASSERT_GREATER_THAN_UINT(0u, barons);

    const int64_t floors_before = floor_height_sum();
    for (unsigned i = 0u; i < barons; ++i)
    {
        P_DamageMobj(found[i], PLAYER.mo, PLAYER.mo, 10000);
    }
    scn_tics(400u);

    /* The last baron's death lowers the floor of the sectors tagged 666. */
    TEST_ASSERT_LESS_THAN_INT64(floors_before, floor_height_sum());
}

static void test_killing_both_barons_of_the_last_map_lowers_the_floor(void)
{
    scn_run(script_killing_both_barons_of_the_last_map_lowers_the_floor);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_every_monster_type_lives_and_dies);
    RUN_TEST_ISOLATED(test_the_boss_brain_spits_cubes_and_dies);
    RUN_TEST_ISOLATED(test_killing_both_barons_of_the_last_map_lowers_the_floor);
    return UNITY_END();
}
