/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief The fff fakes and register memory behind the stand-in headers; see stub_hal.h.
 */

#include <setjmp.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "board_fakes.h"

DEFINE_FFF_GLOBALS;

GPIO_PRT_Type stub_gpio_ports[16];
uint32_t SystemCoreClock = 150000000u;
stub_core_debug_t stub_core_debug;
stub_dwt_t stub_dwt;
int stub_csd_hw;
cyhal_uart_t cy_retarget_io_uart_obj;
stub_smif_t stub_smif_registers;
cy_stc_smif_mem_config_t S25FL512S_SlaveSlot_0;
cy_stc_smif_block_config_t smifBlockConfig;
cy_stc_capsense_context_t cy_capsense_context;
uintptr_t stub_wad_xip_address;

DEFINE_FAKE_VOID_FUNC(Cy_GPIO_Write, GPIO_PRT_Type *, uint32_t, uint32_t)
DEFINE_FAKE_VOID_FUNC(__enable_irq)
DEFINE_FAKE_VOID_FUNC(NVIC_ClearPendingIRQ, IRQn_Type)
DEFINE_FAKE_VOID_FUNC(NVIC_EnableIRQ, IRQn_Type)
DEFINE_FAKE_VALUE_FUNC(cy_rslt_t, cybsp_init)
DEFINE_FAKE_VALUE_FUNC(cy_rslt_t, cyhal_system_delay_ms, uint32_t)
DEFINE_FAKE_VALUE_FUNC(cy_rslt_t, cyhal_system_set_isr, int, int, uint8_t, stub_isr_fn_t)
DEFINE_FAKE_VALUE_FUNC(uint32_t, cyhal_uart_readable, cyhal_uart_t *)
DEFINE_FAKE_VALUE_FUNC(uint32_t, cyhal_uart_writable, cyhal_uart_t *)
DEFINE_FAKE_VALUE_FUNC(cy_rslt_t, cyhal_uart_getc, cyhal_uart_t *, uint8_t *, uint32_t)
DEFINE_FAKE_VALUE_FUNC(cy_rslt_t, cyhal_uart_write, cyhal_uart_t *, void *, size_t *)
DEFINE_FAKE_VALUE_FUNC(bool, cyhal_uart_is_tx_active, cyhal_uart_t *)
DEFINE_FAKE_VALUE_FUNC(cy_rslt_t, cy_retarget_io_init, cyhal_gpio_t, cyhal_gpio_t, uint32_t)
DEFINE_FAKE_VALUE_FUNC(cy_rslt_t, cyhal_qspi_init, cyhal_qspi_t *, cyhal_gpio_t,
                       const cyhal_qspi_slave_pin_config_t *, uint32_t, uint8_t, void *)
DEFINE_FAKE_VALUE_FUNC(uint32_t, cyhal_qspi_get_frequency, cyhal_qspi_t *)
DEFINE_FAKE_VALUE_FUNC(cy_rslt_t, cyhal_qspi_read, cyhal_qspi_t *, const cyhal_qspi_command_t *,
                       uint32_t, void *, size_t *)
DEFINE_FAKE_VALUE_FUNC(cy_en_smif_status_t, Cy_SMIF_MemQuadEnable, stub_smif_t *,
                       const cy_stc_smif_mem_config_t *, stub_smif_context_t *)
DEFINE_FAKE_VALUE_FUNC(cy_en_smif_status_t, Cy_SMIF_MemInit, stub_smif_t *,
                       const cy_stc_smif_block_config_t *, stub_smif_context_t *)
DEFINE_FAKE_VOID_FUNC(Cy_SMIF_SetMode, stub_smif_t *, cy_en_smif_mode_t)
DEFINE_FAKE_VALUE_FUNC(cy_capsense_status_t, Cy_CapSense_Init, cy_stc_capsense_context_t *)
DEFINE_FAKE_VALUE_FUNC(cy_capsense_status_t, Cy_CapSense_Enable, cy_stc_capsense_context_t *)
DEFINE_FAKE_VALUE_FUNC(cy_capsense_status_t, Cy_CapSense_RegisterCallback,
                       cy_en_capsense_callback_event_t, stub_capsense_callback_t,
                       cy_stc_capsense_context_t *)
DEFINE_FAKE_VALUE_FUNC(cy_capsense_status_t, Cy_CapSense_ScanAllWidgets,
                       cy_stc_capsense_context_t *)
DEFINE_FAKE_VALUE_FUNC(cy_capsense_status_t, Cy_CapSense_ProcessAllWidgets,
                       cy_stc_capsense_context_t *)
DEFINE_FAKE_VALUE_FUNC(uint32_t, Cy_CapSense_IsSensorActive, uint32_t, uint32_t,
                       cy_stc_capsense_context_t *)
DEFINE_FAKE_VALUE_FUNC(cy_stc_capsense_touch_t *, Cy_CapSense_GetTouchInfo, uint32_t,
                       cy_stc_capsense_context_t *)
DEFINE_FAKE_VOID_FUNC(Cy_CapSense_InterruptHandler, void *, cy_stc_capsense_context_t *)
DEFINE_FAKE_VALUE_FUNC(cy_rslt_t, mtb_st7789v_init8, const mtb_st7789v_pins_t *)
DEFINE_FAKE_VOID_FUNC(mtb_st7789v_write_command, uint8_t)
DEFINE_FAKE_VOID_FUNC(mtb_st7789v_write_data, uint8_t)
DEFINE_FAKE_VOID_FUNC(mtb_st7789v_write_data_stream, uint8_t *, int)
DEFINE_FAKE_VOID_FUNC(mtb_st7789v_read_data_stream, uint8_t *, int)
DEFINE_FAKE_VOID_FUNC(mtb_st7789v_write_reset_pin, bool)

