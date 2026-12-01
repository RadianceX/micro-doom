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
// Network server code
//

/**
 * @file
 * @brief Network server.
 */

#ifndef NET_SERVER_H
#define NET_SERVER_H

// initialize server and wait for connections

/**
 * @brief Initialize the network server.
 */
void NET_SV_Init(void);

// run server: check for new packets received etc.

/**
 * @brief Run the network server.
 */
void NET_SV_Run(void);

// Shut down the server
// Blocks until all clients disconnect, or until a 5 second timeout

/**
 * @brief Shut the network server down.
 */
void NET_SV_Shutdown(void);

// Add a network module to the context used by the server

/**
 * @brief Add a network module to the server.
 *
 * @param module Module.
 */
void NET_SV_AddModule(net_module_t *module);

// Register server with master server.

/**
 * @brief Register the server with the master.
 */
void NET_SV_RegisterWithMaster(void);

#endif /* #ifndef NET_SERVER_H */
