/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef MICRO_DOOM_CONFIG_H
#define MICRO_DOOM_CONFIG_H

#define PACKAGE_NAME "micro-doom"
#define PACKAGE_TARNAME "micro-doom"
#define PACKAGE_VERSION "1.0"
#define PACKAGE_STRING "micro-doom 1.0"
#define PROGRAM_PREFIX "doom-"

#include <assert.h>

#define HAVE_DECL_STRCASECMP 1
#define HAVE_DECL_STRNCASECMP 1
#define HAVE_MMAP 0
#define HAVE_DIRENT_H 0
#define HAVE_LIBSAMPLERATE 0

typedef unsigned int uint;
#define __fast_mul(left, right) ((left) * (right))
#define __mul_instruction(left, right) ((left) * (right))
#define panic_unsupported() I_Error("unsupported operation")
#define panic(...) I_Error(__VA_ARGS__)
#define hard_assert(condition) assert(condition)

#endif