/* The image symbols that doom_whx.S defines on the board. */
const uint8_t doom_whx_start = 'I';
const uint32_t doom_whx_size = 1234567u;

static jmp_buf catch_frame;
static bool catching;
static bool left_by_assertion;
static unsigned delay_limit;
static unsigned delay_calls;

void stub_cy_assert(bool condition)
{
    if (condition)
    {
        return;
    }
    if (!catching)
    {
        (void)fprintf(stderr, "CY_ASSERT failed outside fakes_catch()\n");
        _Exit(3);
    }
    left_by_assertion = true;
    longjmp(catch_frame, 1);
}

/** @brief Custom fake of cyhal_system_delay_ms(): count the calls and leave after the limit. */
static cy_rslt_t counting_delay(uint32_t ms)
{
    (void)ms;
    ++delay_calls;
    if (catching && (delay_limit != 0u) && (delay_calls >= delay_limit))
    {
        longjmp(catch_frame, 1);
    }
    return CY_RSLT_SUCCESS;
}

void fakes_leave_after_delays(unsigned count)
{
    delay_limit = count;
    delay_calls = 0u;
}

bool fakes_assertion_failed(void)
{
    return left_by_assertion;
}

bool fakes_catch(void (*fn)(void *), void *arg)
{
    left_by_assertion = false;
    delay_calls = 0u;
    catching = true;
    const bool left_early = (setjmp(catch_frame) != 0);
    if (!left_early)
    {
        fn(arg);
    }
    catching = false;
    return left_early;
}

void fakes_reset(void)
{
    RESET_FAKE(Cy_GPIO_Write);
    RESET_FAKE(__enable_irq);
    RESET_FAKE(NVIC_ClearPendingIRQ);
    RESET_FAKE(NVIC_EnableIRQ);
    RESET_FAKE(cybsp_init);
    RESET_FAKE(cyhal_system_delay_ms);
    RESET_FAKE(cyhal_system_set_isr);
    RESET_FAKE(cyhal_uart_readable);
    RESET_FAKE(cyhal_uart_writable);
    RESET_FAKE(cyhal_uart_getc);
    RESET_FAKE(cyhal_uart_write);
    RESET_FAKE(cyhal_uart_is_tx_active);
    RESET_FAKE(cy_retarget_io_init);
    RESET_FAKE(cyhal_qspi_init);
    RESET_FAKE(cyhal_qspi_get_frequency);
    RESET_FAKE(cyhal_qspi_read);
    RESET_FAKE(Cy_SMIF_MemQuadEnable);
    RESET_FAKE(Cy_SMIF_MemInit);
    RESET_FAKE(Cy_SMIF_SetMode);
    RESET_FAKE(Cy_CapSense_Init);
    RESET_FAKE(Cy_CapSense_Enable);
    RESET_FAKE(Cy_CapSense_RegisterCallback);
    RESET_FAKE(Cy_CapSense_ScanAllWidgets);
    RESET_FAKE(Cy_CapSense_ProcessAllWidgets);
    RESET_FAKE(Cy_CapSense_IsSensorActive);
    RESET_FAKE(Cy_CapSense_GetTouchInfo);
    RESET_FAKE(Cy_CapSense_InterruptHandler);
    RESET_FAKE(mtb_st7789v_init8);
    RESET_FAKE(mtb_st7789v_write_command);
    RESET_FAKE(mtb_st7789v_write_data);
    RESET_FAKE(mtb_st7789v_write_data_stream);
    RESET_FAKE(mtb_st7789v_read_data_stream);
    RESET_FAKE(mtb_st7789v_write_reset_pin);
    FFF_RESET_HISTORY();

    (void)memset(stub_gpio_ports, 0, sizeof(stub_gpio_ports));
    (void)memset(&stub_core_debug, 0, sizeof(stub_core_debug));
    (void)memset(&stub_dwt, 0, sizeof(stub_dwt));
    (void)memset(&stub_smif_registers, 0, sizeof(stub_smif_registers));
    SystemCoreClock = 150000000u;
    stub_wad_xip_address = (uintptr_t)&doom_whx_start;
    delay_limit = 0u;
    delay_calls = 0u;
    left_by_assertion = false;
    cyhal_system_delay_ms_fake.custom_fake = counting_delay;
}

static char capture_path[] = "/tmp/board_fakes_XXXXXX";
static int capture_fd = -1;
static int saved_stdout = -1;
static char captured[1u << 17];

void fakes_capture_begin(void)
{
    (void)fflush(stdout);
    (void)snprintf(capture_path, sizeof(capture_path), "/tmp/board_fakes_XXXXXX");
    capture_fd = mkstemp(capture_path);
    saved_stdout = dup(STDOUT_FILENO);
    (void)dup2(capture_fd, STDOUT_FILENO);
}

const char *fakes_capture_end(void)
{
    (void)fflush(stdout);
    (void)dup2(saved_stdout, STDOUT_FILENO);
    (void)close(saved_stdout);
    const ssize_t size = pread(capture_fd, captured, sizeof(captured) - 1u, 0);
    captured[(size > 0) ? size : 0] = '\0';
    (void)close(capture_fd);
    (void)unlink(capture_path);
    return captured;
}
