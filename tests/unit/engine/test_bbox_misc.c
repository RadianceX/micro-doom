/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Tests of the bounding box helpers (m_bbox.c) and the string helpers (m_misc.c).
 */

#include <limits.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "m_bbox.h"
#include "m_misc.h"
#include "unity.h"

void setUp(void)
{
}
void tearDown(void)
{
}

static void test_clear_box_makes_an_empty_box(void)
{
    fixed_t box[4];

    M_ClearBox(box);

    TEST_ASSERT_EQUAL_INT(INT_MIN, box[BOXTOP]);
    TEST_ASSERT_EQUAL_INT(INT_MIN, box[BOXRIGHT]);
    TEST_ASSERT_EQUAL_INT(INT_MAX, box[BOXBOTTOM]);
    TEST_ASSERT_EQUAL_INT(INT_MAX, box[BOXLEFT]);
}

static void test_add_to_box_grows_the_box_to_cover_the_points(void)
{
    fixed_t box[4];
    M_ClearBox(box);

    /* A point sets only one edge per axis (else-if), as in vanilla Doom: the first point of a
       cleared box becomes the left and bottom edge, a later one can then set right and top. */
    M_AddToBox(box, 10, 20);
    TEST_ASSERT_EQUAL_INT(10, box[BOXLEFT]);
    TEST_ASSERT_EQUAL_INT(20, box[BOXBOTTOM]);
    TEST_ASSERT_EQUAL_INT(INT_MIN, box[BOXRIGHT]);
    TEST_ASSERT_EQUAL_INT(INT_MIN, box[BOXTOP]);

    M_AddToBox(box, -5, 30);
    M_AddToBox(box, 7, -8);

    TEST_ASSERT_EQUAL_INT(30, box[BOXTOP]);
    TEST_ASSERT_EQUAL_INT(-8, box[BOXBOTTOM]);
    TEST_ASSERT_EQUAL_INT(-5, box[BOXLEFT]);
    TEST_ASSERT_EQUAL_INT(7, box[BOXRIGHT]);
}

static void test_str_to_int_reads_decimal_hex_and_octal(void)
{
    int value = -1;

    TEST_ASSERT_TRUE(M_StrToInt("42", &value));
    TEST_ASSERT_EQUAL_INT(42, value);
    TEST_ASSERT_TRUE(M_StrToInt("  -17", &value));
    TEST_ASSERT_EQUAL_INT(-17, value);
    TEST_ASSERT_TRUE(M_StrToInt("0x1F", &value));
    TEST_ASSERT_EQUAL_INT(31, value);
    TEST_ASSERT_TRUE(M_StrToInt("0X10", &value));
    TEST_ASSERT_EQUAL_INT(16, value);
    TEST_ASSERT_TRUE(M_StrToInt("017", &value));
    TEST_ASSERT_EQUAL_INT(15, value);
    value = 99;
    TEST_ASSERT_FALSE(M_StrToInt("abc", &value));
    TEST_ASSERT_EQUAL_INT(99, value);
}

static void test_force_case_changes_letters_only(void)
{
    char text[] = "Doom 1.9 e1m1!";

    M_ForceUppercase(text);
    TEST_ASSERT_EQUAL_STRING("DOOM 1.9 E1M1!", text);
    M_ForceLowercase(text);
    TEST_ASSERT_EQUAL_STRING("doom 1.9 e1m1!", text);
}

static void test_str_case_str_finds_ignoring_case(void)
{
    const char *haystack = "Hello World";

    TEST_ASSERT_EQUAL_PTR(haystack + 6, M_StrCaseStr(haystack, "WORLD"));
    TEST_ASSERT_EQUAL_PTR(haystack, M_StrCaseStr(haystack, "hello"));
    TEST_ASSERT_EQUAL_PTR(haystack, M_StrCaseStr(haystack, ""));
    TEST_ASSERT_NULL(M_StrCaseStr(haystack, "worlds"));
    TEST_ASSERT_NULL(M_StrCaseStr("ab", "abc"));
}

static void test_string_duplicate_makes_an_independent_copy(void)
{
    char original[] = "copy me";
    char *copy = M_StringDuplicate(original);

    TEST_ASSERT_NOT_EQUAL(original, copy);
    TEST_ASSERT_EQUAL_STRING("copy me", copy);
    original[0] = 'X';
    TEST_ASSERT_EQUAL_STRING("copy me", copy);
    free(copy);
}

