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
//
// Dehacked entrypoint and common code
//

/**
 * @file
 * @brief Dehacked patch loading and parsing.
 */

#ifndef DEH_MAIN_H
#define DEH_MAIN_H

#include "doomtype.h"
#include "deh_str.h"
#include "sha1.h"

// These are the limits that dehacked uses (from dheinit.h in the dehacked
// source).  If these limits are exceeded, it does not generate an error, but
// a warning is displayed.

#define DEH_VANILLA_NUMSTATES 966
#define DEH_VANILLA_NUMSFX    107

/**
 * @brief Load the Dehacked files named on the command line.
 */
void DEH_ParseCommandLine(void);

/**
 * @brief Load a Dehacked file.
 *
 * @param filename File name.
 * @return Non-zero on success.
 */
int DEH_LoadFile(const char *filename);

/**
 * @brief Load every Dehacked file in a directory.
 *
 * @param path Directory.
 */
void DEH_AutoLoadPatches(const char *path);

/**
 * @brief Load a Dehacked patch from a lump.
 *
 * @param lumpnum Lump number.
 * @param allow_long Accept lines longer than the vanilla limit.
 * @param allow_error Continue after an error.
 * @return Non-zero on success.
 */
int DEH_LoadLump(int lumpnum, boolean allow_long, boolean allow_error);

/**
 * @brief Load a Dehacked patch from a named lump.
 *
 * @param name Lump name.
 * @param allow_long Accept lines longer than the vanilla limit.
 * @param allow_error Continue after an error.
 * @return Non-zero on success.
 */
int DEH_LoadLumpByName(const char *name, boolean allow_long, boolean allow_error);

/**
 * @brief Split a line of the form "name = value".
 *
 * @param line Line; modified in place.
 * @param variable_name Receives the name.
 * @param value Receives the value.
 * @return true if the line is an assignment.
 */
boolean DEH_ParseAssignment(char *line, char **variable_name, char **value);

/**
 * @brief Compute the checksum of the Dehacked state.
 *
 * @param digest Receives the SHA-1 digest.
 */
void DEH_Checksum(sha1_digest_t digest);

extern boolean deh_allow_extended_strings;
extern boolean deh_allow_long_strings;
extern boolean deh_allow_long_cheats;
extern boolean deh_apply_cheats;

#endif /* #ifndef DEH_MAIN_H */
