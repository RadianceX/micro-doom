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
//     Definitions for use in networking code.
//

/**
 * @file
 * @brief Definitions for use in networking code.
 */

#ifndef NET_PACKET_H
#define NET_PACKET_H

#include "net_defs.h"

/**
 * @brief Create a packet.
 *
 * @param initial_size Initial capacity.
 * @return The packet.
 */
net_packet_t *NET_NewPacket(int initial_size);

/**
 * @brief Copy a packet.
 *
 * @param packet Packet.
 * @return The copy.
 */
net_packet_t *NET_PacketDup(net_packet_t *packet);

/**
 * @brief Release a packet.
 *
 * @param packet Packet.
 */
void NET_FreePacket(net_packet_t *packet);

/**
 * @brief Read a 8-bit unsigned value from a packet.
 *
 * @param packet Packet.
 * @param data Receives the value.
 * @return true on success.
 */
boolean NET_ReadInt8(net_packet_t *packet, unsigned int *data);

/**
 * @brief Read a 16-bit unsigned value from a packet.
 *
 * @param packet Packet.
 * @param data Receives the value.
 * @return true on success.
 */
boolean NET_ReadInt16(net_packet_t *packet, unsigned int *data);

/**
 * @brief Read a 32-bit unsigned value from a packet.
 *
 * @param packet Packet.
 * @param data Receives the value.
 * @return true on success.
 */
boolean NET_ReadInt32(net_packet_t *packet, unsigned int *data);

/**
 * @brief Read a 8-bit signed value from a packet.
 *
 * @param packet Packet.
 * @param data Receives the value.
 * @return true on success.
 */
boolean NET_ReadSInt8(net_packet_t *packet, signed int *data);

/**
 * @brief Read a 16-bit signed value from a packet.
 *
 * @param packet Packet.
 * @param data Receives the value.
 * @return true on success.
 */
boolean NET_ReadSInt16(net_packet_t *packet, signed int *data);

/**
 * @brief Read a 32-bit signed value from a packet.
 *
 * @param packet Packet.
 * @param data Receives the value.
 * @return true on success.
 */
boolean NET_ReadSInt32(net_packet_t *packet, signed int *data);

/**
 * @brief Read a string from a packet.
 *
 * @param packet Packet.
 * @return The string inside the packet, or NULL.
 */
char *NET_ReadString(net_packet_t *packet);

/**
 * @brief Read a string from a packet, replacing unprintable characters.
 *
 * @param packet Packet.
 * @return The string, or NULL.
 */
char *NET_ReadSafeString(net_packet_t *packet);

/**
 * @brief Write a 8-bit value to a packet.
 *
 * @param packet Packet.
 * @param i Value.
 */
void NET_WriteInt8(net_packet_t *packet, unsigned int i);

/**
 * @brief Write a 16-bit value to a packet.
 *
 * @param packet Packet.
 * @param i Value.
 */
void NET_WriteInt16(net_packet_t *packet, unsigned int i);

/**
 * @brief Write a 32-bit value to a packet.
 *
 * @param packet Packet.
 * @param i Value.
 */
void NET_WriteInt32(net_packet_t *packet, unsigned int i);

/**
 * @brief Write a string to a packet.
 *
 * @param packet Packet.
 * @param string String.
 */
void NET_WriteString(net_packet_t *packet, const char *string);

#endif /* #ifndef NET_PACKET_H */
