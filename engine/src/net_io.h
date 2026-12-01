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
//      Network packet manipulation (net_packet_t)
//

/**
 * @file
 * @brief Network packet manipulation (net_packet_t).
 */

#ifndef NET_IO_H
#define NET_IO_H

#include "net_defs.h"

extern net_addr_t net_broadcast_addr;

/**
 * @brief Create a network context.
 *
 * @return The context.
 */
net_context_t *NET_NewContext(void);

/**
 * @brief Add a network module to a context.
 *
 * @param context Context.
 * @param module Module.
 */
void NET_AddModule(net_context_t *context, net_module_t *module);

/**
 * @brief Send a packet.
 *
 * @param addr Destination.
 * @param packet Packet.
 */
void NET_SendPacket(net_addr_t *addr, net_packet_t *packet);

/**
 * @brief Send a packet to all addresses on the network.
 *
 * @param context Context.
 * @param packet Packet.
 */
void NET_SendBroadcast(net_context_t *context, net_packet_t *packet);

/**
 * @brief Receive a packet.
 *
 * @param context Context.
 * @param addr Receives the sender.
 * @param packet Receives the packet.
 * @return true if a packet was received.
 */
boolean NET_RecvPacket(net_context_t *context, net_addr_t **addr, net_packet_t **packet);

/**
 * @brief Text of an address.
 *
 * @param addr Address.
 * @return Text.
 */
char *NET_AddrToString(net_addr_t *addr);

/**
 * @brief Release an address.
 *
 * @param addr Address.
 */
void NET_FreeAddress(net_addr_t *addr);

/**
 * @brief Resolve an address.
 *
 * @param context Context.
 * @param address Text.
 * @return The address, or NULL.
 */
net_addr_t *NET_ResolveAddress(net_context_t *context, const char *address);

#endif /* #ifndef NET_IO_H */
