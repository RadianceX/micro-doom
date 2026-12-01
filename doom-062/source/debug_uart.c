/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief KitProg UART debug channel: injected input commands and framebuffer
 *        dump requests.
 */

#include <stdio.h>
#include <string.h>

#include "cybsp.h"
#include "cyhal.h"
#include "cy_retarget_io.h"

#include "doom_platform.h"
#include "target_internal.h"

/** @brief Largest dump tic accepted by @c TIMEDEMO <tic>. */
#define TIMEDEMO_MAX_DUMP_TIC (99999u)

static char uart_control_command[16];
static size_t uart_control_command_length;
static bool uart_button0_pulse;
static bool uart_button1_pulse;
static bool uart_enter_pulse;
static bool uart_escape_pulse;
static bool uart_timedemo_pulse;
static uint32_t uart_timedemo_dump_tic;
static bool uart_framebuffer_requested;
static bool uart_readback_requested;

/**
 * @brief Parse the argument of a @c TIMEDEMO command.
 *
 * @param      argument Text after "TIMEDEMO": empty, or one space and 1 to 5 digits.
 * @param[out] dump_tic 0 for no argument, otherwise the tic (1..TIMEDEMO_MAX_DUMP_TIC).
 * @return true if the argument is valid.
 */
static bool parse_timedemo_argument(const char *argument, uint32_t *dump_tic)
{
    bool valid = true;
    uint32_t value = 0u;
    if (argument[0] != '\0')
    {
        size_t digits = 0u;
        valid = (argument[0] == ' ');
        for (size_t i = 1u; valid && (argument[i] != '\0'); ++i)
        {
            const char c = argument[i];
            valid = (c >= '0') && (c <= '9') && (digits < 5u);
            if (valid)
            {
                value = (value * 10u) + ((uint32_t)c - (uint32_t)'0');
                digits++;
            }
        }
        valid = valid && (value >= 1u) && (value <= TIMEDEMO_MAX_DUMP_TIC);
    }
    *dump_tic = value;
    return valid;
}

static void execute_uart_control_command(void)
{
    uart_control_command[uart_control_command_length] = '\0';
    if (strcmp(uart_control_command, "BTN0") == 0)
    {
        uart_button0_pulse = true;
    }
    else if (strcmp(uart_control_command, "BTN1") == 0)
    {
        uart_button1_pulse = true;
    }
    else if (strcmp(uart_control_command, "ENTER") == 0)
    {
        uart_enter_pulse = true;
    }
    else if (strcmp(uart_control_command, "ESCAPE") == 0)
    {
        uart_escape_pulse = true;
    }
    else if (strncmp(uart_control_command, "TIMEDEMO", 8u) == 0)
    {
        uint32_t dump_tic;
        if (!parse_timedemo_argument(&uart_control_command[8], &dump_tic))
        {
            printf("UART CONTROL ERROR: invalid TIMEDEMO argument '%s'\r\n",
                   &uart_control_command[8]);
            uart_control_command_length = 0u;
            return;
        }
        uart_timedemo_pulse = true;
        uart_timedemo_dump_tic = dump_tic;
    }
    else
    {
        printf("UART CONTROL ERROR: unknown command '%s'\r\n", uart_control_command);
        uart_control_command_length = 0u;
        return;
    }

    printf("UART CONTROL: %s queued\r\n", uart_control_command);
    fflush(stdout);
    uart_control_command_length = 0u;
}

static void poll_uart_controls(void)
{
    /* Set after a rejected byte or an overlong command: skip to the end of the line. */
    static bool uart_discard_line;

    while (cyhal_uart_readable(&cy_retarget_io_uart_obj) != 0u)
    {
        uint8_t value;
        if (CY_RSLT_SUCCESS != cyhal_uart_getc(&cy_retarget_io_uart_obj, &value, 1u))
        {
            return;
        }

        const char c = (char)value;
        if ((c == 'F') && (uart_control_command_length == 0u) && !uart_discard_line)
        {
            uart_framebuffer_requested = true;
        }
        else if ((c == '\r') || (c == '\n'))
        {
            if (uart_discard_line)
            {
                uart_discard_line = false;
            }
            else if (uart_control_command_length != 0u)
            {
                execute_uart_control_command();
            }
            else
            {
                /* Empty line: nothing to do. */
            }
        }
        else if (uart_discard_line)
        {
            /* Rest of a rejected line. */
        }
        else if (((c >= 'A') && (c <= 'Z')) || ((c >= '0') && (c <= '9')) || (c == ' '))
        {
            if (uart_control_command_length < (sizeof(uart_control_command) - 1u))
            {
                uart_control_command[uart_control_command_length] = c;
                uart_control_command_length++;
            }
            else
            {
                printf("UART CONTROL ERROR: command too long\r\n");
                uart_control_command_length = 0u;
                uart_discard_line = true;
            }
        }
        else
        {
            printf("UART CONTROL ERROR: invalid command byte 0x%02x\r\n", value);
            uart_control_command_length = 0u;
            uart_discard_line = true;
        }
    }
}

