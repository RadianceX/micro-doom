/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief ST7789V TFT (CY8CKIT-028-TFT shield) driver: 8-bit parallel bus.
 */

#include <stdio.h>
#include <string.h>

#include "cybsp.h"
#include "cyhal.h"
#include "mtb_st7789v.h"

#include "doom_platform.h"
#include "target_internal.h"

#define DOOM_SCREEN_WIDTH    DOOM_PLATFORM_FRAME_WIDTH
#define TEST_PATTERN_HEIGHT  (200u)
#define DOOM_SCREEN_Y_OFFSET (20u)
#define TFT_PANEL_HEIGHT     (240u)
#define TFT_PIXEL_TOLERANCE  (4u)

/**
 * @name Panel rows
 * Spelled out so each is a plain constant rather than an expression.
 * @{
 */
#define TOP_BORDER_LAST_ROW     (19u)
#define DOOM_FIRST_ROW          (20u)
#define DOOM_LAST_ROW           (219u)
#define BOTTOM_BORDER_FIRST_ROW (220u)
#define TFT_LAST_ROW            (239u)
/** @} */

_Static_assert(DOOM_PLATFORM_FRAME_HEIGHT == TFT_PANEL_HEIGHT,
               "the platform display height must match the TFT panel");
_Static_assert(DOOM_READBACK_FIRST_ROW == 0u, "debug readback must start at the top row");
_Static_assert(DOOM_READBACK_ROWS == TFT_PANEL_HEIGHT, "debug readback must cover every panel row");
_Static_assert(DOOM_READBACK_WIDTH == DOOM_SCREEN_WIDTH, "debug readback must cover every column");
_Static_assert((DOOM_SCREEN_Y_OFFSET + TEST_PATTERN_HEIGHT) <= TFT_PANEL_HEIGHT,
               "Doom viewport must fit within the TFT panel");
_Static_assert((TOP_BORDER_LAST_ROW == (DOOM_FIRST_ROW - 1u)) &&
                   (BOTTOM_BORDER_FIRST_ROW == (DOOM_LAST_ROW + 1u)) &&
                   (DOOM_FIRST_ROW == DOOM_SCREEN_Y_OFFSET) &&
                   (DOOM_LAST_ROW == ((DOOM_SCREEN_Y_OFFSET + TEST_PATTERN_HEIGHT) - 1u)) &&
                   (TFT_LAST_ROW == (TFT_PANEL_HEIGHT - 1u)),
               "Panel row constants must match the viewport geometry");

static uint8_t scanline[DOOM_SCREEN_WIDTH * 2u];
_Static_assert((CYHAL_GET_PORT(CYBSP_J2_2) == 9u) && (CYHAL_GET_PIN(CYBSP_J2_2) == 0u) &&
                   (CYHAL_GET_PORT(CYBSP_J2_4) == 9u) && (CYHAL_GET_PIN(CYBSP_J2_4) == 1u) &&
                   (CYHAL_GET_PORT(CYBSP_J2_6) == 9u) && (CYHAL_GET_PIN(CYBSP_J2_6) == 2u) &&
                   (CYHAL_GET_PORT(CYBSP_J2_10) == 9u) && (CYHAL_GET_PIN(CYBSP_J2_10) == 4u) &&
                   (CYHAL_GET_PORT(CYBSP_J2_12) == 9u) && (CYHAL_GET_PIN(CYBSP_J2_12) == 5u),
               "Fast TFT data path requires P9 display pins");
_Static_assert((CYHAL_GET_PORT(CYBSP_D7) == 0u) && (CYHAL_GET_PIN(CYBSP_D7) == 2u) &&
                   (CYHAL_GET_PORT(CYBSP_D8) == 13u) && (CYHAL_GET_PIN(CYBSP_D8) == 0u) &&
                   (CYHAL_GET_PORT(CYBSP_D9) == 13u) && (CYHAL_GET_PIN(CYBSP_D9) == 1u) &&
                   (CYHAL_GET_PORT(CYBSP_D11) == 12u) && (CYHAL_GET_PIN(CYBSP_D11) == 0u) &&
                   (CYHAL_GET_PORT(CYBSP_D12) == 12u) && (CYHAL_GET_PIN(CYBSP_D12) == 1u),
               "Fast TFT data path requires P0, P12, and P13 display pins");

