/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Run a Unity test in a forked child so that engine globals start fresh.
 */

#ifndef HOST_ISOLATE_H
#define HOST_ISOLATE_H

#include <stddef.h>

#include "unity.h"

/**
 * @brief Run one Unity test function in a child process and count it in the parent.
 *
 * @param fn   Test function.
 * @param name Its name, as Unity prints it.
 * @param line Source line of the RUN_TEST_ISOLATED() call.
 */
void host_run_isolated(void (*fn)(void), const char *name, int line);

/**
 * @brief Run @p fn in a forked child and return what the child wrote to stdout.
 *
 * @param      fn       Function to run in the child.
 * @param[out] buffer   Receives the child's stdout, NUL-terminated (truncated to fit).
 * @param      capacity Size of @p buffer.
 * @return Number of bytes stored, not counting the NUL.
 */
size_t host_in_child(void (*fn)(void), char *buffer, size_t capacity);

/** @brief Like RUN_TEST(), but in a fresh process. */
#define RUN_TEST_ISOLATED(fn) host_run_isolated((fn), #fn, __LINE__)

#endif
