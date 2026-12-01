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
// DESCRIPTION:  Head up display
//

/**
 * @file
 * @brief Heads-up display: messages, titles and chat.
 */

#ifndef __HU_STUFF_H__
#define __HU_STUFF_H__

#include "d_event.h"

//
// Globally visible constants.
//
#define HU_FONTSTART '!' // the first font characters
#define HU_FONTEND   '_' // the last font characters

// Calculate # of glyphs in font.
#define HU_FONTSIZE (HU_FONTEND - HU_FONTSTART + 1)

#define HU_BROADCAST 5

#define HU_MSGX      0
#define HU_MSGY      0
#define HU_MSGWIDTH  64 // in characters
#define HU_MSGHEIGHT 1  // in lines

#define HU_MSGTIMEOUT (4 * TICRATE)

//
// HEADS UP TEXT
//

/**
 * @brief Load the fonts and initialize the heads-up display.
 */
void HU_Init(void);

/**
 * @brief Set up the heads-up display for a new level.
 */
void HU_Start(void);

/**
 * @brief Handle an input event of the heads-up display (chat keys).
 *
 * @param ev Input event.
 * @return true if the event was used.
 */
boolean HU_Responder(event_t *ev);

/**
 * @brief Update the messages by one tic.
 */
void HU_Ticker(void);

/**
 * @brief Draw the messages and the title of the level.
 */
void HU_Drawer(void);

/**
 * @brief Next character of the chat queue.
 *
 * @return The character, or 0 if the queue is empty.
 */
char HU_dequeueChatChar(void);

/**
 * @brief Restore the background behind the heads-up display.
 */
void HU_Erase(void);

extern const constcharstar chat_macros[10];

#endif
