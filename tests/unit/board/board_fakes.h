/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Helpers for the board-port tests: the fff fakes of stub_hal.h and a way to leave code
 *        that would otherwise stop or loop forever (CY_ASSERT, endless delay loops).
 */

#ifndef BOARD_FAKES_H
#define BOARD_FAKES_H

#include "stub_hal.h"

/**
 * @brief Call @p fn and report whether it was left through a failed CY_ASSERT() or through
 *        the delay limit set by fakes_leave_after_delays().
 *
 * The port stops in `for (;;)` after an assertion; here the assertion jumps back instead.
 *
 * @param fn  Function to call.
 * @param arg Passed to @p fn.
 * @return true if @p fn was left early.
 */
bool fakes_catch(void (*fn)(void *), void *arg);

/**
 * @brief Make cyhal_system_delay_ms() leave fakes_catch() once it has been called @p count times.
 *
 * @param count Calls allowed before leaving (0: never).
 */
void fakes_leave_after_delays(unsigned count);

/** @brief Whether the last fakes_catch() was left by a failed CY_ASSERT(). */
bool fakes_assertion_failed(void);

/** @brief Start capturing everything written to stdout (printf of the port). */
void fakes_capture_begin(void);

/**
 * @brief Stop capturing and return what was written.
 *
 * @return NUL-terminated text, valid until the next fakes_capture_begin().
 */
const char *fakes_capture_end(void);

#endif
