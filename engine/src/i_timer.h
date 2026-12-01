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
//      System-specific timer interface
//

/**
 * @file
 * @brief System-specific timer interface.
 */

#ifndef __I_TIMER__
#define __I_TIMER__

#define TICRATE 35

/**
 * @brief Current time in tics.
 *
 * Called by D_DoomLoop,
 * returns current time in tics.
 *
 * @return Tics since start.
 */
int I_GetTime(void);

/**
 * @brief Current time in milliseconds.
 *
 * returns current time in ms
 *
 * @return Milliseconds since start.
 */
int I_GetTimeMS(void);

/**
 * @brief Wait.
 *
 * Pause for a specified number of ms
 *
 * @param ms Time in milliseconds.
 */
void I_Sleep(int ms);

/**
 * @brief Initialize the timer.
 *
 * Initialize timer
 */
void I_InitTimer(void);

/**
 * @brief Wait for vertical blanks.
 *
 * Wait for vertical retrace or pause a bit.
 *
 * @param count Number of blanks.
 */
void I_WaitVBL(int count);

#endif