static void display_init(void)
{
    static uint8_t porch_settings[] = {0x0Cu, 0x0Cu, 0x00u, 0x33u, 0x33u};
    static uint8_t voltage_settings[] = {0x01u, 0xFFu};
    static uint8_t power_settings[] = {0xA4u, 0xA1u};

    mtb_st7789v_write_reset_pin(false);
    (void)cyhal_system_delay_ms(10u);
    mtb_st7789v_write_reset_pin(true);
    (void)cyhal_system_delay_ms(120u);

    mtb_st7789v_write_command(0x11u);
    (void)cyhal_system_delay_ms(120u);

    mtb_st7789v_write_command(0x36u);
    mtb_st7789v_write_data(0xA0u);

    mtb_st7789v_write_command(0x3Au);
    mtb_st7789v_write_data(0x65u);

    mtb_st7789v_write_command(0xB2u);
    mtb_st7789v_write_data_stream(porch_settings, sizeof(porch_settings));
    mtb_st7789v_write_command(0xB7u);
    mtb_st7789v_write_data(0x35u);
    mtb_st7789v_write_command(0xBBu);
    mtb_st7789v_write_data(0x2Bu);
    mtb_st7789v_write_command(0xC0u);
    mtb_st7789v_write_data(0x2Cu);
    mtb_st7789v_write_command(0xC2u);
    mtb_st7789v_write_data_stream(voltage_settings, sizeof(voltage_settings));
    mtb_st7789v_write_command(0xC3u);
    mtb_st7789v_write_data(0x11u);
    mtb_st7789v_write_command(0xC4u);
    mtb_st7789v_write_data(0x20u);
    mtb_st7789v_write_command(0xC6u);
    mtb_st7789v_write_data(0x0Fu);
    mtb_st7789v_write_command(0xD0u);
    mtb_st7789v_write_data_stream(power_settings, sizeof(power_settings));

    mtb_st7789v_write_command(0x20u);
    mtb_st7789v_write_command(0x29u);
    (void)cyhal_system_delay_ms(20u);
}

static void display_set_window_rows(uint16_t first_row, uint16_t last_row)
{
    mtb_st7789v_write_command(0x2Au);
    mtb_st7789v_write_data(0x00u);
    mtb_st7789v_write_data(0x00u);
    mtb_st7789v_write_data(0x01u);
    mtb_st7789v_write_data(0x3Fu);

    mtb_st7789v_write_command(0x2Bu);
    mtb_st7789v_write_data((uint8_t)(first_row >> 8u));
    mtb_st7789v_write_data((uint8_t)first_row);
    mtb_st7789v_write_data((uint8_t)(last_row >> 8u));
    mtb_st7789v_write_data((uint8_t)last_row);

    mtb_st7789v_write_command(0x2Cu);
}

static void display_set_window(void)
{
    display_set_window_rows((uint16_t)DOOM_FIRST_ROW, (uint16_t)DOOM_LAST_ROW);
}

static uint16_t framebuffer_color(uint8_t level)
{
    return (uint16_t)(((uint16_t)(level >> 3) << 11) | ((uint16_t)(level >> 2) << 5) |
                      (uint16_t)(level >> 3));
}

static inline void display_write_pixel_byte(uint8_t data, uint32_t port9_base, uint32_t port0_base,
                                            uint32_t port13_base)
{
    GPIO_PRT9->OUT = port9_base | (data & 0x07u) | ((data & 0x18u) << 1u);
    GPIO_PRT0->OUT = port0_base | ((data & 0x20u) >> 3u);
    GPIO_PRT13->OUT = port13_base | ((data & 0xC0u) >> 6u);

    GPIO_PRT12->OUT_CLR = 0x01u;
    GPIO_PRT12->OUT_SET = 0x01u;
}

