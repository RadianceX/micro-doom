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
// DESCRIPTION:  none
//	Implements special effects:
//	Texture animation, height or lighting changes
//	 according to adjacent sectors, respective
//	 utility functions, etc.
//

/**
 * @file
 * @brief Special sectors, line specials and the level effect thinkers.
 */

#ifndef __P_SPEC__
#define __P_SPEC__

//
// End-level timer (-TIMER option)
//
extern boolean levelTimer;
extern int levelTimeCount;

//      Define values for map objects
#define MO_TELEPORTMAN 14

/**
 * @brief Set up the animated flats and textures.
 *
 * at game start
 */
void P_InitPicAnims(void);

/**
 * @brief Create the thinkers for the special sectors and lines of a level.
 *
 * at map load
 */
void P_SpawnSpecials(void);

/**
 * @brief Animate flats and textures and run button timers.
 *
 * every tic
 */
void P_UpdateSpecials(void);

/**
 * @brief Activate a line when it is used.
 *
 * when needed
 *
 * @param thing Object that uses the line.
 * @param line Line.
 * @param side Side of the line the object is on.
 * @return true if the line was used.
 */
boolean P_UseSpecialLine(mobj_t *thing, line_t *line, int side);

/**
 * @brief Activate a line when it is shot.
 *
 * @param thing Shooter.
 * @param line Line.
 */
void P_ShootSpecialLine(mobj_t *thing, line_t *line);

/**
 * @brief Activate a line when it is crossed.
 *
 * @param linenum Offset of the line in the line array.
 * @param side Side the object crosses from.
 * @param thing Object that crosses.
 */
void P_CrossSpecialLine(int linenum, int side, mobj_t *thing);

/**
 * @brief Apply the special of the sector the player is in (damage, secret).
 *
 * @param player The player.
 */
void P_PlayerInSpecialSector(player_t *player);

/**
 * @brief Whether a line of a sector has two sides.
 *
 * @param sector Sector number.
 * @param line Index of the line in the sector.
 * @return Non-zero if the line is two-sided.
 */
int twoSided(int sector, int line);

/**
 * @brief Sector on a side of a line of a sector.
 *
 * @param currentSector Sector number.
 * @param line Index of the line in the sector.
 * @param side Side.
 * @return The sector.
 */
sector_t *getSector(int currentSector, int line, int side);

/**
 * @brief Side of a line of a sector.
 *
 * @param currentSector Sector number.
 * @param line Index of the line in the sector.
 * @param side Side.
 * @return The side.
 */
side_t *getSide(int currentSector, int line, int side);

/**
 * @brief Lowest floor height next to a sector.
 *
 * @param sec Sector.
 * @return Height.
 */
fixed_t P_FindLowestFloorSurrounding(sector_t *sec);

/**
 * @brief Highest floor height next to a sector.
 *
 * @param sec Sector.
 * @return Height.
 */
fixed_t P_FindHighestFloorSurrounding(sector_t *sec);

/**
 * @brief Lowest floor next to a sector that is higher than a height.
 *
 * @param sec Sector.
 * @param currentheight Height to exceed.
 * @return Height, or currentheight if there is none.
 */
fixed_t P_FindNextHighestFloor(sector_t *sec, int currentheight);

/**
 * @brief Lowest ceiling height next to a sector.
 *
 * @param sec Sector.
 * @return Height.
 */
fixed_t P_FindLowestCeilingSurrounding(sector_t *sec);

/**
 * @brief Highest ceiling height next to a sector.
 *
 * @param sec Sector.
 * @return Height.
 */
fixed_t P_FindHighestCeilingSurrounding(sector_t *sec);

/**
 * @brief Find the next sector that has the tag of a line.
 *
 * @param line Line.
 * @param start Sector number to continue after, or -1 to start.
 * @return Sector number, or -1 when there are no more.
 */
int P_FindSectorFromLineTag(line_t *line, int start);

/**
 * @brief Lowest light level next to a sector.
 *
 * @param sector Sector.
 * @param max Value to return if no neighbour is lower.
 * @return Light level.
 */
int P_FindMinSurroundingLight(sector_t *sector, int max);

/**
 * @brief Sector on the other side of a line.
 *
 * @param line Line.
 * @param sec Sector on one side.
 * @return The other sector, or NULL if the line is one-sided.
 */
sector_t *getNextSector(line_t *line, sector_t *sec);

