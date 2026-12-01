/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief The board's target_config.h with the image address made a variable, so that tests can
 *        make the linked image's address match or mismatch what storage.c expects.
 */

#ifndef STUB_TARGET_CONFIG_H
#define STUB_TARGET_CONFIG_H

#include "../../../../doom-062/source/target_config.h"
#include "stub_hal.h"

#undef DOOM_WAD_XIP_ADDRESS
#define DOOM_WAD_XIP_ADDRESS (stub_wad_xip_address)

#endif
