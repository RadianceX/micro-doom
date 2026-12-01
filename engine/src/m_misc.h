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
//      Miscellaneous.
//

/**
 * @file
 * @brief Miscellaneous functions: files, strings and formatting.
 */

#ifndef __M_MISC__
#define __M_MISC__

#include <stdio.h>
#include <stdarg.h>

#include "doomtype.h"

#if !NO_FILE_ACCESS
/**
 * @brief Write a file.
 *
 * @param name File name.
 * @param source Data.
 * @param length Length in bytes.
 * @return true on success.
 */
boolean M_WriteFile(const char *name, const void *source, int length);

/**
 * @brief Read a file into zone memory.
 *
 * @param name File name.
 * @param buffer Receives the data.
 * @return Length in bytes.
 */
int M_ReadFile(const char *name, byte **buffer);

/**
 * @brief Create a directory.
 *
 * @param dir Directory.
 */
void M_MakeDirectory(const char *dir);

/**
 * @brief Name of a temporary file.
 *
 * @param s File name.
 * @return Path; free it with free().
 */
char *M_TempFile(const char *s);

/**
 * @brief Whether a file exists.
 *
 * @param file File name.
 * @return true if it exists.
 */
boolean M_FileExists(const char *file);

/**
 * @brief Find a file ignoring case.
 *
 * @param file File name.
 * @return Name as found; free it with free(), NULL if there is none.
 */
char *M_FileCaseExists(const char *file);

/**
 * @brief Length of an open file.
 *
 * @param handle File.
 * @return Length in bytes.
 */
long M_FileLength(FILE *handle);

/**
 * @brief Directory part of a path.
 *
 * @param path Path.
 * @return The directory; free it with free().
 */
char *M_DirName(const char *path);

/**
 * @brief File name part of a path.
 *
 * @param path Path.
 * @return The file name.
 */
const char *M_BaseName(const char *path);

/**
 * @brief Name of a file without directory and extension.
 *
 * @param path Path.
 * @param dest Receives up to 8 upper case characters.
 */
void M_ExtractFileBase(const char *path, char *dest);
#endif
/**
 * @brief Parse an integer.
 *
 * @param str Text, decimal or hexadecimal.
 * @param result Receives the value.
 * @return true on success.
 */
boolean M_StrToInt(const char *str, int *result);

/**
 * @brief Convert text to upper case.
 *
 * @param text Text; changed in place.
 */
void M_ForceUppercase(char *text);

/**
 * @brief Convert text to lower case.
 *
 * @param text Text; changed in place.
 */
void M_ForceLowercase(char *text);

/**
 * @brief Find text ignoring case.
 *
 * @param haystack Text to search in.
 * @param needle Text to find.
 * @return Position of the match, or NULL.
 */
const char *M_StrCaseStr(const char *haystack, const char *needle);

/**
 * @brief Copy a string.
 *
 * @param orig String.
 * @return New copy; free it with free().
 */
char *M_StringDuplicate(const char *orig);

/**
 * @brief Copy a string with a size limit.
 *
 * @param dest Destination.
 * @param src Source.
 * @param dest_size Size of the destination.
 * @return true if the whole string fitted.
 */
boolean M_StringCopy(char *dest, const char *src, size_t dest_size);

/**
 * @brief Append a string with a size limit.
 *
 * @param dest Destination.
 * @param src Text to append.
 * @param dest_size Size of the destination.
 * @return true if the whole string fitted.
 */
boolean M_StringConcat(char *dest, const char *src, size_t dest_size);

/**
 * @brief Replace the matches of a text in a string.
 *
 * @param haystack String.
 * @param needle Text to replace.
 * @param replacement New text.
 * @return New string; free it with free().
 */
char *M_StringReplace(const char *haystack, const char *needle, const char *replacement);

/**
 * @brief Join strings.
 *
 * @param s First string; further strings follow, ending with NULL.
 * @return New string; free it with free().
 */
char *M_StringJoin(const char *s, ...);

/**
 * @brief Whether a string starts with a prefix.
 *
 * @param s String.
 * @param prefix Prefix.
 * @return true if it does.
 */
boolean M_StringStartsWith(const char *s, const char *prefix);

/**
 * @brief Whether a string ends with a suffix.
 *
 * @param s String.
 * @param suffix Suffix.
 * @return true if it does.
 */
boolean M_StringEndsWith(const char *s, const char *suffix);

/**
 * @brief Portable vsnprintf that always terminates the buffer.
 *
 * @param buf Buffer.
 * @param buf_len Size of the buffer.
 * @param s Format.
 * @param args Arguments.
 * @return Number of characters written.
 */
int M_vsnprintf(char *buf, size_t buf_len, const char *s, va_list args);

/**
 * @brief Portable snprintf that always terminates the buffer.
 *
 * @param buf Buffer.
 * @param buf_len Size of the buffer.
 * @param s Format.
 * @return Number of characters written.
 */
int M_snprintf(char *buf, size_t buf_len, const char *s, ...) PRINTF_ATTR(3, 4);

/**
 * @brief Convert text from the DOS code page to UTF-8.
 *
 * @param ansi Text.
 * @return New string; free it with free().
 */
char *M_OEMToUTF8(const char *ansi);

#endif
