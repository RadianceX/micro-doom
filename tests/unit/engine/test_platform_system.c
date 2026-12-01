/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Tests of the system layer (engine/platform/system.c) and the benchmark clock
 *        (engine/platform/perf.c).
 */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "d_loop.h"
#include "doom_platform.h"
#include "host_board.h"
#include "host_isolate.h"
#include "i_perf.h"
#include "i_system.h"
#include "i_timer.h"
#include "unity.h"

void setUp(void)
{
}
void tearDown(void)
{
}

static int call_order[8];
static int call_count;

static void exit_a(void)
{
    call_order[call_count++] = 'a';
}

static void exit_b(void)
{
    call_order[call_count++] = 'b';
}

static void exit_c(void)
{
    call_order[call_count++] = 'c';
}

static void quit_thunk(void *arg)
{
    (void)arg;
    I_Quit();
}

static void error_thunk(void *arg)
{
    (void)arg;
    I_Error("something %d went %s", 42, "wrong");
}

static void register_null_thunk(void *arg)
{
    (void)arg;
    I_AtExit(NULL, false);
}

static void zone_null_thunk(void *arg)
{
    (void)arg;
    (void)I_ZoneBase(NULL);
}

static void realloc_thunk(void *arg)
{
    *(void **)arg = I_Realloc(NULL, (size_t)-1 / 2u);
}

static void register_many_thunk(void *arg)
{
    (void)arg;
    for (int i = 0; i < 9; ++i)
    {
        I_AtExit(exit_a, false);
    }
}

static void report_thunk(void *arg)
{
    (void)arg;
    I_PerfReport();
}

static void print_thunk(void *arg)
{
    (void)arg;
    I_Init();
    I_PrintStartupBanner("DOOM Shareware");
    I_PrintBanner("banner");
    I_PrintDivider();
}

static void test_the_zone_is_one_static_64_kb_block(void)
{
    int size_a = 0;
    int size_b = 0;

    byte *a = I_ZoneBase(&size_a);
    byte *b = I_ZoneBase(&size_b);

    TEST_ASSERT_EQUAL_INT(64 * 1024, size_a);
    TEST_ASSERT_EQUAL_INT(size_a, size_b);
    TEST_ASSERT_EQUAL_PTR(a, b);
    TEST_ASSERT_EQUAL_UINT(0u, (uintptr_t)a & 7u);
}

static void test_a_null_zone_size_is_an_error(void)
{
    TEST_ASSERT_TRUE(host_catch_i_error(zone_null_thunk, NULL));
    TEST_ASSERT_NOT_NULL(strstr(host_last_error(), "I_ZoneBase called with a null size"));
}

static void test_time_follows_the_millisecond_clock(void)
{
    host_freeze_clock_us(1000u * 1000u);
    TEST_ASSERT_EQUAL_INT(1000, I_GetTimeMS());
    TEST_ASSERT_EQUAL_INT(35, I_GetTime());

    host_freeze_clock_us(500u * 1000u);
    TEST_ASSERT_EQUAL_INT(17, I_GetTime());
    host_freeze_clock_us(0u);
    TEST_ASSERT_EQUAL_INT(0, I_GetTime());
    host_freeze_clock_us(4000u * 1000u);
    TEST_ASSERT_EQUAL_INT(140, I_GetTime());
}

static void test_sleeping_and_waiting_advance_the_clock(void)
{
    host_freeze_clock_us(10u * 1000u);

    I_Sleep(50);
    TEST_ASSERT_EQUAL_INT(60, I_GetTimeMS());
    I_Sleep(0);
    I_Sleep(-5);
    TEST_ASSERT_EQUAL_INT(60, I_GetTimeMS());
    I_WaitVBL(7); /* 7 / 70 s */
    TEST_ASSERT_EQUAL_INT(160, I_GetTimeMS());
    I_WaitVBL(0);
    TEST_ASSERT_EQUAL_INT(160, I_GetTimeMS());
}

static void test_realloc_keeps_the_contents(void)
{
    char *block = I_Realloc(NULL, 8u);
    TEST_ASSERT_NOT_NULL(block);
    (void)strcpy(block, "abcdefg");

    block = I_Realloc(block, 4096u);

    TEST_ASSERT_EQUAL_STRING("abcdefg", block);
    free(block);
}

static void test_a_failing_realloc_is_an_error(void)
{
    void *result = NULL;

    TEST_ASSERT_TRUE(host_catch_i_error(realloc_thunk, &result));

    TEST_ASSERT_NOT_NULL(strstr(host_last_error(), "out of memory reallocating"));
}

static void test_i_error_prints_the_message_and_runs_only_error_handlers_in_reverse(void)
{
    I_AtExit(exit_a, true);
    I_AtExit(exit_b, false);
    I_AtExit(exit_c, true);

    TEST_ASSERT_TRUE(host_catch_i_error(error_thunk, NULL));

    TEST_ASSERT_EQUAL_STRING("something 42 went wrong", host_last_error());
    TEST_ASSERT_EQUAL_INT(2, call_count);
    TEST_ASSERT_EQUAL_INT('c', call_order[0]);
    TEST_ASSERT_EQUAL_INT('a', call_order[1]);
}

