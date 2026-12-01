//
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
//     Pseudo-random number generator for secure demos.
//

/**
 * @file
 * @brief Pseudo-random number generator for secure demos.
 */

#ifndef __AES_PRNG_H__
#define __AES_PRNG_H__

#include "doomtype.h"

// Nonce value used as random seed for secure demos.

typedef byte prng_seed_t[16];

/**
 * @brief Start the secure pseudo-random generator.
 *
 * @param seed Seed (key) of the generator.
 */
void PRNG_Start(prng_seed_t seed);

/**
 * @brief Stop the pseudo-random generator.
 */
void PRNG_Stop(void);

/**
 * @brief Next value of the pseudo-random generator.
 *
 * @return Next 32-bit value.
 */
unsigned int PRNG_Random(void);

#endif /* #ifndef __AES_PRNG_H__ */
