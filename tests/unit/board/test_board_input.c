/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Tests of the CapSense input of the board port (input.c) against fakes of the CapSense
 *        and HAL functions.
 */

#include <stdbool.h>
#include <string.h>

#include "board_fakes.h"
#include "doom_platform.h"
#include "host_isolate.h"
#include "target_internal.h"
#include "unity.h"

static target_uart_pulses_t uart_pulses;
static bool button0_active;
static bool button1_active;

/** @brief The UART side of the port, as a fake that hands out the test's pulses. */
void target_uart_poll(target_uart_pulses_t *pulses)
{
    *pulses = uart_pulses;
}

/** @brief CapSense fake: report the buttons the test presses. */
static uint32_t sensor_active(uint32_t widget, uint32_t sensor, cy_stc_capsense_context_t *context)
{
    (void)sensor;
    (void)context;
    if (widget == CY_CAPSENSE_BUTTON0_WDGT_ID)
    {
        return button0_active ? 1u : 0u;
    }
    return button1_active ? 1u : 0u;
}

void setUp(void)
{
    fakes_reset();
    memset(&uart_pulses, 0, sizeof(uart_pulses));
    button0_active = false;
    button1_active = false;
    Cy_CapSense_IsSensorActive_fake.custom_fake = sensor_active;
}

void tearDown(void)
{
}

static void init_thunk(void *arg)
{
    (void)arg;
    target_input_init();
}

