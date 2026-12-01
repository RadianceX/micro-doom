/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Tests of the UART debug protocol of the board port (debug_uart.c): the command
 *        parser and the framebuffer and panel readback dumps the Python tools read.
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "board_fakes.h"
#include "doom_platform.h"
#include "host_isolate.h"
#include "target_internal.h"
#include "unity.h"

#define WIRE_CAPACITY (1u << 20)

static const char *rx_text;
static size_t rx_position;
static bool getc_fails;
static uint32_t tx_chunk_limit;
static unsigned writable_zero_polls;
static bool write_fails;
static uint8_t wire[WIRE_CAPACITY];
static size_t wire_length;
static unsigned tx_busy_polls;
static unsigned row_reads;
static uint16_t row_requests[300];

static uint32_t readable(cyhal_uart_t *uart)
{
    (void)uart;
    return ((rx_text != NULL) && (rx_text[rx_position] != '\0')) ? 1u : 0u;
}

static cy_rslt_t get_char(cyhal_uart_t *uart, uint8_t *value, uint32_t timeout)
{
    (void)uart;
    (void)timeout;
    if (getc_fails)
    {
        return 1u;
    }
    *value = (uint8_t)rx_text[rx_position++];
    return CY_RSLT_SUCCESS;
}

static uint32_t writable(cyhal_uart_t *uart)
{
    (void)uart;
    if (writable_zero_polls != 0u)
    {
        --writable_zero_polls;
        return 0u;
    }
    return tx_chunk_limit;
}

static cy_rslt_t write_bytes(cyhal_uart_t *uart, void *data, size_t *length)
{
    (void)uart;
    if (write_fails)
    {
        return 9u;
    }
    TEST_ASSERT_LESS_OR_EQUAL_UINT32(tx_chunk_limit, (uint32_t)*length);
    TEST_ASSERT_LESS_THAN_size_t(WIRE_CAPACITY - wire_length, *length + 1u);
    (void)memcpy(&wire[wire_length], data, *length);
    wire_length += *length;
    return CY_RSLT_SUCCESS;
}

static bool tx_active(cyhal_uart_t *uart)
{
    (void)uart;
    if (tx_busy_polls != 0u)
    {
        --tx_busy_polls;
        return true;
    }
    return false;
}

/** @brief The display's row read-back, as a fake: row n is filled with the byte n. */
void target_display_read_row(uint16_t panel_row, uint8_t *rgb, size_t length)
{
    if (row_reads < (sizeof(row_requests) / sizeof(row_requests[0])))
    {
        row_requests[row_reads] = panel_row;
    }
    ++row_reads;
    (void)memset(rgb, (int)(panel_row & 0xFFu), length);
}

void setUp(void)
{
    fakes_reset();
    rx_text = NULL;
    rx_position = 0u;
    getc_fails = false;
    tx_chunk_limit = 4096u;
    writable_zero_polls = 0u;
    write_fails = false;
    wire_length = 0u;
    tx_busy_polls = 0u;
    row_reads = 0u;
    cyhal_uart_readable_fake.custom_fake = readable;
    cyhal_uart_getc_fake.custom_fake = get_char;
    cyhal_uart_writable_fake.custom_fake = writable;
    cyhal_uart_write_fake.custom_fake = write_bytes;
    cyhal_uart_is_tx_active_fake.custom_fake = tx_active;
}

void tearDown(void)
{
}

/** @brief Send @p text to the port and poll once; the output the port printed is in *output. */
static target_uart_pulses_t send(const char *text, const char **output)
{
    target_uart_pulses_t pulses;
    rx_text = text;
    rx_position = 0u;
    fakes_capture_begin();
    target_uart_poll(&pulses);
    *output = fakes_capture_end();
    return pulses;
}

static void test_the_four_key_commands_are_one_shot_pulses(void)
{
    const char *output;

    target_uart_pulses_t pulses = send("BTN0\n", &output);
    TEST_ASSERT_TRUE(pulses.button0);
    TEST_ASSERT_FALSE(pulses.button1);
    TEST_ASSERT_NOT_NULL(strstr(output, "UART CONTROL: BTN0 queued\r\n"));

    pulses = send("BTN1\r", &output);
    TEST_ASSERT_TRUE(pulses.button1);
    TEST_ASSERT_FALSE(pulses.button0);

    pulses = send("ENTER\n", &output);
    TEST_ASSERT_TRUE(pulses.enter);
    pulses = send("ESCAPE\r\n", &output);
    TEST_ASSERT_TRUE(pulses.escape);
    TEST_ASSERT_FALSE(pulses.enter);

    pulses = send("", &output);
    TEST_ASSERT_FALSE(pulses.button0 || pulses.button1 || pulses.enter || pulses.escape);
}

