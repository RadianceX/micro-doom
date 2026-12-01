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
//	Savegame I/O, archiving, persistence.
//

/**
 * @file
 * @brief Savegame I/O, archiving, persistence.
 */

#ifndef __P_SAVEG__
#define __P_SAVEG__

#include <stdio.h>

#define SAVEGAME_EOF 0x1d
#define VERSIONSIZE  16

// maximum size of a savegame description

#define SAVESTRINGSIZE 24

// temporary filename to use while saving.

#if !NO_FILE_ACCESS
/**
 * @brief Name of the temporary save file.
 *
 * @return Path.
 */
char *P_TempSaveGameFile(void);

// filename to use for a savegame slot

#endif
/**
 * @brief Name of a save game file.
 *
 * @param slot Save slot.
 * @return Path.
 */
char *P_SaveGameFile(int slot);

// Savegame file header read/write functions

/**
 * @brief Read and check the header of a save game.
 *
 * @return true if the save game is valid.
 */
boolean P_ReadSaveGameHeader(void);

/**
 * @brief Write the header of a save game.
 *
 * @param description Description of the save.
 */
void P_WriteSaveGameHeader(char *description);

// Savegame end-of-file read/write functions

/**
 * @brief Read the end marker of a save game.
 *
 * @return true if it is correct.
 */
boolean P_ReadSaveGameEOF(void);

/**
 * @brief Write the end marker of a save game.
 */
void P_WriteSaveGameEOF(void);

/**
 * @brief Write the players to a save game.
 *
 * Persistent storage/archiving.
 * These are the load / save game routines.
 */
void P_ArchivePlayers(void);

/**
 * @brief Read the players from a save game.
 */
void P_UnArchivePlayers(void);

/**
 * @brief Write the sectors and lines to a save game.
 */
void P_ArchiveWorld(void);

/**
 * @brief Read the sectors and lines from a save game.
 */
void P_UnArchiveWorld(void);

/**
 * @brief Write the thinkers to a save game.
 */
void P_ArchiveThinkers(void);

/**
 * @brief Read the thinkers from a save game.
 */
void P_UnArchiveThinkers(void);

/**
 * @brief Write the sector specials to a save game.
 */
void P_ArchiveSpecials(void);

/**
 * @brief Read the sector specials from a save game.
 */
void P_UnArchiveSpecials(void);

#if !NO_FILE_ACCESS
extern FILE *save_stream;
#endif
#if SAVE_COMPRESSED || LOAD_COMPRESSED
#include "tiny_huff.h"
#endif
#if LOAD_COMPRESSED
extern th_bit_input *sg_bi;
#endif
#if SAVE_COMPRESSED
extern th_bit_output *sg_bo;
#endif
extern boolean savegame_error;

#endif
