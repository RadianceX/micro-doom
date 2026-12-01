/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Declarations shared between the source files of this board port.
 */

#ifndef TARGET_INTERNAL_H
#define TARGET_INTERNAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "cy_result.h"

/** @brief First panel row of the debug readback (display.c checks it). */
#define DOOM_READBACK_FIRST_ROW (0u)
/** @brief Panel rows covered by the debug readback: the whole panel. */
#define DOOM_READBACK_ROWS (240u)
/** @brief Panel pixels per row. */
#define DOOM_READBACK_WIDTH (320u)

/** @brief One-tick input pulses injected over the debug UART since the last poll. */
typedef struct
{
    bool button0;               /**< @c BTN0 received. */
    bool button1;               /**< @c BTN1 received. */
    bool enter;                 /**< @c ENTER received. */
    bool escape;                /**< @c ESCAPE received. */
    bool timedemo;              /**< @c TIMEDEMO received. */
    uint32_t timedemo_dump_tic; /**< Tic argument of @c TIMEDEMO, 0 if none. */
} target_uart_pulses_t;

/* display.c */
/** @brief Initialize the TFT bus and panel; prints the TFT GPIO self-test line. */
void target_display_init(void);
/** @brief Draw a test frame, read pixels back and print the TFT self-test lines. */
void target_display_self_test(void);
/**
 * @brief Read one full panel row (columns 0..319) back from the display memory.
 *
 * @param      panel_row Panel row, 0..239.
 * @param[out] rgb       Receives 3 bytes (R, G, B as returned by the ST7789V) per pixel.
 * @param      length    Bytes to read, at most 320 * 3.
 */
void target_display_read_row(uint16_t panel_row, uint8_t *rgb, size_t length);

/* input.c */
/** @brief Start CapSense scanning of the buttons and slider; prints the CapSense self-test line. */
void target_input_init(void);

/* storage.c */
/** @brief Initialize the QSPI block and the external flash; prints the QSPI self-test lines. */
void target_storage_init(void);
/** @brief Check the linked game image (address, @c IWHX header); prints the result lines. */
void target_storage_probe(void);
/**
 * @brief Read from the external flash in command mode (before XIP is enabled).
 *
 * @param      offset Byte offset in the flash.
 * @param[out] data   Destination buffer; may be NULL only if @p length is 0.
 * @param      length Number of bytes to read.
 * @return CY_RSLT_SUCCESS, an invalid-argument result if the range is outside
 *         the flash, or the HAL error.
 */
cy_rslt_t target_flash_read(uint32_t offset, void *data, size_t length);

/* doom_whx.S */
/** @brief First byte of the linked game image (defined in doom_whx.S). */
extern const uint8_t doom_whx_start;
/** @brief Size of the linked game image in bytes (defined in doom_whx.S). */
extern const uint32_t doom_whx_size;

/* debug_uart.c */
/**
 * @brief Process pending UART commands and return the input pulses they produced.
 *
 * @param[out] pulses Pulses received since the previous call; cleared afterwards.
 */
void target_uart_poll(target_uart_pulses_t *pulses);

#endif
