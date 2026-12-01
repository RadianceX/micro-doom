/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Tests of the cheat sequence matcher (m_cheat.c).
 */

#include <string.h>

#include "doomtype.h"
#include "m_cheat.h"
#include "unity.h"

void setUp(void)
{
}
void tearDown(void)
{
}

/** @brief Feed a string to a cheat; return the key index at which it first matched, or -1. */
static int feed(cheatseq_t *cheat, const char *keys)
{
    int matched_at = -1;
    for (size_t i = 0u; keys[i] != '\0'; ++i)
    {
        if (cht_CheckCheat(cheat, keys[i]) && (matched_at < 0))
        {
            matched_at = (int)i;
        }
    }
    return matched_at;
}

static void test_the_macro_records_the_sequence_length(void)
{
    cheatseq_t cheat = CHEAT("idkfa", 0);

    TEST_ASSERT_EQUAL_UINT8(5, cheat.sequence_len);
    TEST_ASSERT_EQUAL_UINT8(0, cheat.parameter_chars);
}

static void test_the_last_key_completes_a_sequence(void)
{
    cheatseq_t cheat = CHEAT("idkfa", 0);

    TEST_ASSERT_FALSE(cht_CheckCheat(&cheat, 'i'));
    TEST_ASSERT_FALSE(cht_CheckCheat(&cheat, 'd'));
    TEST_ASSERT_FALSE(cht_CheckCheat(&cheat, 'k'));
    TEST_ASSERT_FALSE(cht_CheckCheat(&cheat, 'f'));
    TEST_ASSERT_TRUE(cht_CheckCheat(&cheat, 'a'));
}

static void test_a_cheat_can_be_entered_again_after_a_match(void)
{
    cheatseq_t cheat = CHEAT("idkfa", 0);

    TEST_ASSERT_EQUAL_INT(4, feed(&cheat, "idkfa"));
    TEST_ASSERT_EQUAL_INT(4, feed(&cheat, "idkfa"));
}

static void test_a_wrong_key_restarts_the_sequence(void)
{
    cheatseq_t cheat = CHEAT("idkfa", 0);

    TEST_ASSERT_EQUAL_INT(-1, feed(&cheat, "idxkfa"));
    TEST_ASSERT_EQUAL_INT(4, feed(&cheat, "idkfa"));
}

static void test_a_wrong_key_that_starts_the_sequence_does_not_count_as_its_first_key(void)
{
    cheatseq_t cheat = CHEAT("idkfa", 0);

    /* The second 'i' mismatches 'd' and resets; it is not re-read as a new start (as in vanilla).
     */
    TEST_ASSERT_EQUAL_INT(-1, feed(&cheat, "iidkfa"));
}

static void test_parameters_follow_the_sequence(void)
{
    cheatseq_t cheat = CHEAT("idclev", 2);
    char parameters[2];

    TEST_ASSERT_EQUAL_INT(7, feed(&cheat, "idclev27"));

    cht_GetParam(&cheat, parameters);
    TEST_ASSERT_EQUAL_MEMORY("27", parameters, 2);
}

static void test_a_cheat_with_parameters_waits_for_all_of_them(void)
{
    cheatseq_t cheat = CHEAT("idclev", 2);

    TEST_ASSERT_EQUAL_INT(-1, feed(&cheat, "idclev2"));
    TEST_ASSERT_TRUE(cht_CheckCheat(&cheat, '9'));
}

static void test_a_truncated_cheat_with_parameters_never_matches(void)
{
    /* sequence_len claims six characters but the sequence has two (vanilla behaviour). */
    cheatseq_t cheat = {"id", 6, 2, 0, 0};

    TEST_ASSERT_EQUAL_INT(-1, feed(&cheat, "id12"));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_the_macro_records_the_sequence_length);
    RUN_TEST(test_the_last_key_completes_a_sequence);
    RUN_TEST(test_a_cheat_can_be_entered_again_after_a_match);
    RUN_TEST(test_a_wrong_key_restarts_the_sequence);
    RUN_TEST(test_a_wrong_key_that_starts_the_sequence_does_not_count_as_its_first_key);
    RUN_TEST(test_parameters_follow_the_sequence);
    RUN_TEST(test_a_cheat_with_parameters_waits_for_all_of_them);
    RUN_TEST(test_a_truncated_cheat_with_parameters_never_matches);
    return UNITY_END();
}
