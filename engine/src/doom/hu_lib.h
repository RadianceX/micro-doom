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
// DESCRIPTION:  none
//

/**
 * @file
 * @brief Heads-up display widgets: text lines and input lines.
 */

#ifndef __HULIB__
#define __HULIB__

// We are referring to patches.
#include "r_defs.h"

// font stuff
#define HU_CHARERASE KEY_BACKSPACE

#define HU_MAXLINES      4
#define HU_MAXLINELENGTH 80

//
// Typedefs of widgets
//

// Text Line widget
//  (parent of Scrolling Text and Input Text widgets)
typedef struct
{
    // left-justified position of scrolling text window
    int x;
    int y;

    vpatch_sequence_t f;          // font
    int sc;                       // start character
    char l[HU_MAXLINELENGTH + 1]; // line of text
    int len;                      // current line length

    // whether this line needs to be udpated
    int needsupdate;

} hu_textline_t;

// Scrolling Text window widget
//  (child of Text Line widget)
typedef struct
{
    hu_textline_t l[HU_MAXLINES]; // text lines to draw
    int h;                        // height in lines
    int cl;                       // current line number

    // pointer to boolean stating whether to update window
    boolean *on;
    boolean laston; // last value of *->on.

} hu_stext_t;

// Input Text Line widget
//  (child of Text Line widget)
typedef struct
{
    hu_textline_t l; // text line to input on

    // left margin past which I am not to delete characters
    int lm;

    // pointer to boolean stating whether to update window
    boolean *on;
    boolean laston; // last value of *->on;

} hu_itext_t;

//
// Widget creation, access, and update routines
//

/**
 * @brief Initialize the heads-up display library.
 *
 * initializes heads-up widget library
 */
void HUlib_init(void);

//
// textline code
//

/**
 * @brief Empty a text line.
 *
 * clear a line of text
 *
 * @param t Text line.
 */
void HUlib_clearTextLine(hu_textline_t *t);

/**
 * @brief Initialize a text line.
 *
 * @param t Text line.
 * @param x Left position.
 * @param y Top position.
 * @param f Font.
 * @param sc Character that maps to the first font patch.
 */
void HUlib_initTextLine(hu_textline_t *t, int x, int y, vpatch_sequence_t f, int sc);

/**
 * @brief Append a character to a text line.
 *
 * returns success
 *
 * @param t Text line.
 * @param ch Character.
 * @return true if the character fitted.
 */
boolean HUlib_addCharToTextLine(hu_textline_t *t, char ch);

/**
 * @brief Remove the last character of a text line.
 *
 * returns success
 *
 * @param t Text line.
 * @return true if a character was removed.
 */
boolean HUlib_delCharFromTextLine(hu_textline_t *t);

/**
 * @brief Draw a text line.
 *
 * draws tline
 *
 * @param l Text line.
 * @param drawcursor Draw the cursor after the text.
 */
void HUlib_drawTextLine(hu_textline_t *l, boolean drawcursor);

/**
 * @brief Restore the background behind a text line.
 *
 * erases text line
 *
 * @param l Text line.
 */
void HUlib_eraseTextLine(hu_textline_t *l);

//
// Scrolling Text window widget routines
//

/**
 * @brief Initialize a scrolling text.
 *
 * ?
 *
 * @param s Scrolling text.
 * @param x Left position.
 * @param y Top position.
 * @param h Number of lines.
 * @param font Font.
 * @param startchar Character that maps to the first font patch.
 * @param on Flag that shows whether the text is visible.
 */
void HUlib_initSText(hu_stext_t *s, int x, int y, int h, vpatch_sequence_t font, int startchar,
                     boolean *on);

/**
 * @brief Scroll up and start a new line.
 *
 * add a new line
 *
 * @param s Scrolling text.
 */
void HUlib_addLineToSText(hu_stext_t *s);

/**
 * @brief Add a message as a new line.
 *
 * ?
 *
 * @param s Scrolling text.
 * @param prefix Text in front of the message, or NULL.
 * @param msg Message.
 */
void HUlib_addMessageToSText(hu_stext_t *s, const char *prefix, const char *msg);

/**
 * @brief Draw a scrolling text.
 *
 * draws stext
 *
 * @param s Scrolling text.
 */
void HUlib_drawSText(hu_stext_t *s);

/**
 * @brief Restore the background behind a scrolling text.
 *
 * erases all stext lines
 *
 * @param s Scrolling text.
 */
void HUlib_eraseSText(hu_stext_t *s);

/**
 * @brief Initialize an input text.
 *
 * Input Text Line widget routines
 *
 * @param it Input text.
 * @param x Left position.
 * @param y Top position.
 * @param font Font.
 * @param startchar Character that maps to the first font patch.
 * @param on Flag that shows whether the text is visible.
 */
void HUlib_initIText(hu_itext_t *it, int x, int y, vpatch_sequence_t font, int startchar,
                     boolean *on);

/**
 * @brief Remove the last character of an input text.
 *
 * enforces left margin
 *
 * @param it Input text.
 */
void HUlib_delCharFromIText(hu_itext_t *it);

/**
 * @brief Empty the line of an input text.
 *
 * enforces left margin
 *
 * @param it Input text.
 */
void HUlib_eraseLineFromIText(hu_itext_t *it);

/**
 * @brief Reset an input text to its prefix.
 *
 * resets line and left margin
 *
 * @param it Input text.
 */
void HUlib_resetIText(hu_itext_t *it);

/**
 * @brief Set the prefix of an input text.
 *
 * left of left-margin
 *
 * @param it Input text.
 * @param str Prefix.
 */
void HUlib_addPrefixToIText(hu_itext_t *it, char *str);

/**
 * @brief Enter a character into an input text.
 *
 * whether eaten
 *
 * @param it Input text.
 * @param ch Character.
 * @return true if the character was used.
 */
boolean HUlib_keyInIText(hu_itext_t *it, unsigned char ch);

/**
 * @brief Draw an input text.
 *
 * @param it Input text.
 */
void HUlib_drawIText(hu_itext_t *it);

/**
 * @brief Restore the background behind an input text.
 *
 * erases all itext lines
 *
 * @param it Input text.
 */
void HUlib_eraseIText(hu_itext_t *it);

#endif
