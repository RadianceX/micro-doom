/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Stand-ins for the Infineon types and functions that doom-062/source uses.
 *
 * Only the names the board port needs are declared, with the shapes it uses them in. The
 * functions are fff fakes (defined in fakes.c); the peripheral registers are plain host memory.
 * Every other stub header (cybsp.h, cyhal.h, ...) includes this one.
 */

#ifndef STUB_HAL_H
#define STUB_HAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "fff.h"

/* ---- cy_result.h ---------------------------------------------------------------------- */

typedef uint32_t cy_rslt_t;
#define CY_RSLT_SUCCESS          (0u)
#define CY_RSLT_TYPE_ERROR       (1u)
#define CY_RSLT_MODULE_USER_BASE (0x1000u)
#define CY_RSLT_CREATE(type, module, code) \
    ((((uint32_t)(type)) << 24) | (((uint32_t)(module)) << 8) | ((uint32_t)(code)))
#define CYRET_SUCCESS (0u)
typedef uint32_t cy_capsense_status_t;

/* ---- GPIO -------------------------------------------------------------------------------- */

typedef uint32_t cyhal_gpio_t;
#define NC ((cyhal_gpio_t)0xFFFFu)
#define STUB_PIN(port, pin) ((cyhal_gpio_t)(((port) << 3) | (pin)))
#define CYHAL_GET_PORT(pin) ((pin) >> 3)
#define CYHAL_GET_PIN(pin)  ((pin) & 7u)

typedef struct
{
    volatile uint32_t OUT;
    volatile uint32_t OUT_CLR;
    volatile uint32_t OUT_SET;
} GPIO_PRT_Type;

extern GPIO_PRT_Type stub_gpio_ports[16];
#define GPIO_PRT0  (&stub_gpio_ports[0])
#define GPIO_PRT9  (&stub_gpio_ports[9])
#define GPIO_PRT12 (&stub_gpio_ports[12])
#define GPIO_PRT13 (&stub_gpio_ports[13])

/* Pins as the CY8CKIT-062-WIFI-BT shield wiring (display.c asserts these at build time). */
#define CYBSP_J2_2   STUB_PIN(9, 0)
#define CYBSP_J2_4   STUB_PIN(9, 1)
#define CYBSP_J2_6   STUB_PIN(9, 2)
#define CYBSP_J2_10  STUB_PIN(9, 4)
#define CYBSP_J2_12  STUB_PIN(9, 5)
#define CYBSP_D7     STUB_PIN(0, 2)
#define CYBSP_D8     STUB_PIN(13, 0)
#define CYBSP_D9     STUB_PIN(13, 1)
#define CYBSP_D10    STUB_PIN(12, 3)
#define CYBSP_D11    STUB_PIN(12, 0)
#define CYBSP_D12    STUB_PIN(12, 1)
#define CYBSP_D13    STUB_PIN(12, 2)
#define CYBSP_QSPI_D0         STUB_PIN(11, 0)
#define CYBSP_QSPI_D1         STUB_PIN(11, 1)
#define CYBSP_QSPI_D2         STUB_PIN(11, 2)
#define CYBSP_QSPI_D3         STUB_PIN(11, 3)
#define CYBSP_QSPI_SCK        STUB_PIN(11, 7)
#define CYBSP_QSPI_FLASH_SSEL STUB_PIN(11, 6)
#define CYBSP_DEBUG_UART_TX   STUB_PIN(5, 1)
#define CYBSP_DEBUG_UART_RX   STUB_PIN(5, 0)

DECLARE_FAKE_VOID_FUNC(Cy_GPIO_Write, GPIO_PRT_Type *, uint32_t, uint32_t);

/* ---- CMSIS ------------------------------------------------------------------------------ */

extern uint32_t SystemCoreClock;

typedef struct
{
    uint32_t DEMCR;
} stub_core_debug_t;
typedef struct
{
    uint32_t CTRL;
    uint32_t CYCCNT;
} stub_dwt_t;
extern stub_core_debug_t stub_core_debug;
extern stub_dwt_t stub_dwt;
#define CoreDebug                    (&stub_core_debug)
#define DWT                          (&stub_dwt)
#define CoreDebug_DEMCR_TRCENA_Msk   (0x01000000u)
#define DWT_CTRL_CYCCNTENA_Msk       (0x00000001u)

typedef int IRQn_Type;
DECLARE_FAKE_VOID_FUNC(__enable_irq);
DECLARE_FAKE_VOID_FUNC(NVIC_ClearPendingIRQ, IRQn_Type);
DECLARE_FAKE_VOID_FUNC(NVIC_EnableIRQ, IRQn_Type);

/** @brief CY_ASSERT() calls this; a failed assertion makes the test harness jump out (fakes.c). */
void stub_cy_assert(bool condition);
#define CY_ASSERT(x) stub_cy_assert((x) ? true : false)

