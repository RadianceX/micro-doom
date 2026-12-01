/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief External QSPI flash (S25FL512S): game image check and XIP memory map.
 */

#include <stdio.h>
#include <string.h>

#include "cybsp.h"
#include "cyhal.h"
#include "cyhal_qspi.h"
#include "cycfg_qspi_memslot.h"
#include "cy_smif_memslot.h"

#include "doom_platform.h"
#include "target_internal.h"

/** @brief Requested QSPI interface clock; the HAL grants the nearest it can derive. */
#define DOOM_QSPI_FREQUENCY_HZ (50000000u)

#define DOOM_PLATFORM_RSLT_ERR_INVALID_ARG \
    (CY_RSLT_CREATE(CY_RSLT_TYPE_ERROR, CY_RSLT_MODULE_USER_BASE, 1u))

static cyhal_qspi_t qspi;
static bool qspi_ready;
static bool qspi_memory_mapped;

static void qspi_init(void)
{
    const cyhal_qspi_slave_pin_config_t pin_config = {
        .io =
            {
                CYBSP_QSPI_D0,
                CYBSP_QSPI_D1,
                CYBSP_QSPI_D2,
                CYBSP_QSPI_D3,
                NC,
                NC,
                NC,
                NC,
            },
        .ssel = CYBSP_QSPI_FLASH_SSEL,
    };
    cy_rslt_t result =
        cyhal_qspi_init(&qspi, CYBSP_QSPI_SCK, &pin_config, DOOM_QSPI_FREQUENCY_HZ, 0u, NULL);
    if (CY_RSLT_SUCCESS != result)
    {
        printf("QSPI init failed: 0x%08lx\r\n", (unsigned long)result);
        return;
    }

    qspi_ready = true;
    printf("TEST PASS: QSPI init\r\n");
    printf("QSPI clock: %lu Hz (requested %lu), cache fast 0x%08lx slow 0x%08lx\r\n",
           (unsigned long)cyhal_qspi_get_frequency(&qspi), (unsigned long)DOOM_QSPI_FREQUENCY_HZ,
           (unsigned long)qspi.base->FAST_CA_CTL, (unsigned long)qspi.base->SLOW_CA_CTL);
}

static bool flash_read_bounds_test(void)
{
    uint8_t byte;

    return (target_flash_read(QSPI_FLASH_SIZE, &byte, 1u) == DOOM_PLATFORM_RSLT_ERR_INVALID_ARG) &&
           (target_flash_read(UINT32_MAX, &byte, 1u) == DOOM_PLATFORM_RSLT_ERR_INVALID_ARG) &&
           (target_flash_read(0u, NULL, 1u) == DOOM_PLATFORM_RSLT_ERR_INVALID_ARG);
}

static bool flash_jedec_id_test(void)
{
    static const cyhal_qspi_command_t flash_jedec_id_command = {
        .instruction =
            {
                .bus_width = CYHAL_QSPI_CFG_BUS_SINGLE,
                .data_rate = CYHAL_QSPI_DATARATE_SDR,
                .two_byte_cmd = false,
                .value = 0x9Fu,
                .disabled = false,
            },
        .address =
            {
                .bus_width = CYHAL_QSPI_CFG_BUS_SINGLE,
                .data_rate = CYHAL_QSPI_DATARATE_SDR,
                .size = CYHAL_QSPI_CFG_SIZE_8,
                .disabled = true,
            },
        .mode_bits =
            {
                .disabled = true,
            },
        .dummy_cycles =
            {
                .bus_width = CYHAL_QSPI_CFG_BUS_SINGLE,
                .data_rate = CYHAL_QSPI_DATARATE_SDR,
                .dummy_count = 0u,
            },
        .data =
            {
                .bus_width = CYHAL_QSPI_CFG_BUS_SINGLE,
                .data_rate = CYHAL_QSPI_DATARATE_SDR,
            },
    };

    uint8_t id[3];
    size_t transferred = sizeof(id);
    cy_rslt_t result = cyhal_qspi_read(&qspi, &flash_jedec_id_command, 0u, id, &transferred);
    if ((CY_RSLT_SUCCESS != result) || (transferred != sizeof(id)))
    {
        printf("QSPI JEDEC ID read failed: 0x%08lx\r\n", (unsigned long)result);
        return false;
    }

    printf("QSPI JEDEC ID: %02x %02x %02x\r\n", id[0], id[1], id[2]);
    return (id[0] == 0x01u) && (id[1] == 0x02u) && (id[2] == 0x20u);
}

bool MD_EnableImageMemoryMap(void)
{
    if (qspi_memory_mapped)
    {
        return true;
    }
    if (!qspi_ready)
    {
        printf("QSPI memory map unavailable: QSPI is not initialized\r\n");
        return false;
    }

    cy_en_smif_status_t status =
        Cy_SMIF_MemQuadEnable(qspi.base, &S25FL512S_SlaveSlot_0, &qspi.context);
    if (CY_SMIF_SUCCESS != status)
    {
        printf("QSPI quad-enable failed: 0x%08lx\r\n", (unsigned long)status);
        return false;
    }

    status = Cy_SMIF_MemInit(qspi.base, &smifBlockConfig, &qspi.context);
    if (CY_SMIF_SUCCESS != status)
    {
        printf("QSPI memory-map setup failed: 0x%08lx\r\n", (unsigned long)status);
        return false;
    }

    Cy_SMIF_SetMode(qspi.base, CY_SMIF_MEMORY);
    qspi_memory_mapped = true;
    qspi_ready = false;
    printf("TEST PASS: QSPI memory map enabled at 0x%08lx\r\n",
           (unsigned long)DOOM_QSPI_MEMORY_BASE);
    return true;
}

