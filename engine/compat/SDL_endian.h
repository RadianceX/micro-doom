/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef MICRO_DOOM_SDL_ENDIAN_H
#define MICRO_DOOM_SDL_ENDIAN_H

#include <stdint.h>

#define SDL_LIL_ENDIAN 1234
#define SDL_BIG_ENDIAN 4321
#define SDL_BYTEORDER SDL_LIL_ENDIAN
#define SDL_SwapLE16(value) ((uint16_t)(value))
#define SDL_SwapLE32(value) ((uint32_t)(value))
#define SDL_SwapBE16(value) __builtin_bswap16((uint16_t)(value))
#define SDL_SwapBE32(value) __builtin_bswap32((uint32_t)(value))

#endif
