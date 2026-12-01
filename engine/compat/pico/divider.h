/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef MICRO_DOOM_PICO_DIVIDER_H
#define MICRO_DOOM_PICO_DIVIDER_H

#include <stdint.h>

static inline uint32_t hw_divider_u32_quotient_inlined(uint32_t dividend,
                                                        uint32_t divisor)
{
    return dividend / divisor;
}

static inline int32_t hw_divider_s32_quotient_inlined(int32_t dividend,
                                                      int32_t divisor)
{
    return dividend / divisor;
}

#endif
