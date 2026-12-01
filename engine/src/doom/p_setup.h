//
// Copyright(C) 1993-1996 Id Software, Inc.
// Copyright(C) 2005-2014 Simon Howard
// Copyright(C) 2021-2022 Graham Sanderson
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
//   Setup a game, startup stuff.
//

/**
 * @file
 * @brief Setup a game, startup stuff.
 */

#ifndef __P_SETUP__
#define __P_SETUP__

#include "w_wad.h"

extern should_be_const lumpinfo_t *maplumpinfo;

/**
 * @brief Load a map and set up the level.
 *
 * NOT called by W_Ticker. Fixme.
 *
 * @param episode Episode number.
 * @param map Map number.
 * @param playermask Unused.
 * @param skill Skill level.
 */
void P_SetupLevel(int episode, int map, int playermask, skill_t skill);

/**
 * @brief Initialize the play simulation (switches, animations, sprites).
 *
 * Called by startup code.
 */
void P_Init(void);

#endif