static void test_string_copy_truncates_and_reports_it(void)
{
    char buffer[6];

    TEST_ASSERT_TRUE(M_StringCopy(buffer, "abcde", sizeof(buffer)));
    TEST_ASSERT_EQUAL_STRING("abcde", buffer);
    TEST_ASSERT_FALSE(M_StringCopy(buffer, "abcdefgh", sizeof(buffer)));
    TEST_ASSERT_EQUAL_STRING("abcde", buffer);
    TEST_ASSERT_FALSE(M_StringCopy(buffer, "x", 0u));
    TEST_ASSERT_TRUE(M_StringCopy(buffer, "", 1u));
    TEST_ASSERT_EQUAL_STRING("", buffer);
}

static void test_string_concat_appends_and_truncates(void)
{
    char buffer[8] = "ab";

    TEST_ASSERT_TRUE(M_StringConcat(buffer, "cd", sizeof(buffer)));
    TEST_ASSERT_EQUAL_STRING("abcd", buffer);
    TEST_ASSERT_FALSE(M_StringConcat(buffer, "efghij", sizeof(buffer)));
    TEST_ASSERT_EQUAL_STRING("abcdefg", buffer);
}

static void test_string_starts_and_ends_with(void)
{
    TEST_ASSERT_TRUE(M_StringStartsWith("doom1.whx", "doom"));
    TEST_ASSERT_FALSE(M_StringStartsWith("doom1.whx", "Doom"));
    TEST_ASSERT_FALSE(M_StringStartsWith("do", "doom"));
    TEST_ASSERT_TRUE(M_StringStartsWith("doom", ""));
    TEST_ASSERT_TRUE(M_StringEndsWith("doom1.whx", ".whx"));
    TEST_ASSERT_FALSE(M_StringEndsWith("doom1.whx", ".wad"));
    TEST_ASSERT_FALSE(M_StringEndsWith("x", "xx"));
    TEST_ASSERT_TRUE(M_StringEndsWith("doom", ""));
}

static void test_string_replace_replaces_every_occurrence(void)
{
    char *result = M_StringReplace("one two one", "one", "three");

    TEST_ASSERT_EQUAL_STRING("three two three", result);
    free(result);
    result = M_StringReplace("aaa", "a", "");
    TEST_ASSERT_EQUAL_STRING("", result);
    free(result);
    result = M_StringReplace("abc", "x", "y");
    TEST_ASSERT_EQUAL_STRING("abc", result);
    free(result);
}

static void test_string_join_concatenates_until_null(void)
{
    char *result = M_StringJoin("a", "bc", "def", NULL);

    TEST_ASSERT_EQUAL_STRING("abcdef", result);
    free(result);
    result = M_StringJoin("only", NULL);
    TEST_ASSERT_EQUAL_STRING("only", result);
    free(result);
}

static void test_snprintf_truncates_and_returns_the_stored_length(void)
{
    char buffer[8];

    TEST_ASSERT_EQUAL_INT(4, M_snprintf(buffer, sizeof(buffer), "%d-%d", 12, 3));
    TEST_ASSERT_EQUAL_STRING("12-3", buffer);
    TEST_ASSERT_EQUAL_INT(7, M_snprintf(buffer, sizeof(buffer), "%s", "abcdefghij"));
    TEST_ASSERT_EQUAL_STRING("abcdefg", buffer);
    TEST_ASSERT_EQUAL_INT(0, M_snprintf(buffer, 0u, "%s", "x"));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_clear_box_makes_an_empty_box);
    RUN_TEST(test_add_to_box_grows_the_box_to_cover_the_points);
    RUN_TEST(test_str_to_int_reads_decimal_hex_and_octal);
    RUN_TEST(test_force_case_changes_letters_only);
    RUN_TEST(test_str_case_str_finds_ignoring_case);
    RUN_TEST(test_string_duplicate_makes_an_independent_copy);
    RUN_TEST(test_string_copy_truncates_and_reports_it);
    RUN_TEST(test_string_concat_appends_and_truncates);
    RUN_TEST(test_string_starts_and_ends_with);
    RUN_TEST(test_string_replace_replaces_every_occurrence);
    RUN_TEST(test_string_join_concatenates_until_null);
    RUN_TEST(test_snprintf_truncates_and_returns_the_stored_length);
    return UNITY_END();
}
