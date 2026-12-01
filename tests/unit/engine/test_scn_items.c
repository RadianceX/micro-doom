/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Scenario tests of pickups, weapons and the player's controls. Rendering is switched
 *        off for the pickups, because the shareware image has no sprites for most of them.
 */

#include <stdint.h>

#include "d_player.h"
#include "doom/doomstat.h"
#include "doom/d_items.h"
#include "doom/info.h"
#include "doom/p_inter.h"
#include "doom/p_local.h"
#include "doom/p_mobj.h"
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

#define PLAYER (players[consoleplayer])

/** @brief A number that changes when the player's inventory, health or powers change. */
static int64_t inventory_fingerprint(void)
{
    int64_t total = PLAYER.health + (PLAYER.armorpoints * 3) + (PLAYER.armortype * 11);
    for (int i = 0; i < NUMAMMO; ++i)
    {
        total += (int64_t)PLAYER.ammo[i] * (17 + i) + (int64_t)PLAYER.maxammo[i] * (31 + i);
    }
    for (int i = 0; i < NUMWEAPONS; ++i)
    {
        total += PLAYER.weaponowned[i] ? (1000 + i) : 0;
    }
    for (int i = 0; i < NUMCARDS; ++i)
    {
        total += PLAYER.cards[i] ? (5000 + i) : 0;
    }
    for (int i = 0; i < NUMPOWERS; ++i)
    {
        total += PLAYER.powers[i] ? (9000 + i) : 0;
    }
    total += PLAYER.backpack ? 100000 : 0;
    return total;
}

static void script_every_pickup_type_can_be_picked_up(void)
{
    scn_start_level(1, 1, 1);
    scn_type("iddqd");
    nodrawers = true;

    /* Start poor, so that picking up anything changes something. */
    for (int i = 0; i < NUMAMMO; ++i)
    {
        PLAYER.ammo[i] = 0;
    }
    PLAYER.health = 20;
    mobj_full(PLAYER.mo)->health = 20;
    PLAYER.armorpoints = 0;
    PLAYER.armortype = 0;

    unsigned changed = 0u;
    unsigned pickups = 0u;
    for (int type = 0; type < (int)NUMMOBJTYPES; ++type)
    {
        if ((mobjinfo[type].flags & MF_SPECIAL) == 0)
        {
            continue;
        }
        if (Z_FreeMemory() < 4000)
        {
            break;
        }
        ++pickups;
        const int64_t before = inventory_fingerprint();
        mobj_t *item = P_SpawnMobj(PLAYER.mo->xy.x, PLAYER.mo->xy.y, ONFLOORZ, (mobjtype_t)type);
        P_TouchSpecialThing(item, PLAYER.mo);
        changed += (inventory_fingerprint() != before) ? 1u : 0u;
        PLAYER.health = 20; /* keep the health pickups meaningful for the next ones */
        scn_tics(1u);
    }

    TEST_ASSERT_GREATER_THAN_UINT(20u, pickups);
    TEST_ASSERT_GREATER_THAN_UINT(15u, changed);
}

static void test_every_pickup_type_can_be_picked_up(void)
{
    scn_run(script_every_pickup_type_can_be_picked_up);
}

static void script_every_weapon_fires_and_the_number_keys_select_them(void)
{
    scn_start_level(1, 1, 1);
    scn_type("iddqd");
    scn_type("idkfa");

    for (int weapon = 0; weapon < 7; ++weapon)
    {
        scn_key('1' + weapon, 1u);
        scn_tics(25u); /* lowering the old weapon, raising the new one */
        const weapontype_t selected = PLAYER.readyweapon;
        const ammotype_t ammo_type = weaponinfo[selected].ammo;
        const int ammo_before = (ammo_type == am_noammo) ? 0 : PLAYER.ammo[ammo_type];
        scn_key_down(KEY_RCTRL);
        scn_tics(40u);
        scn_key_up(KEY_RCTRL);
        scn_tics(10u);
        if ((ammo_type != am_noammo) && (weapon < 5))
        {
            TEST_ASSERT_LESS_THAN_INT_MESSAGE(ammo_before, PLAYER.ammo[ammo_type],
                                              "firing used no ammo");
        }
    }

    TEST_ASSERT_GREATER_THAN_INT(0, PLAYER.health);
    /* The shareware game cannot select the plasma gun or the BFG, so '6' and '7' leave the last
       selectable weapon, the rocket launcher on '5'. */
    TEST_ASSERT_EQUAL_INT(wp_missile, PLAYER.readyweapon);
}