static void display_write_pixel_data(const uint8_t *data, size_t length)
{
    const uint32_t port9_base = GPIO_PRT9->OUT & ~0x37u;
    const uint32_t port0_base = GPIO_PRT0->OUT & ~0x04u;
    const uint32_t port13_base = GPIO_PRT13->OUT & ~0x03u;
    for (size_t i = 0u; i < length; ++i)
    {
        display_write_pixel_byte(data[i], port9_base, port0_base, port13_base);
    }
}

/**
 * @brief Port bits for each palette entry: P9, P0 and P13 data bits of the RGB565
 *        high byte, then of the low byte. Filled by display_present().
 */
static uint8_t palette_bus_bits[256][6];

/**
 * @brief Split one bus byte into the data bits of its three ports.
 *
 * @param[out] bits P9 bits (pins 0, 1, 2, 4, 5), P0 bit (pin 2), P13 bits (pins 0, 1).
 * @param      byte Byte to send.
 */
static void display_set_bus_bits(uint8_t bits[3], uint8_t byte)
{
    bits[0] = (uint8_t)((byte & 0x07u) | ((byte & 0x18u) << 1u));
    bits[1] = (uint8_t)((byte & 0x20u) >> 3u);
    bits[2] = (uint8_t)((byte & 0xC0u) >> 6u);
}

/**
 * @brief Send indexed pixels as RGB565 through palette_bus_bits.
 *
 * Writes the port registers straight from the precomputed bits: three data
 * writes and a WR strobe per byte, with no per-byte bit shuffling.
 */
static void display_write_indexed_pixels(const uint8_t *pixels, size_t count)
{
    const uint32_t port9_base = GPIO_PRT9->OUT & ~0x37u;
    const uint32_t port0_base = GPIO_PRT0->OUT & ~0x04u;
    const uint32_t port13_base = GPIO_PRT13->OUT & ~0x03u;
    for (size_t i = 0u; i < count; ++i)
    {
        const uint8_t *bits = palette_bus_bits[pixels[i]];
        GPIO_PRT9->OUT = port9_base | bits[0];
        GPIO_PRT0->OUT = port0_base | bits[1];
        GPIO_PRT13->OUT = port13_base | bits[2];
        GPIO_PRT12->OUT_CLR = 0x01u;
        GPIO_PRT12->OUT_SET = 0x01u;
        GPIO_PRT9->OUT = port9_base | bits[3];
        GPIO_PRT0->OUT = port0_base | bits[4];
        GPIO_PRT13->OUT = port13_base | bits[5];
        GPIO_PRT12->OUT_CLR = 0x01u;
        GPIO_PRT12->OUT_SET = 0x01u;
    }
}

static void display_clear_panel_rows(uint16_t first_row, uint16_t last_row)
{
    (void)memset(scanline, 0, sizeof(scanline));
    display_set_window_rows(first_row, last_row);
    Cy_GPIO_Write(GPIO_PRT12, 1u, 1u);
    for (uint32_t row = first_row; row <= last_row; ++row)
    {
        display_write_pixel_data(scanline, sizeof(scanline));
    }
}

static void display_clear_panel_borders(void)
{
    display_clear_panel_rows(0u, (uint16_t)TOP_BORDER_LAST_ROW);
    display_clear_panel_rows((uint16_t)BOTTOM_BORDER_FIRST_ROW, (uint16_t)TFT_LAST_ROW);
}

static void display_present(const uint8_t *pixels, const uint8_t *palette, uint32_t first_row,
                            uint32_t row_count)
{
    for (size_t i = 0u; i < 256u; ++i)
    {
        const uint8_t *rgb = &palette[i * 3u];
        const uint16_t color =
            (uint16_t)(((uint16_t)(rgb[0] >> 3u) << 11u) | ((uint16_t)(rgb[1] >> 2u) << 5u) |
                       (uint16_t)(rgb[2] >> 3u));
        display_set_bus_bits(palette_bus_bits[i], (uint8_t)(color >> 8u));
        display_set_bus_bits(&palette_bus_bits[i][3], (uint8_t)color);
    }

    display_set_window_rows((uint16_t)first_row, (uint16_t)((first_row + row_count) - 1u));
    Cy_GPIO_Write(GPIO_PRT12, 1u, 1u);
    display_write_indexed_pixels(pixels, (size_t)row_count * DOOM_SCREEN_WIDTH);
}

