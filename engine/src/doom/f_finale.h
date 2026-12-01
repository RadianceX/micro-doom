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
//
//

/**
 * @file
 * @brief Game completion: the finale screens.
 */

#ifndef __F_FINALE__
#define __F_FINALE__

#include "doomtype.h"
#include "d_event.h"
//
// FINALE
//

/**
 * @brief Handle an input event during the finale.
 *
 * Called by main loop.
 *
 * @param ev Input event.
 * @return true if the event was used.
 */
boolean F_Responder(event_t *ev);

/**
 * @brief Update the finale by one tic.
 *
 * Called by main loop.
 */
void F_Ticker(void);

/**
 * @brief Draw the finale.
 *
 * Called by main loop.
 */
void F_Drawer(void);

/**
 * @brief Start the finale after the last map of an episode.
 */
void F_StartFinale(void);

/**
 * @brief Draw the text of the finale.
 *
 * F_TextWrite only draws the last two characters typed, as the screen is not cleared between
 * frames. Setting the window [from, to) in characters counted back from the last one typed lets the
 * renderer repaint the whole text; F_TextCount is the number of characters typed so far.
 */
void F_TextWrite(void);

/**
 * @brief Select the part of the text that is drawn.
 *
 * @param from First character.
 * @param to End of the range.
 */
void F_TextSetWindow(int from, int to);

/**
 * @brief Number of characters of the text that are shown so far.
 *
 * @return Character count.
 */
int F_TextCount(void);

/**
 * @brief Name of the background picture of the finale.
 *
 * @return Lump name.
 */
const char *F_ArtScreenLumpName(void);

typedef enum
{
    F_STAGE_TEXT,
    F_STAGE_ARTSCREEN,
    F_STAGE_CAST,
} finalestage_t;

// Stage of animation:
extern finalestage_t finalestage;
extern const char *finaleflat;

/**
 * @brief Scroll position of the bunny picture.
 *
 * @return Scroll offset in pixels.
 */
int F_BunnyScrollPos(void);

/**
 * @brief Draw the scrolling bunny pictures.
 */
void F_BunnyDrawPatches(void);

/**
 * @brief Sprite of the monster that is shown in the cast call.
 *
 * return the sprite to to draw or -1-x to draw x flipped
 *
 * @return Sprite frame number.
 */
int F_CastSprite(void);

/**
 * @brief Draw the cast call.
 */
void F_CastDrawer(void);
#endif
