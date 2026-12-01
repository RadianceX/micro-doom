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
// DESCRIPTION:
//     Querying servers to find their current status.
//

/**
 * @file
 * @brief Querying servers to find their current status.
 */

#ifndef NET_QUERY_H
#define NET_QUERY_H

#include "net_defs.h"

typedef void (*net_query_callback_t)(net_addr_t *addr, net_querydata_t *querydata,
                                     unsigned int ping_time, void *user_data);

/**
 * @brief Start a query of the servers on the local network.
 *
 * @return Non-zero on success.
 */
extern int NET_StartLANQuery(void);

/**
 * @brief Start a query of the master server.
 *
 * @return Non-zero on success.
 */
extern int NET_StartMasterQuery(void);

/**
 * @brief Query the servers on the local network.
 */
extern void NET_LANQuery(void);

/**
 * @brief Query the master server.
 */
extern void NET_MasterQuery(void);

/**
 * @brief Query one server.
 *
 * @param addr Server address.
 */
extern void NET_QueryAddress(char *addr);

/**
 * @brief Find a server on the local network.
 *
 * @return Its address, or NULL.
 */
extern net_addr_t *NET_FindLANServer(void);

/**
 * @brief Process the query and report the servers found.
 *
 * @param callback Called for each server.
 * @param user_data Passed to the callback.
 * @return Non-zero while the query is running.
 */
extern int NET_Query_Poll(net_query_callback_t callback, void *user_data);

/**
 * @brief Resolve the address of the master server.
 *
 * @param context Context.
 * @return The address.
 */
extern net_addr_t *NET_Query_ResolveMaster(net_context_t *context);

/**
 * @brief Register with the master server.
 *
 * @param master_addr Address of the master.
 */
extern void NET_Query_AddToMaster(net_addr_t *master_addr);

/**
 * @brief Check whether registration finished.
 *
 * @param result Receives whether it succeeded.
 * @return true when finished.
 */
extern boolean NET_Query_CheckAddedToMaster(boolean *result);

/**
 * @brief Handle a reply of the master server.
 *
 * @param packet Packet.
 */
extern void NET_Query_MasterResponse(net_packet_t *packet);

#endif /* #ifndef NET_QUERY_H */
