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
//	Mission start screen wipe/melt, special effects.
//

/**
 * @file
 * @brief Mission start screen wipe/melt, special effects.
 */

#ifndef __F_WIPE_H__
#define __F_WIPE_H__

//
//                       SCREEN WIPE PACKAGE
//

enum
{
    // simple gradual pixel change for 8-bit only
    wipe_ColorXForm,

    // weird screen melt
    wipe_Melt,

    wipe_NUMWIPES
};

/**
 * @brief Save the screen at the start of a wipe.
 *
 * @param x Left edge.
 * @param y Top edge.
 * @param width Width.
 * @param height Height.
 * @return 0.
 */
int wipe_StartScreen(int x, int y, int width, int height);

/**
 * @brief Save the screen at the end of a wipe.
 *
 * @param x Left edge.
 * @param y Top edge.
 * @param width Width.
 * @param height Height.
 * @return 0.
 */
int wipe_EndScreen(int x, int y, int width, int height);

/**
 * @brief Advance a screen wipe.
 *
 * @param wipeno Wipe type.
 * @param x Left edge.
 * @param y Top edge.
 * @param width Width.
 * @param height Height.
 * @param ticks Tics to advance.
 * @return Non-zero when the wipe is done.
 */
int wipe_ScreenWipe(int wipeno, int x, int y, int width, int height, int ticks);

typedef enum
{
    WIPESTATE_NONE,
    WIPESTATE_SKIP1,
    WIPESTATE_REDRAW1,
    WIPESTATE_SKIP2,
    WIPESTATE_REDRAW2,
    WIPESTATE_SKIP3,
} wipestate_t;
extern wipestate_t wipestate;
extern volatile uint8_t wipe_min;
#endif