//
// SPECIAL
//
/**
 * @brief Start the donut effect on the tagged sectors.
 *
 * @param line Triggering line.
 * @return Non-zero if something started.
 */
int EV_DoDonut(line_t *line);

//
// P_LIGHTS
//
typedef struct
{
    thinker_t thinker;
    sector_t *sector;
    int count;
    int maxlight;
    int minlight;

} fireflicker_t;

typedef struct
{
    thinker_t thinker;
    sector_t *sector;
    int count;
    int maxlight;
    int minlight;
    int maxtime;
    int mintime;

} lightflash_t;

typedef struct
{
    thinker_t thinker;
    sector_t *sector;
    int count;
    int minlight;
    int maxlight;
    int darktime;
    int brighttime;

} strobe_t;

typedef struct
{
    thinker_t thinker;
    sector_t *sector;
    int minlight;
    int maxlight;
    int direction;

} glow_t;

#define GLOWSPEED    8
#define STROBEBRIGHT 5
#define FASTDARK     15
#define SLOWDARK     35

/**
 * @brief Make a sector flicker like fire.
 *
 * @param sector Sector.
 */
void P_SpawnFireFlicker(sector_t *sector);

/**
 * @brief Thinker: random light flashes.
 *
 * @param flash Thinker data.
 */
void T_LightFlash(lightflash_t *flash);

/**
 * @brief Make a sector flash randomly.
 *
 * @param sector Sector.
 */
void P_SpawnLightFlash(sector_t *sector);

/**
 * @brief Thinker: strobing light.
 *
 * @param flash Thinker data.
 */
void T_StrobeFlash(strobe_t *flash);

/**
 * @brief Thinker: fire flicker.
 *
 * @param flick Thinker data.
 */
void T_FireFlicker(fireflicker_t *flick);

/**
 * @brief Make a sector strobe.
 *
 * @param sector Sector.
 * @param fastOrSlow Duration of the dark phase.
 * @param inSync Start in step with the other strobing sectors.
 */
void P_SpawnStrobeFlash(sector_t *sector, int fastOrSlow, int inSync);

/**
 * @brief Make the tagged sectors strobe.
 *
 * @param line Triggering line.
 */
void EV_StartLightStrobing(line_t *line);

/**
 * @brief Turn the lights of the tagged sectors down.
 *
 * @param line Triggering line.
 */
void EV_TurnTagLightsOff(line_t *line);

/**
 * @brief Turn the lights of the tagged sectors up.
 *
 * @param line Triggering line.
 * @param bright Light level; 0 selects the brightest neighbour.
 */
void EV_LightTurnOn(line_t *line, int bright);

/**
 * @brief Thinker: pulsing light.
 *
 * @param g Thinker data.
 */
void T_Glow(glow_t *g);

/**
 * @brief Make a sector pulse.
 *
 * @param sector Sector.
 */
void P_SpawnGlowingLight(sector_t *sector);

//
// P_SWITCH
//
typedef struct
{
    texturename_def_t name1;
    texturename_def_t name2;
    int8_t episode;

} switchlist_t;

typedef enum
{
    top,
    middle,
    bottom

} bwhere_e;

typedef struct
{
    line_t *line;
#if !DOOM_SMALL
    bwhere_e where;
#else
    uint8_t where;
#endif
#if !DOOM_SMALL
    int btimer;
#else
    uint8_t btimer;
#endif
    lumpindex_t btexture;
    xy_positioned_t *soundorg;
} button_t;

// max # of wall switches in a level
#define MAXSWITCHES 50

// 4 players, 4 buttons each at once, max.
#define MAXBUTTONS 16

// 1 second, in ticks.
#define BUTTONTIME 35

extern button_t buttonlist[MAXBUTTONS];

/**
 * @brief Flip a switch and start its timer.
 *
 * @param line Switch line.
 * @param useAgain Whether the switch can be used again.
 */
void P_ChangeSwitchTexture(line_t *line, int useAgain);

/**
 * @brief Build the table of switch textures.
 */
void P_InitSwitchList(void);

//
// P_PLATS
//
typedef enum
{
    up,
    down,
    waiting,
    in_stasis

} plat_e;

typedef enum
{
    perpetualRaise,
    downWaitUpStay,
    raiseAndChange,
    raiseToNearestAndChange,
    blazeDWUS

} plattype_e;