static void test_i_quit_runs_every_handler_in_reverse_and_says_goodbye(void)
{
    I_AtExit(exit_a, true);
    I_AtExit(exit_b, false);
    I_AtExit(exit_c, false);

    TEST_ASSERT_TRUE(host_catch_i_error(quit_thunk, NULL));

    TEST_ASSERT_EQUAL_INT(3, call_count);
    TEST_ASSERT_EQUAL_INT('c', call_order[0]);
    TEST_ASSERT_EQUAL_INT('b', call_order[1]);
    TEST_ASSERT_EQUAL_INT('a', call_order[2]);
    TEST_ASSERT_NOT_NULL(strstr(host_output(), "DOOM: quit"));
}

static void test_registering_a_null_handler_is_an_error(void)
{
    TEST_ASSERT_TRUE(host_catch_i_error(register_null_thunk, NULL));
    TEST_ASSERT_NOT_NULL(strstr(host_last_error(), "invalid or excessive I_AtExit registration"));
}

static void test_a_ninth_handler_is_an_error(void)
{
    TEST_ASSERT_TRUE(host_catch_i_error(register_many_thunk, NULL));
    TEST_ASSERT_NOT_NULL(strstr(host_last_error(), "invalid or excessive I_AtExit registration"));
}

static void test_banners_use_the_uart_line_ending(void)
{
    TEST_ASSERT_FALSE(host_catch_i_error(print_thunk, NULL));

    const char *output = host_output();
    TEST_ASSERT_NOT_NULL(strstr(output, "DOOM: system initialized\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "\r\n--- DOOM Shareware ---\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "banner\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "----------------------------------------\r\n"));
}

static void test_the_base_ticcmd_is_always_empty(void)
{
    ticcmd_t *cmd = I_BaseTiccmd();
    cmd->forwardmove = 50;

    const ticcmd_t *again = I_BaseTiccmd();

    TEST_ASSERT_EQUAL_INT(0, again->forwardmove);
    TEST_ASSERT_EQUAL_INT(0, again->buttons);
    TEST_ASSERT_TRUE(I_ConsoleStdout());
    int value = 0;
    TEST_ASSERT_FALSE(I_GetMemoryValue(0u, &value, (int)sizeof(value)));
}

static void test_a_benchmark_run_reports_the_time_per_part(void)
{
    host_freeze_clock_us(1000000u);
    gametic = 100;
    I_PerfStart(5u);
    TEST_ASSERT_TRUE(I_PerfRunning());
    TEST_ASSERT_EQUAL_UINT32(5u, I_PerfDumpTic());
    TEST_ASSERT_EQUAL_UINT32(0u, I_PerfDemoTic());

    I_PerfFrameMark();
    I_PerfBegin(PERF_TICS);
    host_advance_clock_us(10000u);
    I_PerfEnd(PERF_TICS);
    I_PerfBegin(PERF_RENDER);
    host_advance_clock_us(20000u);
    I_PerfEnd(PERF_RENDER);
    I_PerfBegin(PERF_PRESENT);
    host_advance_clock_us(5000u);
    I_PerfEnd(PERF_PRESENT);
    host_advance_clock_us(15000u);
    I_PerfFrameMark();

    gametic = 107;
    TEST_ASSERT_EQUAL_UINT32(7u, I_PerfDemoTic());
    host_freeze_clock_us(1700000u);
    TEST_ASSERT_FALSE(host_catch_i_error(report_thunk, NULL));

    /* 7 tics in 700 ms: 10.00 fps. One 50 ms frame: 10 ms of tics, 20 of rendering, 5 of
       presenting, and the other 15 ms. */
    TEST_ASSERT_NOT_NULL(
        strstr(host_output(), "TIMEDEMO RESULT gametics=7 ms=700 fps_x100=1000\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(host_output(),
                                "PERF frames=1 frame_us=50000 tics_us=10000 render_us=20000 "
                                "present_us=5000 other_us=15000\r\n"));
    TEST_ASSERT_FALSE(I_PerfRunning());
    TEST_ASSERT_EQUAL_UINT32(0u, I_PerfDumpTic());
    TEST_ASSERT_EQUAL_UINT32(0u, I_PerfDemoTic());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_the_zone_is_one_static_64_kb_block);
    RUN_TEST_ISOLATED(test_a_null_zone_size_is_an_error);
    RUN_TEST_ISOLATED(test_time_follows_the_millisecond_clock);
    RUN_TEST_ISOLATED(test_sleeping_and_waiting_advance_the_clock);
    RUN_TEST_ISOLATED(test_realloc_keeps_the_contents);
    RUN_TEST_ISOLATED(test_a_failing_realloc_is_an_error);
    RUN_TEST_ISOLATED(test_i_error_prints_the_message_and_runs_only_error_handlers_in_reverse);
    RUN_TEST_ISOLATED(test_i_quit_runs_every_handler_in_reverse_and_says_goodbye);
    RUN_TEST_ISOLATED(test_registering_a_null_handler_is_an_error);
    RUN_TEST_ISOLATED(test_a_ninth_handler_is_an_error);
    RUN_TEST_ISOLATED(test_banners_use_the_uart_line_ending);
    RUN_TEST_ISOLATED(test_the_base_ticcmd_is_always_empty);
    RUN_TEST_ISOLATED(test_a_benchmark_run_reports_the_time_per_part);
    return UNITY_END();
}
