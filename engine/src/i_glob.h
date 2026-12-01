//
// Copyright(C) 2018 Simon Howard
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
//	System specific file globbing interface.
//

/**
 * @file
 * @brief System specific file globbing interface.
 */

#ifndef __I_GLOB__
#define __I_GLOB__

#define GLOB_FLAG_NOCASE 0x01
#define GLOB_FLAG_SORTED 0x02

typedef struct glob_s glob_t;

/**
 * @brief Start a directory search for files matching a pattern.
 *
 * Start reading a list of file paths from the given directory which match
 * the given glob pattern. I_EndGlob() must be called on completion.
 *
 * @param directory Directory.
 * @param glob Pattern.
 * @param flags GLOB_FLAG_* flags.
 * @return Search handle.
 */
glob_t *I_StartGlob(const char *directory, const char *glob, int flags);

/**
 * @brief Start a directory search for files matching several patterns.
 *
 * Same as I_StartGlob but multiple glob patterns can be provided. The list
 * of patterns must be terminated with NULL.
 *
 * @param directory Directory.
 * @param flags GLOB_FLAG_* flags.
 * @param glob First pattern; further patterns follow, ending with NULL.
 * @return Search handle.
 */
glob_t *I_StartMultiGlob(const char *directory, int flags, const char *glob, ...);

/**
 * @brief End a directory search.
 *
 * Finish reading file list.
 *
 * @param glob Search handle.
 */
void I_EndGlob(glob_t *glob);

/**
 * @brief Next file found by a search.
 *
 * Read the name of the next globbed filename. NULL is returned if there
 * are no more found.
 *
 * @param glob Search handle.
 * @return File name, or NULL when there are no more.
 */
const char *I_NextGlob(glob_t *glob);

#endif
