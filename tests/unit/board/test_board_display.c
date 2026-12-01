/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Tests of the TFT code of the board port (display.c): panel start-up, the self-test, the
 *        palette to bus-bits path of MD_PresentIndexed() and the row read-back.
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "board_fakes.h"
#include "doom_platform.h"
#include "host_isolate.h"
#include "target_internal.h"
#include "unity.h"

#define MAX_STREAM_BYTES (200u * 640u)

static uint8_t streamed[MAX_STREAM_BYTES];
static size_t streamed_length;
static unsigned stream_calls;
static uint8_t readback_gray[8];
static unsigned readback_calls;
static unsigned read_stream_length;

static void write_stream(uint8_t *data, int length)
{
    ++stream_calls;
    if ((streamed_length + (size_t)length) <= sizeof(streamed))
    {
        (void)memcpy(&streamed[streamed_length], data, (size_t)length);
    }
    streamed_length += (size_t)length;
}

/** @brief The panel's answer: a dummy byte, then R, G, B of the pixel, all of the next gray. */
static void read_stream(uint8_t *data, int length)
{
    read_stream_length = (unsigned)length;
    for (int i = 0; i < length; ++i)
    {
        data[i] = (uint8_t)i;
    }
    if (length == 8)
    {
        const uint8_t gray = readback_gray[readback_calls++ % sizeof(readback_gray)];
        data[0] = 0u;
        data[1] = gray;
        data[2] = gray;
        data[3] = gray;
    }
}

void setUp(void)
{
    fakes_reset();
    streamed_length = 0u;
    stream_calls = 0u;
    readback_calls = 0u;
    read_stream_length = 0u;
    /* The four self-test pixels (white, green, red, blue-ish) and the two cleared corners. */
    static const uint8_t grays[] = {0xFFu, 0x1Cu, 0xE0u, 0x03u, 0u, 0u};
    (void)memcpy(readback_gray, grays, sizeof(grays));
    mtb_st7789v_write_data_stream_fake.custom_fake = write_stream;
    mtb_st7789v_read_data_stream_fake.custom_fake = read_stream;
}

void tearDown(void)
{
}

static void init_thunk(void *arg)
{
    (void)arg;
    target_display_init();
}

/** @brief The data bytes that followed the n-th write of command @p command. */
static unsigned commands_equal(const uint8_t *expected, unsigned count)
{
    unsigned matches = 0u;
    for (unsigned i = 0u; (i < count) && (i < mtb_st7789v_write_command_fake.call_count); ++i)
    {
        matches += (mtb_st7789v_write_command_fake.arg0_history[i] == expected[i]) ? 1u : 0u;
    }
    return matches;
}

