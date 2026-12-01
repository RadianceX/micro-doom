/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Links the game image (WHX) into the firmware.
 *
 * The BSP linker script places .cy_xip in the external QSPI flash (XIP region
 * at 0x18000000), so `make program` writes the image together with the
 * firmware. DOOM_WHX_PATH is set by the Makefile; the image is not tracked as a
 * dependency, so rebuild with `make clean build` after replacing it.
 *
 * doom_whx_size (internal flash) holds the image size in bytes, so C code never
 * has to subtract the addresses of two separate symbols.
 */

    .section .cy_xip, "a"
    .balign 4
    .global doom_whx_start
    .global doom_whx_end
doom_whx_start:
    .incbin DOOM_WHX_PATH
doom_whx_end:

    .section .rodata.doom_whx_size, "a"
    .balign 4
    .global doom_whx_size
doom_whx_size:
    .word doom_whx_end - doom_whx_start