cy_rslt_t target_flash_read(uint32_t offset, void *data, size_t length)
{
    static const cyhal_qspi_command_t flash_read_command = {
        .instruction =
            {
                .bus_width = CYHAL_QSPI_CFG_BUS_SINGLE,
                .data_rate = CYHAL_QSPI_DATARATE_SDR,
                .two_byte_cmd = false,
                .value = 0x13u,
                .disabled = false,
            },
        .address =
            {
                .bus_width = CYHAL_QSPI_CFG_BUS_SINGLE,
                .data_rate = CYHAL_QSPI_DATARATE_SDR,
                .size = CYHAL_QSPI_CFG_SIZE_32,
                .disabled = false,
            },
        .mode_bits =
            {
                .disabled = true,
            },
        .dummy_cycles =
            {
                .bus_width = CYHAL_QSPI_CFG_BUS_SINGLE,
                .data_rate = CYHAL_QSPI_DATARATE_SDR,
                .dummy_count = 0u,
            },
        .data =
            {
                .bus_width = CYHAL_QSPI_CFG_BUS_SINGLE,
                .data_rate = CYHAL_QSPI_DATARATE_SDR,
            },
    };

    if (((data == NULL) && (length != 0u)) || (offset > QSPI_FLASH_SIZE) ||
        (length > (size_t)(QSPI_FLASH_SIZE - offset)))
    {
        return DOOM_PLATFORM_RSLT_ERR_INVALID_ARG;
    }
    if (!qspi_ready || qspi_memory_mapped)
    {
        return CYHAL_QSPI_RSLT_ERR_INSTANCE;
    }
    if (length == 0u)
    {
        return CY_RSLT_SUCCESS;
    }

    size_t transferred = length;
    cy_rslt_t result = cyhal_qspi_read(&qspi, &flash_read_command, offset, data, &transferred);
    if (CY_RSLT_SUCCESS != result)
    {
        return result;
    }
    return (transferred == length) ? CY_RSLT_SUCCESS : CYHAL_QSPI_RSLT_ERR_TIMEOUT;
}

void target_storage_init(void)
{
    qspi_init();

    if (flash_read_bounds_test())
    {
        printf("TEST PASS: QSPI read bounds\r\n");
    }
    else
    {
        printf("TEST FAIL: QSPI read bounds\r\n");
    }
    if (flash_jedec_id_test())
    {
        printf("TEST PASS: QSPI JEDEC ID\r\n");
    }
    else
    {
        printf("TEST FAIL: QSPI JEDEC ID\r\n");
    }
}

void target_storage_probe(void)
{
    /* First four bytes of every WHX image. */
    static const uint8_t whx_magic[4] = {(uint8_t)'I', (uint8_t)'W', (uint8_t)'H', (uint8_t)'X'};
    cy_rslt_t result;
    uint8_t flash_probe[4];
    result = target_flash_read(0u, flash_probe, sizeof(flash_probe));
    if (CY_RSLT_SUCCESS == result)
    {
        printf("TEST PASS: QSPI read\r\n");
        printf("QSPI flash[0..3]: %02x %02x %02x %02x\r\n", flash_probe[0], flash_probe[1],
               flash_probe[2], flash_probe[3]);
    }
    else
    {
        printf("TEST FAIL: QSPI read\r\n");
        printf("QSPI flash read failed: 0x%08lx\r\n", (unsigned long)result);
    }

    const uintptr_t whx_address = (uintptr_t)&doom_whx_start;
    if (whx_address != DOOM_WAD_XIP_ADDRESS)
    {
        printf("TEST FAIL: QSPI WHX linked at 0x%08lx, expected 0x%08lx\r\n",
               (unsigned long)whx_address, (unsigned long)DOOM_WAD_XIP_ADDRESS);
        return;
    }

    uint8_t wad_probe[4];
    result = target_flash_read(DOOM_WAD_FLASH_OFFSET, wad_probe, sizeof(wad_probe));
    if (CY_RSLT_SUCCESS != result)
    {
        printf("QSPI WAD region read failed: 0x%08lx\r\n", (unsigned long)result);
        return;
    }
    printf("QSPI WAD region: %02x %02x %02x %02x (%lu bytes linked)\r\n", wad_probe[0],
           wad_probe[1], wad_probe[2], wad_probe[3], (unsigned long)doom_whx_size);
    if (memcmp(wad_probe, whx_magic, sizeof(whx_magic)) == 0)
    {
        printf("TEST PASS: QSPI WHX header\r\n");
    }
    else
    {
        printf("TEST FAIL: QSPI WHX header missing; program the board with `make program`\r\n");
    }
}
