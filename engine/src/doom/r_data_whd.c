//
// Copyright(C) 1993-1996 Id Software, Inc.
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
// DESCRIPTION:
//	Preparation of data for rendering,
//	generation of lookups, caching, retrieval by name.
//

/**
 * @file
 * @brief Preparation of data for rendering, generation of lookups, caching, retrieval by name.
 */

#if USE_WHD
#include <stdio.h>

#include "deh_main.h"
#include "i_swap.h"
#include "i_system.h"
#include "z_zone.h"

#include "w_wad.h"

#include "doomdef.h"
#include "m_misc.h"
#include "r_local.h"
#include "p_local.h"

#include "doomstat.h"
#include "r_sky.h"
#include "r_data.h"
#include <assert.h>

//
// Graphics.
// DOOM graphics for walls and sprites
// is stored in vertical runs of opaque pixels (posts).
// A column is composed of zero or more posts,
// a patch or sprite is composed of zero or more columns.
//

lumpindex_t firstflat;
lumpindex_t numflats;

lumpindex_t firstspritelump;
lumpindex_t lastspritelump;
lumpindex_t numspritelumps;

cardinal_t numtextures;
const whdtexture_t *whd_textures;
// todo if this is too big, we can do cachelump num directly (and save about 400 bytes)
const uint16_t *whd_vpatch_numbers;

// needed for texture pegging
fixed_t *textureheight;

// for global animation
flatname_t whd_flattranslation[NUM_SPECIAL_FLATS];
const uint8_t *whd_specialtoflat;
texturename_t whd_texturetranslation[NUM_SPECIAL_TEXTURES];

// framedrawable stuff
framedrawable_t framedrawables[MAX_FRAME_DRAWABLES];
uint8_t num_framedrawables;
static_assert(MAX_FRAME_DRAWABLES < (1u << (8 * sizeof(num_framedrawables))), "");
framedrawable_t *skytexture_fd;
uint8_t dc_translation_index;
byte translated_fds[3];

// needed for pre rendering
const int32_t *whd_sprite_meta;
const uint16_t *whd_sprite_frame_meta;

const lighttable_t *colormaps;

//
// MAPTEXTURE_T CACHING
// When a texture is first needed,
//  it counts the number of composite columns
//  required in the texture and allocates space
//  for a column directory and any new columns.
// The directory will simply point inside other patches
//  if there is only one patch in a given column,
//  but any columns with multiple patches
//  will have new column_ts generated.
//

//
// R_GenerateComposite
// Using the texture definition,
//  the composite texture is created from the patches,
//  and each column is cached.
//
void R_GenerateComposite(int texnum)
{
}

//
// R_GenerateLookup
//
void R_GenerateLookup(int texnum)
{
}

void reset_framedrawables(void)
{
    //    printf("FD %d\n", num_framedrawables);
    num_framedrawables = 0;
    translated_fds[0] = translated_fds[1] = translated_fds[2] = 0xff;
    skytexture_fd = lookup_texture(skytexture);
    if (!whd_textures[skytexture].patch_count)
    {
        // this is a single covering opaque patch at 0, 0
        skytexture_patch = whd_textures[skytexture].patch0;
    }
    else
    {
        assert(whd_textures[skytexture].patch_count == 1);
        uint8_t *patch_table = &((uint8_t *)whd_textures)[whd_textures[skytexture].metdata_offset];
        skytexture_patch = patch_table[0] + (patch_table[1] << 8);
    }
}

framedrawable_t *lookup_texture(int real_id)
{
    if (!real_id)
        return NULL; // E4M5 at least has 0 as texture values
    // todo hash table
    framedrawable_t *fd = framedrawables;
    if (dc_translation_index)
    {
        // since the only things translated are the players, we just track one fd per translation
        // index
        if (translated_fds[dc_translation_index - 1] < num_framedrawables)
        {
            if (framedrawables[translated_fds[dc_translation_index - 1]].real_id == real_id)
                return &framedrawables[translated_fds[dc_translation_index - 1]];
        }
        translated_fds[dc_translation_index - 1] = num_framedrawables;
        fd += num_framedrawables;
    }
    else
    {
        for (int i = 0; i < num_framedrawables; i++, fd++)
        {
            if (fd->real_id == real_id)
            {
                return fd;
            }
        }
    }
    hard_assert(num_framedrawables < MAX_FRAME_DRAWABLES);
    num_framedrawables++;
    fd->real_id = (int16_t)real_id;
    return fd;
}

