/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Tests of the QSPI flash code of the board port (storage.c): start-up checks, the
 *        bounded flash read, the memory map and the image probe.
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "board_fakes.h"
#include "doom_platform.h"
#include "host_isolate.h"
#include "target_internal.h"
#include "unity.h"

static uint8_t jedec_id[3];
static size_t jedec_transferred;
static cy_rslt_t jedec_result;
static uint8_t flash_bytes[4];
static size_t flash_transferred_delta;
static cy_rslt_t flash_result;
static cyhal_qspi_slave_pin_config_t captured_pins;

static cy_rslt_t qspi_init(cyhal_qspi_t *obj, cyhal_gpio_t sclk,
                           const cyhal_qspi_slave_pin_config_t *pins, uint32_t hz, uint8_t mode,
                           void *clk)
{
    (void)sclk;
    captured_pins = *pins; /* the port's copy lives on its stack */
    (void)hz;
    (void)mode;
    (void)clk;
    obj->base = &stub_smif_registers;
    return CY_RSLT_SUCCESS;
}

/** @brief cyhal_qspi_read(): answers the JEDEC command (0x9F) and the flash read (0x13). */
static cy_rslt_t qspi_read(cyhal_qspi_t *obj, const cyhal_qspi_command_t *command, uint32_t address,
                           void *data, size_t *length)
{
    (void)obj;
    (void)address;
    if (command->instruction.value == 0x9Fu)
    {
        (void)memcpy(data, jedec_id, sizeof(jedec_id));
        *length = jedec_transferred;
        return jedec_result;
    }
    (void)memcpy(data, flash_bytes,
                 (*length < sizeof(flash_bytes)) ? *length : sizeof(flash_bytes));
    *length -= flash_transferred_delta;
    return flash_result;
}

void setUp(void)
{
    fakes_reset();
    jedec_id[0] = 0x01u;
    jedec_id[1] = 0x02u;
    jedec_id[2] = 0x20u;
    jedec_transferred = 3u;
    jedec_result = CY_RSLT_SUCCESS;
    (void)memcpy(flash_bytes, "IWHX", 4);
    flash_transferred_delta = 0u;
    flash_result = CY_RSLT_SUCCESS;
    cyhal_qspi_init_fake.custom_fake = qspi_init;
    cyhal_qspi_read_fake.custom_fake = qspi_read;
    cyhal_qspi_get_frequency_fake.return_val = 49000000u;
}

void tearDown(void)
{
}

static const char *init_storage(void)
{
    fakes_capture_begin();
    target_storage_init();
    return fakes_capture_end();
}

