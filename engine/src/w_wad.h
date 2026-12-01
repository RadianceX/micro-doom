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
//	WAD I/O functions.
//

/**
 * @file
 * @brief WAD I/O functions.
 */

#ifndef __W_WAD__
#define __W_WAD__

#include <stdio.h>

#include "doomtype.h"
#include "w_file.h"

//
// TYPES
//

//
// WADFILE I/O related stuff.
//

#if !USE_WHD
typedef struct lumpinfo_s lumpinfo_t;
#else
typedef uint32_t lumpinfo_t;
#endif

#if !USE_WHD
struct lumpinfo_s
{
#if !USE_MEMMAP_ONLY
    char name[8];
    wad_file_t *wad_file;
    int position;
    int size;
    void *cache;
#else
    const char *name;
    const void *mem;
    int size;
#endif
#if PRINT_TOUCHED_LUMPS
    int8_t touched;
#endif

    // Used for hash table lookups
#if DOOM_SMALL
    short next;
#else
    lumpindex_t next;
#endif
};
#endif

#if !USE_WHD
extern lumpinfo_t **lumpinfo;
static inline should_be_const lumpinfo_t *lump_info(int lump)
{
    return lumpinfo[lump];
}
#else
extern const lumpinfo_t *lump_offsets;
static inline const lumpinfo_t *lump_info(int lump)
{
    return &lump_offsets[lump];
}
#endif
extern unsigned int numlumps;

/**
 * @brief Add a WAD file.
 *
 * @param filename File name.
 * @return The file, or NULL on failure.
 */
wad_file_t *W_AddFile(const char *filename);

/**
 * @brief Reload the directories of the WAD files.
 */
void W_Reload(void);

/**
 * @brief Number of a lump.
 *
 * @param name Lump name.
 * @return Lump number, or -1 if there is no such lump.
 */
lumpindex_t W_CheckNumForName(const char *name);

/**
 * @brief Number of a lump; error if there is none.
 *
 * @param name Lump name.
 * @return Lump number.
 */
lumpindex_t W_GetNumForName(const char *name);

/**
 * @brief Length of a lump.
 *
 * @param lump Lump number.
 * @return Length in bytes.
 */
int W_LumpLength(lumpindex_t lump);

/**
 * @brief Read a lump.
 *
 * @param lump Lump number.
 * @param dest Destination.
 */
void W_ReadLump(lumpindex_t lump, void *dest);

#if USE_MEMMAP_ONLY
extern const uint8_t *whd_map_base;
static inline should_be_const uint8_t *lump_data(const lumpinfo_t *lump)
{
#if !USE_WHD
    return (const uint8_t *)lump->mem;
#else
    return whd_map_base + ((*lump) & 0xffffffu);
#endif
}
#endif

static inline should_be_const void *W_CacheLumpNum(lumpindex_t lumpnum, int tag)
{
    return lump_data(lump_info(lumpnum));
}

/**
 * @brief Lump data in the zone; load if needed.
 *
 * @param name Lump name.
 * @param tag Zone purge tag.
 * @return The data.
 */
should_be_const void *W_CacheLumpName(const char *name, int tag);

/**
 * @brief Build the hash table of the lump names.
 */
void W_GenerateHashTable(void);

/**
 * @brief Hash of a lump name.
 *
 * @param s Name.
 * @return Hash.
 */
extern unsigned int W_LumpNameHash(const char *s);

/**
 * @brief Allow the zone to free a cached lump.
 *
 * @param lump Lump number.
 */
void W_ReleaseLumpNum(lumpindex_t lump);

/**
 * @brief Allow the zone to free a cached lump.
 *
 * @param name Lump name.
 */
void W_ReleaseLumpName(const char *name);

/**
 * @brief Name of the file that holds a lump.
 *
 * @param lump Lump.
 * @return File name.
 */
const char *W_WadNameForLump(const lumpinfo_t *lump);

/**
 * @brief Whether a lump is from the IWAD.
 *
 * @param lump Lump.
 * @return true if it is.
 */
boolean W_IsIWADLump(const lumpinfo_t *lump);

#endif
