/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Tests of the fixed-point arithmetic (m_fixed.c) and the lookup tables (tables.c).
 */

#include <limits.h>
#include <math.h>
#include <stdlib.h>

#include "m_fixed.h"
#include "tables.h"
#include "unity.h"

void setUp(void)
{
}
void tearDown(void)
{
}

static void test_fixed_mul_of_units_and_halves(void)
{
    TEST_ASSERT_EQUAL_INT(FRACUNIT, FixedMul(FRACUNIT, FRACUNIT));
    TEST_ASSERT_EQUAL_INT(3 * FRACUNIT, FixedMul(FRACUNIT + (FRACUNIT / 2), 2 * FRACUNIT));
    TEST_ASSERT_EQUAL_INT(FRACUNIT / 4, FixedMul(FRACUNIT / 2, FRACUNIT / 2));
    TEST_ASSERT_EQUAL_INT(0, FixedMul(0, 12345 * FRACUNIT));
}

static void test_fixed_mul_keeps_signs_and_rounds_toward_minus_infinity(void)
{
    TEST_ASSERT_EQUAL_INT(-FRACUNIT / 2, FixedMul(-FRACUNIT / 2, FRACUNIT));
    TEST_ASSERT_EQUAL_INT(FRACUNIT / 2, FixedMul(-FRACUNIT / 2, -FRACUNIT));
    /* (-1 * 1) >> 16 is -1: the shift floors. */
    TEST_ASSERT_EQUAL_INT(-1, FixedMul(-1, 1));
    TEST_ASSERT_EQUAL_INT(0, FixedMul(1, 1));
}

static void test_fixed_mul_uses_64_bit_intermediate(void)
{
    /* 20000.0 * 1.5 = 30000.0 is within range, though the raw product overflows 32 bits. */
    TEST_ASSERT_EQUAL_INT(30000 * FRACUNIT, FixedMul(20000 * FRACUNIT, FRACUNIT + (FRACUNIT / 2)));
}

static void test_fixed_div_exact_results(void)
{
    TEST_ASSERT_EQUAL_INT(FRACUNIT / 2, FixedDiv(FRACUNIT, 2 * FRACUNIT));
    TEST_ASSERT_EQUAL_INT(3 * FRACUNIT, FixedDiv(6 * FRACUNIT, 2 * FRACUNIT));
    TEST_ASSERT_EQUAL_INT(-FRACUNIT, FixedDiv(FRACUNIT, -FRACUNIT));
    TEST_ASSERT_EQUAL_INT(0, FixedDiv(0, FRACUNIT));
}

static void test_fixed_div_saturates_on_overflow_and_zero_divisor(void)
{
    TEST_ASSERT_EQUAL_INT(INT_MAX, FixedDiv(1 << 28, 1 << 14));
    TEST_ASSERT_EQUAL_INT(INT_MIN, FixedDiv(-(1 << 28), 1 << 14));
    TEST_ASSERT_EQUAL_INT(INT_MAX, FixedDiv(FRACUNIT, 0));
    TEST_ASSERT_EQUAL_INT(INT_MIN, FixedDiv(-FRACUNIT, 0));
    /* Just below the limit the division still happens: ((2^28 - 1) << 16) / 2^14. */
    TEST_ASSERT_EQUAL_INT(1073741820, FixedDiv((1 << 28) - 1, 1 << 14));
}

static void test_finesine_matches_sine_over_the_full_circle(void)
{
    int worst = 0;
    for (int i = 0; i < FINEANGLES; ++i)
    {
        const double angle = ((double)i + 0.5) * 2.0 * M_PI / (double)FINEANGLES;
        const int expected = (int)lround(sin(angle) * 65536.0);
        const int error = abs(finesine(i) - expected);
        worst = (error > worst) ? error : worst;
    }
    TEST_ASSERT_LESS_OR_EQUAL_INT(2, worst);
}

static void test_finecosine_is_sine_shifted_by_a_quarter_turn(void)
{
    for (int i = 0; i < FINEANGLES; i += 17)
    {
        TEST_ASSERT_EQUAL_INT(finesine(i + (FINEANGLES / 4)), finecosine(i));
    }
    TEST_ASSERT_LESS_OR_EQUAL_INT(2, abs(finecosine(0) - 65536));
}

static void test_finetangent_matches_tangent_away_from_the_poles(void)
{
    for (int i = 256; i < (FINEANGLES / 2) - 256; ++i)
    {
        const double angle =
            ((double)(i - (FINEANGLES / 4)) + 0.5) * 2.0 * M_PI / (double)FINEANGLES;
        const double expected = tan(angle) * 65536.0;
        const double tolerance = fabs(expected) * 0.002 + 3.0;
        TEST_ASSERT_TRUE_MESSAGE(fabs((double)finetangent(i) - expected) <= tolerance,
                                 "finetangent differs from tan()");
    }
}

static void test_tantoangle_matches_arctangent(void)
{
    TEST_ASSERT_EQUAL_UINT32(0u, tantoangle[0]);
    TEST_ASSERT_UINT32_WITHIN(1u << 16, ANG45, tantoangle[SLOPERANGE]);
    for (int i = 0; i <= SLOPERANGE; i += 7)
    {
        const double expected = atan((double)i / (double)SLOPERANGE) / (2.0 * M_PI) * 4294967296.0;
        TEST_ASSERT_TRUE_MESSAGE(fabs((double)tantoangle[i] - expected) <= (double)(1u << 17),
                                 "tantoangle differs from atan()");
    }
}

static void test_gamma_tables_are_monotonic_and_get_brighter(void)
{
    for (int level = 0; level < 4; ++level)
    {
        TEST_ASSERT_EQUAL_UINT8(255, gammatable[level][255]);
        for (int i = 1; i < 256; ++i)
        {
            TEST_ASSERT_GREATER_OR_EQUAL_UINT8(gammatable[level][i - 1], gammatable[level][i]);
        }
    }
    for (int level = 1; level < 4; ++level)
    {
        TEST_ASSERT_GREATER_THAN_UINT8(gammatable[level - 1][100], gammatable[level][100]);
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_fixed_mul_of_units_and_halves);
    RUN_TEST(test_fixed_mul_keeps_signs_and_rounds_toward_minus_infinity);
    RUN_TEST(test_fixed_mul_uses_64_bit_intermediate);
    RUN_TEST(test_fixed_div_exact_results);
    RUN_TEST(test_fixed_div_saturates_on_overflow_and_zero_divisor);
    RUN_TEST(test_finesine_matches_sine_over_the_full_circle);
    RUN_TEST(test_finecosine_is_sine_shifted_by_a_quarter_turn);
    RUN_TEST(test_finetangent_matches_tangent_away_from_the_poles);
    RUN_TEST(test_tantoangle_matches_arctangent);
    RUN_TEST(test_gamma_tables_are_monotonic_and_get_brighter);
    return UNITY_END();
}
