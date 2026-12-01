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
//   Menu widget stuff, episode selection and such.
//

/**
 * @file
 * @brief Menus: selection, options, episode and skill screens.
 */

#ifndef __M_MENU__
#define __M_MENU__

#include "d_event.h"

/**
 * @brief Handle an input event of the menu.
 *
 * MENUS
 *
 * Called by main loop,
 * saves config file and calls I_Quit when user exits.
 * Even when the menu is not displayed,
 * this can resize the view and change game parameters.
 * Does all the real work of the menu interaction.
 *
 * @param ev Input event.
 * @return true if the event was used.
 */
boolean M_Responder(event_t *ev);

/**
 * @brief Update the menu by one tic.
 *
 * Called by main loop,
 * only used for menu (skull cursor) animation.
 */
void M_Ticker(void);

/**
 * @brief Draw the menu.
 *
 * Called by main loop,
 * draws the menus directly into the screen buffer.
 */
void M_Drawer(void);

/**
 * @brief Initialize the menu.
 *
 * Called by D_DoomMain,
 * loads the config file.
 */
void M_Init(void);

/**
 * @brief Open the main menu.
 *
 * Called by intro code to force menu up upon a keypress,
 * does nothing if menu is already up.
 */
void M_StartControlPanel(void);

/**
 * @brief Whether there is a menu to go back to.
 *
 * @return true if there is a previous menu.
 */
boolean M_HasPreviousMenu(void);

/**
 * @brief Show a message box.
 *
 * @param string Message text.
 * @param routine Called with the answer key, or NULL.
 * @param input true if the message waits for a y/n answer.
 */
void M_StartMessage(const char *string, boolean (*routine)(int), boolean input);

/**
 * @brief Show a message box with a second text.
 *
 * @param string Message text.
 * @param routine Called with the answer key, or NULL.
 * @param input true if the message waits for a y/n answer.
 * @param string2 Second text.
 */
void M_StartMessage2(const char *string, boolean (*routine)(int), boolean input,
                     const char *string2);
#if !NO_USE_SAVE
/**
 * @brief Save the game from the menu.
 *
 * @param choice Selected save slot.
 */
void M_SaveGame(int choice);
#endif
/**
 * @brief Close all menus.
 */
void M_ClearMenus(void);

/**
 * @brief Close the message box.
 *
 * Dismiss a pending message box without running its response routine.
 */
void M_ClearMessage(void);

extern uint8_t inhelpscreens;
extern isb_int8_t detailLevel;
extern isb_int8_t screenblocks;
extern boolean menuactive;

#endif