static void test_a_good_start_up_passes_all_three_checks_and_configures_the_pins(void)
{
    const char *output = init_storage();

    TEST_ASSERT_EQUAL_UINT(1u, cyhal_qspi_init_fake.call_count);
    TEST_ASSERT_EQUAL_UINT32(CYBSP_QSPI_SCK, cyhal_qspi_init_fake.arg1_val);
    const cyhal_qspi_slave_pin_config_t *pins = &captured_pins;
    TEST_ASSERT_EQUAL_UINT32(CYBSP_QSPI_D0, pins->io[0]);
    TEST_ASSERT_EQUAL_UINT32(CYBSP_QSPI_D3, pins->io[3]);
    TEST_ASSERT_EQUAL_UINT32(NC, pins->io[4]);
    TEST_ASSERT_EQUAL_UINT32(CYBSP_QSPI_FLASH_SSEL, pins->ssel);
    TEST_ASSERT_EQUAL_UINT32(50000000u, cyhal_qspi_init_fake.arg3_val);
    TEST_ASSERT_NOT_NULL(strstr(output, "TEST PASS: QSPI init\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "QSPI clock: 49000000 Hz (requested 50000000)"));
    TEST_ASSERT_NOT_NULL(strstr(output, "TEST PASS: QSPI read bounds\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "QSPI JEDEC ID: 01 02 20\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "TEST PASS: QSPI JEDEC ID\r\n"));
    TEST_ASSERT_NULL(strstr(output, "TEST FAIL"));
}

static void test_a_failing_qspi_init_is_reported_and_leaves_the_flash_unusable(void)
{
    cyhal_qspi_init_fake.custom_fake = NULL;
    cyhal_qspi_init_fake.return_val = 0x77u;

    const char *output = init_storage();

    TEST_ASSERT_NOT_NULL(strstr(output, "QSPI init failed: 0x00000077\r\n"));
    TEST_ASSERT_NULL(strstr(output, "TEST PASS: QSPI init"));
    /* The bounds are checked before the state, so that test still passes. */
    TEST_ASSERT_NOT_NULL(strstr(output, "TEST PASS: QSPI read bounds\r\n"));
    TEST_ASSERT_EQUAL_UINT32(CYHAL_QSPI_RSLT_ERR_INSTANCE, target_flash_read(0u, flash_bytes, 4u));
}

static void test_a_wrong_jedec_id_fails_the_check(void)
{
    jedec_id[2] = 0x19u;

    const char *output = init_storage();

    TEST_ASSERT_NOT_NULL(strstr(output, "QSPI JEDEC ID: 01 02 19\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "TEST FAIL: QSPI JEDEC ID\r\n"));
}

static void test_a_failing_or_short_jedec_read_fails_the_check(void)
{
    jedec_result = 0x55u;
    const char *output = init_storage();
    TEST_ASSERT_NOT_NULL(strstr(output, "QSPI JEDEC ID read failed: 0x00000055\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "TEST FAIL: QSPI JEDEC ID\r\n"));
}

static void test_a_short_jedec_transfer_fails_the_check(void)
{
    jedec_transferred = 2u;
    const char *output = init_storage();
    TEST_ASSERT_NOT_NULL(strstr(output, "TEST FAIL: QSPI JEDEC ID\r\n"));
}

static void test_flash_reads_check_their_arguments_first(void)
{
    uint8_t byte;
    (void)init_storage();

    const cy_rslt_t invalid = CY_RSLT_CREATE(CY_RSLT_TYPE_ERROR, CY_RSLT_MODULE_USER_BASE, 1u);
    TEST_ASSERT_EQUAL_UINT32(invalid, target_flash_read(QSPI_FLASH_SIZE + 1u, &byte, 1u));
    TEST_ASSERT_EQUAL_UINT32(invalid, target_flash_read(QSPI_FLASH_SIZE, &byte, 1u));
    TEST_ASSERT_EQUAL_UINT32(invalid, target_flash_read(UINT32_MAX, &byte, 1u));
    TEST_ASSERT_EQUAL_UINT32(invalid, target_flash_read(0u, NULL, 1u));
    TEST_ASSERT_EQUAL_UINT32(invalid, target_flash_read(QSPI_FLASH_SIZE - 1u, &byte, 2u));
    TEST_ASSERT_EQUAL_UINT32(CY_RSLT_SUCCESS, target_flash_read(QSPI_FLASH_SIZE - 1u, &byte, 1u));
    TEST_ASSERT_EQUAL_UINT32(CY_RSLT_SUCCESS, target_flash_read(QSPI_FLASH_SIZE, NULL, 0u));
}

static void test_a_flash_read_sends_the_four_byte_read_command(void)
{
    uint8_t data[4];
    (void)init_storage();
    const unsigned reads_before = cyhal_qspi_read_fake.call_count;

    TEST_ASSERT_EQUAL_UINT32(CY_RSLT_SUCCESS, target_flash_read(0x1234u, data, sizeof(data)));

    TEST_ASSERT_EQUAL_UINT(reads_before + 1u, cyhal_qspi_read_fake.call_count);
    const cyhal_qspi_command_t *command = cyhal_qspi_read_fake.arg1_val;
    TEST_ASSERT_EQUAL_HEX16(0x13u, command->instruction.value);
    TEST_ASSERT_EQUAL_INT(CYHAL_QSPI_CFG_SIZE_32, command->address.size);
    TEST_ASSERT_FALSE(command->address.disabled);
    TEST_ASSERT_EQUAL_UINT32(0x1234u, cyhal_qspi_read_fake.arg2_val);
    TEST_ASSERT_EQUAL_MEMORY("IWHX", data, 4);
}

static void test_a_failing_or_short_flash_read_is_reported_to_the_caller(void)
{
    uint8_t data[4];
    (void)init_storage();

    flash_result = 0x31u;
    TEST_ASSERT_EQUAL_UINT32(0x31u, target_flash_read(0u, data, sizeof(data)));

    flash_result = CY_RSLT_SUCCESS;
    flash_transferred_delta = 1u;
    TEST_ASSERT_EQUAL_UINT32(CYHAL_QSPI_RSLT_ERR_TIMEOUT,
                             target_flash_read(0u, data, sizeof(data)));
}

static void test_the_memory_map_needs_a_working_qspi(void)
{
    cyhal_qspi_init_fake.custom_fake = NULL;
    cyhal_qspi_init_fake.return_val = 1u;
    (void)init_storage();

    fakes_capture_begin();
    const bool mapped = MD_EnableImageMemoryMap();
    const char *output = fakes_capture_end();

    TEST_ASSERT_FALSE(mapped);
    TEST_ASSERT_NOT_NULL(
        strstr(output, "QSPI memory map unavailable: QSPI is not initialized\r\n"));
    TEST_ASSERT_EQUAL_UINT(0u, Cy_SMIF_MemQuadEnable_fake.call_count);
}

static void test_a_failing_quad_enable_is_reported(void)
{
    (void)init_storage();
    Cy_SMIF_MemQuadEnable_fake.return_val = CY_SMIF_BAD_PARAM;

    fakes_capture_begin();
    const bool mapped = MD_EnableImageMemoryMap();
    const char *output = fakes_capture_end();

    TEST_ASSERT_FALSE(mapped);
    TEST_ASSERT_NOT_NULL(strstr(output, "QSPI quad-enable failed: 0x00000001\r\n"));
    TEST_ASSERT_EQUAL_UINT(0u, Cy_SMIF_MemInit_fake.call_count);
}

static void test_a_failing_memory_map_setup_is_reported_and_leaves_direct_reads_possible(void)
{
    uint8_t data[4];
    (void)init_storage();
    Cy_SMIF_MemInit_fake.return_val = CY_SMIF_BAD_PARAM;

    fakes_capture_begin();
    const bool mapped = MD_EnableImageMemoryMap();
    const char *output = fakes_capture_end();

    TEST_ASSERT_FALSE(mapped);
    TEST_ASSERT_NOT_NULL(strstr(output, "QSPI memory-map setup failed: 0x00000001\r\n"));
    TEST_ASSERT_EQUAL_UINT(0u, Cy_SMIF_SetMode_fake.call_count);
    TEST_ASSERT_EQUAL_UINT32(CY_RSLT_SUCCESS, target_flash_read(0u, data, sizeof(data)));
}

static void test_the_memory_map_switches_the_smif_to_memory_mode_once(void)
{
    uint8_t data[4];
    (void)init_storage();

    fakes_capture_begin();
    TEST_ASSERT_TRUE(MD_EnableImageMemoryMap());
    const char *output = fakes_capture_end();
    TEST_ASSERT_TRUE(MD_EnableImageMemoryMap());

    TEST_ASSERT_NOT_NULL(strstr(output, "TEST PASS: QSPI memory map enabled at 0x18000000\r\n"));
    TEST_ASSERT_EQUAL_UINT(1u, Cy_SMIF_MemQuadEnable_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(1u, Cy_SMIF_MemInit_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(1u, Cy_SMIF_SetMode_fake.call_count);
    TEST_ASSERT_EQUAL_INT(CY_SMIF_MEMORY, Cy_SMIF_SetMode_fake.arg1_val);
    /* Once memory-mapped, direct command reads are no longer possible. */
    TEST_ASSERT_EQUAL_UINT32(CYHAL_QSPI_RSLT_ERR_INSTANCE,
                             target_flash_read(0u, data, sizeof(data)));
}

static const char *probe(void)
{
    fakes_capture_begin();
    target_storage_probe();
    return fakes_capture_end();
}

static void test_the_probe_passes_for_a_linked_whx_image(void)
{
    (void)init_storage();

    const char *output = probe();

    TEST_ASSERT_NOT_NULL(strstr(output, "TEST PASS: QSPI read\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "QSPI flash[0..3]: 49 57 48 58\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "QSPI WAD region: 49 57 48 58 (1234567 bytes linked)\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "TEST PASS: QSPI WHX header\r\n"));
    TEST_ASSERT_NULL(strstr(output, "TEST FAIL"));
}

static void test_the_probe_fails_when_the_flash_cannot_be_read(void)
{
    cyhal_qspi_init_fake.custom_fake = NULL;
    cyhal_qspi_init_fake.return_val = 1u;
    (void)init_storage();

    const char *output = probe();

    TEST_ASSERT_NOT_NULL(strstr(output, "TEST FAIL: QSPI read\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "QSPI flash read failed: 0x"));
}

static void test_the_probe_fails_when_the_image_is_linked_at_the_wrong_address(void)
{
    (void)init_storage();
    stub_wad_xip_address = (uintptr_t)&doom_whx_start + 0x100u;

    const char *output = probe();

    TEST_ASSERT_NOT_NULL(strstr(output, "TEST FAIL: QSPI WHX linked at 0x"));
    TEST_ASSERT_NULL(strstr(output, "QSPI WAD region"));
}

static void test_the_probe_fails_when_the_flash_has_no_whx_header(void)
{
    (void)init_storage();
    (void)memcpy(flash_bytes, "WAD2", 4);

    const char *output = probe();

    TEST_ASSERT_NOT_NULL(strstr(output, "TEST FAIL: QSPI WHX header missing"));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_a_good_start_up_passes_all_three_checks_and_configures_the_pins);
    RUN_TEST_ISOLATED(test_a_failing_qspi_init_is_reported_and_leaves_the_flash_unusable);
    RUN_TEST_ISOLATED(test_a_wrong_jedec_id_fails_the_check);
    RUN_TEST_ISOLATED(test_a_failing_or_short_jedec_read_fails_the_check);
    RUN_TEST_ISOLATED(test_a_short_jedec_transfer_fails_the_check);
    RUN_TEST_ISOLATED(test_flash_reads_check_their_arguments_first);
    RUN_TEST_ISOLATED(test_a_flash_read_sends_the_four_byte_read_command);
    RUN_TEST_ISOLATED(test_a_failing_or_short_flash_read_is_reported_to_the_caller);
    RUN_TEST_ISOLATED(test_the_memory_map_needs_a_working_qspi);
    RUN_TEST_ISOLATED(test_a_failing_quad_enable_is_reported);
    RUN_TEST_ISOLATED(test_a_failing_memory_map_setup_is_reported_and_leaves_direct_reads_possible);
    RUN_TEST_ISOLATED(test_the_memory_map_switches_the_smif_to_memory_mode_once);
    RUN_TEST_ISOLATED(test_the_probe_passes_for_a_linked_whx_image);
    RUN_TEST_ISOLATED(test_the_probe_fails_when_the_flash_cannot_be_read);
    RUN_TEST_ISOLATED(test_the_probe_fails_when_the_image_is_linked_at_the_wrong_address);
    RUN_TEST_ISOLATED(test_the_probe_fails_when_the_flash_has_no_whx_header);
    return UNITY_END();
}
