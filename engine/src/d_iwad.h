//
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
//     Find IWAD and initialize according to IWAD type.
//

/**
 * @file
 * @brief Find IWAD and initialize according to IWAD type.
 */

#ifndef __D_IWAD__
#define __D_IWAD__

#include "d_mode.h"

#if !DOOM_ONLY
#define IWAD_MASK_DOOM                                                                    \
    ((1 << doom) | (1 << doom2) | (1 << pack_tnt) | (1 << pack_plut) | (1 << pack_chex) | \
     (1 << pack_hacx))
#define IWAD_MASK_HERETIC (1 << heretic)
#define IWAD_MASK_HEXEN   (1 << hexen)
#define IWAD_MASK_STRIFE  (1 << strife)
#else
#define IWAD_MASK_DOOM ((1 << doom) | (1 << doom2) | (1 << pack_tnt) | (1 << pack_plut))
#endif

typedef struct
{
    const char *name;
    GameMission_t mission;
    GameMode_t mode;
    const char *description;
} iwad_t;

/**
 * @brief Search for a WAD file by name; exit with an error if it is not found.
 *
 * @param filename Name of the file.
 * @return Full path of the file.
 */
char *D_FindWADByName(const char *filename);

/**
 * @brief Search for a WAD file by name.
 *
 * @param filename Name of the file.
 * @return Full path of the file, or NULL if not found.
 */
char *D_TryFindWADByName(const char *filename);

/**
 * @brief Find an IWAD in the standard places.
 *
 * @param mask Bit mask of the game missions that are acceptable.
 * @param mission Receives the mission of the IWAD found.
 * @return Path of the IWAD, or NULL if none was found.
 */
char *D_FindIWAD(int mask, GameMission_t *mission);

/**
 * @brief Find all IWADs in the standard places.
 *
 * @param mask Bit mask of the game missions that are acceptable.
 * @return NULL-terminated list of the IWADs found.
 */
const iwad_t **D_FindAllIWADs(int mask);

/**
 * @brief Name of the IWAD that save games of a mission use.
 *
 * @param gamemission Game mission.
 * @return IWAD file name.
 */
const char *D_SaveGameIWADName(GameMission_t gamemission);

/**
 * @brief Name of the IWAD that a mission and mode should be played with.
 *
 * @param mission Game mission.
 * @param mode Game mode.
 * @return IWAD file name.
 */
const char *D_SuggestIWADName(GameMission_t mission, GameMode_t mode);

/**
 * @brief Name of the game for a mission and mode.
 *
 * @param mission Game mission.
 * @param mode Game mode.
 * @return Game name.
 */
const char *D_SuggestGameName(GameMission_t mission, GameMode_t mode);

/**
 * @brief Check that the IWAD matches the mission and warn if not.
 *
 * @param mission Game mission that is expected.
 */
void D_CheckCorrectIWAD(GameMission_t mission);

/**
 * @brief Identify the mission of an IWAD from its file name.
 *
 * @param name File name.
 * @return Game mission, or none if unknown.
 */
GameMission_t IdentifyIWADByName(const char *name);
#endif
