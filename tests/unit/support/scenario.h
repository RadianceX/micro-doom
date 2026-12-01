/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Scripted scenarios: a test body that drives the running engine one frame at a time.
 *
 * scn_run() boots the engine on the fake board and runs a script on a coroutine. The script
 * is ordinary test code: it calls the scn_* helpers to let the engine run (each helper hands
 * control back to the engine until the awaited frames have passed) and uses Unity assertions
 * on the engine's globals between them. Use RUN_TEST_ISOLATED() so every scenario starts with
 * fresh engine state.
 */

#ifndef SCENARIO_H
#define SCENARIO_H

#include <stdbool.h>
#include <stdint.h>

/** @brief Body of a scenario. */
typedef void (*scn_script_fn)(void);

/**
 * @brief Boot the engine, run @p script and stop.
 *
 * The engine runs one game tic per frame (singletics). If the script fails an assertion, or
 * the engine ends in I_Error() before the script finishes, the calling test fails.
 *
 * @param script Scenario body.
 */
void scn_run(scn_script_fn script);

/**
 * @brief Declare that the script ends the engine itself (the quit menu, I_Quit()).
 *
 * Call before scn_run(); the engine stopping before the script returns then counts as success.
 */
void scn_expect_engine_exit(void);

/**
 * @brief Let the engine run for @p frames frames.
 *
 * @param frames Number of frames (input polls).
 */
void scn_frames(unsigned frames);

/**
 * @brief Let the engine run until @p tics more game tics have passed.
 *
 * @param tics Number of game tics (gametic increments).
 */
void scn_tics(unsigned tics);

/**
 * @brief Let the engine run until @p condition is true, at most @p max_frames frames.
 *
 * @param condition  Predicate on the engine's state.
 * @param max_frames Limit; the test fails if it is reached.
 */
void scn_wait_until(bool (*condition)(void), unsigned max_frames);

/**
 * @brief Wait until any level is running (started from the menu, not by scn_start_level()).
 */
void scn_wait_until_level(void);

/**
 * @brief Start a new game and wait until the level is running (leveltime counting).
 *
 * @param skill   Skill 0..4 (0 = I'm too young to die).
 * @param episode Episode, 1 for the shareware image.
 * @param map     Map, 1..9.
 */
void scn_start_level(int skill, int episode, int map);

/**
 * @brief Press a key (an ev_keydown event), hold it for @p tics tics, then release it.
 *
 * @param key  Key code from doomkeys.h, or an ASCII character.
 * @param tics Tics to hold, at least 1.
 */
void scn_key(int key, unsigned tics);

/**
 * @brief Type a string of ASCII characters, one tic per key (cheats, text).
 *
 * @param text Characters to type.
 */
void scn_type(const char *text);

/**
 * @brief Post a key-down event without waiting.
 *
 * @param key Key code or ASCII character.
 */
void scn_key_down(int key);

/**
 * @brief Post a key-up event without waiting.
 *
 * @param key Key code or ASCII character.
 */
void scn_key_up(int key);

#endif
