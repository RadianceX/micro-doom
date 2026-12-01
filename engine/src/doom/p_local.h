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
//	Play functions, animation, global header.
//

/**
 * @file
 * @brief Play functions, animation, global header.
 */

#ifndef __P_LOCAL__
#define __P_LOCAL__

#ifndef __R_LOCAL__
#include "r_local.h"
#endif

#define FLOATSPEED (FRACUNIT * 4)

#define MAXHEALTH  100
#define VIEWHEIGHT (41 * FRACUNIT)

// mapblocks are used to check movement
// against lines and things
#define MAPBLOCKUNITS 128
#define MAPBLOCKSIZE  (MAPBLOCKUNITS * FRACUNIT)
#define MAPBLOCKSHIFT (FRACBITS + 7)
#define MAPBMASK      (MAPBLOCKSIZE - 1)
#define MAPBTOFRAC    (MAPBLOCKSHIFT - FRACBITS)

// player radius for movement checking
#define PLAYERRADIUS 16 * FRACUNIT

// MAXRADIUS is for precalculated sector block boxes
// the spider demon is larger,
// but we do not have any moving sectors nearby
#define MAXRADIUS 32 * FRACUNIT

#define GRAVITY FRACUNIT
#define MAXMOVE (30 * FRACUNIT)

#define USERANGE     (64 * FRACUNIT)
#define MELEERANGE   (64 * FRACUNIT)
#define MISSILERANGE (32 * 64 * FRACUNIT)

// follow a player exlusively for 3 seconds
#define BASETHRESHOLD 100

//
// P_TICK
//

// both the head and tail of the thinker list
extern thinker_t thinkercap;

/**
 * @brief Empty the thinker list.
 */
void P_InitThinkers(void);

/**
 * @brief Add a thinker to the list.
 *
 * @param thinker Thinker to add.
 */
void P_AddThinker(thinker_t *thinker);

/**
 * @brief Mark a thinker for removal.
 *
 * @param thinker Thinker to remove.
 */
void P_RemoveThinker(thinker_t *thinker);

//
// P_PSPR
//
/**
 * @brief Set up the weapon sprites of a player at level start.
 *
 * @param curplayer The player.
 */
void P_SetupPsprites(player_t *curplayer);

/**
 * @brief Advance the weapon sprites of a player.
 *
 * @param curplayer The player.
 */
void P_MovePsprites(player_t *curplayer);

/**
 * @brief Lower the weapon of a player.
 *
 * @param player The player.
 */
void P_DropWeapon(player_t *player);

//
// P_USER
//
/**
 * @brief Update a player by one tic.
 *
 * @param player The player.
 */
void P_PlayerThink(player_t *player);

//
// P_MOBJ
//
#define ONFLOORZ   INT_MIN
#define ONCEILINGZ INT_MAX

// Time interval for item respawning.
#define ITEMQUESIZE 128

extern spawnpoint_t itemrespawnque[ITEMQUESIZE];
extern isb_int16_t itemrespawntime[ITEMQUESIZE];
extern isb_uint8_t iquehead;
extern isb_uint8_t iquetail;

/**
 * @brief Respawn items that are due.
 */
void P_RespawnSpecials(void);

/**
 * @brief Create a map object.
 *
 * @param x X position.
 * @param y Y position.
 * @param z Z position (or ONFLOORZ / ONCEILINGZ).
 * @param type Object type.
 * @return The new object.
 */
mobj_t *P_SpawnMobj(fixed_t x, fixed_t y, fixed_t z, mobjtype_t type);

/**
 * @brief Remove a map object from the level.
 *
 * @param th Object to remove.
 */
void P_RemoveMobj(mobj_t *th);

/**
 * @brief Replace a null object by a dummy.
 *
 * @param th Object, or NULL.
 * @return th, or a dummy object when th is NULL.
 */
mobj_t *P_SubstNullMobj(mobj_t *th);

/**
 * @brief Change the state of an object.
 *
 * @param mobj Object.
 * @param state New state.
 * @return false if the object was removed.
 */
boolean P_SetMobjState(mobj_t *mobj, statenum_t state);

/**
 * @brief Update an object by one tic.
 *
 * @param mobj Object.
 */
void P_MobjThinker(mobj_t *mobj);

/**
 * @brief Spawn a bullet puff.
 *
 * @param x X position.
 * @param y Y position.
 * @param z Z position.
 */
void P_SpawnPuff(fixed_t x, fixed_t y, fixed_t z);

/**
 * @brief Spawn blood.
 *
 * @param x X position.
 * @param y Y position.
 * @param z Z position.
 * @param damage Damage that was done, which selects the size.
 */
void P_SpawnBlood(fixed_t x, fixed_t y, fixed_t z, int damage);

/**
 * @brief Fire a missile at an object.
 *
 * @param source Shooter.
 * @param dest Target.
 * @param type Missile type.
 * @return The missile.
 */
