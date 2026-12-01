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
//    System-specific keyboard/mouse input.
//

/**
 * @file
 * @brief System-specific keyboard/mouse input.
 */

#ifndef __I_INPUT__
#define __I_INPUT__

#include "doomtype.h"

#define MAX_MOUSE_BUTTONS 8

extern float mouse_acceleration;
extern int mouse_threshold;

/**
 * @brief Register the input settings as configuration variables.
 */
void I_BindInputVariables(void);

/**
 * @brief Read the mouse state and post a mouse event.
 */
void I_ReadMouse(void);

/**
 * @brief Start text input in a screen area.
 *
 * I_StartTextInput begins text input, activating the on-screen keyboard
 * (if one is used). The caller indicates that any entered text will be
 * displayed in the rectangle given by the provided set of coordinates.
 *
 * @param x1 Left edge.
 * @param y1 Top edge.
 * @param x2 Right edge.
 * @param y2 Bottom edge.
 */
void I_StartTextInput(int x1, int y1, int x2, int y2);

/**
 * @brief Stop text input.
 *
 * I_StopTextInput finishes text input, deactivating the on-screen keyboard
 * (if one is used).
 */
void I_StopTextInput(void);

/**
 * @brief Read the input devices and post the events.
 */
void I_GetEvent(void);

/**
 * @brief Read the input devices, waiting up to a time.
 */
void I_GetEventTimeout(int);

/**
 * @brief Character that a key press types.
 *
 * @param scancode Key code.
 * @param shiftdown Whether shift is held.
 * @return Character, or 0 if the key types none.
 */
int GetTypedChar(int scancode, boolean shiftdown);

#endif
