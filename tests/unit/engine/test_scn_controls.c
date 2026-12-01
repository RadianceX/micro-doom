/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Scenario tests of controls the platform glue does not use itself but the engine
 *        handles: mouse and joystick events, weapon cycling keys, the sound volume menu and
 *        ending the game.
 */

#include <stdint.h>

#include "d_event.h"
#include "d_player.h"
#include "doom/doomstat.h"
#include "doom/m_menu.h"
#include "doomkeys.h"
#include "host_isolate.h"
#include "m_controls.h"
#include "scenario.h"
#include "unity.h"

void setUp(void)
{
}
void tearDown(void)
{
}

#define PLAYER (players[consoleplayer])

static void post_event(evtype_t type, int d1, int d2, int d3, int d4)
{
    event_t event = {.type = type, .data1 = d1, .data2 = d2, .data3 = d3, .data4 = d4};
    D_PostEvent(&event);
}

static void script_mouse_and_joystick_move_and_turn_the_player(void)
{
    scn_start_level(1, 1, 1);
    scn_type("iddqd");
    const angle_t angle0 = mobj_full(PLAYER.mo)->angle;
    const fixed_t x0 = PLAYER.mo->xy.x;
    const fixed_t y0 = PLAYER.mo->xy.y;

    for (int i = 0; i < 30; ++i)
    {
        post_event(ev_mouse, 0, 30, 20, 0); /* turn right and forward */
        scn_tics(1u);
    }
    TEST_ASSERT_NOT_EQUAL(angle0, mobj_full(PLAYER.mo)->angle);

    for (int i = 0; i < 40; ++i)
    {
        post_event(ev_joystick, 0, -20, 40, -10);
        scn_tics(1u);
    }
    post_event(ev_mouse, 1, 0, 0, 0); /* left button: fire */
    scn_tics(10u);
    post_event(ev_mouse, 6, 0, 0, 0); /* right and middle buttons: strafe and forward */
    scn_tics(10u);
    post_event(ev_mouse, 0, 0, 0, 0);
    post_event(ev_joystick, 0xF, 0, 0, 0); /* four buttons */
    scn_tics(10u);
    post_event(ev_joystick, 0, 0, 0, 0);
    scn_tics(5u);

    TEST_ASSERT_TRUE((PLAYER.mo->xy.x != x0) || (PLAYER.mo->xy.y != y0));
    TEST_ASSERT_EQUAL_INT(GS_LEVEL, gamestate);
}

static void test_mouse_and_joystick_move_and_turn_the_player(void)
{
    scn_run(script_mouse_and_joystick_move_and_turn_the_player);
}

static void script_the_weapon_cycling_keys_step_through_the_owned_weapons(void)
{
    scn_start_level(1, 1, 1);
    scn_type("iddqd");
    scn_type("idkfa");
    key_nextweapon = '9';
    key_prevweapon = '8';
    scn_key('2', 1u);
    scn_tics(30u);
    TEST_ASSERT_EQUAL_INT(wp_pistol, PLAYER.readyweapon);

    scn_key('9', 1u);
    scn_tics(30u);
    const weapontype_t after_next = PLAYER.readyweapon;
    TEST_ASSERT_NOT_EQUAL(wp_pistol, after_next);

    scn_key('8', 1u);
    scn_tics(30u);
    TEST_ASSERT_EQUAL_INT(wp_pistol, PLAYER.readyweapon);
}

static void test_the_weapon_cycling_keys_step_through_the_owned_weapons(void)
{
    scn_run(script_the_weapon_cycling_keys_step_through_the_owned_weapons);
}

static void script_the_volume_menu_changes_the_volumes(void)
{
    scn_frames(10u);
    const int sfx_before = sfxVolume;
    const int music_before = musicVolume;

    scn_key(KEY_F4, 1u);
    TEST_ASSERT_TRUE(menuactive);
    scn_key(KEY_LEFTARROW, 1u);
    scn_key(KEY_LEFTARROW, 1u);
    TEST_ASSERT_LESS_THAN_INT(sfx_before, sfxVolume);
    scn_key(KEY_RIGHTARROW, 1u);
    TEST_ASSERT_GREATER_THAN_INT(sfx_before - 2, sfxVolume);
    scn_key(KEY_DOWNARROW, 1u); /* the empty row between the sliders is skipped */
    scn_key(KEY_LEFTARROW, 1u);
    TEST_ASSERT_LESS_THAN_INT(music_before, musicVolume);
    scn_key(KEY_RIGHTARROW, 1u);
    scn_key(KEY_RIGHTARROW, 1u);
    TEST_ASSERT_GREATER_THAN_INT(music_before - 1, musicVolume);
    for (int i = 0; i < 20; ++i)
    {
        scn_key(KEY_RIGHTARROW, 1u); /* the volume stops at its maximum */
    }
    TEST_ASSERT_LESS_OR_EQUAL_INT(15, musicVolume);
}

static void test_the_volume_menu_changes_the_volumes(void)
{
    scn_run(script_the_volume_menu_changes_the_volumes);
}

static bool on_title(void)
{
    return (gamestate == GS_DEMOSCREEN) || demoplayback;
}

static void script_end_game_returns_to_the_title_screen(void)
{
    scn_start_level(1, 1, 1);

    scn_key(KEY_F7, 1u); /* end game */
    TEST_ASSERT_TRUE(menuactive);
    scn_key('n', 1u);
    TEST_ASSERT_EQUAL_INT(GS_LEVEL, gamestate);
    scn_key(KEY_F7, 1u);
    scn_key('y', 1u);
    scn_wait_until(on_title, 300u);

    TEST_ASSERT_FALSE(menuactive);
}

static void test_end_game_returns_to_the_title_screen(void)
{
    scn_run(script_end_game_returns_to_the_title_screen);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_mouse_and_joystick_move_and_turn_the_player);
    RUN_TEST_ISOLATED(test_the_weapon_cycling_keys_step_through_the_owned_weapons);
    RUN_TEST_ISOLATED(test_the_volume_menu_changes_the_volumes);
    RUN_TEST_ISOLATED(test_end_game_returns_to_the_title_screen);
    return UNITY_END();
}
