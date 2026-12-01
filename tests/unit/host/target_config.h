/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Board facts for the host test build; stands in for a board's target_config.h.
 */

#ifndef TARGET_CONFIG_H
#define TARGET_CONFIG_H

/**
 * @brief Address at which the engine reads the game image.
 *
 * host_board.c maps engine/data/doom1.whx at this fixed userspace address; the engine
 * needs it as a constant because wad_file.c initialises static objects with it.
 */
#define DOOM_WAD_XIP_ADDRESS (0x40000000u)

#endif
