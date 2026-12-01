//
// Copyright(C) 1993-1996 Id Software, Inc.
// Copyright(C) 2005-2014 Simon Howard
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
//
//

/**
 * @file
 * @brief Random number generators.
 */

#ifndef __M_RANDOM__
#define __M_RANDOM__

#include "doomtype.h"

/**
 * @brief Next number of the menu random sequence.
 *
 * Returns a number from 0 to 255,
 * from a lookup table.
 *
 * @return Number in 0..255.
 */
int M_Random(void);

/**
 * @brief Next number of the play random sequence.
 *
 * As M_Random, but used only by the play simulation.
 *
 * @return Number in 0..255.
 */
int P_Random(void);

/**
 * @brief Restart both random sequences.
 *
 * Fix randoms for demos.
 */
void M_ClearRandom(void);

/**
 * @brief Difference of two play random numbers.
 *
 * Defined version of P_Random() - P_Random()
 *
 * @return Number in -255..255.
 */
int P_SubRandom(void);

#endif
