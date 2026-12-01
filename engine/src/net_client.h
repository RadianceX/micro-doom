//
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
// Network client code
//

/**
 * @file
 * @brief Network client.
 */

#ifndef NET_CLIENT_H
#define NET_CLIENT_H

#include "doomtype.h"
#include "d_ticcmd.h"
#include "sha1.h"
#include "net_defs.h"

#if !NO_USE_NET
/**
 * @brief Connect to a server.
 *
 * @param addr Server address.
 * @param data Data about this client.
 * @return true on success.
 */
boolean NET_CL_Connect(net_addr_t *addr, net_connect_data_t *data);

/**
 * @brief Disconnect from the server.
 */
void NET_CL_Disconnect(void);

/**
 * @brief Run the network client.
 */
void NET_CL_Run(void);

/**
 * @brief Initialize the network client.
 */
void NET_CL_Init(void);

/**
 * @brief Ask the server to start the game.
 */
void NET_CL_LaunchGame(void);

/**
 * @brief Start the game with the given settings.
 *
 * @param settings Game settings.
 */
void NET_CL_StartGame(net_gamesettings_t *settings);

/**
 * @brief Send a tic command to the server.
 *
 * @param ticcmd Command.
 * @param maketic Tic number.
 */
void NET_CL_SendTiccmd(ticcmd_t *ticcmd, int maketic);

/**
 * @brief Get the game settings of the server.
 *
 * @param _settings Receives the settings.
 * @return true if settings are available.
 */
boolean NET_CL_GetSettings(net_gamesettings_t *_settings);

/**
 * @brief Initialize the network code.
 */
void NET_Init(void);

/**
 * @brief Register the network settings as configuration variables.
 */
void NET_BindVariables(void);

extern boolean net_client_connected;
extern boolean net_client_received_wait_data;
extern net_waitdata_t net_client_wait_data;
extern char *net_client_reject_reason;
extern boolean net_waiting_for_launch;
extern const char *net_player_name;

extern sha1_digest_t net_server_wad_sha1sum;
extern sha1_digest_t net_server_deh_sha1sum;
extern unsigned int net_server_is_freedoom;
extern sha1_digest_t net_local_wad_sha1sum;
extern sha1_digest_t net_local_deh_sha1sum;
extern unsigned int net_local_is_freedoom;

#elif !USE_PICO_NET
extern boolean net_client_connected;
#endif
extern boolean drone;

#endif /* #ifndef NET_CLIENT_H */
