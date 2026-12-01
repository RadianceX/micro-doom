/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Scenario tests of the monsters: the player is placed in front of every monster of a
 *        map and fights it with each weapon.
 */

#include <stdint.h>

#include "d_player.h"
#include "doom/doomstat.h"
#include "doom/p_local.h"
#include "doom/p_mobj.h"
#include "doom/r_main.h"
#include "doomkeys.h"
#include "host_isolate.h"
#include "scenario.h"
#include "tables.h"
#include "unity.h"

void setUp(void)
{
}
void tearDown(void)
{
}

#define PLAYER            (players[consoleplayer])
#define MAX_MONSTERS      (96)
#define APPROACH_DISTANCE (96 * FRACUNIT)
#define FIGHT_TICS        (24u)

static int current_map;

/** @brief Collect the living monsters of the map (collected first: killing one edits the list). */
static unsigned collect_monsters(mobj_t **monsters, unsigned capacity)
{
    unsigned count = 0u;
    for (thinker_t *thinker = thinker_next(&thinkercap);
         (thinker != &thinkercap) && (count < capacity); thinker = thinker_next(thinker))
    {
        if (thinker->function == ThinkF_P_MobjThinker)
        {
            mobj_t *mobj = (mobj_t *)thinker;
            if (((mobj->flags & MF_COUNTKILL) != 0) && ((mobj->flags & MF_SHOOTABLE) != 0))
            {
                monsters[count++] = mobj;
            }
        }
    }
    return count;
}

/**
 * @brief Put the player in sight of @p monster, 96 units away, facing it.
 *
 * @return true if a free spot with a line of sight was found.
 */
static bool face_monster(mobj_t *monster)
{
    static const int offsets[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
    mobj_t *player = PLAYER.mo;
    for (int i = 0; i < 4; ++i)
    {
        const fixed_t x = monster->xy.x + (offsets[i][0] * APPROACH_DISTANCE);
        const fixed_t y = monster->xy.y + (offsets[i][1] * APPROACH_DISTANCE);
        if (P_TeleportMove(player, x, y) && P_CheckSight(player, monster))
        {
            mobj_full(player)->angle = R_PointToAngle2(x, y, monster->xy.x, monster->xy.y);
            return true;
        }
    }
    return false;
}

/** @brief Fight one monster with the pistol first (pain states), then heavier weapons. */
static void fight(mobj_t *monster)
{
    static const weapontype_t weapons[] = {wp_pistol, wp_shotgun, wp_chaingun, wp_missile,
                                           wp_plasma};
    for (size_t i = 0u; i < sizeof(weapons) / sizeof(weapons[0]); ++i)
    {
        if ((monster->flags & MF_SHOOTABLE) == 0)
        {
            return;
        }
        if (!face_monster(monster))
        {
            return;
        }
        PLAYER.pendingweapon = weapons[i];
        scn_tics(10u); /* the weapon is raised */
        scn_key_down(KEY_RCTRL);
        scn_tics(FIGHT_TICS);
        scn_key_up(KEY_RCTRL);
    }
}

static void script_fight_every_monster(void)
{
    mobj_t *monsters[MAX_MONSTERS];

    scn_start_level(1, 1, current_map);
    scn_type("iddqd");
    scn_type("idkfa");
    const unsigned count = collect_monsters(monsters, MAX_MONSTERS);
    TEST_ASSERT_GREATER_THAN_UINT(0u, count);

    for (unsigned i = 0u; i < count; ++i)
    {
        fight(monsters[i]);
    }

    TEST_ASSERT_GREATER_THAN_INT(0, PLAYER.killcount);
    TEST_ASSERT_GREATER_THAN_INT(0, PLAYER.health);
}

#define MONSTER_TEST(map)                              \
    static void test_fight_monsters_on_map_##map(void) \
    {                                                  \
        current_map = (map);                           \
        scn_run(script_fight_every_monster);           \
    }

MONSTER_TEST(1)
MONSTER_TEST(2)
MONSTER_TEST(3)
MONSTER_TEST(4)
MONSTER_TEST(5)
MONSTER_TEST(8)

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_fight_monsters_on_map_1);
    RUN_TEST_ISOLATED(test_fight_monsters_on_map_2);
    RUN_TEST_ISOLATED(test_fight_monsters_on_map_3);
    RUN_TEST_ISOLATED(test_fight_monsters_on_map_4);
    RUN_TEST_ISOLATED(test_fight_monsters_on_map_5);
    RUN_TEST_ISOLATED(test_fight_monsters_on_map_8);
    return UNITY_END();
}
