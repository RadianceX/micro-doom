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
//	Refresh, visplane stuff (floor, ceilings).
//

/**
 * @file
 * @brief Refresh, visplane stuff (floor, ceilings).
 */

#ifndef __R_PLANE__
#define __R_PLANE__

#include "r_data.h"

// Visplane related.

#if !NO_DRAWSEGS
extern short *lastopening;
#endif

typedef void (*planefunction_t)(int top, int bottom);

extern planefunction_t floorfunc;
extern planefunction_t ceilingfunc_t;

extern floor_ceiling_clip_t floorclip[SCREENWIDTH];
extern floor_ceiling_clip_t ceilingclip[SCREENWIDTH];

extern fixed_t yslope[LEVEL_VIEWHEIGHT];
#if !FIXED_SCREENWIDTH
extern fixed_t _distscale[SCREENWIDTH];
#define distscale(x) _distscale[x]
#else
extern const uint16_t _distscale[SCREENWIDTH];
#define distscale(x) (_distscale[x] | (fixed_t)0x10000)
#endif
extern fixed_t basexscale;
extern fixed_t baseyscale;

/**
 * @brief Initialize the visplane code.
 */
void R_InitPlanes(void);

/**
 * @brief Reset the visplanes for a new frame.
 */
void R_ClearPlanes(void);

/**
 * @brief Draw one row of a floor or ceiling.
 *
 * @param y Screen row.
 * @param x1 First column.
 * @param x2 Last column.
 */
void R_MapPlane(int y, int x1, int x2);

/**
 * @brief Close the spans of a column and start new ones.
 *
 * @param x Column.
 * @param t1 Previous top.
 * @param b1 Previous bottom.
 * @param t2 New top.
 * @param b2 New bottom.
 */
void R_MakeSpans(int x, int t1, int b1, int t2, int b2);

#if !NO_VISPLANES
/**
 * @brief Draw all visplanes.
 */
void R_DrawPlanes(void);

/**
 * @brief Find or create a visplane.
 *
 * @param height Plane height.
 * @param picnum Flat number.
 * @param lightlevel Light level.
 * @return The visplane.
 */
visplane_t *R_FindPlane(fixed_t height, int picnum, int lightlevel);

/**
 * @brief Split a visplane if the new range overlaps what it has.
 *
 * @param pl Visplane.
 * @param start First column.
 * @param stop Last column.
 * @return The plane to use.
 */
visplane_t *R_CheckPlane(visplane_t *pl, int start, int stop);
#endif

#endif