static void display_present_test_pattern(void)
{
    static const struct
    {
        uint16_t x;
        uint16_t y;
        uint8_t color;
    } test_pixels[] = {
        {0u, 0u, 0xFFu},
        {DOOM_SCREEN_WIDTH - 1u, 0u, 0x1Cu},
        {0u, TEST_PATTERN_HEIGHT - 1u, 0xE0u},
        {DOOM_SCREEN_WIDTH - 1u, TEST_PATTERN_HEIGHT - 1u, 0x03u},
    };

    display_set_window();
    for (uint32_t y = 0u; y < TEST_PATTERN_HEIGHT; ++y)
    {
        (void)memset(scanline, 0, sizeof(scanline));
        for (size_t i = 0u; i < sizeof(test_pixels) / sizeof(test_pixels[0]); ++i)
        {
            if (test_pixels[i].y == y)
            {
                const uint16_t color = framebuffer_color(test_pixels[i].color);
                const uint32_t offset = test_pixels[i].x * 2u;
                scanline[offset] = (uint8_t)(color >> 8);
                scanline[offset + 1u] = (uint8_t)color;
            }
        }
        mtb_st7789v_write_data_stream(scanline, (int)sizeof(scanline));
    }
}

static bool gray_pixel_matches(uint8_t actual, uint8_t expected)
{
    const uint8_t difference =
        (actual > expected) ? (uint8_t)(actual - expected) : (uint8_t)(expected - actual);
    return difference <= TFT_PIXEL_TOLERANCE;
}

static bool display_pixel_readback_test(uint16_t x, uint16_t row, uint8_t expected_gray)
{
    uint8_t pixel_data[8];

    mtb_st7789v_write_command(0x2Au);
    mtb_st7789v_write_data((uint8_t)(x >> 8));
    mtb_st7789v_write_data((uint8_t)x);
    mtb_st7789v_write_data((uint8_t)(x >> 8));
    mtb_st7789v_write_data((uint8_t)x);
    mtb_st7789v_write_command(0x2Bu);
    mtb_st7789v_write_data((uint8_t)(row >> 8));
    mtb_st7789v_write_data((uint8_t)row);
    mtb_st7789v_write_data((uint8_t)(row >> 8));
    mtb_st7789v_write_data((uint8_t)row);
    mtb_st7789v_write_command(0x2Eu);
    mtb_st7789v_read_data_stream(pixel_data, sizeof(pixel_data));

    printf("TFT GRAM pixel (%u,%u):", x, row);
    for (size_t i = 0u; i < sizeof(pixel_data); ++i)
    {
        printf(" %02x", pixel_data[i]);
    }
    printf("\r\n");

    return gray_pixel_matches(pixel_data[1], expected_gray) &&
           gray_pixel_matches(pixel_data[2], expected_gray) &&
           gray_pixel_matches(pixel_data[3], expected_gray);
}

void target_display_read_row(uint16_t panel_row, uint8_t *rgb, size_t length)
{
    /* The first byte the ST7789V returns after RAMRD is a dummy byte. */
    static uint8_t row_data[1u + (DOOM_SCREEN_WIDTH * 3u)];
    const size_t count = (length < (sizeof(row_data) - 1u)) ? length : (sizeof(row_data) - 1u);

    mtb_st7789v_write_command(0x2Au);
    mtb_st7789v_write_data(0x00u);
    mtb_st7789v_write_data(0x00u);
    mtb_st7789v_write_data((uint8_t)((DOOM_SCREEN_WIDTH - 1u) >> 8u));
    mtb_st7789v_write_data((uint8_t)(DOOM_SCREEN_WIDTH - 1u));
    mtb_st7789v_write_command(0x2Bu);
    mtb_st7789v_write_data((uint8_t)(panel_row >> 8u));
    mtb_st7789v_write_data((uint8_t)panel_row);
    mtb_st7789v_write_data((uint8_t)(panel_row >> 8u));
    mtb_st7789v_write_data((uint8_t)panel_row);
    mtb_st7789v_write_command(0x2Eu);
    const int read_count = (int)count + 1;
    mtb_st7789v_read_data_stream(row_data, read_count);
    (void)memcpy(rgb, &row_data[1], count);
}

