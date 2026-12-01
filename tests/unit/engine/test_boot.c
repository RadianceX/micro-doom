/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief The engine boots on the fake board and shows the title screen.
 */

#include <string.h>

#include "host_board.h"
#include "host_isolate.h"
#include "unity.h"

void setUp(void)
{
}
void tearDown(void)
{
}

static bool stop_at_poll_100(uint32_t poll, doom_input_t *input)
{
    (void)input;
    return poll < 100u;
}

static size_t distinct_colours(const uint8_t *rgb, size_t pixels)
{
    static uint8_t seen[1u << 21];
    size_t count = 0u;
    (void)memset(seen, 0, sizeof(seen));
    for (size_t i = 0u; i < pixels; ++i)
    {
        const uint32_t key = ((uint32_t)rgb[i * 3u] << 16) | ((uint32_t)rgb[(i * 3u) + 1u] << 8) |
                             rgb[(i * 3u) + 2u];
        const uint32_t slot = key >> 3;
        const uint8_t bit = (uint8_t)(1u << (key & 7u));
        if ((seen[slot] & bit) == 0u)
        {
            seen[slot] |= bit;
            ++count;
        }
    }
    return count;
}

static void test_engine_boots_to_title_and_presents_frames(void)
{
    const host_stop_t stop = host_run_engine(stop_at_poll_100);

    TEST_ASSERT_EQUAL_INT(HOST_STOP_CALLBACK, stop);
    TEST_ASSERT_GREATER_THAN_UINT32(0u, host_present_calls());
    TEST_ASSERT_GREATER_THAN_size_t(
        50u,
        distinct_colours(host_panel_rgb(), DOOM_PLATFORM_FRAME_WIDTH * DOOM_PLATFORM_FRAME_HEIGHT));
}

static void test_missing_image_reports_error(void)
{
    host_board_set_image_missing(true);

    const host_stop_t stop = host_run_engine(stop_at_poll_100);

    TEST_ASSERT_EQUAL_INT(HOST_STOP_ENGINE_EXIT, stop);
    TEST_ASSERT_NOT_NULL(strstr(host_last_error(), "QSPI WHX missing"));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_engine_boots_to_title_and_presents_frames);
    RUN_TEST_ISOLATED(test_missing_image_reports_error);
    return UNITY_END();
}
