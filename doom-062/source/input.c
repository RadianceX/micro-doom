/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief CapSense buttons and slider (CY8CKIT-062-WIFI-BT).
 */

#include <stdio.h>

#include "cybsp.h"
#include "cycfg.h"
#include "cycfg_capsense.h"
#include "cyhal.h"

#include "doom_platform.h"
#include "target_internal.h"

#define CAPSENSE_INTR_PRIORITY (7u)

static volatile bool capsense_scan_complete;

static void capsense_isr(void)
{
    Cy_CapSense_InterruptHandler(CYBSP_CSD_HW, &cy_capsense_context);
}

static void capsense_callback(cy_stc_capsense_active_scan_sns_t *active_scan)
{
    (void)active_scan;
    capsense_scan_complete = true;
}

static void capsense_init(void)
{
    static const cy_stc_sysint_t interrupt_config = {
        .intrSrc = CYBSP_CSD_IRQ,
        .intrPriority = CAPSENSE_INTR_PRIORITY,
    };

    cy_capsense_status_t status = Cy_CapSense_Init(&cy_capsense_context);
    if (CYRET_SUCCESS != status)
    {
        printf("CapSense init failed: 0x%08lx\r\n", (unsigned long)status);
        CY_ASSERT(CYRET_SUCCESS == status);
        for (;;)
        {
        }
    }

    cy_rslt_t result =
        cyhal_system_set_isr(CYBSP_CSD_IRQ, CYBSP_CSD_IRQ, CAPSENSE_INTR_PRIORITY, &capsense_isr);
    if (CY_RSLT_SUCCESS != result)
    {
        printf("CapSense ISR setup failed: 0x%08lx\r\n", (unsigned long)result);
        CY_ASSERT(CY_RSLT_SUCCESS == result);
        for (;;)
        {
        }
    }

    NVIC_ClearPendingIRQ(interrupt_config.intrSrc);
    NVIC_EnableIRQ(interrupt_config.intrSrc);

    status = Cy_CapSense_Enable(&cy_capsense_context);
    if (CYRET_SUCCESS == status)
    {
        status = Cy_CapSense_RegisterCallback(CY_CAPSENSE_END_OF_SCAN_E, capsense_callback,
                                              &cy_capsense_context);
    }
    if (CYRET_SUCCESS == status)
    {
        status = Cy_CapSense_ScanAllWidgets(&cy_capsense_context);
    }
    if (CYRET_SUCCESS != status)
    {
        printf("CapSense start failed: 0x%08lx\r\n", (unsigned long)status);
        CY_ASSERT(CYRET_SUCCESS == status);
        for (;;)
        {
        }
    }
}

void target_input_init(void)
{
    capsense_init();
    printf("TEST PASS: CapSense init\r\n");
}

void MD_PollInput(doom_input_t *input)
{
    static doom_input_t previous_input;
    target_uart_pulses_t pulses;

    CY_ASSERT(input != NULL);

    target_uart_poll(&pulses);

    if (capsense_scan_complete)
    {
        cy_capsense_status_t status = Cy_CapSense_ProcessAllWidgets(&cy_capsense_context);
        if (CYRET_SUCCESS != status)
        {
            printf("CapSense processing failed: 0x%08lx\r\n", (unsigned long)status);
        }
        status = Cy_CapSense_ScanAllWidgets(&cy_capsense_context);
        if (CYRET_SUCCESS != status)
        {
            printf("CapSense scan restart failed: 0x%08lx\r\n", (unsigned long)status);
        }
        capsense_scan_complete = false;
    }

    input->button0 =
        (Cy_CapSense_IsSensorActive(CY_CAPSENSE_BUTTON0_WDGT_ID, CY_CAPSENSE_BUTTON0_SNS0_ID,
                                    &cy_capsense_context) != 0u) ||
        pulses.button0;
    input->button1 =
        (Cy_CapSense_IsSensorActive(CY_CAPSENSE_BUTTON1_WDGT_ID, CY_CAPSENSE_BUTTON1_SNS0_ID,
                                    &cy_capsense_context) != 0u) ||
        pulses.button1;
    input->uart_enter = pulses.enter;
    input->uart_escape = pulses.escape;
    input->uart_timedemo = pulses.timedemo;
    input->uart_timedemo_dump_tic = pulses.timedemo_dump_tic;

    cy_stc_capsense_touch_t *touch =
        Cy_CapSense_GetTouchInfo(CY_CAPSENSE_LINEARSLIDER0_WDGT_ID, &cy_capsense_context);
    input->slider_active =
        (touch != NULL) && (touch->numPosition != 0u) && (touch->ptrPosition != NULL);
    input->slider = input->slider_active ? touch->ptrPosition->x : 0u;

    if ((input->button0 != previous_input.button0) || (input->button1 != previous_input.button1) ||
        (input->slider_active != previous_input.slider_active))
    {
        printf("Input: button0=%u button1=%u slider=%u\r\n", input->button0 ? 1u : 0u,
               input->button1 ? 1u : 0u, input->slider);
        previous_input = *input;
    }
}
