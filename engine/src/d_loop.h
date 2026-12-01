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
//	Main loop stuff.
//

/**
 * @file
 * @brief Main loop stuff.
 */

#ifndef __D_LOOP__
#define __D_LOOP__

#include "net_defs.h"

// Callback function invoked while waiting for the netgame to start.
// The callback is invoked when new players are ready. The callback
// should return true, or return false to abort startup.

typedef boolean (*netgame_startup_callback_t)(int ready_players, int num_players);

typedef struct
{
    // Read events from the event queue, and process them.

    void (*ProcessEvents)();

    // Given the current input state, fill in the fields of the specified
    // ticcmd_t structure with data for a new tic.

    void (*BuildTiccmd)(ticcmd_t *cmd, int maketic);

    // Advance the game forward one tic, using the specified player input.

    void (*RunTic)(ticcmd_t *cmds, boolean *ingame);

    // Run the menu (runs independently of the game).

    void (*RunMenu)();
} loop_interface_t;

/**
 * @brief Register the callbacks of the main loop.
 *
 * Register callback functions for the main loop code to use.
 *
 * @param i Callback table.
 */
void D_RegisterLoopCallbacks(loop_interface_t *i);

/**
 * @brief Build new tic commands and exchange them with the other nodes.
 *
 * Create any new ticcmds and broadcast to other players.
 */
void NetUpdate(void);

/**
 * @brief Leave the network game.
 *
 * Broadcasts special packets to other players
 *  to notify of game exit
 */
void D_QuitNetGame(void);

/**
 * @brief Run as many game tics as are ready.
 *
 * ? how many ticks to run?
 */
void TryRunTics(void);

/**
 * @brief Start the game loop timing.
 *
 * Called at start of game loop to initialize timers
 */
void D_StartGameLoop(void);

// Initialize networking code and connect to server.

/**
 * @brief Initialize the network game.
 *
 * @param connect_data Connection data of this node.
 * @return true if a network game was started.
 */
boolean D_InitNetGame(net_connect_data_t *connect_data);

// Start game with specified settings. The structure will be updated
// with the actual settings for the game.

/**
 * @brief Start a network game with the given settings.
 *
 * @param settings Game settings.
 * @param callback Called with progress while waiting.
 */
void D_StartNetGame(net_gamesettings_t *settings, netgame_startup_callback_t callback);

extern boolean singletics;
extern int gametic;
extern isb_int8_t ticdup;

/**
 * @brief Warn when a recorded demo would not play in the original game.
 *
 * Check if it is permitted to record a demo with a non-vanilla feature.
 *
 * @param conditional Whether the feature is in use.
 * @param feature Name of the feature.
 * @return The value of conditional.
 */
boolean D_NonVanillaRecord(boolean conditional, const char *feature);

/**
 * @brief Warn when a demo uses a feature that the original game lacks.
 *
 * Check if it is permitted to play back a demo with a non-vanilla feature.
 *
 * @param conditional Whether the feature is in use.
 * @param lumpnum Lump of the demo.
 * @param feature Name of the feature.
 * @return The value of conditional.
 */
boolean D_NonVanillaPlayback(boolean conditional, int lumpnum, const char *feature);

// The complete set of data for a particular tic.
typedef struct
{
    ticcmd_t cmds[NET_MAXPLAYERS];
} ticcmd_set_t;

#if USE_PICO_NET
/**
 * @brief Reset the tic counters and mark the Pico network game as connected.
 *
 * setup game loop for piconet play
 */
void D_StartPicoNetGame();
extern ticcmd_set_t ticdata[BACKUPTICS]; // we share the ticdata with piconet
#endif
#endif
