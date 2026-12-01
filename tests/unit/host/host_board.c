/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Fake board for the host tests; see host_board.h.
 */

#include "host_board.h"

#include <fcntl.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <ucontext.h>
#include <unistd.h>

#include "doom/d_main.h"

/** @brief Defined in d_main.c; main.c of the board port declares it the same way. */
void D_DoomMain(void) __attribute__((weak));

#ifndef HOST_REPO_ROOT
#error "HOST_REPO_ROOT must name the repository root"
#endif

#define PANEL_BYTES        (DOOM_PLATFORM_FRAME_WIDTH * DOOM_PLATFORM_FRAME_HEIGHT * 3u)
#define OUTPUT_MAX         (1u << 20)
#define ENGINE_STACK_BYTES (8u * 1024u * 1024u)

static uint8_t panel_rgb[PANEL_BYTES];
static uint32_t present_calls;
static uint32_t poll_count;
static uint32_t clock_ms;
static uint32_t clock_sub_ms_us; /* microseconds past clock_ms */
static bool clock_frozen;
static bool image_missing;
static bool image_mapped;
static bool dump_requested;
static uint32_t last_dump_view_rows;
static uint32_t last_dump_tail_rows;
static host_tic_fn tic_callback;
static doom_input_t preset_input;
static bool catch_active;
static jmp_buf catch_jump;
static ucontext_t host_context;
static ucontext_t engine_context;
static uint8_t *engine_stack;
static host_stop_t stop_reason;
static char output[OUTPUT_MAX];
static char last_error[512];

