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
//	System specific interface stuff.
//

/**
 * @file
 * @brief Video interface: screen update and palette.
 */

#ifndef __I_VIDEO__
#define __I_VIDEO__

#include "doomtype.h"

// Screen width and height.

#define SCREENWIDTH     320
#define SCREENHEIGHT    200
#define MAIN_VIEWHEIGHT (SCREENHEIGHT - 32 /* ST_HEIGHT */)
// Rows of the 3D view in a level, and so of each frame buffer. The 2D screens (menus, splashes, the
// intermission) keep the 320x200 layout whose split between the buffer and the status bar strip is
// MAIN_VIEWHEIGHT.
#define LEVEL_VIEWHEIGHT 184

// Double-buffered 8-bit frame buffers the renderer draws into (platform layer).
extern uint8_t frame_buffer[2][SCREENWIDTH * LEVEL_VIEWHEIGHT];

// Screen height used when aspect_ratio_correct=true.

#define SCREENHEIGHT_4_3 240

typedef boolean (*grabmouse_callback_t)(void);

/**
 * @brief Initialize the graphics.
 *
 * Called by D_DoomMain,
 * determines the hardware configuration
 * and sets up the video mode
 */
void I_InitGraphics(void);

/**
 * @brief Read the graphics options of the command line.
 */
void I_GraphicsCheckCommandLine(void);

/**
 * @brief Shut the graphics down.
 */
void I_ShutdownGraphics(void);

// Takes full 8 bit values.
#if !USE_WHD
/**
 * @brief Set the palette.
 *
 * @param palette 768 bytes of RGB values.
 */
void I_SetPalette(should_be_const byte *palette);
#else
/**
 * @brief Select a palette of the game data.
 *
 * @param num Palette number.
 */
void I_SetPaletteNum(int num);
#endif
/**
 * @brief Palette entry closest to a colour.
 *
 * @param r Red.
 * @param g Green.
 * @param b Blue.
 * @return Palette index.
 */
int I_GetPaletteIndex(int r, int g, int b);

/**
 * @brief Prepare a frame update without drawing.
 */
void I_UpdateNoBlit(void);

/**
 * @brief Present the frame on the display.
 */
void I_FinishUpdate(void);

/**
 * @brief Copy the screen contents.
 *
 * @param scr Receives the pixels.
 */
void I_ReadScreen(pixel_t *scr);

/**
 * @brief Show the disk icon while data is read.
 */
void I_BeginRead(void);

/**
 * @brief Set the window title.
 *
 * @param title Title.
 */
void I_SetWindowTitle(const char *title);

/**
 * @brief Check whether the program runs as a screensaver.
 */
void I_CheckIsScreensaver(void);

/**
 * @brief Set the function that decides whether the mouse is grabbed.
 *
 * @param func Function.
 */
void I_SetGrabMouseCallback(grabmouse_callback_t func);

/**
 * @brief Show or hide the frame rate dots.
 *
 * @param dots_on Whether to show them.
 */
void I_DisplayFPSDots(boolean dots_on);

/**
 * @brief Register the video settings as configuration variables.
 */
void I_BindVideoVariables(void);

/**
 * @brief Set the initial window title.
 */
void I_InitWindowTitle(void);

/**
 * @brief Set the window icon.
 */
void I_InitWindowIcon(void);

// Called before processing any tics in a frame (just after displaying a frame).
// Time consuming syncronous operations are performed here (joystick reading).

/**
 * @brief Start a frame.
 */
void I_StartFrame(void);

// Called before processing each tic in a frame.
// Quick syncronous operations are performed here.

/**
 * @brief Read the input of the tic.
 */
void I_StartTic(void);

// Enable the loading disk image displayed when reading from disk.

/**
 * @brief Enable the disk icon.
 *
 * @param xoffs Horizontal offset.
 * @param yoffs Vertical offset.
 */
void I_EnableLoadingDisk(int xoffs, int yoffs);

extern should_be_const constcharstar video_driver;
extern boolean screenvisible;

#if !USE_VANILLA_KEYBOARD_MAPPING_ONLY
extern int vanilla_keyboard_mapping;
#else
#define vanilla_keyboard_mapping true
#endif
extern boolean screensaver_mode;
extern isb_int8_t usegamma;
extern pixel_t *I_VideoBuffer;

extern int screen_width;
extern int screen_height;
extern int fullscreen;
extern int aspect_ratio_correct;
extern int integer_scaling;
extern int vga_porch_flash;
extern int force_software_renderer;

extern should_be_const constcharstar window_position;

/**
 * @brief Position of the window.
 *
 * @param x Receives the left edge.
 * @param y Receives the top edge.
 * @param w Window width.
 * @param h Window height.
 */
void I_GetWindowPosition(int *x, int *y, int w, int h);

// Joystic/gamepad hysteresis
extern unsigned int joywait;

enum
{
    VIDEO_TYPE_NONE, // note order is important as we compare (also there is an array of handlers)
    VIDEO_TYPE_TEXT,
    VIDEO_TYPE_SAVING,
    VIDEO_TYPE_DOUBLE,
    VIDEO_TYPE_SINGLE,
    VIDEO_TYPE_WIPE,
};
#define FIRST_VIDEO_TYPE_WITH_OVERLAYS VIDEO_TYPE_DOUBLE

extern uint8_t next_video_type;
extern uint8_t next_frame_index; // next frame_index to be picked up by the diplsau
extern uint8_t next_overlay_index;
#if !DEMO1_ONLY
extern uint8_t *next_video_scroll;
#endif
extern int16_t *wipe_yoffsets_raw; // work area for y offsets
extern uint8_t *wipe_yoffsets;     // position of start of y in each column (clipped 0->200)
extern uint32_t *wipe_linelookup;  // offset of front image from start of screenbuffer (actually
                                   // address of in PICO_ON_DEVICE)
#endif