static void test_init_wires_the_pins_and_sends_the_panel_setup(void)
{
    fakes_capture_begin();
    target_display_init();
    const char *output = fakes_capture_end();

    TEST_ASSERT_EQUAL_UINT(1u, mtb_st7789v_init8_fake.call_count);
    const mtb_st7789v_pins_t *pins = mtb_st7789v_init8_fake.arg0_val;
    TEST_ASSERT_EQUAL_UINT32(CYBSP_J2_2, pins->db08);
    TEST_ASSERT_EQUAL_UINT32(CYBSP_J2_12, pins->db12);
    TEST_ASSERT_EQUAL_UINT32(CYBSP_D7, pins->db13);
    TEST_ASSERT_EQUAL_UINT32(CYBSP_D9, pins->db15);
    TEST_ASSERT_EQUAL_UINT32(CYBSP_D10, pins->nrd);
    TEST_ASSERT_EQUAL_UINT32(CYBSP_D11, pins->nwr);
    TEST_ASSERT_EQUAL_UINT32(CYBSP_D12, pins->dc);
    TEST_ASSERT_EQUAL_UINT32(CYBSP_D13, pins->rst);
    TEST_ASSERT_NOT_NULL(strstr(output, "TEST PASS: TFT GPIO init\r\n"));

    /* Reset low for 10 ms, high for 120 ms, sleep out, then the settings, then display on. */
    TEST_ASSERT_EQUAL_UINT(2u, mtb_st7789v_write_reset_pin_fake.call_count);
    TEST_ASSERT_FALSE(mtb_st7789v_write_reset_pin_fake.arg0_history[0]);
    TEST_ASSERT_TRUE(mtb_st7789v_write_reset_pin_fake.arg0_history[1]);
    TEST_ASSERT_EQUAL_UINT32(10u, cyhal_system_delay_ms_fake.arg0_history[0]);
    TEST_ASSERT_EQUAL_UINT32(120u, cyhal_system_delay_ms_fake.arg0_history[1]);
    static const uint8_t expected_commands[] = {0x11, 0x36, 0x3A, 0xB2, 0xB7, 0xBB, 0xC0,
                                                0xC2, 0xC3, 0xC4, 0xC6, 0xD0, 0x20, 0x29};
    TEST_ASSERT_EQUAL_UINT(sizeof(expected_commands), mtb_st7789v_write_command_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(sizeof(expected_commands),
                           commands_equal(expected_commands, sizeof(expected_commands)));
    TEST_ASSERT_EQUAL_UINT8(0xA0u,
                            mtb_st7789v_write_data_fake.arg0_history[0]); /* 0x36: rotation */
    TEST_ASSERT_EQUAL_UINT8(0x65u, mtb_st7789v_write_data_fake.arg0_history[1]); /* 0x3A: RGB565 */
    TEST_ASSERT_EQUAL_UINT(3u, stream_calls); /* the porch, voltage and power settings */
}

static void test_a_failing_gpio_init_stops_start_up(void)
{
    mtb_st7789v_init8_fake.return_val = 0x44u;
    fakes_capture_begin();

    const bool left = fakes_catch(init_thunk, NULL);
    const char *output = fakes_capture_end();

    TEST_ASSERT_TRUE(left);
    TEST_ASSERT_TRUE(fakes_assertion_failed());
    TEST_ASSERT_NOT_NULL(strstr(output, "TFT GPIO init failed: 0x00000044\r\n"));
    TEST_ASSERT_EQUAL_UINT(0u, mtb_st7789v_write_command_fake.call_count);
}

/** @brief RGB565 of a gray level, as framebuffer_color() builds it (green is not shifted evenly).
 */
static uint16_t gray_color(uint8_t level)
{
    return (uint16_t)(((level >> 3) << 11) | ((level >> 2) << 5) | (level >> 3));
}

static void test_the_self_test_draws_four_corner_pixels_and_reads_them_back(void)
{
    target_display_init();
    mtb_st7789v_write_command_fake.call_count = 0u;
    stream_calls = 0u;
    streamed_length = 0u;

    fakes_capture_begin();
    target_display_self_test();
    const char *output = fakes_capture_end();

    /* 200 rows of 320 RGB565 pixels. */
    TEST_ASSERT_EQUAL_UINT(200u, stream_calls);
    TEST_ASSERT_EQUAL_size_t(200u * 640u, streamed_length);
    const uint16_t white = gray_color(0xFFu);
    TEST_ASSERT_EQUAL_HEX8((uint8_t)(white >> 8), streamed[0]);
    TEST_ASSERT_EQUAL_HEX8((uint8_t)white, streamed[1]);
    const uint16_t green = gray_color(0x1Cu);
    TEST_ASSERT_EQUAL_HEX8((uint8_t)(green >> 8), streamed[319u * 2u]);
    TEST_ASSERT_EQUAL_HEX8((uint8_t)green, streamed[(319u * 2u) + 1u]);
    const uint16_t red = gray_color(0xE0u);
    TEST_ASSERT_EQUAL_HEX8((uint8_t)(red >> 8), streamed[199u * 640u]);
    const uint16_t blue = gray_color(0x03u);
    TEST_ASSERT_EQUAL_HEX8((uint8_t)blue, streamed[(199u * 640u) + (319u * 2u) + 1u]);
    TEST_ASSERT_EQUAL_HEX8(0u, streamed[640u + 10u]); /* everything else is black */

    TEST_ASSERT_NOT_NULL(strstr(output, "TEST PASS: TFT frame transfer\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "TFT GRAM pixel (0,20): 00 ff ff ff"));
    TEST_ASSERT_NOT_NULL(strstr(output, "TFT GRAM pixel (319,219):"));
    TEST_ASSERT_NOT_NULL(strstr(output, "TEST PASS: TFT pixel readback\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "TFT GRAM pixel (0,239):"));
    TEST_ASSERT_NOT_NULL(strstr(output, "TEST PASS: TFT border clear\r\n"));
}

static void test_the_readback_tolerates_four_levels_but_not_five(void)
{
    target_display_init();
    readback_gray[0] = 0xFFu - 4u;

    fakes_capture_begin();
    target_display_self_test();
    const char *within = fakes_capture_end();
    TEST_ASSERT_NOT_NULL(strstr(within, "TEST PASS: TFT pixel readback"));

    readback_calls = 0u;
    readback_gray[0] = 0xFFu - 5u;
    fakes_capture_begin();
    target_display_self_test();
    const char *beyond = fakes_capture_end();
    TEST_ASSERT_NOT_NULL(strstr(beyond, "TEST FAIL: TFT pixel readback"));
}

static void test_a_border_that_is_not_black_fails_the_border_check(void)
{
    target_display_init();
    readback_gray[4] = 0x20u;

    fakes_capture_begin();
    target_display_self_test();
    const char *output = fakes_capture_end();

    TEST_ASSERT_NOT_NULL(strstr(output, "TEST FAIL: TFT border clear\r\n"));
}

/** @brief Bus bits that the port expects for one byte on P9, P0 and P13. */
static void expected_bus(uint8_t byte, uint32_t *p9, uint32_t *p0, uint32_t *p13)
{
    *p9 = (uint32_t)((byte & 0x07u) | ((byte & 0x18u) << 1));
    *p0 = (uint32_t)((byte & 0x20u) >> 3);
    *p13 = (uint32_t)((byte & 0xC0u) >> 6);
}

static void test_a_presented_row_sets_the_window_and_ends_on_the_last_pixels_low_byte(void)
{
    static uint8_t pixels[320u * 2u];
    static uint8_t palette[768];
    (void)memset(pixels, 3, sizeof(pixels));
    pixels[sizeof(pixels) - 1u] = 7u; /* the last pixel uses palette entry 7 */
    palette[(7u * 3u) + 0u] = 0xF8u;  /* RGB565 0xF81F: red and blue */
    palette[(7u * 3u) + 1u] = 0x00u;
    palette[(7u * 3u) + 2u] = 0xF8u;
    stub_gpio_ports[9].OUT = 0xAAAA0000u | 0x08u; /* bits outside the data pins stay */
    stub_gpio_ports[0].OUT = 0x5000u | 0x01u;
    stub_gpio_ports[13].OUT = 0x700u;

    MD_PresentIndexed(pixels, palette, 30u, 2u);

    /* Column window 0..319, row window 30..31, then memory write. */
    TEST_ASSERT_EQUAL_UINT(3u, mtb_st7789v_write_command_fake.call_count);
    TEST_ASSERT_EQUAL_HEX8(0x2Au, mtb_st7789v_write_command_fake.arg0_history[0]);
    TEST_ASSERT_EQUAL_HEX8(0x2Bu, mtb_st7789v_write_command_fake.arg0_history[1]);
    TEST_ASSERT_EQUAL_HEX8(0x2Cu, mtb_st7789v_write_command_fake.arg0_history[2]);
    static const uint8_t window_data[] = {0x00, 0x00, 0x01, 0x3F, 0x00, 30, 0x00, 31};
    for (size_t i = 0u; i < sizeof(window_data); ++i)
    {
        TEST_ASSERT_EQUAL_HEX8(window_data[i], mtb_st7789v_write_data_fake.arg0_history[i]);
    }
    TEST_ASSERT_EQUAL_UINT(1u, Cy_GPIO_Write_fake.call_count);
    TEST_ASSERT_EQUAL_PTR(GPIO_PRT12, Cy_GPIO_Write_fake.arg0_val);

    /* 0xF81F: the last byte on the bus is the low byte 0x1F. */
    uint32_t p9;
    uint32_t p0;
    uint32_t p13;
    expected_bus(0x1Fu, &p9, &p0, &p13);
    TEST_ASSERT_EQUAL_HEX32((0xAAAA0000u | 0x08u) & ~0x37u & 0xFFFFFFFFu,
                            stub_gpio_ports[9].OUT & ~0x37u);
    TEST_ASSERT_EQUAL_HEX32(p9, stub_gpio_ports[9].OUT & 0x37u);
    TEST_ASSERT_EQUAL_HEX32(p0, stub_gpio_ports[0].OUT & 0x04u);
    TEST_ASSERT_EQUAL_HEX32(0x5000u & ~0x04u, stub_gpio_ports[0].OUT & ~0x04u & 0x5000u);
    TEST_ASSERT_EQUAL_HEX32(p13, stub_gpio_ports[13].OUT & 0x03u);
    TEST_ASSERT_EQUAL_HEX32(0x700u, stub_gpio_ports[13].OUT & ~0x03u);
    TEST_ASSERT_EQUAL_HEX32(0x01u, stub_gpio_ports[12].OUT_CLR);
    TEST_ASSERT_EQUAL_HEX32(0x01u, stub_gpio_ports[12].OUT_SET);
}

static void test_each_palette_color_maps_to_its_rgb565_low_byte_on_the_bus(void)
{
    static const struct
    {
        uint8_t r, g, b;
    } colors[] = {{0, 0, 0}, {255, 255, 255}, {0, 255, 0}, {0, 0, 255}, {255, 0, 0}, {16, 32, 8}};
    static uint8_t pixels[320u];
    static uint8_t palette[768];

    for (size_t i = 0u; i < sizeof(colors) / sizeof(colors[0]); ++i)
    {
        (void)memset(pixels, 1, sizeof(pixels));
        palette[3u] = colors[i].r;
        palette[4u] = colors[i].g;
        palette[5u] = colors[i].b;
        MD_PresentIndexed(pixels, palette, 0u, 1u);

        const uint16_t color =
            (uint16_t)(((colors[i].r >> 3) << 11) | ((colors[i].g >> 2) << 5) | (colors[i].b >> 3));
        uint32_t p9;
        uint32_t p0;
        uint32_t p13;
        expected_bus((uint8_t)color, &p9, &p0, &p13);
        TEST_ASSERT_EQUAL_HEX32_MESSAGE(p9, stub_gpio_ports[9].OUT & 0x37u, "P9");
        TEST_ASSERT_EQUAL_HEX32_MESSAGE(p0, stub_gpio_ports[0].OUT & 0x04u, "P0");
        TEST_ASSERT_EQUAL_HEX32_MESSAGE(p13, stub_gpio_ports[13].OUT & 0x03u, "P13");
    }
}

static void test_presenting_outside_the_panel_or_with_null_buffers_does_nothing(void)
{
    static uint8_t pixels[320u * 240u];
    static uint8_t palette[768];

    MD_PresentIndexed(NULL, palette, 0u, 1u);
    MD_PresentIndexed(pixels, NULL, 0u, 1u);
    MD_PresentIndexed(pixels, palette, 0u, 0u);
    MD_PresentIndexed(pixels, palette, 240u, 1u);
    MD_PresentIndexed(pixels, palette, 239u, 2u);
    MD_PresentIndexed(pixels, palette, 0u, 241u);
    MD_PresentIndexed(pixels, palette, UINT32_MAX, 2u);

    TEST_ASSERT_EQUAL_UINT(0u, mtb_st7789v_write_command_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(0u, Cy_GPIO_Write_fake.call_count);

    MD_PresentIndexed(pixels, palette, 239u, 1u);
    MD_PresentIndexed(pixels, palette, 0u, 240u);
    TEST_ASSERT_EQUAL_UINT(2u, Cy_GPIO_Write_fake.call_count);
}

static void test_clearing_rows_blanks_them_and_checks_the_range(void)
{
    stub_gpio_ports[9].OUT = 0xFFu;
    stub_gpio_ports[13].OUT = 0xFFu;
    stub_gpio_ports[0].OUT = 0xFFu;

    MD_ClearRows(10u, 5u);

    TEST_ASSERT_EQUAL_UINT(3u, mtb_st7789v_write_command_fake.call_count);
    TEST_ASSERT_EQUAL_HEX8(10u, mtb_st7789v_write_data_fake.arg0_history[5]);
    TEST_ASSERT_EQUAL_HEX8(14u, mtb_st7789v_write_data_fake.arg0_history[7]);
    TEST_ASSERT_EQUAL_HEX32(0u, stub_gpio_ports[9].OUT & 0x37u);
    TEST_ASSERT_EQUAL_HEX32(0u, stub_gpio_ports[0].OUT & 0x04u);
    TEST_ASSERT_EQUAL_HEX32(0u, stub_gpio_ports[13].OUT & 0x03u);
    TEST_ASSERT_EQUAL_HEX32(0xC8u, stub_gpio_ports[9].OUT & ~0x37u); /* other bits kept */

    mtb_st7789v_write_command_fake.call_count = 0u;
    MD_ClearRows(0u, 0u);
    MD_ClearRows(240u, 1u);
    MD_ClearRows(239u, 2u);
    MD_ClearRows(0u, 241u);
    MD_ClearRows(UINT32_MAX, 1u);
    TEST_ASSERT_EQUAL_UINT(0u, mtb_st7789v_write_command_fake.call_count);
    MD_ClearRows(239u, 1u);
    TEST_ASSERT_EQUAL_UINT(3u, mtb_st7789v_write_command_fake.call_count);
}

static void test_reading_a_row_back_skips_the_dummy_byte(void)
{
    uint8_t rgb[960];

    target_display_read_row(77u, rgb, sizeof(rgb));

    TEST_ASSERT_EQUAL_HEX8(0x2Au, mtb_st7789v_write_command_fake.arg0_history[0]);
    TEST_ASSERT_EQUAL_HEX8(0x2Bu, mtb_st7789v_write_command_fake.arg0_history[1]);
    TEST_ASSERT_EQUAL_HEX8(0x2Eu, mtb_st7789v_write_command_fake.arg0_history[2]);
    TEST_ASSERT_EQUAL_HEX8(0x01u, mtb_st7789v_write_data_fake.arg0_history[2]);
    TEST_ASSERT_EQUAL_HEX8(0x3Fu, mtb_st7789v_write_data_fake.arg0_history[3]);
    TEST_ASSERT_EQUAL_HEX8(0u, mtb_st7789v_write_data_fake.arg0_history[4]);
    TEST_ASSERT_EQUAL_HEX8(77u, mtb_st7789v_write_data_fake.arg0_history[5]);
    TEST_ASSERT_EQUAL_UINT(961u, read_stream_length);
    TEST_ASSERT_EQUAL_HEX8(1u, rgb[0]); /* byte 0 of the stream is the dummy byte */
    TEST_ASSERT_EQUAL_HEX8(0u, rgb[255]);
}

static void test_reading_a_short_or_long_row_is_clamped_to_the_row_length(void)
{
    uint8_t rgb[2000];

    target_display_read_row(0u, rgb, 10u);
    TEST_ASSERT_EQUAL_UINT(11u, read_stream_length);

    target_display_read_row(0u, rgb, sizeof(rgb));
    TEST_ASSERT_EQUAL_UINT(961u, read_stream_length);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_init_wires_the_pins_and_sends_the_panel_setup);
    RUN_TEST_ISOLATED(test_a_failing_gpio_init_stops_start_up);
    RUN_TEST_ISOLATED(test_the_self_test_draws_four_corner_pixels_and_reads_them_back);
    RUN_TEST_ISOLATED(test_the_readback_tolerates_four_levels_but_not_five);
    RUN_TEST_ISOLATED(test_a_border_that_is_not_black_fails_the_border_check);
    RUN_TEST_ISOLATED(test_a_presented_row_sets_the_window_and_ends_on_the_last_pixels_low_byte);
    RUN_TEST_ISOLATED(test_each_palette_color_maps_to_its_rgb565_low_byte_on_the_bus);
    RUN_TEST_ISOLATED(test_presenting_outside_the_panel_or_with_null_buffers_does_nothing);
    RUN_TEST_ISOLATED(test_clearing_rows_blanks_them_and_checks_the_range);
    RUN_TEST_ISOLATED(test_reading_a_row_back_skips_the_dummy_byte);
    RUN_TEST_ISOLATED(test_reading_a_short_or_long_row_is_clamped_to_the_row_length);
    return UNITY_END();
}
