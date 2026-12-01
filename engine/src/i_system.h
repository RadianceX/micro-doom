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
 * @brief System interface: memory, errors, exit.
 */

#ifndef __I_SYSTEM__
#define __I_SYSTEM__

#include "d_ticcmd.h"
#include "d_event.h"

typedef void (*atexit_func_t)(void);

/**
 * @brief Initialize the system interface.
 *
 * Called by DoomMain.
 */
void I_Init(void);

/**
 * @brief Memory for the zone allocator.
 *
 * Called by startup code
 * to get the ammount of memory to malloc
 * for the zone management.
 *
 * @param size Receives the size in bytes.
 * @return Start of the memory.
 */
byte *I_ZoneBase(int *size);

/**
 * @brief Whether standard output is a console.
 *
 * @return true if it is.
 */
boolean I_ConsoleStdout(void);

// Asynchronous interrupt functions should maintain private queues
// that are read by the synchronous functions
// to be converted into events.

/**
 * @brief An empty tic command.
 *
 * Either returns a null ticcmd,
 * or calls a loadable driver to build it.
 * This ticcmd will then be modified by the gameloop
 * for normal input.
 *
 * @return The command.
 */
ticcmd_t *I_BaseTiccmd(void);

// Called by M_Responder when quit is selected.
// Clean exit, displays sell blurb.
void I_Quit(void) NORETURN;

/**
 * @brief Handle a key press while the game exits with an error.
 *
 * @param scancode Key code.
 * @param shift Whether shift is held.
 * @param kb_buffer Keyboard state buffer.
 * @param kb_len Size of the buffer.
 */
extern void handle_exit_key_down(int scancode, boolean shift, uint8_t *kb_buffer, int kb_len);
extern int8_t at_exit_screen;
extern uint8_t *exit_screen_kb_buffer_80;

/**
 * @brief Print an error and end the program.
 *
 * @param error printf format of the message.
 */
void I_Error(const char *error, ...) NORETURN PRINTF_ATTR(1, 2);

#include "pico/sem.h"
extern semaphore_t render_frame_ready, display_frame_freed;

/**
 * @brief Rumble feedback; does nothing.
 *
 * @param on Unused.
 * @param off Unused.
 * @param total Unused.
 */
void I_Tactile(int on, int off, int total);

/**
 * @brief Resize an allocation; error if there is no memory.
 *
 * @param ptr Allocation, or NULL.
 * @param size New size in bytes.
 * @return The new allocation.
 */
void *I_Realloc(void *ptr, size_t size);

/**
 * @brief Read a value from DOS memory at an address (emulated).
 *
 * @param offset Address.
 * @param value Receives the value.
 * @param size Size of the value (1, 2 or 4).
 * @return true if the address is emulated.
 */
boolean I_GetMemoryValue(unsigned int offset, void *value, int size);

// Schedule a function to be called when the program exits.
// If run_if_error is true, the function is called if the exit
// is due to an error (I_Error)

/**
 * @brief Register a function to run at exit.
 *
 * @param func Function.
 * @param run_if_error Whether to run it on an error exit.
 */
void I_AtExit(atexit_func_t func, boolean run_if_error);

// Add all system-specific config file variable bindings.

/**
 * @brief Register all settings as configuration variables.
 */
void I_BindVariables(void);

// Print startup banner copyright message.

/**
 * @brief Print the banner at startup.
 *
 * @param gamedescription Name of the game.
 */
void I_PrintStartupBanner(const char *gamedescription);

// Print a centered text banner displaying the given string.

/**
 * @brief Print a centred line of the banner.
 *
 * @param text Text.
 */
void I_PrintBanner(const char *text);

// Print a dividing line for startup banners.

/**
 * @brief Print the divider line of the banner.
 */
void I_PrintDivider(void);

#if USE_ZONE_FOR_MALLOC
extern boolean disallow_core1_malloc;
#endif
#endif