/* ---- cybsp ------------------------------------------------------------------------------ */

DECLARE_FAKE_VALUE_FUNC(cy_rslt_t, cybsp_init);
#define CYBSP_CSD_IRQ (11)
extern int stub_csd_hw;
#define CYBSP_CSD_HW ((void *)&stub_csd_hw)

/* ---- cyhal system and UART ------------------------------------------------------------- */

typedef struct
{
    int unused;
} cyhal_uart_t;
extern cyhal_uart_t cy_retarget_io_uart_obj;

DECLARE_FAKE_VALUE_FUNC(cy_rslt_t, cyhal_system_delay_ms, uint32_t);
typedef void (*stub_isr_fn_t)(void);
DECLARE_FAKE_VALUE_FUNC(cy_rslt_t, cyhal_system_set_isr, int, int, uint8_t, stub_isr_fn_t);
DECLARE_FAKE_VALUE_FUNC(uint32_t, cyhal_uart_readable, cyhal_uart_t *);
DECLARE_FAKE_VALUE_FUNC(uint32_t, cyhal_uart_writable, cyhal_uart_t *);
DECLARE_FAKE_VALUE_FUNC(cy_rslt_t, cyhal_uart_getc, cyhal_uart_t *, uint8_t *, uint32_t);
DECLARE_FAKE_VALUE_FUNC(cy_rslt_t, cyhal_uart_write, cyhal_uart_t *, void *, size_t *);
DECLARE_FAKE_VALUE_FUNC(bool, cyhal_uart_is_tx_active, cyhal_uart_t *);
DECLARE_FAKE_VALUE_FUNC(cy_rslt_t, cy_retarget_io_init, cyhal_gpio_t, cyhal_gpio_t, uint32_t);

/* ---- QSPI and SMIF ---------------------------------------------------------------------- */

typedef struct
{
    uint32_t FAST_CA_CTL;
    uint32_t SLOW_CA_CTL;
} stub_smif_t;
extern stub_smif_t stub_smif_registers;

typedef struct
{
    int unused;
} stub_smif_context_t;

typedef struct
{
    stub_smif_t *base;
    stub_smif_context_t context;
} cyhal_qspi_t;

typedef enum
{
    CYHAL_QSPI_CFG_BUS_SINGLE = 0,
} cyhal_qspi_bus_width_t;
typedef enum
{
    CYHAL_QSPI_DATARATE_SDR = 0,
} cyhal_qspi_datarate_t;
typedef enum
{
    CYHAL_QSPI_CFG_SIZE_8 = 0,
    CYHAL_QSPI_CFG_SIZE_32 = 3,
} cyhal_qspi_size_t;

#define CYHAL_QSPI_RSLT_ERR_TIMEOUT  ((cy_rslt_t)0x0100A0u)
#define CYHAL_QSPI_RSLT_ERR_INSTANCE ((cy_rslt_t)0x0100A1u)

typedef struct
{
    struct
    {
        cyhal_qspi_bus_width_t bus_width;
        cyhal_qspi_datarate_t data_rate;
        bool two_byte_cmd;
        uint16_t value;
        bool disabled;
    } instruction;
    struct
    {
        cyhal_qspi_bus_width_t bus_width;
        cyhal_qspi_datarate_t data_rate;
        cyhal_qspi_size_t size;
        bool disabled;
    } address;
    struct
    {
        bool disabled;
    } mode_bits;
    struct
    {
        cyhal_qspi_bus_width_t bus_width;
        cyhal_qspi_datarate_t data_rate;
        uint8_t dummy_count;
    } dummy_cycles;
    struct
    {
        cyhal_qspi_bus_width_t bus_width;
        cyhal_qspi_datarate_t data_rate;
    } data;
} cyhal_qspi_command_t;

typedef struct
{
    cyhal_gpio_t io[8];
    cyhal_gpio_t ssel;
} cyhal_qspi_slave_pin_config_t;

DECLARE_FAKE_VALUE_FUNC(cy_rslt_t, cyhal_qspi_init, cyhal_qspi_t *, cyhal_gpio_t,
                        const cyhal_qspi_slave_pin_config_t *, uint32_t, uint8_t, void *);
DECLARE_FAKE_VALUE_FUNC(uint32_t, cyhal_qspi_get_frequency, cyhal_qspi_t *);
DECLARE_FAKE_VALUE_FUNC(cy_rslt_t, cyhal_qspi_read, cyhal_qspi_t *, const cyhal_qspi_command_t *,
                        uint32_t, void *, size_t *);

typedef enum
{
    CY_SMIF_SUCCESS = 0,
    CY_SMIF_BAD_PARAM = 1,
} cy_en_smif_status_t;
typedef enum
{
    CY_SMIF_NORMAL = 0,
    CY_SMIF_MEMORY = 1,
} cy_en_smif_mode_t;
typedef struct
{
    int unused;
} cy_stc_smif_mem_config_t;
typedef struct
{
    int unused;
} cy_stc_smif_block_config_t;
extern cy_stc_smif_mem_config_t S25FL512S_SlaveSlot_0;
extern cy_stc_smif_block_config_t smifBlockConfig;