typedef struct
{
    thinker_t thinker;
    sector_t *sector;
    fixed_t speed;
    fixed_t low;
    fixed_t high;
    int wait;
    int count;
    plat_e status;
    plat_e oldstatus;
    boolean crush;
    int tag;
    plattype_e type;

} plat_t;

static inline shortptr_t plat_to_shortptr(plat_t *c)
{
    return ptr_to_shortptr(c);
}
#define shortptr_to_plat(s) ((plat_t *)shortptr_to_ptr(s))

#define PLATWAIT  3
#define PLATSPEED FRACUNIT
#define MAXPLATS  30

extern shortptr_t /*plat_t* */ activeplats[MAXPLATS];

/**
 * @brief Thinker: moving platform.
 *
 * @param plat Thinker data.
 */
void T_PlatRaise(plat_t *plat);

/**
 * @brief Start platforms on the tagged sectors.
 *
 * @param line Triggering line.
 * @param type Platform type.
 * @param amount Extra amount for the types that need one.
 * @return Non-zero if a platform started.
 */
int EV_DoPlat(line_t *line, plattype_e type, int amount);

/**
 * @brief Add a platform to the active list.
 *
 * @param plat Platform.
 */
void P_AddActivePlat(plat_t *plat);

/**
 * @brief Remove a platform from the active list.
 *
 * @param plat Platform.
 */
void P_RemoveActivePlat(plat_t *plat);

/**
 * @brief Stop the platforms of the tagged sectors.
 *
 * @param line Triggering line.
 */
void EV_StopPlat(line_t *line);

/**
 * @brief Restart the platforms of a tag that were stopped.
 *
 * @param tag Sector tag.
 */
void P_ActivateInStasis(int tag);

//
// P_DOORS
//
typedef enum
{
    vld_normal,
    vld_close30ThenOpen,
    vld_close,
    vld_open,
    vld_raiseIn5Mins,
    vld_blazeRaise,
    vld_blazeOpen,
    vld_blazeClose

} vldoor_e;

typedef struct
{
    thinker_t thinker;
    vldoor_e type;
    sector_t *sector;
    fixed_t topheight;
    fixed_t speed;

    // 1 = up, 0 = waiting at top, -1 = down
    int direction;

    // tics to wait at the top
    int topwait;
    // (keep in case a door going down is reset)
    // when it reaches 0, start going down
    int topcountdown;

} vldoor_t;

#define VDOORSPEED FRACUNIT * 2
#define VDOORWAIT  150

/**
 * @brief Use a door.
 *
 * @param line Door line.
 * @param thing Object that uses it.
 */
void EV_VerticalDoor(line_t *line, mobj_t *thing);

/**
 * @brief Start doors on the tagged sectors.
 *
 * @param line Triggering line.
 * @param type Door type.
 * @return Non-zero if a door started.
 */
int EV_DoDoor(line_t *line, vldoor_e type);

/**
 * @brief Start a door that needs a key.
 *
 * @param line Door line.
 * @param type Door type.
 * @param thing Object that uses it.
 * @return Non-zero if a door started.
 */
int EV_DoLockedDoor(line_t *line, vldoor_e type, mobj_t *thing);

/**
 * @brief Thinker: moving door.
 *
 * @param door Thinker data.
 */
void T_VerticalDoor(vldoor_t *door);

/**
 * @brief Close a door after 30 seconds.
 *
 * @param sec Door sector.
 */
void P_SpawnDoorCloseIn30(sector_t *sec);

/**
 * @brief Open a door after 5 minutes.
 *
 * @param sec Door sector.
 * @param secnum Sector number.
 */
void P_SpawnDoorRaiseIn5Mins(sector_t *sec, int secnum);

//
// P_CEILNG
//
typedef enum
{
    lowerToFloor,
    raiseToHighest,
    lowerAndCrush,
    crushAndRaise,
    fastCrushAndRaise,
    silentCrushAndRaise

} ceiling_e;

typedef struct
{
    thinker_t thinker;
    ceiling_e type;
    sector_t *sector;
    fixed_t bottomheight;
    fixed_t topheight;
    fixed_t speed;
    boolean crush;

    // 1 = up, 0 = waiting, -1 = down
    int direction;

    // ID
    int tag;
    int olddirection;

} ceiling_t;

static inline shortptr_t ceiling_to_shortptr(ceiling_t *c)
{
    return ptr_to_shortptr(c);
}
#define shortptr_to_ceiling(s) ((ceiling_t *)shortptr_to_ptr(s))

#define CEILSPEED   FRACUNIT
#define CEILWAIT    150
#define MAXCEILINGS 30