static void test_init_starts_capsense_in_order(void)
{
    fakes_capture_begin();
    target_input_init();
    const char *output = fakes_capture_end();

    TEST_ASSERT_EQUAL_UINT(1u, Cy_CapSense_Init_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(1u, cyhal_system_set_isr_fake.call_count);
    TEST_ASSERT_EQUAL_INT(CYBSP_CSD_IRQ, cyhal_system_set_isr_fake.arg0_val);
    TEST_ASSERT_EQUAL_INT(CYBSP_CSD_IRQ, cyhal_system_set_isr_fake.arg1_val);
    TEST_ASSERT_EQUAL_UINT8(7u, cyhal_system_set_isr_fake.arg2_val);
    TEST_ASSERT_NOT_NULL(cyhal_system_set_isr_fake.arg3_val);
    TEST_ASSERT_EQUAL_INT(CYBSP_CSD_IRQ, NVIC_ClearPendingIRQ_fake.arg0_val);
    TEST_ASSERT_EQUAL_INT(CYBSP_CSD_IRQ, NVIC_EnableIRQ_fake.arg0_val);
    TEST_ASSERT_EQUAL_UINT(1u, Cy_CapSense_Enable_fake.call_count);
    TEST_ASSERT_EQUAL_INT(CY_CAPSENSE_END_OF_SCAN_E, Cy_CapSense_RegisterCallback_fake.arg0_val);
    TEST_ASSERT_NOT_NULL(Cy_CapSense_RegisterCallback_fake.arg1_val);
    TEST_ASSERT_EQUAL_UINT(1u, Cy_CapSense_ScanAllWidgets_fake.call_count);
    TEST_ASSERT_NOT_NULL(strstr(output, "TEST PASS: CapSense init\r\n"));
}

static void test_the_interrupt_handler_forwards_to_capsense(void)
{
    target_input_init();
    stub_isr_fn_t isr = cyhal_system_set_isr_fake.arg3_val;

    isr();

    TEST_ASSERT_EQUAL_UINT(1u, Cy_CapSense_InterruptHandler_fake.call_count);
    TEST_ASSERT_EQUAL_PTR(CYBSP_CSD_HW, Cy_CapSense_InterruptHandler_fake.arg0_val);
    TEST_ASSERT_EQUAL_PTR(&cy_capsense_context, Cy_CapSense_InterruptHandler_fake.arg1_val);
}

static void test_a_failing_capsense_init_stops_start_up(void)
{
    Cy_CapSense_Init_fake.return_val = 1u;
    fakes_capture_begin();

    const bool left = fakes_catch(init_thunk, NULL);
    const char *output = fakes_capture_end();

    TEST_ASSERT_TRUE(left);
    TEST_ASSERT_TRUE(fakes_assertion_failed());
    TEST_ASSERT_NOT_NULL(strstr(output, "CapSense init failed: 0x00000001\r\n"));
    TEST_ASSERT_EQUAL_UINT(0u, cyhal_system_set_isr_fake.call_count);
}

static void test_a_failing_isr_setup_stops_start_up(void)
{
    cyhal_system_set_isr_fake.return_val = 5u;
    fakes_capture_begin();

    const bool left = fakes_catch(init_thunk, NULL);
    const char *output = fakes_capture_end();

    TEST_ASSERT_TRUE(left);
    TEST_ASSERT_NOT_NULL(strstr(output, "CapSense ISR setup failed: 0x00000005\r\n"));
    TEST_ASSERT_EQUAL_UINT(0u, Cy_CapSense_Enable_fake.call_count);
}

static void test_a_failing_enable_stops_start_up_without_scanning(void)
{
    Cy_CapSense_Enable_fake.return_val = 2u;
    fakes_capture_begin();

    const bool left = fakes_catch(init_thunk, NULL);
    const char *output = fakes_capture_end();

    TEST_ASSERT_TRUE(left);
    TEST_ASSERT_NOT_NULL(strstr(output, "CapSense start failed: 0x00000002\r\n"));
    TEST_ASSERT_EQUAL_UINT(0u, Cy_CapSense_RegisterCallback_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(0u, Cy_CapSense_ScanAllWidgets_fake.call_count);
}

static void test_a_failing_callback_registration_stops_start_up_without_scanning(void)
{
    Cy_CapSense_RegisterCallback_fake.return_val = 3u;
    fakes_capture_begin();

    const bool left = fakes_catch(init_thunk, NULL);
    const char *output = fakes_capture_end();

    TEST_ASSERT_TRUE(left);
    TEST_ASSERT_NOT_NULL(strstr(output, "CapSense start failed: 0x00000003\r\n"));
    TEST_ASSERT_EQUAL_UINT(0u, Cy_CapSense_ScanAllWidgets_fake.call_count);
}

static void test_a_failing_first_scan_stops_start_up(void)
{
    Cy_CapSense_ScanAllWidgets_fake.return_val = 4u;
    fakes_capture_begin();

    const bool left = fakes_catch(init_thunk, NULL);
    const char *output = fakes_capture_end();

    TEST_ASSERT_TRUE(left);
    TEST_ASSERT_NOT_NULL(strstr(output, "CapSense start failed: 0x00000004\r\n"));
}

static void test_buttons_come_from_capsense_or_the_uart(void)
{
    doom_input_t input;

    MD_PollInput(&input);
    TEST_ASSERT_FALSE(input.button0);
    TEST_ASSERT_FALSE(input.button1);

    button0_active = true;
    MD_PollInput(&input);
    TEST_ASSERT_TRUE(input.button0);
    TEST_ASSERT_FALSE(input.button1);

    button0_active = false;
    uart_pulses.button1 = true;
    MD_PollInput(&input);
    TEST_ASSERT_FALSE(input.button0);
    TEST_ASSERT_TRUE(input.button1);
}

static void test_uart_requests_are_copied_to_the_input(void)
{
    doom_input_t input;
    uart_pulses.enter = true;
    uart_pulses.escape = true;
    uart_pulses.timedemo = true;
    uart_pulses.timedemo_dump_tic = 321u;

    MD_PollInput(&input);

    TEST_ASSERT_TRUE(input.uart_enter);
    TEST_ASSERT_TRUE(input.uart_escape);
    TEST_ASSERT_TRUE(input.uart_timedemo);
    TEST_ASSERT_EQUAL_UINT32(321u, input.uart_timedemo_dump_tic);
}

static void test_the_slider_reports_its_position_only_while_touched(void)
{
    doom_input_t input;
    cy_stc_capsense_position_t position = {.x = 187u, .y = 0u};
    cy_stc_capsense_touch_t touch = {.numPosition = 1u, .ptrPosition = &position};

    Cy_CapSense_GetTouchInfo_fake.return_val = &touch;
    MD_PollInput(&input);
    TEST_ASSERT_TRUE(input.slider_active);
    TEST_ASSERT_EQUAL_UINT16(187u, input.slider);
    TEST_ASSERT_EQUAL_UINT32(CY_CAPSENSE_LINEARSLIDER0_WDGT_ID,
                             Cy_CapSense_GetTouchInfo_fake.arg0_val);

    touch.numPosition = 0u;
    MD_PollInput(&input);
    TEST_ASSERT_FALSE(input.slider_active);
    TEST_ASSERT_EQUAL_UINT16(0u, input.slider);

    touch.numPosition = 1u;
    touch.ptrPosition = NULL;
    MD_PollInput(&input);
    TEST_ASSERT_FALSE(input.slider_active);

    Cy_CapSense_GetTouchInfo_fake.return_val = NULL;
    MD_PollInput(&input);
    TEST_ASSERT_FALSE(input.slider_active);
}

static void test_a_finished_scan_is_processed_and_restarted_once(void)
{
    doom_input_t input;
    target_input_init();
    stub_capsense_callback_t on_scan_done = Cy_CapSense_RegisterCallback_fake.arg1_val;
    const unsigned scans_after_init = Cy_CapSense_ScanAllWidgets_fake.call_count;

    MD_PollInput(&input);
    TEST_ASSERT_EQUAL_UINT(0u, Cy_CapSense_ProcessAllWidgets_fake.call_count);

    on_scan_done(NULL);
    MD_PollInput(&input);
    TEST_ASSERT_EQUAL_UINT(1u, Cy_CapSense_ProcessAllWidgets_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(scans_after_init + 1u, Cy_CapSense_ScanAllWidgets_fake.call_count);

    MD_PollInput(&input);
    TEST_ASSERT_EQUAL_UINT(1u, Cy_CapSense_ProcessAllWidgets_fake.call_count);
}

static void test_capsense_errors_while_polling_are_reported_not_fatal(void)
{
    doom_input_t input;
    target_input_init();
    stub_capsense_callback_t on_scan_done = Cy_CapSense_RegisterCallback_fake.arg1_val;
    Cy_CapSense_ProcessAllWidgets_fake.return_val = 6u;
    Cy_CapSense_ScanAllWidgets_fake.return_val = 7u;
    on_scan_done(NULL);
    fakes_capture_begin();

    MD_PollInput(&input);
    const char *output = fakes_capture_end();

    TEST_ASSERT_NOT_NULL(strstr(output, "CapSense processing failed: 0x00000006\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "CapSense scan restart failed: 0x00000007\r\n"));
}

static void test_a_change_of_input_is_logged_once(void)
{
    doom_input_t input;
    fakes_capture_begin();

    MD_PollInput(&input);
    button0_active = true;
    MD_PollInput(&input);
    MD_PollInput(&input);
    const char *output = fakes_capture_end();

    TEST_ASSERT_NOT_NULL(strstr(output, "Input: button0=1 button1=0 slider=0\r\n"));
    const char *first = strstr(output, "Input:");
    TEST_ASSERT_NULL(strstr(first + 1, "Input:"));
}

static void poll_null_thunk(void *arg)
{
    (void)arg;
    MD_PollInput(NULL);
}

static void test_polling_without_a_destination_fails_the_assertion(void)
{
    TEST_ASSERT_TRUE(fakes_catch(poll_null_thunk, NULL));
    TEST_ASSERT_TRUE(fakes_assertion_failed());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_init_starts_capsense_in_order);
    RUN_TEST_ISOLATED(test_the_interrupt_handler_forwards_to_capsense);
    RUN_TEST_ISOLATED(test_a_failing_capsense_init_stops_start_up);
    RUN_TEST_ISOLATED(test_a_failing_isr_setup_stops_start_up);
    RUN_TEST_ISOLATED(test_a_failing_enable_stops_start_up_without_scanning);
    RUN_TEST_ISOLATED(test_a_failing_callback_registration_stops_start_up_without_scanning);
    RUN_TEST_ISOLATED(test_a_failing_first_scan_stops_start_up);
    RUN_TEST_ISOLATED(test_buttons_come_from_capsense_or_the_uart);
    RUN_TEST_ISOLATED(test_uart_requests_are_copied_to_the_input);
    RUN_TEST_ISOLATED(test_the_slider_reports_its_position_only_while_touched);
    RUN_TEST_ISOLATED(test_a_finished_scan_is_processed_and_restarted_once);
    RUN_TEST_ISOLATED(test_capsense_errors_while_polling_are_reported_not_fatal);
    RUN_TEST_ISOLATED(test_a_change_of_input_is_logged_once);
    RUN_TEST_ISOLATED(test_polling_without_a_destination_fails_the_assertion);
    return UNITY_END();
}
