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
//	System specific interface stuff.
//

/**
 * @file
 * @brief Doom main program interface.
 */

#ifndef __D_MAIN__
#define __D_MAIN__

#include "doomdef.h"

// Read events from all input devices

/**
 * @brief Send the queued events to the responders.
 */
void D_ProcessEvents(void);

//
// BASE LEVEL
//
/**
 * @brief Update the title page by one tic.
 */
void D_PageTicker(void);

/**
 * @brief Draw the title or credit page.
 */
void D_PageDrawer(void);

/**
 * @brief Request that the next demo or page starts at the next tic.
 */
void D_AdvanceDemo(void);

/**
 * @brief Start the next demo or page of the attract loop.
 */
void D_DoAdvanceDemo(void);

/**
 * @brief Restart the attract loop with the title page.
 */
void D_StartTitle(void);

//
// GLOBAL VARIABLES
//

extern gameaction_t gameaction;
extern const char *pagename;
extern boolean advancedemo;

#endif
