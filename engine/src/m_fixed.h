//
// Copyright(C) 1993-1996 Id Software, Inc.
// Copyright(C) 2005-2014 Simon Howard
// Copyright(C) 2021-2022 Graham Sanderson
// Copyright(C) 2026 RadianceX (modified for micro-doom)
//
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// DESCRIPTION:
//	Fixed point arithemtics, implementation.
//

/**
 * @file
 * @brief Fixed point arithmetic.
 */

#ifndef __M_FIXED__
#define __M_FIXED__

//
// Fixed point, 32bit as 16.16.
//
#ifndef FRACBITS
#define FRACBITS 16
#endif
#define FRACUNIT (1 << FRACBITS)

typedef int fixed_t;

#if PICO_BUILD
#include <stdint.h>
static inline fixed_t FixedMulInline(fixed_t a, fixed_t b)
{
    return (((uint64_t)a) * b) >> FRACBITS;
}
#endif
/**
 * @brief Multiply two fixed point numbers.
 *
 * @param a First factor.
 * @param b Second factor.
 * @return Product in fixed point.
 */
fixed_t FixedMul(fixed_t a, fixed_t b);

/**
 * @brief Divide two fixed point numbers; saturates on overflow.
 *
 * @param a Dividend.
 * @param b Divisor.
 * @return Quotient in fixed point.
 */
fixed_t FixedDiv(fixed_t a, fixed_t b);

#endif
