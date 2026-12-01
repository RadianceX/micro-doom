/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Scripted scenarios; see scenario.h.
 */

#include "scenario.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>

#include "d_event.h"
#include "d_loop.h"
#include "doom/d_main.h"
#include "doom/doomstat.h"
#include "doom/g_game.h"
#include "host_board.h"
#include "unity.h"

#define SCRIPT_STACK_BYTES (1024u * 1024u)
#define LEVEL_START_LIMIT  (400u)
#define BOOT_POLLS         (3u)

static ucontext_t poll_context;
static ucontext_t script_context;
static scn_script_fn script_function;
static bool script_done;
static bool script_failed;
static bool engine_exit_expected;

/** @brief Engine side: called once per input poll; runs the script until it waits again. */
static bool poll_callback(uint32_t poll, doom_input_t *input)
{
    (void)input;
    if (script_done)
    {
        return false;
    }
    /* The first polls happen inside the engine's own start-up, before the title loop is set
       up (gamestate is not valid yet); let the engine settle before the script takes over. */
    if (poll < BOOT_POLLS)
    {
        return true;
    }
    (void)swapcontext(&poll_context, &script_context);
    return !script_done;
}

/** @brief Script side: entry point of the coroutine. */
static void script_entry(void)
{
    if (TEST_PROTECT())
    {
        singletics = true;
        script_function();
    }
    else
    {
        script_failed = true;
    }
    script_done = true;
    (void)swapcontext(&script_context, &poll_context);
}

void scn_expect_engine_exit(void)
{
    engine_exit_expected = true;
}

void scn_run(scn_script_fn script)
{
    /* TEST_PROTECT() in the script replaces Unity's abort frame; put the runner's back before
       any failure of this function, which would otherwise jump onto the script's stack. */
    jmp_buf runner_frame;
    (void)memcpy(&runner_frame, &Unity.AbortFrame, sizeof(runner_frame));
    script_function = script;
    script_done = false;
    script_failed = false;

    void *stack =
        mmap(NULL, SCRIPT_STACK_BYTES, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    TEST_ASSERT_NOT_EQUAL(MAP_FAILED, stack);
    (void)getcontext(&script_context);
    script_context.uc_stack.ss_sp = stack;
    script_context.uc_stack.ss_size = SCRIPT_STACK_BYTES;
    script_context.uc_link = &poll_context;
    makecontext(&script_context, script_entry, 0);

    const host_stop_t stop = host_run_engine(poll_callback);
    (void)munmap(stack, SCRIPT_STACK_BYTES);
    (void)memcpy(&Unity.AbortFrame, &runner_frame, sizeof(runner_frame));

    if (script_failed)
    {
        /* The assertion message went into the captured stdout; show its last line. */
        const char *output = host_output();
        const char *last_line = output;
        for (const char *c = output; *c != '\0'; ++c)
        {
            if ((*c == '\n') && (c[1] != '\0'))
            {
                last_line = c + 1;
            }
        }
        (void)printf("%s", last_line);
        TEST_FAIL_MESSAGE("scenario script failed");
    }
    if (engine_exit_expected && (stop == HOST_STOP_ENGINE_EXIT))
    {
        return;
    }
    if (!script_done || (stop == HOST_STOP_ENGINE_EXIT))
    {
        (void)printf("engine output: %s\n", host_output());
        TEST_FAIL_MESSAGE("the engine ended in I_Error() before the script finished");
    }
}

void scn_frames(unsigned frames)
{
    for (unsigned i = 0u; i < frames; ++i)
    {
        (void)swapcontext(&script_context, &poll_context);
    }
}

void scn_tics(unsigned tics)
{
    const int target = gametic + (int)tics;
    unsigned guard = 0u;
    while (gametic < target)
    {
        scn_frames(1u);
        TEST_ASSERT_LESS_THAN_UINT_MESSAGE(tics + 1000u, ++guard, "game tics do not advance");
    }
}

void scn_wait_until(bool (*condition)(void), unsigned max_frames)
{
    for (unsigned i = 0u; !condition(); ++i)
    {
        TEST_ASSERT_LESS_THAN_UINT_MESSAGE(max_frames, i, "condition not reached in time");
        scn_frames(1u);
    }
}

static int requested_episode;
static int requested_map;

/** @brief True once G_Ticker() has started the deferred new game. */
static bool new_game_taken(void)
{
    return gameaction == ga_nothing;
}

/** @brief True once the requested level is being played (not an attract-mode demo). */
static bool level_is_running(void)
{
    return (gamestate == GS_LEVEL) && (gameaction == ga_nothing) && !demoplayback &&
           (gameepisode == requested_episode) && (gamemap == requested_map) && (leveltime > 1);
}

static bool any_level_is_running(void)
{
    return (gamestate == GS_LEVEL) && (gameaction == ga_nothing) && !demoplayback &&
           (leveltime > 1);
}

void scn_wait_until_level(void)
{
    scn_wait_until(any_level_is_running, LEVEL_START_LIMIT);
}

void scn_start_level(int skill, int episode, int map)
{
    requested_episode = episode;
    requested_map = map;
    /* A pending title-loop step would cancel the new game (D_DoAdvanceDemo clears gameaction). */
    advancedemo = false;
    if (gamestate == GS_FINALE)
    {
        /* The finale does not take a deferred new game; start it the way G_DoNewGame() does. */
        gameaction = ga_nothing;
        G_InitNew((skill_t)skill, episode, map);
        scn_wait_until(level_is_running, LEVEL_START_LIMIT);
        return;
    }
    G_DeferedInitNew((skill_t)skill, episode, map, false);
    /* Restarting the level that is already running would satisfy level_is_running() at once;
       wait until the engine has taken the request first. */
    scn_wait_until(new_game_taken, LEVEL_START_LIMIT);
    scn_wait_until(level_is_running, LEVEL_START_LIMIT);
}

void scn_key_down(int key)
{
    event_t event = {.type = ev_keydown, .data1 = key, .data2 = key, .data3 = key};
    D_PostEvent(&event);
}

void scn_key_up(int key)
{
    event_t event = {.type = ev_keyup, .data1 = key, .data2 = key, .data3 = key};
    D_PostEvent(&event);
}

void scn_key(int key, unsigned tics)
{
    scn_key_down(key);
    scn_tics((tics > 0u) ? tics : 1u);
    scn_key_up(key);
    scn_tics(1u);
}

void scn_type(const char *text)
{
    for (const char *c = text; *c != '\0'; ++c)
    {
        scn_key((unsigned char)*c, 1u);
    }
}
