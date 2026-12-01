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
// 	The status bar widget code.
//

/**
 * @file
 * @brief The status bar widget code.
 */

#ifndef __STLIB__
#define __STLIB__

// We are referring to patches.
#include "r_defs.h"

//
// Typedefs of widgets
//

// Number widget

typedef struct
{
    // upper right-hand corner
    //  of the number (right-justified)
    isb_int16_t x;
    isb_int16_t y;

    // max # of digits in number
    isb_int8_t width;

    // pointer to current value
    int *num;

    // pointer to boolean stating
    //  whether to update number
    boolean *on;

    vpatch_sequence_t p;
    int16_t cached;

} st_number_t;

// Percent widget ("child" of number widget,
//  or, more precisely, contains a number widget.)
typedef struct
{
    // number information
    st_number_t n;

    // percent sign graphic
    vpatch_handle_small_t p;

} st_percent_t;

// Multiple Icon widget
typedef struct
{
    // center-justified location of icons
    isb_int16_t x;
    isb_int16_t y;

    // pointer to current icon
    isb_int8_t *inum;

    // pointer to boolean stating
    //  whether to update icon
    boolean *on;

    // list of icons
    vpatch_handle_small_t *p;

    int8_t cached;

} st_multicon_t;

// Binary Icon widget

typedef struct
{
    // center-justified location of icon
    isb_uint8_t x;
    isb_uint8_t y;
    vpatch_handle_small_t p; // icon

    // pointer to current icon status
    boolean *val;

    // pointer to boolean
    //  stating whether to update icon
    boolean *on;

    int8_t cached;

} st_binicon_t;

//
// Widget creation, access, and update routines
//

/**
 * @brief Initialize the status bar widget library.
 *
 * Initializes widget library.
 * More precisely, initialize STMINUS,
 *  everything else is done somewhere else.
 */
void STlib_init(void);

/**
 * @brief Initialize a number widget.
 *
 * Number widget routines
 *
 * @param n Widget.
 * @param x Right edge.
 * @param y Top.
 * @param pl Digit patches.
 * @param num Value to show.
 * @param on Visibility flag.
 * @param width Maximum number of digits.
 */
void STlib_initNum(st_number_t *n, int x, int y, vpatch_sequence_t pl, int *num, boolean *on,
                   int width);

/**
 * @brief Draw a number widget.
 *
 * @param n Widget.
 * @param refresh Draw even if unchanged.
 */
void STlib_updateNum(st_number_t *n, boolean refresh);

/**
 * @brief Initialize a percentage widget.
 *
 * Percent widget routines
 *
 * @param p Widget.
 * @param x Right edge.
 * @param y Top.
 * @param pl Digit patches.
 * @param num Value to show.
 * @param on Visibility flag.
 * @param percent Percent sign patch.
 */
void STlib_initPercent(st_percent_t *p, int x, int y, vpatch_sequence_t pl, int *num, boolean *on,
                       vpatch_handle_small_t percent);

/**
 * @brief Draw a percentage widget.
 *
 * @param per Widget.
 * @param refresh Draw even if unchanged.
 */
void STlib_updatePercent(st_percent_t *per, int refresh);

/**
 * @brief Initialize an icon widget that shows one of several icons.
 *
 * Multiple Icon widget routines
 *
 * @param mi Widget.
 * @param x Left.
 * @param y Top.
 * @param il Icons.
 * @param inum Index of the icon to show.
 * @param on Visibility flag.
 */
void STlib_initMultIcon(st_multicon_t *mi, int x, int y, vpatch_handle_small_t *il,
                        isb_int8_t *inum, boolean *on);

/**
 * @brief Draw an icon widget.
 *
 * @param mi Widget.
 * @param refresh Draw even if unchanged.
 */
void STlib_updateMultIcon(st_multicon_t *mi, boolean refresh);

// Binary Icon widget routines

/**
 * @brief Initialize an on/off icon widget.
 *
 * @param b Widget.
 * @param x Left.
 * @param y Top.
 * @param i Icon.
 * @param val Whether the icon is shown.
 * @param on Visibility flag.
 */
void STlib_initBinIcon(st_binicon_t *b, int x, int y, vpatch_handle_small_t i, boolean *val,
                       boolean *on);

/**
 * @brief Draw an on/off icon widget.
 *
 * @param bi Widget.
 * @param refresh Draw even if unchanged.
 */
void STlib_updateBinIcon(st_binicon_t *bi, boolean refresh);

#endif
