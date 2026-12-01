/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef MICRO_DOOM_HARDWARE_GPIO_H
#define MICRO_DOOM_HARDWARE_GPIO_H

#include <stdint.h>

typedef struct
{
    unsigned int unused;
} spin_lock_t;

static inline unsigned int get_core_num(void)
{
    return 0u;
}

static inline spin_lock_t *spin_lock_instance(unsigned int lock_num)
{
    static spin_lock_t lock;
    (void)lock_num;
    return &lock;
}

static inline uint32_t spin_lock_blocking(spin_lock_t *lock)
{
    (void)lock;
    return 0u;
}

static inline void spin_unlock(spin_lock_t *lock, uint32_t saved_interrupts)
{
    (void)lock;
    (void)saved_interrupts;
}

#define CU_REGISTER_DEBUG_PINS(...)
#define DEBUG_PINS_SET(pin, mask) ((void)0)
#define DEBUG_PINS_CLR(pin, mask) ((void)0)

#endif
