/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Checks that the host test build itself works.
 */

#include "unity.h"

void setUp(void)
{
}
void tearDown(void)
{
}

static void test_unity_runs(void)
{
    TEST_ASSERT_EQUAL_INT(4, 2 + 2);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_unity_runs);
    return UNITY_END();
}
