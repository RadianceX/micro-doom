/*
 * Copyright (C) 2026 RadianceX
 * Based in part on the platform layers of Chocolate Doom
 * (Copyright (C) 2005-2014 Simon Howard) and rp2040-doom
 * (Copyright (C) 2021-2022 Graham Sanderson).
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Engine video interface: indexed frame buffer, palette, frame presentation.
 */

#include <stdarg.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "doom_platform.h"
#include "d_event.h"
#include "doom/d_main.h"
#include "doom/doomstat.h"
#include "doom/m_menu.h"
#include "doomkeys.h"
#include "i_perf.h"
#include "i_sound.h"
#include "i_system.h"
#include "i_timer.h"
#include "i_video.h"
#include "doom/f_wipe.h"
#include "z_zone.h"
#include "w_wad.h"
#include "picodoom.h"
#include "tables.h"

#define PLAYPAL_PALETTE_BYTES (768u)                           /**< 256 colors x RGB. */
#define STATUS_BAR_HEIGHT     (SCREENHEIGHT - MAIN_VIEWHEIGHT) /**< Rows of the status bar strip. */
/** @brief Display row of the first row of a level frame, 184 view rows and the status bar,
 * centered. */
#define LEVEL_FIRST_ROW ((DOOM_PLATFORM_FRAME_HEIGHT - (LEVEL_VIEWHEIGHT + STATUS_BAR_HEIGHT)) / 2u)
/** @brief Display row of the first row of any other screen, 168 rows and the strip, centered. */
#define SCREEN_FIRST_ROW ((DOOM_PLATFORM_FRAME_HEIGHT - SCREENHEIGHT) / 2u)

_Static_assert((unsigned int)SCREENWIDTH == DOOM_PLATFORM_FRAME_WIDTH,
               "Doom frame width must match the platform contract");
_Static_assert((unsigned int)SCREENHEIGHT <= DOOM_PLATFORM_FRAME_HEIGHT,
               "the 2D screens must fit on the display");
_Static_assert((unsigned int)(LEVEL_VIEWHEIGHT + STATUS_BAR_HEIGHT) <= DOOM_PLATFORM_FRAME_HEIGHT,
               "a level frame must fit on the display");

uint8_t frame_buffer[2][SCREENWIDTH * LEVEL_VIEWHEIGHT] __attribute__((aligned(4)));
semaphore_t render_frame_ready = {.count = 0u};
semaphore_t display_frame_freed = {.count = 1u};
volatile uint8_t interp_in_use;
uint8_t restart_song_state;
uint8_t next_video_type = VIDEO_TYPE_SINGLE;
uint8_t next_frame_index;
uint8_t next_overlay_index;
int16_t *wipe_yoffsets_raw;
uint8_t *wipe_yoffsets;
uint32_t *wipe_linelookup;
volatile uint8_t wipe_min;

pixel_t *I_VideoBuffer;
boolean screenvisible = true;
boolean screensaver_mode;
isb_int8_t usegamma;
unsigned int joywait;
int screen_width = SCREENWIDTH;
int screen_height = SCREENHEIGHT;
int fullscreen;
int aspect_ratio_correct;
int integer_scaling;
int vga_porch_flash;
int force_software_renderer;
should_be_const constcharstar video_driver = "psoc6";
should_be_const constcharstar window_position = "";

static uint8_t fallback_palette[PLAYPAL_PALETTE_BYTES];
static const uint8_t *current_palette;
static uint8_t gamma_palette[PLAYPAL_PALETTE_BYTES];

void I_InitGraphics(void)
{
    (void)memset(frame_buffer[0], 0, sizeof(frame_buffer[0]));
    I_VideoBuffer = frame_buffer[0];
    screen_width = SCREENWIDTH;
    screen_height = SCREENHEIGHT;
    current_palette = fallback_palette;
    pd_init();
    printf("DOOM: indexed video initialized (%dx%d)\r\n", SCREENWIDTH, SCREENHEIGHT);
}

void I_ShutdownGraphics(void)
{
}

void I_GraphicsCheckCommandLine(void)
{
}

/**
 * @brief Moves @p base towards @p target by multiplier/65536, rounding towards minus infinity.
 */
static uint8_t tint_channel(uint8_t base, int target, int multiplier)
{
    const int base_value = (int)base;
    const int product = (target - base_value) * multiplier;
    const int delta = (product >= 0) ? (product / 65536) : -(((-product) + 65535) / 65536);
    const int value = base_value + delta;
    return (uint8_t)value;
}

