/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Tests of platform.c (bring-up order, the cycle-counter clock) and main.c (start-up),
 *        with fakes for the rest of the port and for the HAL.
 */

#include <stdbool.h>
#include <string.h>

#include "board_fakes.h"
#include "doom_platform.h"
#include "host_isolate.h"
#include "unity.h"

/** @brief main() of main.c, renamed by the build. */
int board_main(void);

static char order[16];
static size_t order_count;
static int doom_main_calls;
static bool memory_map_result;

static void note(char what)
{
    if (order_count < (sizeof(order) - 1u))
    {
        order[order_count++] = what;
        order[order_count] = '\0';
    }
}

/* The rest of the port, as recording stand-ins. */
void target_display_init(void)
{
    note('d');
}

void target_input_init(void)
{
    note('i');
}

void target_storage_init(void)
{
    note('s');
}

void target_display_self_test(void)
{
    note('T');
}

void target_storage_probe(void)
{
    note('P');
}

bool MD_EnableImageMemoryMap(void)
{
    note('M');
    return memory_map_result;
}

void D_DoomMain(void)
{
    ++doom_main_calls;
}

void setUp(void)
{
    fakes_reset();
    order[0] = '\0';
    order_count = 0u;
    doom_main_calls = 0;
    memory_map_result = true;
}

void tearDown(void)
{
}

static void test_bring_up_runs_display_input_storage_then_the_self_tests(void)
{
    MD_Init();

    TEST_ASSERT_EQUAL_STRING("disTP", order);
}

static void test_bring_up_starts_the_cycle_counter(void)
{
    stub_dwt.CYCCNT = 12345u;
    stub_dwt.CTRL = 0u;

    MD_Init();

    TEST_ASSERT_NOT_EQUAL(0u, stub_core_debug.DEMCR & CoreDebug_DEMCR_TRCENA_Msk);
    TEST_ASSERT_NOT_EQUAL(0u, stub_dwt.CTRL & DWT_CTRL_CYCCNTENA_Msk);
    TEST_ASSERT_EQUAL_UINT32(0u, stub_dwt.CYCCNT);
    TEST_ASSERT_EQUAL_UINT32(0u, MD_GetTimeUs());
}

static void test_time_is_the_cycle_count_over_the_core_clock(void)
{
    MD_Init();

    stub_dwt.CYCCNT = 150000000u; /* one second at 150 MHz */
    TEST_ASSERT_EQUAL_UINT32(1000u, MD_GetTimeMs());
    TEST_ASSERT_EQUAL_UINT32(1000000u, MD_GetTimeUs());
    stub_dwt.CYCCNT = 150000000u + 75000u; /* half a millisecond more */
    TEST_ASSERT_EQUAL_UINT32(1000u, MD_GetTimeMs());
    TEST_ASSERT_EQUAL_UINT32(1000500u, MD_GetTimeUs());
}

static void test_the_clock_survives_the_32_bit_cycle_counter_wrapping(void)
{
    MD_Init();
    stub_dwt.CYCCNT = 0xFFFFFF00u;
    (void)MD_GetTimeUs();
    const uint32_t before = MD_GetTimeUs();

    stub_dwt.CYCCNT = 0x00000100u; /* 0x200 cycles later */
    const uint32_t after = MD_GetTimeUs();

    /* The 64-bit total goes on counting through the wrap: 0xFFFFFF00 + 0x200 cycles. */
    TEST_ASSERT_EQUAL_UINT32((uint32_t)(0xFFFFFF00ull / 150ull), before);
    TEST_ASSERT_EQUAL_UINT32((uint32_t)((0xFFFFFF00ull + 0x200ull) / 150ull), after);
}

static void test_a_different_core_clock_changes_the_scale(void)
{
    MD_Init();
    SystemCoreClock = 100000000u;

    stub_dwt.CYCCNT = 100000000u;

    TEST_ASSERT_EQUAL_UINT32(1000u, MD_GetTimeMs());
    TEST_ASSERT_EQUAL_UINT32(1000000u, MD_GetTimeUs());
}

static void test_delay_calls_the_hal(void)
{
    MD_DelayMs(37u);

    TEST_ASSERT_EQUAL_UINT(1u, cyhal_system_delay_ms_fake.call_count);
    TEST_ASSERT_EQUAL_UINT32(37u, cyhal_system_delay_ms_fake.arg0_val);
}

