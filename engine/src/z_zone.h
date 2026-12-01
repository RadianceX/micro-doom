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
//      Zone Memory Allocation, perhaps NeXT ObjectiveC inspired.
//	Remark: this was the only stuff that, according
//	 to John Carmack, might have been useful for
//	 Quake.
//

/**
 * @file
 * @brief Zone Memory Allocation, perhaps NeXT ObjectiveC inspired.
 */

#ifndef __Z_ZONE__
#define __Z_ZONE__

#include <stdio.h>

//
// ZONE MEMORY
// PU - purge tags.

enum
{
    PU_STATIC = 1, // static entire execution time
    PU_SOUND,      // static while playing
    PU_MUSIC,      // static while playing
    PU_FREE,       // a free block
    PU_LEVEL,      // static until level exited
    PU_LEVSPEC,    // a special thinker in a level

    // Tags >= PU_PURGELEVEL are purgable whenever needed.

    PU_PURGELEVEL,
    PU_CACHE,

    // Total number of different tag types

    PU_NUM_TAGS
};

/**
 * @brief Initialize the zone memory.
 */
void Z_Init(void);
#if !NO_Z_MALLOC_USER_PTR
/**
 * @brief Allocate zone memory.
 *
 * @param size Size in bytes.
 * @param tag Purge tag.
 * @param ptr Pointer that is cleared when the block is purged, or NULL.
 * @return The block.
 */
void *Z_Malloc(int size, int tag, void *ptr);
#else
#include <assert.h>
/**
 * @brief Allocate zone memory that has no owner pointer.
 *
 * @param size Size in bytes.
 * @param tag Purge tag.
 * @return The block.
 */
void *Z_MallocNoUser(int size, int tag);
#define Z_Malloc(s, t, p)        \
    ({                           \
        static_assert(!(p), ""); \
        Z_MallocNoUser(s, t);    \
    })
#endif
/**
 * @brief Free a zone block.
 *
 * @param ptr Block.
 */
void Z_Free(void *ptr);

/**
 * @brief Free the blocks of a range of tags.
 *
 * @param lowtag Lowest tag.
 * @param hightag Highest tag.
 */
void Z_FreeTags(int lowtag, int hightag);

/**
 * @brief Print the heap blocks of a tag range.
 *
 * @param lowtag Lowest tag.
 * @param hightag Highest tag.
 */
void Z_DumpHeap(int lowtag, int hightag);

/**
 * @brief Write the heap blocks to a file.
 *
 * @param f File.
 */
void Z_FileDumpHeap(FILE *f);

/**
 * @brief Check the heap for errors; error if it is corrupt.
 */
void Z_CheckHeap(void);

/**
 * @brief Change the tag of a block.
 *
 * @param ptr Block.
 * @param tag New tag.
 * @param file Source file of the caller.
 * @param line Source line of the caller.
 */
void Z_ChangeTag2(void *ptr, int tag, const char *file, int line);

/**
 * @brief Change the owner pointer of a block.
 *
 * @param ptr Block.
 * @param user New owner pointer.
 */
void Z_ChangeUser(void *ptr, void **user);

/**
 * @brief Free memory in the zone, including purgable blocks.
 *
 * @return Bytes.
 */
int Z_FreeMemory(void);

/**
 * @brief Size of the zone.
 *
 * @return Bytes.
 */
unsigned int Z_ZoneSize(void);

#if Z_MALOOC_EXTRA_DATA
/**
 * @brief Extra data byte in the header of a zone block.
 *
 * @param ptr Block.
 * @return Pointer to the byte.
 */
unsigned char *Z_ObjectExtra(void *ptr);
#endif
//
// This is used to get the local FILE:LINE info from CPP
// prior to really call the function in question.
//
#define Z_ChangeTag(p, t) Z_ChangeTag2((p), (t), __FILE__, __LINE__)

#endif