framedrawable_t *lookup_patch(int patchnum)
{
    return lookup_texture(-(patchnum + firstspritelump));
}

framedrawable_t *lookup_masked_texture(int texturenum)
{
    if (!whd_textures[texturenum].patch_count)
    {
        // this is currently a single patch at 0,0
        return lookup_texture(-whd_textures[texturenum].patch0);
    }
    else
    {
        // turns out this does happen e.g. in E4M3 in ultimate doom
        return lookup_texture(texturenum);
    }
}
//
// R_InitTextures
// Initializes the texture list
//  with the textures from the world map.
//
void R_InitTextures(void)
{
    lumpindex_t lump = W_CheckNumForName("TEXTURE1");
    const uint8_t *data = W_CacheLumpNum(lump, PU_STATIC);
    numtextures = data[0] | (data[1] << 8);
    whd_textures = (const whdtexture_t *)(data + 2);
    assert(numtextures >= NUM_SPECIAL_TEXTURES);

    for (int i = 0; i < count_of(whd_texturetranslation); i++)
        whd_texturetranslation[i] = i;
}

//
// R_InitFlats
//
void R_InitFlats(void)
{
    int i;

    firstflat = W_GetNumForName(DEH_String("F_START")) + 1;
    lumpindex_t lastflat = W_GetNumForName(DEH_String("F_END")) - 1;
    numflats = lastflat - firstflat + 1;
#if USE_FLAT_MAX_256
    assert(numflats <= 256);
#endif
    assert(W_LumpLength(firstflat - 1) == NUM_SPECIAL_FLATS + numflats);
    whd_specialtoflat = W_CacheLumpNum(firstflat - 1, PU_STATIC);

    for (i = 0; i < NUM_SPECIAL_FLATS; i++)
        whd_flattranslation[i] = i;
}

//
// R_InitSpriteLumps
// Finds the width and hoffset of all sprites in the wad,
//  so the sprite does not need to be cached completely
//  just for having the header info ready during rendering.
//
void R_InitSpriteLumps(void)
{
    firstspritelump = W_GetNumForName(DEH_String("S_START")) + 1;
    lastspritelump = W_GetNumForName(DEH_String("S_END")) - 1;

    numspritelumps = lastspritelump - firstspritelump + 1;
    assert(4 * numspritelumps == W_LumpLength(firstspritelump - 1));
    whd_sprite_meta = W_CacheLumpNum(firstspritelump - 1, PU_STATIC);
    whd_sprite_frame_meta = W_CacheLumpNum(lastspritelump + 1, PU_STATIC);

    // todo if this is too big we can do away with it and access the patch directly
    whd_vpatch_numbers = (const uint16_t *)W_CacheLumpName("P_START", PU_STATIC);
    if (W_LumpLength(W_GetNumForName("P_START")) != NUM_VPATCHES * 2)
    {
        I_Error("whd is out of sync with VPATCH enum"); // make sure whd_gen is up to date with
                                                        // code, and whd is regenerated
    }
}

//
// R_InitColormaps
//
void R_InitColormaps(void)
{
    int lump;

    // Load in the light tables,
    //  256 byte align tables.
    lump = W_GetNumForName(DEH_String("COLORMAP"));
    colormaps = W_CacheLumpNum(lump, PU_STATIC);
#if PRINT_COLORMAPS
    int size = W_LumpLength(lump);
    assert(!(size & 0xff));
    printf("\nlighttable_t colormaps[%d * 256] = {\n", size / 256);
    for (int i = 0; i < size; i += 32)
    {
        if (!(i & 0xff))
            printf("    // %d \n", i / 256);
        printf("    ");
        for (int j = i; j < MIN(size, i + 32); j++)
        {
            printf("0x%02x, ", colormaps[j]);
        }
        printf("\n");
    }
    printf("};\n");
#endif
}

//
// R_InitData
// Locates all the lumps
//  that will be used by all views
// Must be called after W_Init.
//
void R_InitData(void)
{
#
    R_InitTextures();
    printf(".");
    R_InitFlats();
    printf(".");
    R_InitSpriteLumps();
    printf(".");
    R_InitColormaps();
}

//
// R_PrecacheLevel
// Preloads all relevant graphics for the level.
//
int flatmemory;
int texturememory;
int spritememory;

void R_PrecacheLevel(void)
{
}

#endif