static void test_timedemo_takes_an_optional_dump_tic(void)
{
    const char *output;

    target_uart_pulses_t pulses = send("TIMEDEMO\n", &output);
    TEST_ASSERT_TRUE(pulses.timedemo);
    TEST_ASSERT_EQUAL_UINT32(0u, pulses.timedemo_dump_tic);

    pulses = send("TIMEDEMO 1\n", &output);
    TEST_ASSERT_TRUE(pulses.timedemo);
    TEST_ASSERT_EQUAL_UINT32(1u, pulses.timedemo_dump_tic);

    pulses = send("TIMEDEMO 99999\n", &output);
    TEST_ASSERT_EQUAL_UINT32(99999u, pulses.timedemo_dump_tic);
    TEST_ASSERT_NOT_NULL(strstr(output, "UART CONTROL: TIMEDEMO 99999 queued\r\n"));

    pulses = send("", &output);
    TEST_ASSERT_FALSE(pulses.timedemo);
}

static void test_bad_timedemo_arguments_are_rejected(void)
{
    static const char *const bad[] = {"TIMEDEMO 0\n", "TIMEDEMO 100000\n", "TIMEDEMO 12A\n",
                                      "TIMEDEMOX\n",  "TIMEDEMO  5\n",     "TIMEDEMO 1 2\n"};
    for (size_t i = 0u; i < sizeof(bad) / sizeof(bad[0]); ++i)
    {
        const char *output;
        target_uart_pulses_t pulses = send(bad[i], &output);
        TEST_ASSERT_FALSE_MESSAGE(pulses.timedemo, bad[i]);
        TEST_ASSERT_NOT_NULL_MESSAGE(
            strstr(output, "UART CONTROL ERROR: invalid TIMEDEMO argument"), bad[i]);
    }
}

static void test_unknown_commands_are_reported(void)
{
    const char *output;

    target_uart_pulses_t pulses = send("BOO\n", &output);

    TEST_ASSERT_FALSE(pulses.button0 || pulses.timedemo);
    TEST_ASSERT_NOT_NULL(strstr(output, "UART CONTROL ERROR: unknown command 'BOO'\r\n"));

    /* A leading F is the framebuffer request, so it never reaches the command: 'OO' is left. */
    (void)send("FOO\n", &output);
    TEST_ASSERT_NOT_NULL(strstr(output, "UART CONTROL ERROR: unknown command 'OO'\r\n"));
}

static void test_a_bad_byte_discards_the_rest_of_the_line_only(void)
{
    const char *output;

    target_uart_pulses_t pulses = send("enter\nBTN0\n", &output);

    TEST_ASSERT_NOT_NULL(strstr(output, "UART CONTROL ERROR: invalid command byte 0x65\r\n"));
    TEST_ASSERT_TRUE(pulses.button0);
    TEST_ASSERT_FALSE(pulses.enter);
}

static void test_a_too_long_command_is_rejected_and_the_next_line_works(void)
{
    const char *output;

    target_uart_pulses_t pulses = send("AAAAAAAAAAAAAAAAAAAA\nENTER\n", &output);

    TEST_ASSERT_NOT_NULL(strstr(output, "UART CONTROL ERROR: command too long\r\n"));
    TEST_ASSERT_TRUE(pulses.enter);
}

static void test_a_command_of_exactly_fifteen_characters_fits(void)
{
    const char *output;

    /* 15 characters: TIMEDEMO + space + 5 digits is the longest valid command (14). */
    target_uart_pulses_t pulses = send("TIMEDEMO 12345\n", &output);

    TEST_ASSERT_EQUAL_UINT32(12345u, pulses.timedemo_dump_tic);
    send("AAAAAAAAAAAAAAA\n", &output);
    TEST_ASSERT_NULL(strstr(output, "too long"));
}

static void test_empty_lines_do_nothing(void)
{
    const char *output;

    target_uart_pulses_t pulses = send("\n\r\n\n", &output);

    TEST_ASSERT_EQUAL_STRING("", output);
    TEST_ASSERT_FALSE(pulses.button0 || pulses.button1 || pulses.enter || pulses.escape);
}

static void test_a_failing_uart_read_stops_the_poll(void)
{
    const char *output;
    getc_fails = true;

    target_uart_pulses_t pulses = send("BTN0\n", &output);

    TEST_ASSERT_FALSE(pulses.button0);
    TEST_ASSERT_EQUAL_UINT(1u, cyhal_uart_getc_fake.call_count);
}

