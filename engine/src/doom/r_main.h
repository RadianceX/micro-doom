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
 * @brief Rendering main loop and setup.
 */

#ifndef __R_MAIN__
#define __R_MAIN__

#include "d_player.h"
#include "r_data.h"

//
// POV related.
//
extern fixed_t viewcos;
extern fixed_t viewsin;

extern int viewwindowx;
extern int viewwindowy;

extern int centerx;
extern int centery;

extern fixed_t centerxfrac;
extern fixed_t centeryfrac;
extern fixed_t projection;

#if !USE_WHD
extern int validcount;
#else
extern int8_t validcount; // really should remove completely
#endif

extern int linecount;
extern int loopcount;

//
// Lighting LUT.
// Used for z-depth cuing per column/row,
//  and other lighting effects (sector ambient, flash).
//

// Lighting constants.
// Now why not 32 levels here?
#define LIGHTLEVELS   16
#define LIGHTSEGSHIFT 4

#define MAXLIGHTSCALE   48
#define LIGHTSCALESHIFT 12
#define MAXLIGHTZ       128
#define LIGHTZSHIFT     20

// todo graham could be const
#if !USE_LIGHTMAP_INDEXES
extern const lighttable_t *scalelight[LIGHTLEVELS][MAXLIGHTSCALE];
extern const lighttable_t *scalelightfixed[MAXLIGHTSCALE];
#if !NO_USE_ZLIGHT
extern const lighttable_t *zlight[LIGHTLEVELS][MAXLIGHTZ];
#endif
#else
extern int8_t scalelight[LIGHTLEVELS][MAXLIGHTSCALE];
extern int8_t scalelightfixed[MAXLIGHTSCALE];
#if !NO_USE_ZLIGHT
extern int8_t zlight[LIGHTLEVELS][MAXLIGHTZ];
#endif
#endif

extern int extralight;
#if !USE_LIGHTMAP_INDEXES
extern const lighttable_t *fixedcolormap;
#else
extern int8_t fixedcolormap;
#endif

// Number of diminishing brightness levels.
// There a 0-31, i.e. 32 LUT in the COLORMAP lump.
#define NUMCOLORMAPS 32

// Blocky/low detail mode.
// B remove this?
//  0 = high, 1 = low
extern int detailshift;

//
// Function pointers to switch refresh/drawing functions.
// Used to select shadow mode etc.
//
extern void (*colfunc)(void);
extern void (*transcolfunc)(void);
extern void (*basecolfunc)(void);
extern void (*fuzzcolfunc)(void);
// No shadow effects on floors.
extern void (*spanfunc)(void);

/**
 * @brief Which side of a BSP node a point is on.
 *
 * Utility functions.
 *
 * @param x X position.
 * @param y Y position.
 * @param node Node.
 * @return 0 for the front, 1 for the back.
 */
int R_PointOnSide(fixed_t x, fixed_t y, node_t *node);

/**
 * @brief Which side of a seg a point is on.
 *
 * @param x X position.
 * @param y Y position.
 * @param line Seg.
 * @return 0 for the front, 1 for the back.
 */
int R_PointOnSegSide(fixed_t x, fixed_t y, seg_t *line);

/**
 * @brief Angle of a vector.
 *
 * @param x X component.
 * @param y Y component.
 * @return Angle.
 */
angle_t R_PointToAngleDX(fixed_t x, fixed_t y);

static inline angle_t R_PointToAngle(fixed_t x, fixed_t y)
{
    x -= viewx;
    y -= viewy;
    return R_PointToAngleDX(x, y);
}

/**
 * @brief Angle from one point to another.
 *
 * @param x1 Start X.
 * @param y1 Start Y.
 * @param x2 End X.
 * @param y2 End Y.
 * @return Angle.
 */
angle_t R_PointToAngle2(fixed_t x1, fixed_t y1, fixed_t x2, fixed_t y2);

/**
 * @brief Distance from the view to a point.
 *
 * @param x X position.
 * @param y Y position.
 * @return Distance.
 */
fixed_t R_PointToDist(fixed_t x, fixed_t y);

/**
 * @brief Projection scale of a wall at a view angle.
 *
 * @param visangle Angle between the view and the wall.
 * @return Scale.
 */
fixed_t R_ScaleFromGlobalAngle(angle_t visangle);

/**
 * @brief Subsector that contains a point.
 *
 * @param x X position.
 * @param y Y position.
 * @return The subsector.
 */
subsector_t *R_PointInSubsector(fixed_t x, fixed_t y);

/**
 * @brief Extend a bounding box to include a point.
 *
 * @param x X position.
 * @param y Y position.
 * @param box Bounding box.
 */
void R_AddPointToBox(int x, int y, fixed_t *box);

//
// REFRESH - the actual rendering functions.
//

/**
 * @brief Render the view of a player.
 *
 * Called by G_Drawer.
 *
 * @param player The player.
 */
void R_RenderPlayerView(player_t *player);

/**
 * @brief Initialize the renderer.
 *
 * Called by startup code.
 */
void R_Init(void);

/**
 * @brief Set the size of the view.
 *
 * Called by M_Responder.
 *
 * @param blocks View size in screen blocks (3..11).
 * @param detail 0 for high, 1 for low detail.
 */
void R_SetViewSize(int blocks, int detail);

#endif
