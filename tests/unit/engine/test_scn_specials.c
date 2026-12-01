/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Scenario tests that give a real line of E1M1 each special type in turn and trigger it.
 *
 * The game image is mapped read-only; the test makes the page of the line's special byte
 * writable (the mapping is private, so the file is untouched) and writes the type there.
 */

#include <stdint.h>
#include <sys/mman.h>
#include <unistd.h>

#include "d_player.h"
#include "doom/doomstat.h"
#include "doom/p_local.h"
#include "doom/p_mobj.h"
#include "doom/p_spec.h"
#include "doom/r_defs.h"
#include "doom/r_state.h"
#include "doomkeys.h"
#include "host_isolate.h"
#include "scenario.h"
#include "unity.h"

void setUp(void)
{
}
void tearDown(void)
{
}

#define PLAYER            (players[consoleplayer])
#define LAST_SPECIAL      (141)
#define SPECIALS_PER_LOAD (1)
#define SETTLE_TICS       (60u)

/** @brief Offset of the special byte in a compressed line, by the low flag bits (r_main.c). */
static const uint8_t special_position[8] = {5, 6, 6, 7, 6, 7, 7, 8};

/** @brief Find a line that has a special and a tag, and so some sectors to act on. */
static line_t *find_tagged_special_line(cardinal_t *index)
{
    line_t *line = lines;
    for (cardinal_t i = 0u; i < numlines; ++i, line += line_next_step(line))
    {
        if ((line_special(line) != 0) && (line_tag(line) != 0))
        {
            *index = i;
            return line;
        }
    }
    return NULL;
}

/** @brief Write @p value into the special byte of @p line (the image mapping is private). */
static void write_special(line_t *line, uint8_t value)
{
    uint8_t *byte = (uint8_t *)&line[special_position[line[1] & 7]];
    const uintptr_t page_size = (uintptr_t)sysconf(_SC_PAGESIZE);
    void *page = (void *)((uintptr_t)byte & ~(page_size - 1u));
    TEST_ASSERT_EQUAL_INT(0, mprotect(page, (size_t)page_size * 2u, PROT_READ | PROT_WRITE));
    *byte = value;
}

/** @brief A fingerprint of the level state a special can change: sector heights, thinkers, player.
 */
static int64_t level_fingerprint(void)
{
    int64_t total = 0;
    for (cardinal_t i = 0u; i < numsectors; ++i)
    {
        total += sector_floorheight(&sectors[i]);
        total += (int64_t)sector_ceilingheight(&sectors[i]) * 3;
    }
    for (thinker_t *thinker = thinker_next(&thinkercap); thinker != &thinkercap;
         thinker = thinker_next(thinker))
    {
        total += 1000003;
    }
    total += PLAYER.mo->xy.x + (int64_t)PLAYER.mo->xy.y * 7;
    return total;
}

static void restart_level(void)
{
    scn_start_level(1, 1, 1);
    scn_type("iddqd");
    scn_type("idkfa");
}

static void script_every_line_special_type_can_be_triggered(void)
{
    restart_level();
    cardinal_t index = 0u;
    line_t *line = find_tagged_special_line(&index);
    TEST_ASSERT_NOT_NULL(line);
    const int original = line_special(line);

    unsigned triggered = 0u;
    unsigned with_effect = 0u;
    for (int special = 1; special <= LAST_SPECIAL; ++special)
    {
        if (((special - 1) % SPECIALS_PER_LOAD) == 0)
        {
            restart_level();
            line = find_tagged_special_line(&index);
            TEST_ASSERT_NOT_NULL(line);
        }
        const int64_t before = level_fingerprint();
        write_special(line, (uint8_t)special);
        TEST_ASSERT_EQUAL_INT(special, line_special(line));
        P_CrossSpecialLine((int)(line - lines), 0, PLAYER.mo);
        (void)P_UseSpecialLine(PLAYER.mo, line, 0);
        P_ShootSpecialLine(PLAYER.mo, line);
        ++triggered;
        scn_tics(SETTLE_TICS);
        if ((gamestate != GS_LEVEL) || (level_fingerprint() != before))
        {
            ++with_effect;
        }
        if (gamestate != GS_LEVEL)
        {
            restart_level();
            line = find_tagged_special_line(&index);
            TEST_ASSERT_NOT_NULL(line);
        }
    }

    TEST_ASSERT_EQUAL_UINT(LAST_SPECIAL, triggered);
    /* Doors, lifts, floors, ceilings, lights, teleporters and exits: about half the types move
     * something. */
    TEST_ASSERT_GREATER_THAN_UINT(40u, with_effect);
    TEST_ASSERT_GREATER_THAN_INT(0, original);
    TEST_ASSERT_EQUAL_INT(GS_LEVEL, gamestate);
}

static void test_every_line_special_type_can_be_triggered(void)
{
    scn_run(script_every_line_special_type_can_be_triggered);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST_ISOLATED(test_every_line_special_type_can_be_triggered);
    return UNITY_END();
}