void I_SetPaletteNum(int number)
{
    const lumpindex_t lump = W_CheckNumForName("PLAYPAL");
    if (lump < 0)
    {
        I_Error("PLAYPAL lump missing");
    }

    const int palette_count = W_LumpLength(lump) / (int)PLAYPAL_PALETTE_BYTES;
    if ((number < 0) || (palette_count == 0))
    {
        I_Error("invalid PLAYPAL index %d (count %d)", number, palette_count);
    }

    const uint8_t *playpal = (const uint8_t *)W_CacheLumpNum(lump, PU_CACHE);
    if (number < palette_count)
    {
        current_palette = &playpal[(size_t)number * PLAYPAL_PALETTE_BYTES];
        return;
    }
    if (palette_count != 1)
    {
        I_Error("invalid PLAYPAL index %d (count %d)", number, palette_count);
    }

    int multiplier;
    int red;
    int green;
    int blue;
    if (number < 9)
    {
        multiplier = number * 65536 / 9;
        red = 255;
        green = blue = 0;
    }
    else if (number < 13)
    {
        multiplier = (number - 8) * 65536 / 8;
        red = 215;
        green = 186;
        blue = 69;
    }
    else
    {
        multiplier = 65536 / 8;
        red = blue = 0;
        green = 256;
    }

    for (size_t i = 0u; i < PLAYPAL_PALETTE_BYTES; i += 3u)
    {
        fallback_palette[i] = tint_channel(playpal[i], red, multiplier);
        fallback_palette[i + 1u] = tint_channel(playpal[i + 1u], green, multiplier);
        fallback_palette[i + 2u] = tint_channel(playpal[i + 2u], blue, multiplier);
    }
    current_palette = fallback_palette;
}

int I_GetPaletteIndex(int red, int green, int blue)
{
    int best_index = 0;
    unsigned int best_distance = UINT_MAX;

    if (current_palette == NULL)
    {
        return 0;
    }
    for (int i = 0; i < 256; ++i)
    {
        const int dr = red - (int)current_palette[i * 3];
        const int dg = green - (int)current_palette[(i * 3) + 1];
        const int db = blue - (int)current_palette[(i * 3) + 2];
        const int sum = (dr * dr) + (dg * dg) + (db * db);
        const unsigned int distance = (unsigned int)sum;
        if (distance < best_distance)
        {
            best_distance = distance;
            best_index = i;
        }
    }
    return best_index;
}

void I_UpdateNoBlit(void)
{
}

/**
 * @brief The palette to show: current_palette brightened by the gamma level (0 = off, 1..4).
 */
static const uint8_t *gamma_corrected_palette(void)
{
    if ((usegamma < 1) || (usegamma > 4))
    {
        return current_palette;
    }
    const uint8_t *table = gammatable[usegamma - 1];
    for (size_t i = 0u; i < PLAYPAL_PALETTE_BYTES; ++i)
    {
        gamma_palette[i] = table[current_palette[i]];
    }
    return gamma_palette;
}

void I_FinishUpdate(void)
{
    if ((I_VideoBuffer != NULL) && (current_palette != NULL))
    {
        const uint8_t *palette = gamma_corrected_palette();
        const uint8_t *status_bar = pd_compose_status_bar();
        /* A level has the taller view; the 2D screens are laid out on 200 rows. */
        const boolean in_level = (next_video_type == VIDEO_TYPE_DOUBLE);
        const uint32_t view_rows =
            in_level ? (uint32_t)LEVEL_VIEWHEIGHT : (uint32_t)MAIN_VIEWHEIGHT;
        const uint32_t first_row = in_level ? LEVEL_FIRST_ROW : SCREEN_FIRST_ROW;
        static uint32_t shown_first_row = UINT32_MAX;

        I_PerfBegin(PERF_PRESENT);
        if ((shown_first_row != first_row) && (shown_first_row != UINT32_MAX) && !in_level)
        {
            /* The level frame is taller, so the rows it covered above and below this one
               still show it. The other way round, the new frame paints over them. */
            MD_ClearRows(LEVEL_FIRST_ROW, SCREEN_FIRST_ROW - LEVEL_FIRST_ROW);
            MD_ClearRows(SCREEN_FIRST_ROW + SCREENHEIGHT, SCREEN_FIRST_ROW - LEVEL_FIRST_ROW);
        }
        shown_first_row = first_row;
        MD_PresentIndexed(I_VideoBuffer, palette, first_row, view_rows);
        MD_PresentIndexed(status_bar, palette, first_row + view_rows, STATUS_BAR_HEIGHT);
        I_PerfEnd(PERF_PRESENT);
        const uint32_t dump_tic = I_PerfDumpTic();
        if ((dump_tic != 0u) && (I_PerfDemoTic() == dump_tic))
        {
            MD_RequestFramebufferDump(true);
        }
        MD_TryDumpFramebuffer(I_VideoBuffer, palette, SCREENWIDTH, view_rows, status_bar,
                              STATUS_BAR_HEIGHT);
    }
}

void I_ReadScreen(pixel_t *screen)
{
    if ((screen != NULL) && (I_VideoBuffer != NULL))
    {
        (void)memcpy(screen, I_VideoBuffer, SCREENWIDTH * LEVEL_VIEWHEIGHT);
    }
}

void I_BeginRead(void)
{
}

void I_SetWindowTitle(const char *title)
{
    (void)title;
}

void I_CheckIsScreensaver(void)
{
}

void I_SetGrabMouseCallback(grabmouse_callback_t callback)
{
    (void)callback;
}

void I_DisplayFPSDots(boolean dots_on)
{
    (void)dots_on;
}

void I_BindVideoVariables(void)
{
}

void I_InitWindowTitle(void)
{
}

void I_InitWindowIcon(void)
{
}

void I_StartFrame(void)
{
}

void I_EnableLoadingDisk(int x, int y)
{
    (void)x;
    (void)y;
}

void I_GetWindowPosition(int *x, int *y, int width, int height)
{
    (void)width;
    (void)height;
    if (x != NULL)
    {
        *x = 0;
    }
    if (y != NULL)
    {
        *y = 0;
    }
}
