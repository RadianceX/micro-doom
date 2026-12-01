/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef MICRO_DOOM_PICO_SEM_H
#define MICRO_DOOM_PICO_SEM_H

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    unsigned int count;
} semaphore_t;

static inline void sem_init(semaphore_t *sem, unsigned int initial_count,
                            unsigned int max_count)
{
    (void)max_count;
    sem->count = initial_count;
}

static inline void sem_release(semaphore_t *sem)
{
    ++sem->count;
}

static inline bool sem_available(semaphore_t *sem)
{
    return sem->count != 0u;
}

static inline void sem_acquire_blocking(semaphore_t *sem)
{
    if (sem->count != 0u)
    {
        --sem->count;
    }
}

static inline bool sem_acquire_timeout_ms(semaphore_t *sem, uint32_t timeout_ms)
{
    (void)timeout_ms;
    if (sem->count == 0u)
    {
        return false;
    }
    --sem->count;
    return true;
}

#endif
