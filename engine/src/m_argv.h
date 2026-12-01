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
//  Nil.
//

/**
 * @file
 * @brief Command-line arguments.
 */

#ifndef __M_ARGV__
#define __M_ARGV__

#include "doomtype.h"

//
// MISC
//
#if NO_USE_ARGS
static inline int M_CheckParm(const char *check)
{
    return 0;
}
static inline int M_CheckParmWithArgs(const char *check, int num_args)
{
    return 0;
}
#else
extern int myargc;
extern char **myargv;

/**
 * @brief Position of a command-line argument.
 *
 * Returns the position of the given parameter
 * in the arg list (0 if not found).
 *
 * @param check Argument, such as "-nomonsters".
 * @return Index in myargv, or 0 if absent.
 */
int M_CheckParm(const char *check);

/**
 * @brief Position of a command-line argument that has parameters.
 *
 * Same as M_CheckParm, but checks that num_args arguments are available
 * following the specified argument.
 *
 * @param check Argument.
 * @param num_args Number of parameters needed.
 * @return Index in myargv, or 0 if absent or too few parameters follow.
 */
int M_CheckParmWithArgs(const char *check, int num_args);

/**
 * @brief Expand a response file (@file) on the command line.
 */
void M_FindResponseFile(void);

// Get name of executable used to run this program:

/**
 * @brief Name of the program.
 *
 * @return File name without the directory.
 */
const char *M_GetExecutableName(void);
#endif
// Parameter has been specified?
static inline boolean M_ParmExists(const char *check)
{
    return M_CheckParm(check) != 0;
}

#endif
