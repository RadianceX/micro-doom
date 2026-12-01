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
// Dehacked I/O code (does all reads from dehacked files)
//

/**
 * @file
 * @brief Dehacked file input from a lump or a file.
 */

#ifndef DEH_IO_H
#define DEH_IO_H

#include "deh_defs.h"

/**
 * @brief Open a Dehacked file.
 *
 * @param filename File name.
 * @return Reading context, or NULL on failure.
 */
deh_context_t *DEH_OpenFile(const char *filename);

/**
 * @brief Open a Dehacked patch stored in a lump.
 *
 * @param lumpnum Lump number.
 * @return Reading context.
 */
deh_context_t *DEH_OpenLump(int lumpnum);

/**
 * @brief Close a Dehacked context.
 *
 * @param context Context to close.
 */
void DEH_CloseFile(deh_context_t *context);

/**
 * @brief Read one character.
 *
 * @param context Reading context.
 * @return The character, or -1 at the end.
 */
int DEH_GetChar(deh_context_t *context);

/**
 * @brief Read a line of text.
 *
 * @param context Reading context.
 * @param extended Allow BEX extended syntax (line continuation).
 * @return The line, or NULL at the end.
 */
char *DEH_ReadLine(deh_context_t *context, boolean extended);

/**
 * @brief Report an error in the patch being read.
 *
 * @param context Reading context.
 * @param msg printf format of the message.
 */
void DEH_Error(deh_context_t *context, const char *msg, ...) PRINTF_ATTR(2, 3);

/**
 * @brief Report a warning about the patch being read.
 *
 * @param context Reading context.
 * @param msg printf format of the message.
 */
void DEH_Warning(deh_context_t *context, const char *msg, ...) PRINTF_ATTR(2, 3);

/**
 * @brief Whether an error was reported on the context.
 *
 * @param context Reading context.
 * @return true if there was an error.
 */
boolean DEH_HadError(deh_context_t *context);

#endif /* #ifndef DEH_IO_H */
