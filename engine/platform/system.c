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
 * @brief Engine system interface: zone memory, errors, exit handlers, timing.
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
#include "i_input.h"
#include "i_sound.h"
#include "i_system.h"
#include "i_timer.h"
#include "i_video.h"
#include "net_client.h"
#include "z_zone.h"
#include "w_wad.h"
#include "picodoom.h"

#define DOOM_ZONE_SIZE (64u * 1024u)

static atexit_func_t exit_functions[8];
static boolean exit_on_error[8];
static size_t exit_function_count;

boolean net_client_connected;

void I_Init(void)
{
    I_InitTimer();
    printf("DOOM: system initialized\r\n");
}

byte *I_ZoneBase(int *size)
{
    static uint8_t doom_zone[DOOM_ZONE_SIZE] __attribute__((aligned(8)));

    if (size == NULL)
    {
        I_Error("I_ZoneBase called with a null size");
    }
    *size = (int)sizeof(doom_zone);
    return doom_zone;
}

boolean I_ConsoleStdout(void)
{
    return true;
}

ticcmd_t *I_BaseTiccmd(void)
{
    static ticcmd_t base_ticcmd;

    (void)memset(&base_ticcmd, 0, sizeof(base_ticcmd));
    return &base_ticcmd;
}

void I_Quit(void)
{
    while (exit_function_count > 0u)
    {
        --exit_function_count;
        exit_functions[exit_function_count]();
    }
    printf("DOOM: quit\r\n");
    for (;;)
    {
        MD_DelayMs(1000u);
    }
}

void I_Error(const char *error, ...)
{
    va_list args;
    va_start(args, error);
    printf("DOOM ERROR: ");
    vprintf(error, args);
    printf("\r\n");
    va_end(args);

    while (exit_function_count > 0u)
    {
        exit_function_count--;
        if (exit_on_error[exit_function_count])
        {
            exit_functions[exit_function_count]();
        }
    }
    for (;;)
    {
        MD_DelayMs(1000u);
    }
}

void I_Tactile(int on, int off, int total)
{
    (void)on;
    (void)off;
    (void)total;
}

void *I_Realloc(void *ptr, size_t size)
{
    void *result = realloc(ptr, size);
    if ((result == NULL) && (size != 0u))
    {
        I_Error("out of memory reallocating %lu bytes", (unsigned long)size);
    }
    return result;
}

boolean I_GetMemoryValue(unsigned int offset, void *value, int size)
{
    (void)offset;
    (void)value;
    (void)size;
    return false;
}

void I_AtExit(atexit_func_t func, boolean run_if_error)
{
    if ((func == NULL) ||
        (exit_function_count >= (sizeof(exit_functions) / sizeof(exit_functions[0]))))
    {
        I_Error("invalid or excessive I_AtExit registration");
    }
    exit_functions[exit_function_count] = func;
    exit_on_error[exit_function_count] = run_if_error;
    ++exit_function_count;
}

void I_BindVariables(void)
{
}

void I_BindInputVariables(void)
{
}

void I_SetOPLDriverVer(opl_driver_ver_t version)
{
    (void)version;
}

void I_PrintStartupBanner(const char *description)
{
    printf("\r\n--- %s ---\r\n", description);
}

void I_PrintBanner(const char *text)
{
    printf("%s\r\n", text);
}

void I_PrintDivider(void)
{
    printf("----------------------------------------\r\n");
}

int I_GetTime(void)
{
    const uint64_t tics = ((uint64_t)MD_GetTimeMs() * (uint64_t)TICRATE) / 1000u;
    return (int)tics;
}

int I_GetTimeMS(void)
{
    return (int)MD_GetTimeMs();
}

void I_Sleep(int ms)
{
    if (ms > 0)
    {
        MD_DelayMs((uint32_t)ms);
    }
}

void I_InitTimer(void)
{
}

void I_WaitVBL(int count)
{
    if (count > 0)
    {
        const int ms = (count * 1000) / 70;
        MD_DelayMs((uint32_t)ms);
    }
}