extern shortptr_t /*ceiling_t**/ activeceilings[MAXCEILINGS];

/**
 * @brief Start ceiling movers on the tagged sectors.
 *
 * @param line Triggering line.
 * @param type Ceiling type.
 * @return Non-zero if a ceiling started.
 */
int EV_DoCeiling(line_t *line, ceiling_e type);

/**
 * @brief Thinker: moving ceiling.
 *
 * @param ceiling Thinker data.
 */
void T_MoveCeiling(ceiling_t *ceiling);

/**
 * @brief Add a ceiling to the active list.
 *
 * @param c Ceiling.
 */
void P_AddActiveCeiling(ceiling_t *c);

/**
 * @brief Remove a ceiling from the active list.
 *
 * @param c Ceiling.
 */
void P_RemoveActiveCeiling(ceiling_t *c);

/**
 * @brief Stop the crushers of the tagged sectors.
 *
 * @param line Triggering line.
 * @return Non-zero if one was stopped.
 */
int EV_CeilingCrushStop(line_t *line);

/**
 * @brief Restart the crushers of a tag that were stopped.
 *
 * @param line Line with the tag.
 */
void P_ActivateInStasisCeiling(line_t *line);

//
// P_FLOOR
//
typedef enum
{
    // lower floor to highest surrounding floor
    lowerFloor,

    // lower floor to lowest surrounding floor
    lowerFloorToLowest,

    // lower floor to highest surrounding floor VERY FAST
    turboLower,

    // raise floor to lowest surrounding CEILING
    raiseFloor,

    // raise floor to next highest surrounding floor
    raiseFloorToNearest,

    // raise floor to shortest height texture around it
    raiseToTexture,

    // lower floor to lowest surrounding floor
    //  and change floorpic
    lowerAndChange,

    raiseFloor24,
    raiseFloor24AndChange,
    raiseFloorCrush,

    // raise to next highest floor, turbo-speed
    raiseFloorTurbo,
    donutRaise,
    raiseFloor512

} floor_e;

typedef enum
{
    build8, // slowly build by 8
    turbo16 // quickly build by 16

} stair_e;

typedef struct
{
    thinker_t thinker;
    floor_e type;
    boolean crush;
    sector_t *sector;
    int direction;
    int newspecial;
    short texture;
    fixed_t floordestheight;
    fixed_t speed;

} floormove_t;

#define FLOORSPEED FRACUNIT

typedef enum
{
    ok,
    crushed,
    pastdest

} result_e;

/**
 * @brief Move the floor or ceiling of a sector one step.
 *
 * @param sector Sector.
 * @param speed Step.
 * @param dest Target height.
 * @param crush Damage objects that are in the way.
 * @param floorOrCeiling 0 for the floor, 1 for the ceiling.
 * @param direction -1 down, 1 up.
 * @return ok, crushed or pastdest.
 */
result_e T_MovePlane(sector_t *sector, fixed_t speed, fixed_t dest, boolean crush,
                     int floorOrCeiling, int direction);

/**
 * @brief Build stairs on the tagged sectors.
 *
 * @param line Triggering line.
 * @param type Stair type.
 * @return Non-zero if stairs started.
 */
int EV_BuildStairs(line_t *line, stair_e type);

/**
 * @brief Start floor movers on the tagged sectors.
 *
 * @param line Triggering line.
 * @param floortype Floor type.
 * @return Non-zero if a floor started.
 */
int EV_DoFloor(line_t *line, floor_e floortype);

/**
 * @brief Thinker: moving floor.
 *
 * @param floor Thinker data.
 */
void T_MoveFloor(floormove_t *floor);

//
// P_TELEPT
//
/**
 * @brief Teleport an object to the tagged destination.
 *
 * @param line Teleporter line.
 * @param side Side that was crossed.
 * @param thing Object.
 * @return Non-zero if the object was teleported.
 */
int EV_Teleport(line_t *line, int side, mobj_t *thing);

//
//      Animating line specials
//
#if WHD_SUPER_TINY
#define MAXLINEANIMS 32 // 64 seems excessive
#else
#define MAXLINEANIMS 64
#endif

extern short numlinespecials;
#if !USE_WHD
extern line_t *linespeciallist[MAXLINEANIMS];
#else
extern uint16_t linespecialoffsetlist[MAXLINEANIMS];
extern uint16_t linespecialoffset;
#endif
#endif