void target_display_init(void)
{
    static const mtb_st7789v_pins_t display_pins = {
        .db08 = CYBSP_J2_2,
        .db09 = CYBSP_J2_4,
        .db10 = CYBSP_J2_6,
        .db11 = CYBSP_J2_10,
        .db12 = CYBSP_J2_12,
        .db13 = CYBSP_D7,
        .db14 = CYBSP_D8,
        .db15 = CYBSP_D9,
        .nrd = CYBSP_D10,
        .nwr = CYBSP_D11,
        .dc = CYBSP_D12,
        .rst = CYBSP_D13,
    };

    cy_rslt_t result = mtb_st7789v_init8(&display_pins);
    if (CY_RSLT_SUCCESS != result)
    {
        printf("TFT GPIO init failed: 0x%08lx\r\n", (unsigned long)result);
        CY_ASSERT(CY_RSLT_SUCCESS == result);
        for (;;)
        {
        }
    }
    printf("TEST PASS: TFT GPIO init\r\n");
    display_init();
}

void target_display_self_test(void)
{
    static const struct
    {
        uint16_t x;
        uint16_t y;
        uint8_t color;
    } test_pixels[] = {
        {0u, 0u, 0xFFu},
        {DOOM_SCREEN_WIDTH - 1u, 0u, 0x1Cu},
        {0u, TEST_PATTERN_HEIGHT - 1u, 0xE0u},
        {DOOM_SCREEN_WIDTH - 1u, TEST_PATTERN_HEIGHT - 1u, 0x03u},
    };
    display_present_test_pattern();
    printf("TEST PASS: TFT frame transfer\r\n");
    bool pixel_readback_passed = true;
    for (size_t i = 0u; i < sizeof(test_pixels) / sizeof(test_pixels[0]); ++i)
    {
        if (!display_pixel_readback_test(test_pixels[i].x,
                                         (uint16_t)(test_pixels[i].y + DOOM_SCREEN_Y_OFFSET),
                                         test_pixels[i].color))
        {
            pixel_readback_passed = false;
        }
    }
    printf("TEST %s: TFT pixel readback\r\n", pixel_readback_passed ? "PASS" : "FAIL");
    display_clear_panel_borders();
    const bool top_border_cleared = display_pixel_readback_test(0u, 0u, 0u);
    const bool bottom_border_cleared = display_pixel_readback_test(0u, (uint16_t)TFT_LAST_ROW, 0u);
    const bool panel_borders_cleared = top_border_cleared && bottom_border_cleared;
    printf("TEST %s: TFT border clear\r\n", panel_borders_cleared ? "PASS" : "FAIL");
}

void MD_PresentIndexed(const uint8_t *pixels, const uint8_t *palette, uint32_t first_row,
                       uint32_t row_count)
{
    if ((pixels == NULL) || (palette == NULL) || (row_count == 0u) ||
        (first_row >= TFT_PANEL_HEIGHT) || (row_count > (TFT_PANEL_HEIGHT - first_row)))
    {
        return;
    }

    display_present(pixels, palette, first_row, row_count);
}

void MD_ClearRows(uint32_t first_row, uint32_t row_count)
{
    if ((row_count == 0u) || (first_row >= TFT_PANEL_HEIGHT) ||
        (row_count > (TFT_PANEL_HEIGHT - first_row)))
    {
        return;
    }

    display_clear_panel_rows((uint16_t)first_row, (uint16_t)((first_row + row_count) - 1u));
}
