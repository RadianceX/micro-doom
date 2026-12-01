/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Fake board for the host tests: implements doom_platform.h on the PC.
 *
 * The engine keeps its state in globals and never returns from D_DoomMain(), so
 * host_run_engine() may be called once per process; run each engine test through
 * RUN_TEST_ISOLATED() (host_isolate.h), which forks a fresh process per test.
 */

#ifndef HOST_BOARD_H
#define HOST_BOARD_H

#include <stdbool.h>
#include <stdint.h>

#include "doom_platform.h"

/**
 * @brief Called from MD_PollInput() once per poll.
 *
 * @param     poll  Number of polls so far, starting at 0.
 * @param[out] input Input state to hand to the engine; zeroed before the call.
 * @return true to continue, false to stop the engine.
 */
typedef bool (*host_tic_fn)(uint32_t poll, doom_input_t *input);

/** @brief Why host_run_engine() returned. */
typedef enum
{
    HOST_STOP_CALLBACK,    /**< The callback returned false. */
    HOST_STOP_ENGINE_EXIT, /**< The engine called I_Error() or I_Quit() (it waits in MD_DelayMs()).
                            */
} host_stop_t;

/**
 * @brief Boot the engine on the fake board and run it until it is stopped.
 *
 * Maps the game image, calls MD_Init() and D_DoomMain(). The engine's stdout is captured
 * for the duration of the call (see host_output()).
 *
 * @param fn Per-poll callback, may be NULL (the engine then runs until it exits).
 * @return Why the engine stopped.
 */
host_stop_t host_run_engine(host_tic_fn fn);

/**
 * @brief Freeze the virtual clock at @p microseconds; it then moves only through
 *        host_advance_clock_us() and MD_DelayMs().
 *
 * By default the clock advances by one millisecond per MD_GetTimeMs() call, so that the engine's
 * waiting loops end; tests of time functions need a clock that stands still.
 *
 * @param microseconds Time to show.
 */
void host_freeze_clock_us(uint32_t microseconds);

/** @brief Move a frozen clock forward. */
void host_advance_clock_us(uint32_t microseconds);

/**
 * @brief Make MD_PollInput() return @p input from now on, until another call (NULL: all zero).
 *
 * Used for code under test that is not run through host_run_engine() (no callback then).
 *
 * @param[in] input Input state to hand out; copied.
 */
void host_set_input(const doom_input_t *input);

/**
 * @brief Call @p fn and report whether it ended in I_Error() or I_Quit().
 *
 * For code under test that is not run through host_run_engine(): the engine's error exit
 * waits in MD_DelayMs() forever, so here it jumps back instead. stdout is captured, see
 * host_output() and host_last_error().
 *
 * @param fn  Function to call.
 * @param arg Passed to @p fn.
 * @return true if the error exit was reached.
 */
bool host_catch_i_error(void (*fn)(void *), void *arg);

/** @brief Make the image look absent: the address is mapped but holds zeros. Call before
 * host_run_engine(). */
void host_board_set_image_missing(bool missing);

/** @brief Panel as RGB, 320 x 240 x 3 bytes, written by MD_PresentIndexed() and MD_ClearRows(). */
const uint8_t *host_panel_rgb(void);

/** @brief Number of MD_PresentIndexed() calls so far. */
uint32_t host_present_calls(void);

/** @brief Number of MD_PollInput() calls so far. */
uint32_t host_poll_count(void);

/** @brief Everything the engine printed during the last host_run_engine(), NUL-terminated. */
const char *host_output(void);

/** @brief The text after "DOOM ERROR: " from the last run, or "" if there was none. */
const char *host_last_error(void);

/** @brief View rows and status bar rows of the last MD_TryDumpFramebuffer() call. */
void host_last_dump_rows(uint32_t *view_rows, uint32_t *tail_rows);

/** @brief Arguments of the last MD_RequestFramebufferDump(), for tests of the platform glue. */
bool host_dump_requested(void);

#endif
