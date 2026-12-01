/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Timedemo benchmark: microsecond timings per frame part and the report.
 */

#include <stdbool.h>
#include <stdio.h>

#include "doom_platform.h"
#include "d_loop.h"
#include "i_perf.h"

/** @brief State of one benchmark run. */
typedef struct
{
    bool active;                        /**< A run is in progress. */
    uint32_t dump_tic;                  /**< Demo tic to dump, 0 for none. */
    int start_gametic;                  /**< gametic at the start of the run. */
    uint32_t start_us;                  /**< Time at the start of the run. */
    uint32_t last_mark_us;              /**< Time of the previous frame mark. */
    bool have_mark;                     /**< last_mark_us is valid. */
    uint32_t frames;                    /**< Frames measured. */
    uint64_t frame_us;                  /**< Total time of the measured frames. */
    uint32_t begin_us[PERF_SLOT_COUNT]; /**< Start time of each open slot. */
    uint64_t slot_us[PERF_SLOT_COUNT];  /**< Total time per slot. */
} perf_run_t;

static perf_run_t perf_run;

void I_PerfStart(uint32_t dump_tic)
{
    const uint32_t now = MD_GetTimeUs();
    perf_run = (perf_run_t){0};
    perf_run.active = true;
    perf_run.dump_tic = dump_tic;
    perf_run.start_gametic = gametic;
    perf_run.start_us = now;
    /* Called from inside a game tic, so a slot can be open: time it from now. */
    for (uint32_t slot = 0u; slot < (uint32_t)PERF_SLOT_COUNT; ++slot)
    {
        perf_run.begin_us[slot] = now;
    }
}

void I_PerfFrameMark(void)
{
    const uint32_t now = MD_GetTimeUs();
    if (perf_run.have_mark)
    {
        perf_run.frame_us += (uint64_t)(uint32_t)(now - perf_run.last_mark_us);
        perf_run.frames++;
    }
    perf_run.last_mark_us = now;
    perf_run.have_mark = true;
}

void I_PerfBegin(perf_slot_t slot)
{
    perf_run.begin_us[slot] = MD_GetTimeUs();
}

void I_PerfEnd(perf_slot_t slot)
{
    const uint32_t now = MD_GetTimeUs();
    perf_run.slot_us[slot] += (uint64_t)(uint32_t)(now - perf_run.begin_us[slot]);
}

bool I_PerfRunning(void)
{
    return perf_run.active;
}

uint32_t I_PerfDumpTic(void)
{
    return perf_run.active ? perf_run.dump_tic : 0u;
}

uint32_t I_PerfDemoTic(void)
{
    uint32_t tic = 0u;
    if (perf_run.active && (gametic >= perf_run.start_gametic))
    {
        tic = (uint32_t)gametic - (uint32_t)perf_run.start_gametic;
    }
    return tic;
}

/** @brief Per-frame average of a total, 0 when no frame was measured. */
static unsigned long per_frame(uint64_t total, uint32_t frames)
{
    uint64_t average = 0u;
    if (frames != 0u)
    {
        average = total / frames;
    }
    return (unsigned long)average;
}

void I_PerfReport(void)
{
    const uint32_t elapsed_ms = (uint32_t)(MD_GetTimeUs() - perf_run.start_us) / 1000u;
    const uint32_t gametics = I_PerfDemoTic();
    const uint64_t fps_x100 =
        (elapsed_ms == 0u) ? 0u : (((uint64_t)gametics * 100000u) / elapsed_ms);

    uint64_t parts = 0u;
    for (uint32_t slot = 0u; slot < (uint32_t)PERF_SLOT_COUNT; ++slot)
    {
        parts += perf_run.slot_us[slot];
    }
    const uint64_t other = (perf_run.frame_us > parts) ? (perf_run.frame_us - parts) : 0u;

    printf("TIMEDEMO RESULT gametics=%lu ms=%lu fps_x100=%lu\r\n", (unsigned long)gametics,
           (unsigned long)elapsed_ms, (unsigned long)fps_x100);
    printf("PERF frames=%lu frame_us=%lu tics_us=%lu render_us=%lu present_us=%lu other_us=%lu\r\n",
           (unsigned long)perf_run.frames, per_frame(perf_run.frame_us, perf_run.frames),
           per_frame(perf_run.slot_us[PERF_TICS], perf_run.frames),
           per_frame(perf_run.slot_us[PERF_RENDER], perf_run.frames),
           per_frame(perf_run.slot_us[PERF_PRESENT], perf_run.frames),
           per_frame(other, perf_run.frames));
    perf_run.active = false;
}
