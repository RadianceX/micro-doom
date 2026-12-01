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
// Handles merging of PWADs, similar to deutex's -merge option
//
// Ideally this should work exactly the same as in deutex, but trying to
// read the deutex source code made my brain hurt.
//

/**
 * @file
 * @brief Merging of PWADs.
 */

#ifndef W_MERGE_H
#define W_MERGE_H

#define W_NWT_MERGE_SPRITES 0x1
#define W_NWT_MERGE_FLATS   0x2

// Add a new WAD and merge it into the main directory

/**
 * @brief Merge a PWAD into the loaded WADs.
 *
 * @param filename File name.
 */
void W_MergeFile(const char *filename);

// NWT-style merging

/**
 * @brief Merge a PWAD using the NWT rules.
 *
 * @param filename File name.
 * @param flags W_NWT_MERGE_* flags.
 */
void W_NWTMergeFile(const char *filename, int flags);

// Acts the same as NWT's "-merge" option.

/**
 * @brief Merge a PWAD that is named with -merge.
 *
 * @param filename File name.
 */
void W_NWTDashMerge(const char *filename);

// Debug function that prints the WAD directory.

/**
 * @brief Print the lump directory.
 */
void W_PrintDirectory(void);

#endif /* #ifndef W_MERGE_H */
