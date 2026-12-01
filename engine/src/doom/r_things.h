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
//	Rendering of moving objects, sprites.
//

/**
 * @file
 * @brief Rendering of moving objects, sprites.
 */

#ifndef __R_THINGS__
#define __R_THINGS__

#if !NO_VISSPRITES
#define MAXVISSPRITES 128

extern vissprite_t vissprites[MAXVISSPRITES];
extern vissprite_t *vissprite_p;
extern vissprite_t vsprsortedhead;
#endif

// Constant arrays used for psprite clipping
//  and initializing clipping.
// todo graham remove these

// vars for R_DrawMaskedColumn
extern floor_ceiling_clip_t minfloorceilingcliparray[SCREENWIDTH];
extern floor_ceiling_clip_t maxfloorceilingcliparray[SCREENWIDTH];
extern floor_ceiling_clip_t *mfloorclip;
extern floor_ceiling_clip_t *mceilingclip;

extern fixed_t spryscale;
extern fixed_t sprtopscreen;

extern fixed_t pspritescale;
extern fixed_t pspriteiscale;

/**
 * @brief Draw a masked column.
 *
 * @param column Column.
 */
void R_DrawMaskedColumn(maskedcolumn_t column);

/**
 * @brief Sort the visible sprites back to front.
 */
void R_SortVisSprites(void);

/**
 * @brief Add the sprites of a sector to the visible list.
 *
 * @param sec Sector.
 */
void R_AddSprites(sector_t *sec);

/**
 * @brief Add the weapon sprites of the player.
 */
void R_AddPSprites(void);

/**
 * @brief Draw all visible sprites.
 */
void R_DrawSprites(void);

/**
 * @brief Draw a sprite before the walls in front of it.
 *
 * @param spr Sprite.
 */
void R_DrawSpriteEarly(vissprite_t *spr);

/**
 * @brief Initialize the sprite tables.
 */
void R_InitSprites();

/**
 * @brief Clear the visible sprites for a new frame.
 */
void R_ClearSprites(void);

/**
 * @brief Draw the sprites and masked walls.
 */
void R_DrawMasked(void);

/**
 * @brief Draw a sprite.
 *
 * @param vis Sprite.
 * @param x1 First column.
 * @param x2 Last column.
 */
void R_DrawVisSprite(vissprite_t *vis, int x1, int x2);

/**
 * @brief Clip a sprite against the walls in front of it.
 *
 * @param vis Sprite.
 * @param xl First column.
 * @param xh Last column.
 */
void R_ClipVisSprite(vissprite_t *vis, int xl, int xh);

#endif
