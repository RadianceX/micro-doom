/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Entry point: board and debug UART bring-up, then the Doom main loop.
 */

#include <stdio.h>

#include "cybsp.h"
#include "cyhal.h"
#include "cy_retarget_io.h"
#include "doom_platform.h"
#include "doom/d_main.h"

void D_DoomMain(void);

#define DOOM_UART_BAUDRATE (460800u)

int main(void)
{
    cy_rslt_t result = cybsp_init();
    if (CY_RSLT_SUCCESS != result)
    {
        CY_ASSERT(CY_RSLT_SUCCESS == result);
        for (;;)
        {
        }
    }

    __enable_irq();

    result = cy_retarget_io_init(CYBSP_DEBUG_UART_TX, CYBSP_DEBUG_UART_RX, DOOM_UART_BAUDRATE);
    if (CY_RSLT_SUCCESS != result)
    {
        CY_ASSERT(CY_RSLT_SUCCESS == result);
        for (;;)
        {
        }
    }
    (void)setvbuf(stdout, NULL, _IONBF, 0);

    printf("\r\nmicro-doom starting\r\n");
    MD_Init();
    if (!MD_EnableImageMemoryMap())
    {
        printf("DOOM ERROR: external QSPI memory map failed\r\n");
        for (;;)
        {
            (void)cyhal_system_delay_ms(1000u);
        }
    }

    printf("DOOM: starting engine\r\n");
    D_DoomMain();
    printf("DOOM ERROR: engine returned unexpectedly\r\n");
    for (;;)
    {
        (void)cyhal_system_delay_ms(1000u);
    }
}
