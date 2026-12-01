/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Platform bring-up order and timing for CY8CKIT-062-WIFI-BT.
 */

#include "cybsp.h"
#include "cyhal.h"

#include "doom_platform.h"
#include "target_internal.h"

static uint32_t timer_last_cycle;
static uint64_t timer_total_cycles;

void MD_Init(void)
{
    target_display_init();
    target_input_init();
    target_storage_init();
    target_display_self_test();
    target_storage_probe();

    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0u;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    timer_last_cycle = DWT->CYCCNT;
    timer_total_cycles = 0u;
}

/**
 * @brief CPU cycles since MD_Init().
 *
 * Extends the 32-bit DWT cycle counter; must be called at least once per 2^32
 * cycles (about 42 s at 100 MHz), which the game loop does.
 */
static uint64_t timer_cycles(void)
{
    const uint32_t current_cycle = DWT->CYCCNT;
    timer_total_cycles += (uint32_t)(current_cycle - timer_last_cycle);
    timer_last_cycle = current_cycle;
    return timer_total_cycles;
}

uint32_t MD_GetTimeMs(void)
{
    const uint64_t cycles_per_ms = (uint64_t)SystemCoreClock / 1000u;
    return (uint32_t)(timer_cycles() / cycles_per_ms);
}

uint32_t MD_GetTimeUs(void)
{
    const uint64_t cycles_per_us = (uint64_t)SystemCoreClock / 1000000u;
    return (uint32_t)(timer_cycles() / cycles_per_us);
}

void MD_DelayMs(uint32_t ms)
{
    (void)cyhal_system_delay_ms(ms);
}