DECLARE_FAKE_VALUE_FUNC(cy_en_smif_status_t, Cy_SMIF_MemQuadEnable, stub_smif_t *,
                        const cy_stc_smif_mem_config_t *, stub_smif_context_t *);
DECLARE_FAKE_VALUE_FUNC(cy_en_smif_status_t, Cy_SMIF_MemInit, stub_smif_t *,
                        const cy_stc_smif_block_config_t *, stub_smif_context_t *);
DECLARE_FAKE_VOID_FUNC(Cy_SMIF_SetMode, stub_smif_t *, cy_en_smif_mode_t);

/* ---- CapSense --------------------------------------------------------------------------- */

typedef struct
{
    int unused;
} cy_stc_capsense_context_t;
extern cy_stc_capsense_context_t cy_capsense_context;

typedef struct
{
    int unused;
} cy_stc_capsense_active_scan_sns_t;
typedef struct
{
    uint16_t x;
    uint16_t y;
} cy_stc_capsense_position_t;
typedef struct
{
    uint8_t numPosition;
    cy_stc_capsense_position_t *ptrPosition;
} cy_stc_capsense_touch_t;
typedef struct
{
    int intrSrc;
    uint32_t intrPriority;
} cy_stc_sysint_t;

#define CY_CAPSENSE_BUTTON0_WDGT_ID    (0u)
#define CY_CAPSENSE_BUTTON0_SNS0_ID    (0u)
#define CY_CAPSENSE_BUTTON1_WDGT_ID    (1u)
#define CY_CAPSENSE_BUTTON1_SNS0_ID    (0u)
#define CY_CAPSENSE_LINEARSLIDER0_WDGT_ID (2u)
typedef enum
{
    CY_CAPSENSE_END_OF_SCAN_E = 0,
} cy_en_capsense_callback_event_t;

DECLARE_FAKE_VALUE_FUNC(cy_capsense_status_t, Cy_CapSense_Init, cy_stc_capsense_context_t *);
DECLARE_FAKE_VALUE_FUNC(cy_capsense_status_t, Cy_CapSense_Enable, cy_stc_capsense_context_t *);
typedef void (*stub_capsense_callback_t)(cy_stc_capsense_active_scan_sns_t *);
DECLARE_FAKE_VALUE_FUNC(cy_capsense_status_t, Cy_CapSense_RegisterCallback,
                        cy_en_capsense_callback_event_t, stub_capsense_callback_t,
                        cy_stc_capsense_context_t *);
DECLARE_FAKE_VALUE_FUNC(cy_capsense_status_t, Cy_CapSense_ScanAllWidgets,
                        cy_stc_capsense_context_t *);
DECLARE_FAKE_VALUE_FUNC(cy_capsense_status_t, Cy_CapSense_ProcessAllWidgets,
                        cy_stc_capsense_context_t *);
DECLARE_FAKE_VALUE_FUNC(uint32_t, Cy_CapSense_IsSensorActive, uint32_t, uint32_t,
                        cy_stc_capsense_context_t *);
DECLARE_FAKE_VALUE_FUNC(cy_stc_capsense_touch_t *, Cy_CapSense_GetTouchInfo, uint32_t,
                        cy_stc_capsense_context_t *);
DECLARE_FAKE_VOID_FUNC(Cy_CapSense_InterruptHandler, void *, cy_stc_capsense_context_t *);

/* ---- ST7789V display driver --------------------------------------------------------------- */

typedef struct
{
    cyhal_gpio_t db08, db09, db10, db11, db12, db13, db14, db15;
    cyhal_gpio_t nrd, nwr, dc, rst;
} mtb_st7789v_pins_t;

DECLARE_FAKE_VALUE_FUNC(cy_rslt_t, mtb_st7789v_init8, const mtb_st7789v_pins_t *);
DECLARE_FAKE_VOID_FUNC(mtb_st7789v_write_command, uint8_t);
DECLARE_FAKE_VOID_FUNC(mtb_st7789v_write_data, uint8_t);
DECLARE_FAKE_VOID_FUNC(mtb_st7789v_write_data_stream, uint8_t *, int);
DECLARE_FAKE_VOID_FUNC(mtb_st7789v_read_data_stream, uint8_t *, int);
DECLARE_FAKE_VOID_FUNC(mtb_st7789v_write_reset_pin, bool);

/* ---- DOOM image symbols (doom_whx.S) and the test's address of it ------------------------ */

/** @brief The address the storage code compares the linked image's address with. */
extern uintptr_t stub_wad_xip_address;

/** @brief Reset every fake and register to its power-on state. */
void fakes_reset(void);

#endif
