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
//  Intermission.
//

/**
 * @file
 * @brief Intermission.
 */

#ifndef __WI_STUFF__
#define __WI_STUFF__

// #include "v_video.h"

#include "doomdef.h"

// States for the intermission

typedef enum
{
    NoState = -1,
    StatCount,
    ShowNextLoc,
} stateenum_t;

/**
 * @brief Update the intermission screen by one tic.
 *
 * Called by main loop, animate the intermission.
 */
void WI_Ticker(void);

/**
 * @brief Draw the intermission screen.
 *
 * Called by main loop,
 * draws the intermission directly into the screen buffer.
 */
void WI_Drawer(void);

/**
 * @brief Start the intermission screen.
 *
 * Setup for an intermission screen.
 *
 * @param wbstartstruct Statistics of the finished level.
 */
void WI_Start(wbstartstruct_t *wbstartstruct);

/**
 * @brief End the intermission screen.
 *
 * Shut down the intermission screen
 */
void WI_End(void);

extern lumpindex_t wi_background_patch_num;
#endif