mobj_t *P_SpawnMissile(mobj_t *source, mobj_t *dest, mobjtype_t type);

/**
 * @brief Fire a missile from the player.
 *
 * @param source The player's object.
 * @param type Missile type.
 */
void P_SpawnPlayerMissile(mobj_t *source, mobjtype_t type);

//
// P_ENEMY
//
/**
 * @brief Wake up monsters that can hear a noise.
 *
 * @param target Object that made the noise.
 * @param emmiter Object at the source of the sound.
 */
void P_NoiseAlert(mobj_t *target, mobj_t *emmiter);

//
// P_MAPUTL
//
typedef struct
{
    fixed_t x;
    fixed_t y;
    fixed_t dx;
    fixed_t dy;
} divline_t;

typedef struct
{
    fixed_t frac; // along trace line
    boolean isaline;
    union
    {
        mobj_t *thing;
        line_t *line;
    } d;
} intercept_t;

// Extended MAXINTERCEPTS, to allow for intercepts overrun emulation.

#define MAXINTERCEPTS_ORIGINAL 128
#if !NO_INTERCEPTS_OVERRUN
#define MAXINTERCEPTS (MAXINTERCEPTS_ORIGINAL + 61)
#else
#define MAXINTERCEPTS MAXINTERCEPTS_ORIGINAL
#endif

extern intercept_t intercepts[MAXINTERCEPTS];
extern intercept_t *intercept_p;

typedef boolean (*traverser_t)(intercept_t *in);

/**
 * @brief Approximate distance of a vector.
 *
 * @param dx X component.
 * @param dy Y component.
 * @return Distance.
 */
fixed_t P_AproxDistance(fixed_t dx, fixed_t dy);

/**
 * @brief Which side of a line a point is on.
 *
 * @param x X position.
 * @param y Y position.
 * @param line Line.
 * @return 0 for the front, 1 for the back.
 */
int P_PointOnLineSide(fixed_t x, fixed_t y, line_t *line);

/**
 * @brief Which side of a divline a point is on.
 *
 * @param x X position.
 * @param y Y position.
 * @param line Divline.
 * @return 0 for the front, 1 for the back.
 */
int P_PointOnDivlineSide(fixed_t x, fixed_t y, divline_t *line);

/**
 * @brief Build a divline from a line.
 *
 * @param li Line.
 * @param dl Receives the divline.
 */
void P_MakeDivline(line_t *li, divline_t *dl);

/**
 * @brief Fraction along a divline at which another one crosses it.
 *
 * @param v2 First divline.
 * @param v1 Second divline.
 * @return Fraction of v2 as a fixed point value.
 */
fixed_t P_InterceptVector(divline_t *v2, divline_t *v1);

/**
 * @brief Which side of a line a bounding box is on.
 *
 * @param tmbox Bounding box.
 * @param ld Line.
 * @return 0 or 1 if the box is on one side, -1 if it straddles the line.
 */
int P_BoxOnLineSide(fixed_t *tmbox, line_t *ld);

extern fixed_t opentop;
extern fixed_t openbottom;
extern fixed_t openrange;
extern fixed_t lowfloor;

/**
 * @brief Compute the opening of a two-sided line into the globals opentop, openbottom and
 * openrange.
 *
 * @param linedef Line.
 */
void P_LineOpening(line_t *linedef);

/**
 * @brief Call a function for each line of a blockmap cell.
 *
 * @param x Cell column.
 * @param y Cell row.
 * @param func Called for each line; returns false to stop.
 * @return false if func stopped the iteration.
 */
boolean P_BlockLinesIterator(int x, int y, boolean (*func)(line_t *));

/**
 * @brief Call a function for each object of a blockmap cell.
 *
 * @param x Cell column.
 * @param y Cell row.
 * @param func Called for each object; returns false to stop.
 * @return false if func stopped the iteration.
 */
boolean P_BlockThingsIterator(int x, int y, boolean (*func)(mobj_t *));

#define PT_ADDLINES  1
#define PT_ADDTHINGS 2
#define PT_EARLYOUT  4

extern divline_t trace;

/**
 * @brief Walk along a line and call a function for each line or object it crosses, nearest first.
 *
 * @param x1 Start X.
 * @param y1 Start Y.
 * @param x2 End X.
 * @param y2 End Y.
 * @param flags PT_ADDLINES and/or PT_ADDTHINGS.
 * @param trav Called for each intercept; returns false to stop.
 * @return false if trav stopped the traverse.
 */
boolean P_PathTraverse(fixed_t x1, fixed_t y1, fixed_t x2, fixed_t y2, int flags,
                       boolean (*trav)(intercept_t *));

/**
 * @brief Remove an object from the sector and blockmap lists.
 *
 * @param thing Object.
 */
void P_UnsetThingPosition(mobj_t *thing);

/**
 * @brief Link an object into the sector and blockmap lists.
 *
 * @param thing Object.
 */
