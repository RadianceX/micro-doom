/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Platform contract: everything a board port must provide to run the engine.
 *
 * The code in engine/platform/ implements the engine's I_* interfaces on top of
 * this header and must not include any vendor (Infineon) headers. A board port
 * lives in doom-<board>/source/ and implements the functions
 * below. It must also supply a "target_config.h" that defines:
 *
 * - @c DOOM_WAD_XIP_ADDRESS: address at which the game image (WHX) is
 *   memory-mapped once MD_EnableImageMemoryMap() succeeds. The port is
 *   responsible for putting the image there (the CY8CKIT-062-WIFI-BT port links
 *   it into the firmware's external-flash region).
 *
 * See docs/ARCHITECTURE.md.
 */

#ifndef DOOM_PLATFORM_H
#define DOOM_PLATFORM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "target_config.h"

/** @brief Width in pixels of the display, and of the rows handed to MD_PresentIndexed(). */
#define DOOM_PLATFORM_FRAME_WIDTH (320u)
/** @brief Height in rows of the display, which MD_PresentIndexed() addresses row by row. */
#define DOOM_PLATFORM_FRAME_HEIGHT (240u)

/** @brief Input state sampled once per game tick by MD_PollInput(). */
typedef struct
{
    bool button0;       /**< Button 0 is pressed (or injected over the debug channel). */
    bool button1;       /**< Button 1 is pressed (or injected over the debug channel). */
    bool uart_enter;    /**< One-tick Enter key injected over the debug channel. */
    bool uart_escape;   /**< One-tick Escape key injected over the debug channel. */
    bool slider_active; /**< The slider is touched; @c slider is valid only then. */
    uint16_t slider;    /**< Slider position, 0 (left) to 300 (right). */
    bool uart_timedemo; /**< One-tick request to start the timedemo benchmark. */
    uint32_t uart_timedemo_dump_tic; /**< Demo tic whose frame to dump, 0 for none. */
} doom_input_t;

/**
 * @brief Bring up display, input and storage.
 *
 * Prints the boot self-test lines (@c TEST PASS: / @c TEST FAIL:) on the debug
 * channel.
 */
void MD_Init(void);

/**
 * @brief Make the game image readable at @c DOOM_WAD_XIP_ADDRESS.
 *
 * @return true if the image is memory-mapped (also when it already was), false
 *         if the external flash is not available.
 */
bool MD_EnableImageMemoryMap(void);

/**
 * @brief Sample the current state of all input devices.
 *
 * @param[out] input Filled with the current state.
 */
void MD_PollInput(doom_input_t *input);

/**
 * @brief Show rows of 8-bit indexed pixels on the display.
 *
 * Only the rows sent are changed, so the engine can lay a frame out anywhere on
 * the display (see MD_ClearRows() for the rows it leaves). Does nothing if a
 * pointer is NULL or the rows lie outside the display.
 *
 * @param[in] pixels    8-bit indexed pixels, DOOM_PLATFORM_FRAME_WIDTH
 *                      columns by @p row_count rows.
 * @param[in] palette   256 RGB triplets (768 bytes).
 * @param     first_row Display row (0 is the top) that the first row of @p pixels is shown at.
 * @param     row_count Number of rows in @p pixels, at least 1;
 *                      @p first_row + @p row_count must not exceed
 *                      DOOM_PLATFORM_FRAME_HEIGHT.
 */
void MD_PresentIndexed(const uint8_t *pixels, const uint8_t *palette, uint32_t first_row,
                       uint32_t row_count);

/**
 * @brief Paint display rows black.
 *
 * Does nothing if the rows lie outside the display.
 *
 * @param first_row First display row to paint.
 * @param row_count Number of rows, at least 1.
 */
void MD_ClearRows(uint32_t first_row, uint32_t row_count);

/**
 * @brief Ask for the next frame to be sent over the debug channel.
 *
 * The next MD_TryDumpFramebuffer() call sends it, as if the host had
 * requested it.
 *
 * @param with_readback Also send the panel's memory as read back from the
 *                      display, so the host can check what is on the screen.
 */
void MD_RequestFramebufferDump(bool with_readback);

/**
 * @brief Send the frame over the debug channel if the host requested it.
 *
 * Optional: a port without a debug channel can make this a no-op.
 *
 * The frame is in two pieces, as for MD_PresentIndexed(), and is sent
 * as one picture of @p height + @p tail_height rows.
 *
 * @param[in] pixels      8-bit indexed pixels, @p width by @p height.
 * @param[in] palette     256 RGB triplets (768 bytes).
 * @param     width       Frame width in pixels.
 * @param     height      Rows in @p pixels.
 * @param[in] tail        Pixels of the rows below those in @p pixels,
 *                        @p width by @p tail_height.
 * @param     tail_height Rows in @p tail.
 */
void MD_TryDumpFramebuffer(const uint8_t *pixels, const uint8_t *palette, uint32_t width,
                           uint32_t height, const uint8_t *tail, uint32_t tail_height);

/**
 * @brief Monotonic time.
 *
 * @return Milliseconds since an arbitrary start point; wraps around at 2^32.
 */
uint32_t MD_GetTimeMs(void);

/**
 * @brief Monotonic time with microsecond resolution, for benchmark timings.
 *
 * @return Microseconds since the same start point as MD_GetTimeMs();
 *         wraps around at 2^32.
 */
uint32_t MD_GetTimeUs(void);

/**
 * @brief Block for at least @p ms milliseconds.
 *
 * @param ms Delay in milliseconds.
 */
void MD_DelayMs(uint32_t ms);

#endif
