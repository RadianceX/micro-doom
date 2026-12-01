/*

Copyright(C) 2005-2014 Simon Howard

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

*/

/**
 * @file
 * @brief Statistics dump of a finished game.
 */

#ifndef DOOM_STATDUMP_H
#define DOOM_STATDUMP_H

/**
 * @brief Remember the statistics of a finished level.
 *
 * @param stats Statistics of the level.
 */
void StatCopy(wbstartstruct_t *stats);

/**
 * @brief Write the statistics of the game.
 */
void StatDump(void);

#endif /* #ifndef DOOM_STATDUMP_H */