void P_SetThingPosition(mobj_t *thing);

/**
 * @brief Move an object to a new position and relink it.
 *
 * @param thing Object.
 * @param x New X.
 * @param y New Y.
 */
void P_ResetThingPosition(mobj_t *thing, fixed_t x, fixed_t y);

//
// P_MAP
//

// If "floatok" true, move would be ok
// if within "tmfloorz - tmceilingz".
extern boolean floatok;
extern fixed_t tmfloorz;
extern fixed_t tmceilingz;

extern line_t *ceilingline;

// fraggle: I have increased the size of this buffer.  In the original Doom,
// overrunning past this limit caused other bits of memory to be overwritten,
// affecting demo playback.  However, in doing so, the limit was still
// exceeded.  So we have to support more than 8 specials.
//
// We keep the original limit, to detect what variables in memory were
// overwritten (see SpechitOverrun())

#define MAXSPECIALCROSS          20
#define MAXSPECIALCROSS_ORIGINAL 8

extern line_t *spechit[MAXSPECIALCROSS];
extern int numspechit;

/**
 * @brief Check whether an object fits at a position; sets the tm* globals.
 *
 * @param thing Object.
 * @param x X position.
 * @param y Y position.
 * @return true if the position is free.
 */
boolean P_CheckPosition(mobj_t *thing, fixed_t x, fixed_t y);

/**
 * @brief Move an object if the way is free.
 *
 * @param thing Object.
 * @param x Target X.
 * @param y Target Y.
 * @return true if the object moved.
 */
boolean P_TryMove(mobj_t *thing, fixed_t x, fixed_t y);

/**
 * @brief Move an object to a position, killing what stands there.
 *
 * @param thing Object.
 * @param x Target X.
 * @param y Target Y.
 * @return true if the move was possible.
 */
boolean P_TeleportMove(mobj_t *thing, fixed_t x, fixed_t y);

/**
 * @brief Move the player along walls it hits.
 *
 * @param mo The player's object.
 */
void P_SlideMove(mobj_t *mo);

/**
 * @brief Whether one object can see another.
 *
 * @param t1 Viewer.
 * @param t2 Target.
 * @return true if there is a line of sight.
 */
boolean P_CheckSight(mobj_t *t1, mobj_t *t2);

/**
 * @brief Activate the line in front of the player.
 *
 * @param player The player.
 */
void P_UseLines(player_t *player);

/**
 * @brief Re-check the objects of a sector after its height changed.
 *
 * @param sector Sector.
 * @param crunch Whether objects are crushed.
 * @return true if an object blocks the change.
 */
boolean P_ChangeSector(sector_t *sector, boolean crunch);

extern mobj_t *linetarget; // who got hit (or NULL)

/**
 * @brief Find the slope for a shot to the nearest target.
 *
 * @param t1 Shooter.
 * @param angle Direction.
 * @param distance Range.
 * @return Slope, or 0 if nothing can be hit; linetarget is set.
 */
fixed_t P_AimLineAttack(mobj_t *t1, angle_t angle, fixed_t distance);

/**
 * @brief Fire a hitscan shot.
 *
 * @param t1 Shooter.
 * @param angle Direction.
 * @param distance Range.
 * @param slope Slope.
 * @param damage Damage.
 */
void P_LineAttack(mobj_t *t1, angle_t angle, fixed_t distance, fixed_t slope, int damage);

/**
 * @brief Damage everything near an explosion.
 *
 * @param spot Centre of the explosion.
 * @param source Object that caused the damage.
 * @param damage Damage at the centre.
 */
void P_RadiusAttack(mobj_t *spot, mobj_t *source, int damage);

//
// P_SETUP
//
extern should_be_const byte *rejectmatrix; // for fast sight rejection
extern rowad_const short *blockmaplump;    // offsets in blockmap are from here
#if !USE_WHD
extern rowad_const short *blockmap;
#else
extern byte *blockmap_whd;
#endif
extern cardinal_t bmapwidth;
extern cardinal_t bmapheight; // in mapblocks
extern fixed_t bmaporgx;
extern fixed_t bmaporgy;                  // origin of block map
extern shortptr_t /*mobj_t*/ *blocklinks; // for thing chains

//
// P_INTER
//
extern int maxammo[NUMAMMO];
extern int clipammo[NUMAMMO];

/**
 * @brief Pick up an item.
 *
 * @param special Item.
 * @param toucher Object that touched it.
 */
void P_TouchSpecialThing(mobj_t *special, mobj_t *toucher);

/**
 * @brief Damage an object.
 *
 * @param target Object that is hurt.
 * @param inflictor Object that does the damage, or NULL.
 * @param source Object that is responsible, or NULL.
 * @param damage Amount.
 */
void P_DamageMobj(mobj_t *target, mobj_t *inflictor, mobj_t *source, int damage);

//
// P_SPEC
//
#include "p_spec.h"

#endif // __P_LOCAL__
