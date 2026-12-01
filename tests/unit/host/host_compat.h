/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Force-included into every host build to supply what newlib's headers give the firmware.
 */

#ifndef HOST_COMPAT_H
#define HOST_COMPAT_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/** @brief newlib's <sys/cdefs.h> defines these; glibc does not. */
#define __aligned(x) __attribute__((__aligned__(x)))
/** @brief See __aligned. */
#define __packed __attribute__((__packed__))

/** @brief See __aligned. */
#define __noinline __attribute__((__noinline__))

#endif
