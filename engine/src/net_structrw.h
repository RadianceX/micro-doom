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

/**
 * @file
 * @brief Reading and writing network structures.
 */

#ifndef NET_STRUCTRW_H
#define NET_STRUCTRW_H

#include "aes_prng.h"
#include "sha1.h"
#include "net_defs.h"
#include "net_packet.h"

/**
 * @brief Write connection data to a packet.
 *
 * @param packet Packet.
 * @param data Data.
 */
void NET_WriteConnectData(net_packet_t *packet, net_connect_data_t *data);

/**
 * @brief Read connection data from a packet.
 *
 * @param packet Packet.
 * @param data Receives the data.
 * @return true on success.
 */
boolean NET_ReadConnectData(net_packet_t *packet, net_connect_data_t *data);

/**
 * @brief Write game settings to a packet.
 *
 * @param packet Packet.
 * @param settings Settings.
 */
extern void NET_WriteSettings(net_packet_t *packet, net_gamesettings_t *settings);

/**
 * @brief Read game settings from a packet.
 *
 * @param packet Packet.
 * @param settings Receives the settings.
 * @return true on success.
 */
extern boolean NET_ReadSettings(net_packet_t *packet, net_gamesettings_t *settings);

/**
 * @brief Write the answer of a query to a packet.
 *
 * @param packet Packet.
 * @param querydata Data.
 */
extern void NET_WriteQueryData(net_packet_t *packet, net_querydata_t *querydata);

/**
 * @brief Read the answer of a query from a packet.
 *
 * @param packet Packet.
 * @param querydata Receives the data.
 * @return true on success.
 */
extern boolean NET_ReadQueryData(net_packet_t *packet, net_querydata_t *querydata);

/**
 * @brief Write a tic command difference to a packet.
 *
 * @param packet Packet.
 * @param diff Difference.
 * @param lowres_turn Whether turns are sent in low resolution.
 */
extern void NET_WriteTiccmdDiff(net_packet_t *packet, net_ticdiff_t *diff, boolean lowres_turn);

/**
 * @brief Read a tic command difference from a packet.
 *
 * @param packet Packet.
 * @param diff Receives the difference.
 * @param lowres_turn Whether turns are sent in low resolution.
 * @return true on success.
 */
extern boolean NET_ReadTiccmdDiff(net_packet_t *packet, net_ticdiff_t *diff, boolean lowres_turn);

/**
 * @brief Difference between two tic commands.
 *
 * @param tic1 Old command.
 * @param tic2 New command.
 * @param diff Receives the difference.
 */
extern void NET_TiccmdDiff(ticcmd_t *tic1, ticcmd_t *tic2, net_ticdiff_t *diff);

/**
 * @brief Apply a difference to a tic command.
 *
 * @param src Old command.
 * @param diff Difference.
 * @param dest Receives the new command.
 */
extern void NET_TiccmdPatch(ticcmd_t *src, net_ticdiff_t *diff, ticcmd_t *dest);

/**
 * @brief Read the tic commands of all players from a packet.
 *
 * @param packet Packet.
 * @param cmd Receives the commands.
 * @param lowres_turn Whether turns are sent in low resolution.
 * @return true on success.
 */
boolean NET_ReadFullTiccmd(net_packet_t *packet, net_full_ticcmd_t *cmd, boolean lowres_turn);

/**
 * @brief Write the tic commands of all players to a packet.
 *
 * @param packet Packet.
 * @param cmd Commands.
 * @param lowres_turn Whether turns are sent in low resolution.
 */
void NET_WriteFullTiccmd(net_packet_t *packet, net_full_ticcmd_t *cmd, boolean lowres_turn);

/**
 * @brief Read a SHA-1 digest from a packet.
 *
 * @param packet Packet.
 * @param digest Receives the digest.
 * @return true on success.
 */
boolean NET_ReadSHA1Sum(net_packet_t *packet, sha1_digest_t digest);

/**
 * @brief Write a SHA-1 digest to a packet.
 *
 * @param packet Packet.
 * @param digest Digest.
 */
void NET_WriteSHA1Sum(net_packet_t *packet, sha1_digest_t digest);

/**
 * @brief Write the state of the waiting room to a packet.
 *
 * @param packet Packet.
 * @param data Data.
 */
void NET_WriteWaitData(net_packet_t *packet, net_waitdata_t *data);

/**
 * @brief Read the state of the waiting room from a packet.
 *
 * @param packet Packet.
 * @param data Receives the data.
 * @return true on success.
 */
boolean NET_ReadWaitData(net_packet_t *packet, net_waitdata_t *data);

/**
 * @brief Read a random generator seed from a packet.
 *
 * @param packet Packet.
 * @param seed Receives the seed.
 * @return true on success.
 */
boolean NET_ReadPRNGSeed(net_packet_t *packet, prng_seed_t seed);

/**
 * @brief Write a random generator seed to a packet.
 *
 * @param packet Packet.
 * @param seed Seed.
 */
void NET_WritePRNGSeed(net_packet_t *packet, prng_seed_t seed);

/**
 * @brief Read a protocol name from a packet.
 *
 * Protocol list exchange.
 *
 * @param packet Packet.
 * @return The protocol.
 */
net_protocol_t NET_ReadProtocol(net_packet_t *packet);

/**
 * @brief Write a protocol name to a packet.
 *
 * @param packet Packet.
 * @param protocol Protocol.
 */
void NET_WriteProtocol(net_packet_t *packet, net_protocol_t protocol);

/**
 * @brief Read a list of protocols from a packet and pick one.
 *
 * @param packet Packet.
 * @return The protocol chosen.
 */
net_protocol_t NET_ReadProtocolList(net_packet_t *packet);

/**
 * @brief Write the list of supported protocols to a packet.
 *
 * @param packet Packet.
 */
void NET_WriteProtocolList(net_packet_t *packet);

#endif /* #ifndef NET_STRUCTRW_H */
