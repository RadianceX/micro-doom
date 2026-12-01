//
// Copyright(C) 2005-2014 Simon Howard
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
//     Common code to parse command line, identifying WAD files to load.
//

/**
 * @file
 * @brief Common code to parse command line, identifying WAD files to load.
 */

#ifndef W_MAIN_H
#define W_MAIN_H

#include "d_mode.h"

/**
 * @brief Load the WAD files named on the command line.
 *
 * @return true if any were loaded.
 */
boolean W_ParseCommandLine(void);

/**
 * @brief Check that the loaded IWAD is the one of a mission.
 *
 * @param mission Game mission.
 */
void W_CheckCorrectIWAD(GameMission_t mission);

/**
 * @brief Load every WAD file in a directory.
 *
 * Autoload all .wad files from the given directory:
 *
 * @param path Directory.
 */
void W_AutoLoadWADs(const char *path);

#endif /* #ifndef W_MAIN_H */