static void map_image(void)
{
    if (image_mapped)
    {
        return;
    }
    const size_t window = 4u * 1024u * 1024u;
    void *at = (void *)(uintptr_t)DOOM_WAD_XIP_ADDRESS;
    void *got;
    if (image_missing)
    {
        got = mmap(at, window, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    }
    else
    {
        const int fd = open(HOST_REPO_ROOT "/engine/data/doom1.whx", O_RDONLY);
        if (fd < 0)
        {
            perror("open doom1.whx");
            exit(2);
        }
        got = mmap(at, window, PROT_READ, MAP_PRIVATE | MAP_FIXED_NOREPLACE, fd, 0);
        (void)close(fd);
    }
    if (got != at)
    {
        (void)fprintf(stderr, "host_board: cannot map the game image at the fixed address\n");
        exit(2);
    }
    image_mapped = true;
}

/** @brief Byte that fills the dead stack: 0, or HOST_STACK_FILL (hex) to find garbage-dependent
 * frames. */
static int stack_fill(void)
{
    const char *text = getenv("HOST_STACK_FILL");
    return (text != NULL) ? (int)strtol(text, NULL, 16) : 0;
}

/** @brief Leave the engine for good: switch back to host_run_engine() and never return here. */
static void stop_engine(host_stop_t reason)
{
    stop_reason = reason;
    (void)setcontext(&host_context);
}

/** @brief Body of the engine context. */
static void engine_main(void)
{
    MD_Init();
    if (MD_EnableImageMemoryMap() && (D_DoomMain != NULL))
    {
        D_DoomMain();
    }
    stop_reason = HOST_STOP_ENGINE_EXIT;
}

/**
 * @brief Run engine_main() on a fresh, zero-filled stack.
 *
 * pd_render.cpp reads a few uninitialised stack variables (valgrind: draw_patch_columns),
 * so the picture would otherwise depend on what the process left on its stack. A fresh
 * anonymous mapping is all zeros, which makes the frames repeatable.
 */
static void run_on_fresh_stack(void)
{
    void *stack =
        mmap(NULL, ENGINE_STACK_BYTES, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (stack == MAP_FAILED)
    {
        perror("mmap engine stack");
        exit(2);
    }
    engine_stack = stack;
    (void)memset(stack, stack_fill(), ENGINE_STACK_BYTES);
    (void)getcontext(&engine_context);
    engine_context.uc_stack.ss_sp = stack;
    engine_context.uc_stack.ss_size = ENGINE_STACK_BYTES;
    engine_context.uc_link = &host_context;
    makecontext(&engine_context, engine_main, 0);
    (void)swapcontext(&host_context, &engine_context);
    (void)munmap(stack, ENGINE_STACK_BYTES);
    engine_stack = NULL;
}

/**
 * @brief Fill the dead part of the engine stack, below the caller's frame.
 *
 * pd_render.cpp's draw_patch_columns() reads pixels[] entries it has not written (the
 * array is on the stack), so a frame can depend on what earlier calls left there. Once
 * per poll this clears everything below the current frame, which makes the leftovers
 * the same in every run.
 */
static void scrub_dead_stack(void)
{
    volatile uint8_t marker = 0u;
    const uintptr_t sp = (uintptr_t)&marker;
    const uintptr_t base = (uintptr_t)engine_stack;
    const uintptr_t red_zone = 1024u;
    if ((engine_stack != NULL) && (sp > (base + red_zone)) && (sp < (base + ENGINE_STACK_BYTES)))
    {
        (void)memset(engine_stack, stack_fill(), (size_t)(sp - base - red_zone));
    }
}

/** @brief Redirect stdout to a temporary file; returns the file descriptor to pass to
 * capture_end(). */
static int capture_begin(int *saved_stdout, char *path_template)
{
    (void)fflush(stdout);
    const int capture_fd = mkstemp(path_template);
    *saved_stdout = dup(STDOUT_FILENO);
    (void)dup2(capture_fd, STDOUT_FILENO);
    return capture_fd;
}

/** @brief Restore stdout; copy what was written into output[] and pick out the I_Error text. */
static void capture_end(int capture_fd, int saved_stdout, const char *path)
{
    (void)fflush(stdout);
    (void)dup2(saved_stdout, STDOUT_FILENO);
    (void)close(saved_stdout);
    const ssize_t size = pread(capture_fd, output, OUTPUT_MAX - 1u, 0);
    output[(size > 0) ? size : 0] = '\0';
    (void)close(capture_fd);
    (void)unlink(path);

    last_error[0] = '\0';
    const char *marker = strstr(output, "DOOM ERROR: ");
    if (marker != NULL)
    {
        marker += strlen("DOOM ERROR: ");
        const size_t length = strcspn(marker, "\r\n");
        const size_t copy = (length < sizeof(last_error) - 1u) ? length : sizeof(last_error) - 1u;
        (void)memcpy(last_error, marker, copy);
        last_error[copy] = '\0';
    }
}

host_stop_t host_run_engine(host_tic_fn fn)
{
    tic_callback = fn;
    present_calls = 0u;
    poll_count = 0u;
    clock_ms = 0u;
    clock_sub_ms_us = 0u;
    clock_frozen = false;
    output[0] = '\0';
    last_error[0] = '\0';

    char capture_path[] = "/tmp/host_board_XXXXXX";
    int saved_stdout;
    const int capture_fd = capture_begin(&saved_stdout, capture_path);
    run_on_fresh_stack();
    capture_end(capture_fd, saved_stdout, capture_path);
    return stop_reason;
}

bool host_catch_i_error(void (*fn)(void *), void *arg)
{
    char capture_path[] = "/tmp/host_board_XXXXXX";
    int saved_stdout;
    output[0] = '\0';
    const int capture_fd = capture_begin(&saved_stdout, capture_path);
    catch_active = true;
    const bool caught = (setjmp(catch_jump) != 0);
    if (!caught)
    {
        fn(arg);
    }
    catch_active = false;
    capture_end(capture_fd, saved_stdout, capture_path);
    return caught;
}

void host_board_set_image_missing(bool missing)
{
    image_missing = missing;
}

const uint8_t *host_panel_rgb(void)
{
    return panel_rgb;
}

uint32_t host_present_calls(void)
{
    return present_calls;
}

uint32_t host_poll_count(void)
{
    return poll_count;
}

const char *host_output(void)
{
    return output;
}

const char *host_last_error(void)
{
    return last_error;
}

bool host_dump_requested(void)
{
    return dump_requested;
}

void MD_Init(void)
{
}

bool MD_EnableImageMemoryMap(void)
{
    map_image();
    return true;
}

void host_set_input(const doom_input_t *input)
{
    (void)memset(&preset_input, 0, sizeof(preset_input));
    if (input != NULL)
    {
        preset_input = *input;
    }
}

void MD_PollInput(doom_input_t *input)
{
    *input = preset_input;
    scrub_dead_stack();
    if ((tic_callback != NULL) && !tic_callback(poll_count, input))
    {
        stop_engine(HOST_STOP_CALLBACK);
    }
    ++poll_count;
}

void MD_PresentIndexed(const uint8_t *pixels, const uint8_t *palette, uint32_t first_row,
                       uint32_t row_count)
{
    if ((pixels == NULL) || (palette == NULL) || (row_count == 0u) ||
        (first_row >= DOOM_PLATFORM_FRAME_HEIGHT) ||
        (row_count > (DOOM_PLATFORM_FRAME_HEIGHT - first_row)))
    {
        return;
    }
    ++present_calls;
    for (uint32_t row = 0u; row < row_count; ++row)
    {
        uint8_t *dest = &panel_rgb[(first_row + row) * DOOM_PLATFORM_FRAME_WIDTH * 3u];
        const uint8_t *src = &pixels[row * DOOM_PLATFORM_FRAME_WIDTH];
        for (uint32_t x = 0u; x < DOOM_PLATFORM_FRAME_WIDTH; ++x)
        {
            (void)memcpy(&dest[x * 3u], &palette[(size_t)src[x] * 3u], 3u);
        }
    }
}

void MD_ClearRows(uint32_t first_row, uint32_t row_count)
{
    if ((row_count == 0u) || (first_row >= DOOM_PLATFORM_FRAME_HEIGHT) ||
        (row_count > (DOOM_PLATFORM_FRAME_HEIGHT - first_row)))
    {
        return;
    }
    (void)memset(&panel_rgb[first_row * DOOM_PLATFORM_FRAME_WIDTH * 3u], 0,
                 (size_t)row_count * DOOM_PLATFORM_FRAME_WIDTH * 3u);
}

void MD_RequestFramebufferDump(bool with_readback)
{
    (void)with_readback;
    dump_requested = true;
}

void MD_TryDumpFramebuffer(const uint8_t *pixels, const uint8_t *palette, uint32_t width,
                           uint32_t height, const uint8_t *tail, uint32_t tail_height)
{
    (void)pixels;
    (void)palette;
    (void)width;
    (void)tail;
    last_dump_view_rows = height;
    last_dump_tail_rows = tail_height;
}

void host_last_dump_rows(uint32_t *view_rows, uint32_t *tail_rows)
{
    *view_rows = last_dump_view_rows;
    *tail_rows = last_dump_tail_rows;
}

uint32_t MD_GetTimeMs(void)
{
    return clock_frozen ? clock_ms : clock_ms++;
}

uint32_t MD_GetTimeUs(void)
{
    return (clock_ms * 1000u) + clock_sub_ms_us;
}

void host_freeze_clock_us(uint32_t microseconds)
{
    clock_frozen = true;
    clock_ms = microseconds / 1000u;
    clock_sub_ms_us = microseconds % 1000u;
}

void host_advance_clock_us(uint32_t microseconds)
{
    host_freeze_clock_us(MD_GetTimeUs() + microseconds);
}

void MD_DelayMs(uint32_t ms)
{
    clock_ms += ms;
    /* Only I_Error() and I_Quit() wait in a loop; there is nothing more to run. */
    if (ms >= 1000u)
    {
        if (catch_active)
        {
            longjmp(catch_jump, 1);
        }
        stop_engine(HOST_STOP_ENGINE_EXIT);
    }
}