static void test_every_weapon_fires_and_the_number_keys_select_them(void)
{
    scn_run(script_every_weapon_fires_and_the_number_keys_select_them);
}

/** @brief Spawn a standing target in sight of the player, turn the player toward it. */
static mobj_t *spawn_target_in_front(mobjtype_t type, fixed_t distance)
{
    static const int offsets[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
    mobj_t *player = PLAYER.mo;
    for (int i = 0; i < 4; ++i)
    {
        const fixed_t x = player->xy.x + (offsets[i][0] * distance);
        const fixed_t y = player->xy.y + (offsets[i][1] * distance);
        mobj_t *target = P_SpawnMobj(x, y, ONFLOORZ, type);
        if (P_TeleportMove(target, x, y) && P_CheckSight(player, target))
        {
            mobj_full(player)->angle = R_PointToAngle2(player->xy.x, player->xy.y, x, y);
            mobj_full(target)->health = 30000;
            target->flags &= ~MF_COUNTKILL;
            return target;
        }
        P_RemoveMobj(target);
    }
    return NULL;
}

/** @brief Select a weapon with its number key and fire it at a fresh barrel; true if it hurt it. */
static bool weapon_hurts_a_barrel(int key, fixed_t distance)
{
    mobj_t *barrel = spawn_target_in_front(MT_BARREL, distance);
    TEST_ASSERT_NOT_NULL(barrel);
    barrel->flags &= ~MF_SOLID;
    scn_key(key, 1u);
    scn_tics(25u); /* lowering the old weapon, raising the new one */
    scn_key_down(KEY_RCTRL);
    scn_tics(40u);
    scn_key_up(KEY_RCTRL);
    const bool hurt = mobj_full(barrel)->health < 30000;
    mobj_full(barrel)->health = 1; /* leave it dying so that it does not shoot back */
    return hurt;
}

static void script_melee_and_area_weapons_hurt_a_close_target(void)
{
    scn_start_level(1, 1, 1);
    scn_type("iddqd");
    scn_type("idkfa");
    nodrawers = true;

    /* With the chainsaw owned (idkfa) the first press of 1 selects it and the second the fist. */
    TEST_ASSERT_TRUE_MESSAGE(weapon_hurts_a_barrel('1', 40 * FRACUNIT), "chainsaw");
    TEST_ASSERT_TRUE_MESSAGE(weapon_hurts_a_barrel('1', 40 * FRACUNIT), "fist");
    TEST_ASSERT_TRUE_MESSAGE(weapon_hurts_a_barrel('2', 80 * FRACUNIT), "pistol");
    TEST_ASSERT_TRUE_MESSAGE(weapon_hurts_a_barrel('3', 80 * FRACUNIT), "shotgun");
    TEST_ASSERT_TRUE_MESSAGE(weapon_hurts_a_barrel('4', 80 * FRACUNIT), "chaingun");
    TEST_ASSERT_TRUE_MESSAGE(weapon_hurts_a_barrel('5', 80 * FRACUNIT), "rocket launcher");
}

static void test_melee_and_area_weapons_hurt_a_close_target(void)
{
    scn_run(script_melee_and_area_weapons_hurt_a_close_target);
}

static void script_movement_keys_move_and_turn_the_player(void)
{
    scn_start_level(1, 1, 1);
    scn_type("iddqd");
    const fixed_t x0 = PLAYER.mo->xy.x;
    const fixed_t y0 = PLAYER.mo->xy.y;
    const angle_t angle0 = mobj_full(PLAYER.mo)->angle;

    scn_key(KEY_LEFTARROW, 10u);
    TEST_ASSERT_NOT_EQUAL(angle0, mobj_full(PLAYER.mo)->angle);
    const angle_t angle1 = mobj_full(PLAYER.mo)->angle;
    scn_key(KEY_RIGHTARROW, 30u);
    TEST_ASSERT_NOT_EQUAL(angle1, mobj_full(PLAYER.mo)->angle);
    scn_key(KEY_UPARROW, 20u);
    scn_key(KEY_DOWNARROW, 20u);
    scn_key(',', 15u);        /* strafe left */
    scn_key('.', 15u);        /* strafe right */
    scn_key_down(KEY_RSHIFT); /* run */
    scn_key(KEY_UPARROW, 20u);
    scn_key_up(KEY_RSHIFT);
    scn_key_down(KEY_RALT); /* strafe on */
    scn_key(KEY_LEFTARROW, 10u);
    scn_key_up(KEY_RALT);

    TEST_ASSERT_TRUE((PLAYER.mo->xy.x != x0) || (PLAYER.mo->xy.y != y0));
    TEST_ASSERT_EQUAL_INT(GS_LEVEL, gamestate);
}

static void test_movement_keys_move_and_turn_the_player(void)
{
    scn_run(script_movement_keys_move_and_turn_the_player);
}

/** @brief Number of shootable zombiemen with their full health. */
static unsigned living_zombiemen(void)
{
    unsigned count = 0u;
    for (thinker_t *thinker = thinker_next(&thinkercap); thinker != &thinkercap;
         thinker = thinker_next(thinker))
    {
        if ((int)thinker->function == (int)ThinkF_P_MobjThinker)
        {
            mobj_t *mobj = (mobj_t *)thinker;
            if ((mobj->type == MT_POSSESSED) && ((mobj->flags & MF_SHOOTABLE) != 0) &&
                (mobj_full(mobj)->health == mobjinfo[MT_POSSESSED].spawnhealth))
            {
                ++count;
            }
        }
    }
    return count;
}

static void script_killed_monsters_come_back_on_nightmare(void)
{
    scn_start_level(4, 1, 1);
    scn_type("iddqd");
    nodrawers = true;

    /* A monster of the map (it has a spawn point to come back to). */
    mobj_t *monster = NULL;
    for (thinker_t *thinker = thinker_next(&thinkercap); thinker != &thinkercap;
         thinker = thinker_next(thinker))
    {
        if (((int)thinker->function == (int)ThinkF_P_MobjThinker) &&
            (((mobj_t *)thinker)->type == MT_POSSESSED))
        {
            monster = (mobj_t *)thinker;
            break;
        }
    }
    TEST_ASSERT_NOT_NULL(monster);
    const unsigned alive_before = living_zombiemen();
    TEST_ASSERT_GREATER_THAN_UINT(0u, alive_before);
    P_DamageMobj(monster, PLAYER.mo, PLAYER.mo, 1000);
    TEST_ASSERT_EQUAL_UINT(alive_before - 1u, living_zombiemen());
    scn_tics(4000u); /* corpses respawn after twelve seconds, then by chance, on nightmare */

    TEST_ASSERT_EQUAL_UINT(alive_before, living_zombiemen());
    TEST_ASSERT_EQUAL_INT(GS_LEVEL, gamestate);
}

static void test_killed_monsters_come_back_on_nightmare(void)
{
    scn_run(script_killed_monsters_come_back_on_nightmare);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_every_pickup_type_can_be_picked_up);
    RUN_TEST_ISOLATED(test_every_weapon_fires_and_the_number_keys_select_them);
    RUN_TEST_ISOLATED(test_melee_and_area_weapons_hurt_a_close_target);
    RUN_TEST_ISOLATED(test_movement_keys_move_and_turn_the_player);
    RUN_TEST_ISOLATED(test_killed_monsters_come_back_on_nightmare);
    return UNITY_END();
}