static void run_main(void *arg)
{
    *(int *)arg = board_main();
}

static void test_main_starts_the_engine_after_the_bring_up(void)
{
    int result = 0;
    fakes_leave_after_delays(2u);
    fakes_capture_begin();

    const bool left = fakes_catch(run_main, &result);
    const char *output = fakes_capture_end();

    TEST_ASSERT_TRUE(left); /* main() never returns: it waits after the engine returns */
    TEST_ASSERT_EQUAL_UINT(1u, cybsp_init_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(1u, __enable_irq_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(1u, cy_retarget_io_init_fake.call_count);
    TEST_ASSERT_EQUAL_UINT32(CYBSP_DEBUG_UART_TX, cy_retarget_io_init_fake.arg0_val);
    TEST_ASSERT_EQUAL_UINT32(CYBSP_DEBUG_UART_RX, cy_retarget_io_init_fake.arg1_val);
    TEST_ASSERT_EQUAL_UINT32(460800u, cy_retarget_io_init_fake.arg2_val);
    TEST_ASSERT_EQUAL_STRING("disTPM", order);
    TEST_ASSERT_EQUAL_INT(1, doom_main_calls);
    TEST_ASSERT_NOT_NULL(strstr(output, "micro-doom starting\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "DOOM: starting engine\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "DOOM ERROR: engine returned unexpectedly\r\n"));
}

static void test_main_stops_when_the_board_does_not_start(void)
{
    int result = 0;
    cybsp_init_fake.return_val = CY_RSLT_CREATE(CY_RSLT_TYPE_ERROR, 1, 1);

    const bool left = fakes_catch(run_main, &result);

    TEST_ASSERT_TRUE(left);
    TEST_ASSERT_TRUE(fakes_assertion_failed());
    TEST_ASSERT_EQUAL_UINT(0u, cy_retarget_io_init_fake.call_count);
    TEST_ASSERT_EQUAL_INT(0, doom_main_calls);
}

static void test_main_stops_when_the_uart_does_not_start(void)
{
    int result = 0;
    cy_retarget_io_init_fake.return_val = CY_RSLT_CREATE(CY_RSLT_TYPE_ERROR, 1, 2);

    const bool left = fakes_catch(run_main, &result);

    TEST_ASSERT_TRUE(left);
    TEST_ASSERT_TRUE(fakes_assertion_failed());
    TEST_ASSERT_EQUAL_INT(0, doom_main_calls);
    TEST_ASSERT_EQUAL_STRING("", order);
}

static void test_main_reports_a_failed_memory_map_and_waits(void)
{
    int result = 0;
    memory_map_result = false;
    fakes_leave_after_delays(3u);
    fakes_capture_begin();

    const bool left = fakes_catch(run_main, &result);
    const char *output = fakes_capture_end();

    TEST_ASSERT_TRUE(left);
    TEST_ASSERT_FALSE(fakes_assertion_failed());
    TEST_ASSERT_EQUAL_INT(0, doom_main_calls);
    TEST_ASSERT_NOT_NULL(strstr(output, "DOOM ERROR: external QSPI memory map failed\r\n"));
    TEST_ASSERT_EQUAL_UINT32(1000u, cyhal_system_delay_ms_fake.arg0_val);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_bring_up_runs_display_input_storage_then_the_self_tests);
    RUN_TEST_ISOLATED(test_bring_up_starts_the_cycle_counter);
    RUN_TEST_ISOLATED(test_time_is_the_cycle_count_over_the_core_clock);
    RUN_TEST_ISOLATED(test_the_clock_survives_the_32_bit_cycle_counter_wrapping);
    RUN_TEST_ISOLATED(test_a_different_core_clock_changes_the_scale);
    RUN_TEST_ISOLATED(test_delay_calls_the_hal);
    RUN_TEST_ISOLATED(test_main_starts_the_engine_after_the_bring_up);
    RUN_TEST_ISOLATED(test_main_stops_when_the_board_does_not_start);
    RUN_TEST_ISOLATED(test_main_stops_when_the_uart_does_not_start);
    RUN_TEST_ISOLATED(test_main_reports_a_failed_memory_map_and_waits);
    return UNITY_END();
}
