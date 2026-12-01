/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Tests of the input mapping of the platform glue (engine/platform/input.c): buttons,
 *        slider zones, UART injections and the benchmark and demo-hash requests.
 */

#include <stdint.h>
#include <string.h>

#include "d_event.h"
#include "doom/d_main.h"
#include "doom/doomstat.h"
#include "doom/m_menu.h"
#include "doomkeys.h"
#include "host_board.h"
#include "host_isolate.h"
#include "i_perf.h"
#include "i_system.h"
#include "i_video.h"
#include "unity.h"

void setUp(void)
{
}
void tearDown(void)
{
}

#define MAX_EVENTS 16

/** @brief What one poll posted: the keys that went down and up. */
typedef struct
{
    int down[MAX_EVENTS];
    int up[MAX_EVENTS];
    int down_count;
    int up_count;
} poll_result_t;

/** @brief Hand @p input to the glue for one poll and collect the key events it posts. */
static poll_result_t poll(const doom_input_t *input)
{
    poll_result_t result;
    (void)memset(&result, 0, sizeof(result));
    host_set_input(input);
    I_StartTic();
    for (event_t *event = D_PopEvent(); event != NULL; event = D_PopEvent())
    {
        if ((event->type == ev_keydown) && (result.down_count < MAX_EVENTS))
        {
            result.down[result.down_count++] = event->data1;
        }
        else if ((event->type == ev_keyup) && (result.up_count < MAX_EVENTS))
        {
            result.up[result.up_count++] = event->data1;
        }
    }
    return result;
}

static bool went_down(const poll_result_t *result, int key)
{
    for (int i = 0; i < result->down_count; ++i)
    {
        if (result->down[i] == key)
        {
            return true;
        }
    }
    return false;
}

static bool went_up(const poll_result_t *result, int key)
{
    for (int i = 0; i < result->up_count; ++i)
    {
        if (result->up[i] == key)
        {
            return true;
        }
    }
    return false;
}

/** @brief Poll once and report whether @p key went down. */
static bool polled_down(const doom_input_t *input, int key)
{
    const poll_result_t result = poll(input);
    return went_down(&result, key);
}

/** @brief Poll once and report whether @p key went up. */
static bool polled_up(const doom_input_t *input, int key)
{
    const poll_result_t result = poll(input);
    return went_up(&result, key);
}

static void in_level(void)
{
    gamestate = GS_LEVEL;
    menuactive = false;
}

static void in_menu(void)
{
    gamestate = GS_DEMOSCREEN;
    menuactive = true;
}

static void on_title(void)
{
    gamestate = GS_DEMOSCREEN;
    menuactive = false;
}

static void test_in_a_level_button0_fires_and_button1_uses(void)
{
    in_level();
    doom_input_t input = {.button0 = true};

    poll_result_t first = poll(&input);
    TEST_ASSERT_TRUE(went_down(&first, KEY_RCTRL));
    TEST_ASSERT_EQUAL_INT(1, first.down_count);

    poll_result_t held = poll(&input);
    TEST_ASSERT_EQUAL_INT(0, held.down_count);
    TEST_ASSERT_EQUAL_INT(0, held.up_count);

    input.button0 = false;
    input.button1 = true;
    poll_result_t switched = poll(&input);
    TEST_ASSERT_TRUE(went_up(&switched, KEY_RCTRL));
    TEST_ASSERT_TRUE(went_down(&switched, ' '));
}

static void test_in_a_level_the_slider_zones_turn_and_walk(void)
{
    in_level();
    /* One finger: the left end turns left; the middle walks; the right end turns right. */
    static const struct
    {
        uint16_t position;
        bool left;
        bool forward;
        bool right;
    } cases[] = {
        {0, true, false, false},   {50, true, false, false},  {74, true, false, false},
        {100, true, true, false},  {124, true, true, false},  {125, false, true, false},
        {150, false, true, false}, {175, false, true, false}, {176, false, true, true},
        {200, false, true, true},  {225, false, true, true},  {226, false, false, true},
        {250, false, false, true}, {300, false, false, true},
    };
    for (size_t i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        /* Release everything first: three idle polls outlast the two-poll hold. */
        for (int idle = 0; idle < 3; ++idle)
        {
            (void)poll(&(doom_input_t){0});
        }
        doom_input_t input = {.slider_active = true, .slider = cases[i].position};
        poll_result_t result = poll(&input);
        TEST_ASSERT_EQUAL_INT_MESSAGE(cases[i].left, went_down(&result, KEY_LEFTARROW), "left");
        TEST_ASSERT_EQUAL_INT_MESSAGE(cases[i].forward, went_down(&result, KEY_UPARROW), "forward");
        TEST_ASSERT_EQUAL_INT_MESSAGE(cases[i].right, went_down(&result, KEY_RIGHTARROW), "right");
    }
}

static void test_a_slider_zone_stays_held_for_two_polls_after_the_touch(void)
{
    in_level();
    doom_input_t touch = {.slider_active = true, .slider = 50u};
    doom_input_t none = {0};

    TEST_ASSERT_TRUE(polled_down(&touch, KEY_LEFTARROW));
    poll_result_t after_one = poll(&none);
    TEST_ASSERT_EQUAL_INT(0, after_one.up_count);
    poll_result_t after_two = poll(&none);
    TEST_ASSERT_TRUE(went_up(&after_two, KEY_LEFTARROW));
}