static void test_a_single_f_requests_a_framebuffer_and_f_inside_a_command_does_not(void)
{
    static uint8_t view[320u * 2u];
    static uint8_t tail[320u];
    static uint8_t palette[768];
    const char *output;

    (void)send("BTN0F\n", &output); /* "BTN0F" is one unknown command */
    MD_TryDumpFramebuffer(view, palette, 320u, 2u, tail, 1u);
    TEST_ASSERT_EQUAL_size_t(0u, wire_length);

    (void)send("F", &output);
    fakes_capture_begin();
    MD_TryDumpFramebuffer(view, palette, 320u, 2u, tail, 1u);
    (void)fakes_capture_end();
    TEST_ASSERT_GREATER_THAN_size_t(0u, wire_length);
}

static void test_the_framebuffer_dump_has_header_pixels_tail_palette_and_trailer(void)
{
    static uint8_t view[320u * 3u];
    static uint8_t tail[320u * 2u];
    static uint8_t palette[768];
    for (size_t i = 0u; i < sizeof(view); ++i)
    {
        view[i] = (uint8_t)(i & 0xFFu);
    }
    (void)memset(tail, 0xAA, sizeof(tail));
    for (size_t i = 0u; i < sizeof(palette); ++i)
    {
        palette[i] = (uint8_t)(255u - (i & 0xFFu));
    }
    const char *output;
    (void)send("F", &output);
    tx_chunk_limit = 1000u;
    tx_busy_polls = 3u;
    writable_zero_polls = 2u;

    fakes_capture_begin();
    MD_TryDumpFramebuffer(view, palette, 320u, 3u, tail, 2u);
    output = fakes_capture_end();

    /* 320 x (3 + 2) rows, 5 * 320 = 1600 pixels, then the 768-byte palette. */
    TEST_ASSERT_NOT_NULL(strstr(output, "FRAMEBUFFER 320 5 1600 768\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "\r\nFRAMEBUFFER_END\r\n"));
    TEST_ASSERT_NULL(strstr(output, "READBACK"));
    TEST_ASSERT_EQUAL_size_t(1600u + 768u, wire_length);
    TEST_ASSERT_EQUAL_MEMORY(view, wire, sizeof(view));
    TEST_ASSERT_EQUAL_MEMORY(tail, &wire[sizeof(view)], sizeof(tail));
    TEST_ASSERT_EQUAL_MEMORY(palette, &wire[1600], sizeof(palette));
    TEST_ASSERT_EQUAL_UINT(0u, tx_busy_polls);
    TEST_ASSERT_EQUAL_UINT(0u, writable_zero_polls);

    /* The request was consumed. */
    wire_length = 0u;
    MD_TryDumpFramebuffer(view, palette, 320u, 3u, tail, 2u);
    TEST_ASSERT_EQUAL_size_t(0u, wire_length);
}

static void test_a_dump_with_readback_adds_all_panel_rows(void)
{
    static uint8_t view[320u * 184u];
    static uint8_t tail[320u * 32u];
    static uint8_t palette[768];
    const char *output;
    MD_RequestFramebufferDump(true);

    fakes_capture_begin();
    MD_TryDumpFramebuffer(view, palette, 320u, 184u, tail, 32u);
    output = fakes_capture_end();

    TEST_ASSERT_NOT_NULL(strstr(output, "FRAMEBUFFER 320 216 69120 768\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "READBACK 320 240 230400\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "\r\nREADBACK_END\r\n"));
    TEST_ASSERT_EQUAL_UINT(240u, row_reads);
    TEST_ASSERT_EQUAL_UINT16(0u, row_requests[0]);
    TEST_ASSERT_EQUAL_UINT16(239u, row_requests[239]);
    const size_t picture = (320u * 216u) + 768u;
    TEST_ASSERT_EQUAL_size_t(picture + (320u * 240u * 3u), wire_length);
    /* Row n of the read-back is filled with the byte n. */
    TEST_ASSERT_EQUAL_HEX8(5, wire[picture + (5u * 960u)]);
    TEST_ASSERT_EQUAL_HEX8(239, wire[picture + (239u * 960u) + 959u]);
}

static void test_a_dump_without_a_request_or_with_null_buffers_sends_nothing(void)
{
    static uint8_t view[320u];
    static uint8_t tail[320u];
    static uint8_t palette[768];
    const char *output;

    fakes_capture_begin();
    MD_TryDumpFramebuffer(view, palette, 320u, 1u, tail, 1u);
    output = fakes_capture_end();
    TEST_ASSERT_EQUAL_STRING("", output);

    MD_RequestFramebufferDump(false);
    MD_TryDumpFramebuffer(NULL, palette, 320u, 1u, tail, 1u);
    MD_TryDumpFramebuffer(view, NULL, 320u, 1u, tail, 1u);
    MD_TryDumpFramebuffer(view, palette, 320u, 1u, NULL, 1u);
    TEST_ASSERT_EQUAL_size_t(0u, wire_length);
    /* The request is still pending after the rejected calls. */
    fakes_capture_begin();
    MD_TryDumpFramebuffer(view, palette, 320u, 1u, tail, 1u);
    (void)fakes_capture_end();
    TEST_ASSERT_GREATER_THAN_size_t(0u, wire_length);
}

static void test_a_failing_uart_write_aborts_the_dump_without_a_trailer(void)
{
    static uint8_t view[320u];
    static uint8_t tail[320u];
    static uint8_t palette[768];
    const char *output;
    MD_RequestFramebufferDump(false);
    write_fails = true;

    fakes_capture_begin();
    MD_TryDumpFramebuffer(view, palette, 320u, 1u, tail, 1u);
    output = fakes_capture_end();

    TEST_ASSERT_NOT_NULL(strstr(output, "Framebuffer UART transmit failed: 0x00000009\r\n"));
    TEST_ASSERT_NULL(strstr(output, "FRAMEBUFFER_END"));
}

static void test_a_failing_uart_write_aborts_the_readback_without_a_trailer(void)
{
    static uint8_t view[320u];
    static uint8_t tail[320u];
    static uint8_t palette[768];
    const char *output;
    MD_RequestFramebufferDump(true);

    fakes_capture_begin();
    MD_TryDumpFramebuffer(view, palette, 320u, 1u, tail, 1u);
    (void)fakes_capture_end();
    TEST_ASSERT_EQUAL_UINT(240u, row_reads);

    /* A second dump whose readback write fails after the picture went out. */
    MD_RequestFramebufferDump(true);
    row_reads = 0u;
    wire_length = 0u;
    cyhal_uart_write_fake.return_val_seq_len = 0u;
    write_fails = false;
    cyhal_uart_write_fake.custom_fake = NULL;
    static const cy_rslt_t results[] = {0u, 0u, 0u, 0u, 8u};
    cyhal_uart_write_fake.return_val_seq = (cy_rslt_t *)results;
    cyhal_uart_write_fake.return_val_seq_len = 5u;
    fakes_capture_begin();
    MD_TryDumpFramebuffer(view, palette, 320u, 1u, tail, 1u);
    output = fakes_capture_end();

    TEST_ASSERT_NOT_NULL(strstr(output, "Framebuffer UART transmit failed: 0x00000008\r\n"));
    TEST_ASSERT_NULL(strstr(output, "READBACK_END"));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_the_four_key_commands_are_one_shot_pulses);
    RUN_TEST_ISOLATED(test_timedemo_takes_an_optional_dump_tic);
    RUN_TEST_ISOLATED(test_bad_timedemo_arguments_are_rejected);
    RUN_TEST_ISOLATED(test_unknown_commands_are_reported);
    RUN_TEST_ISOLATED(test_a_bad_byte_discards_the_rest_of_the_line_only);
    RUN_TEST_ISOLATED(test_a_too_long_command_is_rejected_and_the_next_line_works);
    RUN_TEST_ISOLATED(test_a_command_of_exactly_fifteen_characters_fits);
    RUN_TEST_ISOLATED(test_empty_lines_do_nothing);
    RUN_TEST_ISOLATED(test_a_failing_uart_read_stops_the_poll);
    RUN_TEST_ISOLATED(test_a_single_f_requests_a_framebuffer_and_f_inside_a_command_does_not);
    RUN_TEST_ISOLATED(test_the_framebuffer_dump_has_header_pixels_tail_palette_and_trailer);
    RUN_TEST_ISOLATED(test_a_dump_with_readback_adds_all_panel_rows);
    RUN_TEST_ISOLATED(test_a_dump_without_a_request_or_with_null_buffers_sends_nothing);
    RUN_TEST_ISOLATED(test_a_failing_uart_write_aborts_the_dump_without_a_trailer);
    RUN_TEST_ISOLATED(test_a_failing_uart_write_aborts_the_readback_without_a_trailer);
    return UNITY_END();
}
