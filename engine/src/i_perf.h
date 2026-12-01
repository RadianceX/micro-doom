/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Timedemo benchmark: per-frame timing probes and the result report.
 *
 * Implemented in engine/platform/perf.c. The probes always run; the timedemo
 * start resets them and the end of the demo prints the averages.
 */

#ifndef I_PERF_H
#define I_PERF_H

#include <stdbool.h>
#include <stdint.h>

/** @brief Parts of a frame that are timed separately. */
typedef enum
{
    PERF_TICS,      /**< Game logic: TryRunTics(). */
    PERF_RENDER,    /**< Rendering: D_Display(). */
    PERF_PRESENT,   /**< Screen transfer: MD_PresentIndexed(). */
    PERF_SLOT_COUNT /**< Number of slots. */
} perf_slot_t;

/**
 * @brief Reset all timings and start a benchmark run at the current gametic.
 *
 * @param dump_tic Demo tic (gametic offset from this start) whose frame is
 *                 dumped, or 0 for none.
 */
void I_PerfStart(uint32_t dump_tic);

/** @brief Mark the start of a frame; the time since the previous mark is one frame. */
void I_PerfFrameMark(void);

/**
 * @brief Start timing one part of the frame.
 *
 * @param slot Part being timed.
 */
void I_PerfBegin(perf_slot_t slot);

/**
 * @brief Stop timing one part of the frame and add the time to its total.
 *
 * @param slot Part being timed; must match the preceding I_PerfBegin().
 */
void I_PerfEnd(perf_slot_t slot);

/**
 * @brief Demo tic whose frame is to be dumped.
 *
 * @return The dump tic passed to I_PerfStart() while a run is active, else 0.
 */
uint32_t I_PerfDumpTic(void);

/**
 * @brief Demo tics elapsed in the active run.
 *
 * @return gametic minus the gametic at I_PerfStart(), or 0 when no run is active.
 */
uint32_t I_PerfDemoTic(void);

/**
 * @brief Whether a benchmark run is in progress.
 *
 * @return true from I_PerfStart() until I_PerfReport().
 */
bool I_PerfRunning(void);

/**
 * @brief Print the TIMEDEMO RESULT and PERF lines and end the run.
 */
void I_PerfReport(void);

#endif
