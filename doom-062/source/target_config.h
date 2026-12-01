/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Board facts for CY8CKIT-062-WIFI-BT with the CY8CKIT-028-TFT shield.
 */

#ifndef TARGET_CONFIG_H
#define TARGET_CONFIG_H

/** @brief Start of the QSPI XIP region in the CPU address space. */
#define DOOM_QSPI_MEMORY_BASE (0x18000000u)
/** @brief Offset of the game image in the QSPI flash. */
#define DOOM_WAD_FLASH_OFFSET (0x00000000u)
/**
 * @brief Address at which the engine reads the game image.
 *
 * The image is linked at the start of the XIP region (doom_whx.S puts it in
 * .cy_xip); storage.c checks at boot that the linker placed it here.
 */
#define DOOM_WAD_XIP_ADDRESS (DOOM_QSPI_MEMORY_BASE + DOOM_WAD_FLASH_OFFSET)

/** @brief Size of the S25FL512S QSPI flash in bytes (512 Mbit). */
#define QSPI_FLASH_SIZE (64u * 1024u * 1024u)

#endif