static bool uart_write_all(const uint8_t *data, size_t length)
{
    size_t offset = 0u;
    while (offset < length)
    {
        const uint32_t available = cyhal_uart_writable(&cy_retarget_io_uart_obj);
        if (available == 0u)
        {
            continue;
        }

        size_t chunk_length = length - offset;
        if (chunk_length > available)
        {
            chunk_length = available;
        }
        cy_rslt_t result =
            cyhal_uart_write(&cy_retarget_io_uart_obj, (void *)&data[offset], &chunk_length);
        if ((CY_RSLT_SUCCESS != result) || (chunk_length == 0u))
        {
            printf("Framebuffer UART transmit failed: 0x%08lx\r\n", (unsigned long)result);
            return false;
        }
        offset += chunk_length;
    }

    while (cyhal_uart_is_tx_active(&cy_retarget_io_uart_obj))
    {
    }
    return true;
}

void MD_RequestFramebufferDump(bool with_readback)
{
    uart_framebuffer_requested = true;
    uart_readback_requested = with_readback;
}

/**
 * @brief Send the panel rows that show the Doom frame, read back from the display.
 *
 * Format: "READBACK <width> <rows> <bytes>", the raw bytes (3 per pixel, row by
 * row), then "READBACK_END".
 */
static void send_panel_readback(void)
{
    static uint8_t row_rgb[DOOM_READBACK_WIDTH * 3u];
    printf("READBACK %lu %lu %lu\r\n", (unsigned long)DOOM_READBACK_WIDTH,
           (unsigned long)DOOM_READBACK_ROWS,
           (unsigned long)(DOOM_READBACK_WIDTH * DOOM_READBACK_ROWS * 3u));
    (void)fflush(stdout);
    for (uint16_t row = 0u; row < DOOM_READBACK_ROWS; ++row)
    {
        target_display_read_row((uint16_t)(DOOM_READBACK_FIRST_ROW + row), row_rgb,
                                sizeof(row_rgb));
        if (!uart_write_all(row_rgb, sizeof(row_rgb)))
        {
            return;
        }
    }
    printf("\r\nREADBACK_END\r\n");
    (void)fflush(stdout);
}

void MD_TryDumpFramebuffer(const uint8_t *pixels, const uint8_t *palette, uint32_t width,
                           uint32_t height, const uint8_t *tail, uint32_t tail_height)
{
    if ((pixels == NULL) || (palette == NULL) || (tail == NULL) || !uart_framebuffer_requested)
    {
        return;
    }
    uart_framebuffer_requested = false;
    const bool readback = uart_readback_requested;
    uart_readback_requested = false;

    const size_t pixel_count = (size_t)width * height;
    const size_t tail_count = (size_t)width * tail_height;
    printf("FRAMEBUFFER %lu %lu %lu 768\r\n", (unsigned long)width,
           (unsigned long)height + (unsigned long)tail_height,
           (unsigned long)pixel_count + (unsigned long)tail_count);
    fflush(stdout);
    if (!uart_write_all(pixels, pixel_count) || !uart_write_all(tail, tail_count) ||
        !uart_write_all(palette, 256u * 3u))
    {
        return;
    }
    printf("\r\nFRAMEBUFFER_END\r\n");
    fflush(stdout);
    if (readback)
    {
        send_panel_readback();
    }
}

void target_uart_poll(target_uart_pulses_t *pulses)
{
    poll_uart_controls();

    pulses->button0 = uart_button0_pulse;
    pulses->button1 = uart_button1_pulse;
    pulses->enter = uart_enter_pulse;
    pulses->escape = uart_escape_pulse;
    pulses->timedemo = uart_timedemo_pulse;
    pulses->timedemo_dump_tic = uart_timedemo_dump_tic;
    uart_timedemo_pulse = false;
    uart_button0_pulse = false;
    uart_button1_pulse = false;
    uart_enter_pulse = false;
    uart_escape_pulse = false;
}
