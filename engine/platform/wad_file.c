// Copyright (C) 1993-1996 Id Software, Inc.
// Copyright (C) 2005-2014 Simon Howard
// Copyright (C) 2021-2022 Graham Sanderson
// Copyright (C) 2026 RadianceX
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License, version 2 or later.

#include <string.h>

#include "doomtype.h"
#include "i_system.h"
#include "w_file.h"
#include "w_wad.h"

#include "doom_platform.h"

const uint8_t *whd_map_base = (const uint8_t *)DOOM_WAD_XIP_ADDRESS;

static wad_file_t *memory_open_file(const char *path)
{
    /* First four bytes of every WHX image. */
    static const uint8_t whx_magic[4] = {(uint8_t)'I', (uint8_t)'W', (uint8_t)'H', (uint8_t)'X'};
    static wad_file_t wad_file = {
        .file_class = &memory_wad_file,
        .mapped = (const byte *)DOOM_WAD_XIP_ADDRESS,
        .length = 0u,
        .path = "<QSPI WHX>",
    };

    (void)path;
    if (memcmp(wad_file.mapped, whx_magic, sizeof(whx_magic)) != 0)
    {
        I_Error("QSPI WHX missing at 0x%08lx", (unsigned long)DOOM_WAD_XIP_ADDRESS);
    }
    return &wad_file;
}

static void memory_close_file(wad_file_t *file)
{
    (void)file;
}

static size_t memory_read(wad_file_t *file, unsigned int offset, void *buffer, size_t buffer_len)
{
    (void)file;
    (void)memcpy(buffer, &whd_map_base[offset], buffer_len);
    return buffer_len;
}

const wad_file_class_t memory_wad_file = {
    .OpenFile = memory_open_file,
    .CloseFile = memory_close_file,
    .Read = memory_read,
};
