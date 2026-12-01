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
//   Duh.
//

/**
 * @file
 * @brief Game logic interface.
 */

#ifndef __G_GAME__
#define __G_GAME__

#include "doomdef.h"
#include "d_event.h"
#include "d_ticcmd.h"

//
// GAME
//
/**
 * @brief Spawn a player at a deathmatch start.
 *
 * @param playernum Player number.
 */
void G_DeathMatchSpawnPlayer(int playernum);

/**
 * @brief Start a new game immediately.
 *
 * @param skill Skill level.
 * @param episode Episode number.
 * @param map Map number.
 */
void G_InitNew(skill_t skill, int episode, int map);

/**
 * @brief Start a new game at the next tic.
 *
 * Can be called by the startup code or M_Responder.
 * A normal game starts at map 1,
 * but a warp test can start elsewhere
 *
 * @param skill Skill level.
 * @param episode Episode number.
 * @param map Map number.
 * @param net true for a network game.
 */
void G_DeferedInitNew(skill_t skill, int episode, int map, boolean net);

/**
 * @brief Play a demo at the next tic.
 *
 * @param demo Lump name of the demo.
 */
void G_DeferedPlayDemo(const char *demo);

/**
 * @brief Request loading a saved game.
 *
 * Can be called by the startup code or M_Responder,
 * calls P_SetupLevel or W_EnterWorld.
 *
 * @param name Name of the save file.
 */
void G_LoadGame(char *name);

/**
 * @brief Load the saved game that was requested.
 */
void G_DoLoadGame(void);

/**
 * @brief Request saving the game.
 *
 * Called by M_Responder.
 *
 * @param slot Save slot.
 * @param description Description of the save.
 */
void G_SaveGame(int slot, char *description);

#if !NO_DEMO_RECORDING
/**
 * @brief Start recording a demo.
 *
 * Only called by startup code.
 *
 * @param name Name of the demo file.
 */
void G_RecordDemo(char *name);

/**
 * @brief Write the header of the demo being recorded.
 */
void G_BeginRecording(void);
#endif

/**
 * @brief Play a demo.
 *
 * @param name Lump name of the demo.
 */
void G_PlayDemo(char *name);

/**
 * @brief Play a demo as fast as possible and report the time.
 *
 * @param name Lump name of the demo.
 */
void G_TimeDemo(char *name);

/**
 * @brief End the demo that is playing or recording.
 *
 * @return true if a demo was playing and has ended.
 */
boolean G_CheckDemoStatus(void);

/**
 * @brief Finish the level; go to the next map.
 */
void G_ExitLevel(void);

/**
 * @brief Finish the level; go to the secret map.
 */
void G_SecretExitLevel(void);

/**
 * @brief Leave the intermission screen.
 */
void G_WorldDone(void);

// Read current data from inputs and build a player movement command.

/**
 * @brief Read the player input into a tic command.
 *
 * @param cmd Receives the command.
 * @param maketic Number of the tic the command is for.
 */
void G_BuildTiccmd(ticcmd_t *cmd, int maketic);

/**
 * @brief Run one game tic of the current game state.
 */
void G_Ticker(void);

/**
 * @brief Handle an input event of the game.
 *
 * @param ev Input event.
 * @return true if the event was used.
 */
boolean G_Responder(event_t *ev);

/**
 * @brief Request a screenshot.
 */
void G_ScreenShot(void);

/**
 * @brief Draw the box that tests the mouse speed.
 */
void G_DrawMouseSpeedBox(void);

/**
 * @brief Version code of the original executable that is emulated.
 *
 * @return Version code, such as 109.
 */
int G_VanillaVersionCode(void);

extern isb_int8_t vanilla_savegame_limit;
extern isb_int8_t vanilla_demo_limit;

#endif
