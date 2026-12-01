/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Scenario tests of the menus: navigation, options, help screens, new game, quit.
 */

#include "doom/doomstat.h"
#include "doom/m_menu.h"
#include "doomkeys.h"
#include "host_isolate.h"
#include "i_video.h"
#include "scenario.h"
#include "unity.h"

extern isb_int8_t showMessages;

void setUp(void)
{
}
void tearDown(void)
{
}

static void open_main_menu(void)
{
    scn_frames(10u);
    TEST_ASSERT_FALSE(menuactive);
    scn_key(KEY_ESCAPE, 1u);
    TEST_ASSERT_TRUE(menuactive);
}

static void script_escape_opens_and_closes_the_menu(void)
{
    open_main_menu();

    scn_key(KEY_ESCAPE, 1u);

    TEST_ASSERT_FALSE(menuactive);
}

static void test_escape_opens_and_closes_the_menu(void)
{
    scn_run(script_escape_opens_and_closes_the_menu);
}

static void script_the_options_menu_changes_settings(void)
{
    open_main_menu();
    scn_key(KEY_DOWNARROW, 1u); /* Options */
    scn_key(KEY_ENTER, 1u);
    TEST_ASSERT_TRUE(menuactive);

    /* Options: End Game, Messages, Brightness, Sound Volume. */
    scn_key(KEY_DOWNARROW, 1u);
    const int messages_before = showMessages;
    scn_key(KEY_ENTER, 1u);
    TEST_ASSERT_NOT_EQUAL_MESSAGE(messages_before, showMessages, "messages row");
    scn_key(KEY_ENTER, 1u);
    TEST_ASSERT_EQUAL_INT(messages_before, showMessages);

    scn_key(KEY_DOWNARROW, 1u);
    const int gamma_before = usegamma;
    scn_key(KEY_ENTER, 1u); /* every press steps up and wraps */
    TEST_ASSERT_EQUAL_INT((gamma_before >= 4) ? 0 : gamma_before + 1, usegamma);

    scn_key(KEY_DOWNARROW, 1u); /* Mouse Sensitivity */
    scn_key(KEY_RIGHTARROW, 1u);
    scn_key(KEY_LEFTARROW, 1u);
    scn_key(KEY_DOWNARROW, 1u); /* (empty row below it) */
    scn_key(KEY_DOWNARROW, 1u); /* Sound Volume */
    scn_key(KEY_ENTER, 1u);
    scn_key(KEY_RIGHTARROW, 1u);
    scn_key(KEY_DOWNARROW, 1u);
    scn_key(KEY_LEFTARROW, 1u);
    scn_key(KEY_UPARROW, 1u);
    for (int i = 0; (i < 4) && menuactive; ++i)
    {
        scn_key(KEY_ESCAPE, 1u); /* back out of the menus */
    }
    TEST_ASSERT_FALSE(menuactive);
}

static void test_the_options_menu_changes_settings(void)
{
    scn_run(script_the_options_menu_changes_settings);
}

static void script_function_keys_work_without_the_menu(void)
{
    scn_frames(10u);

    const int gamma_before = usegamma;
    scn_key(KEY_F11, 1u);
    TEST_ASSERT_NOT_EQUAL(gamma_before, usegamma);

    scn_key(KEY_F4, 1u); /* sound volume */
    TEST_ASSERT_TRUE(menuactive);
    scn_key(KEY_ESCAPE, 1u);
    TEST_ASSERT_FALSE(menuactive);

    scn_key(KEY_F1, 1u); /* help */
    TEST_ASSERT_TRUE(menuactive);
    TEST_ASSERT_NOT_EQUAL(0, inhelpscreens);
    scn_key(KEY_ENTER, 1u);
    scn_key(KEY_ESCAPE, 1u);
    TEST_ASSERT_FALSE(menuactive);
}

static void test_function_keys_work_without_the_menu(void)
{
    scn_run(script_function_keys_work_without_the_menu);
}

static void script_read_this_shows_the_help_screens(void)
{
    open_main_menu();
    scn_key(KEY_DOWNARROW, 1u);
    scn_key(KEY_DOWNARROW, 1u); /* Read This! */
    scn_key(KEY_ENTER, 1u);
    TEST_ASSERT_NOT_EQUAL(0, inhelpscreens);
    scn_key(KEY_ENTER, 1u); /* second page */
    scn_key(KEY_ESCAPE, 1u);
    TEST_ASSERT_EQUAL_INT(0, inhelpscreens);
}

static void test_read_this_shows_the_help_screens(void)
{
    scn_run(script_read_this_shows_the_help_screens);
}

static void script_new_game_from_the_menu_starts_a_level(void)
{
    open_main_menu();

    scn_key(KEY_ENTER, 1u); /* New Game */
    scn_key(KEY_ENTER, 1u); /* Knee-Deep in the Dead, the only shareware episode */
    scn_key(KEY_ENTER, 1u); /* the skill menu opens on Hurt Me Plenty */
    scn_wait_until_level();

    TEST_ASSERT_EQUAL_INT(GS_LEVEL, gamestate);
    TEST_ASSERT_EQUAL_INT(sk_medium, gameskill);
    TEST_ASSERT_FALSE(menuactive);
}

static void test_new_game_from_the_menu_starts_a_level(void)
{
    scn_run(script_new_game_from_the_menu_starts_a_level);
}

static void script_the_quit_prompt_can_be_declined_then_confirmed(void)
{
    scn_frames(10u);

    scn_key(KEY_F10, 1u);
    TEST_ASSERT_TRUE(menuactive);
    scn_key('n', 1u);
    TEST_ASSERT_FALSE(menuactive);

    scn_key(KEY_F10, 1u);
    scn_key('y', 1u);
    scn_frames(200u);
    TEST_FAIL_MESSAGE("the engine did not quit");
}

static void test_the_quit_prompt_can_be_declined_then_confirmed(void)
{
    scn_expect_engine_exit();
    scn_run(script_the_quit_prompt_can_be_declined_then_confirmed);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_escape_opens_and_closes_the_menu);
    RUN_TEST_ISOLATED(test_the_options_menu_changes_settings);
    RUN_TEST_ISOLATED(test_function_keys_work_without_the_menu);
    RUN_TEST_ISOLATED(test_read_this_shows_the_help_screens);
    RUN_TEST_ISOLATED(test_new_game_from_the_menu_starts_a_level);
    RUN_TEST_ISOLATED(test_the_quit_prompt_can_be_declined_then_confirmed);
    return UNITY_END();
}