static void test_two_fingers_flipping_between_zones_hold_both(void)
{
    in_level();
    doom_input_t left = {.slider_active = true, .slider = 50u};
    doom_input_t right = {.slider_active = true, .slider = 250u};

    (void)poll(&left);
    (void)poll(&right);
    for (int i = 0; i < 6; ++i)
    {
        poll_result_t result = poll((i % 2) == 0 ? &left : &right);
        TEST_ASSERT_EQUAL_INT_MESSAGE(0, result.up_count, "a zone was released while flipping");
    }
}

static void test_a_stale_slider_position_is_ignored_when_not_touched(void)
{
    in_level();
    doom_input_t input = {.slider_active = false, .slider = 50u};

    poll_result_t result = poll(&input);

    TEST_ASSERT_EQUAL_INT(0, result.down_count);
}

static void test_in_a_menu_the_slider_moves_the_cursor(void)
{
    in_menu();
    doom_input_t up = {.slider_active = true, .slider = 50u};
    doom_input_t down = {.slider_active = true, .slider = 250u};
    doom_input_t middle = {.slider_active = true, .slider = 150u};

    TEST_ASSERT_TRUE(polled_down(&up, KEY_UPARROW));
    poll_result_t to_middle = poll(&middle);
    TEST_ASSERT_TRUE(went_up(&to_middle, KEY_UPARROW));
    TEST_ASSERT_EQUAL_INT(0, to_middle.down_count);
    TEST_ASSERT_TRUE(polled_down(&down, KEY_DOWNARROW));
}

static void test_in_a_menu_button0_enters_and_button1_escapes(void)
{
    in_menu();
    doom_input_t input = {.button0 = true};

    poll_result_t enter = poll(&input);
    TEST_ASSERT_TRUE(went_down(&enter, KEY_ENTER));
    input.button0 = false;
    input.button1 = true;
    poll_result_t escape = poll(&input);
    TEST_ASSERT_TRUE(went_up(&escape, KEY_ENTER));
    TEST_ASSERT_TRUE(went_down(&escape, KEY_ESCAPE));
}

static void test_on_the_title_screen_a_touch_or_a_button_opens_the_menu(void)
{
    on_title();
    doom_input_t touch = {.slider_active = true, .slider = 150u};

    TEST_ASSERT_TRUE(polled_down(&touch, KEY_ESCAPE));
    TEST_ASSERT_TRUE(polled_up(&(doom_input_t){0}, KEY_ESCAPE));
    doom_input_t button = {.button0 = true};
    TEST_ASSERT_TRUE(polled_down(&button, KEY_ESCAPE));
}

static void test_pressing_both_buttons_in_a_level_opens_the_menu_not_fire_and_use(void)
{
    in_level();
    doom_input_t both = {.button0 = true, .button1 = true};

    poll_result_t result = poll(&both);

    TEST_ASSERT_TRUE(went_down(&result, KEY_ESCAPE));
    TEST_ASSERT_FALSE(went_down(&result, KEY_RCTRL));
    TEST_ASSERT_FALSE(went_down(&result, ' '));

    /* Releasing one button keeps the chord until both are up. */
    doom_input_t one = {.button0 = true};
    poll_result_t still = poll(&one);
    TEST_ASSERT_FALSE(went_down(&still, KEY_RCTRL));
    poll_result_t released = poll(&(doom_input_t){0});
    TEST_ASSERT_TRUE(went_up(&released, KEY_ESCAPE));
}

static void test_uart_injections_press_enter_and_escape_for_one_poll(void)
{
    in_level();
    doom_input_t enter = {.uart_enter = true};
    doom_input_t escape = {.uart_escape = true};

    TEST_ASSERT_TRUE(polled_down(&enter, KEY_ENTER));
    poll_result_t next = poll(&escape);
    TEST_ASSERT_TRUE(went_up(&next, KEY_ENTER));
    TEST_ASSERT_TRUE(went_down(&next, KEY_ESCAPE));
}

static void test_a_timedemo_request_starts_the_run_and_blocks_other_keys(void)
{
    in_level();
    menuactive = true;
    doom_input_t request = {.uart_timedemo = true, .uart_timedemo_dump_tic = 7u};

    poll_result_t result = poll(&request);

    TEST_ASSERT_TRUE(I_PerfRunning());
    TEST_ASSERT_EQUAL_UINT32(7u, I_PerfDumpTic());
    TEST_ASSERT_FALSE(menuactive);
    TEST_ASSERT_EQUAL_INT(0, result.down_count);
    doom_input_t button = {.button0 = true};
    TEST_ASSERT_EQUAL_INT(0, poll(&button).down_count);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_in_a_level_button0_fires_and_button1_uses);
    RUN_TEST_ISOLATED(test_in_a_level_the_slider_zones_turn_and_walk);
    RUN_TEST_ISOLATED(test_a_slider_zone_stays_held_for_two_polls_after_the_touch);
    RUN_TEST_ISOLATED(test_two_fingers_flipping_between_zones_hold_both);
    RUN_TEST_ISOLATED(test_a_stale_slider_position_is_ignored_when_not_touched);
    RUN_TEST_ISOLATED(test_in_a_menu_the_slider_moves_the_cursor);
    RUN_TEST_ISOLATED(test_in_a_menu_button0_enters_and_button1_escapes);
    RUN_TEST_ISOLATED(test_on_the_title_screen_a_touch_or_a_button_opens_the_menu);
    RUN_TEST_ISOLATED(test_pressing_both_buttons_in_a_level_opens_the_menu_not_fire_and_use);
    RUN_TEST_ISOLATED(test_uart_injections_press_enter_and_escape_for_one_poll);
    RUN_TEST_ISOLATED(test_a_timedemo_request_starts_the_run_and_blocks_other_keys);
    return UNITY_END();
}
