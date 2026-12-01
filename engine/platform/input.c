/*
 * Copyright (C) 2026 RadianceX
 * Based in part on the platform layers of Chocolate Doom
 * (Copyright (C) 2005-2014 Simon Howard) and rp2040-doom
 * (Copyright (C) 2021-2022 Graham Sanderson).
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Engine input interface: maps CapSense/UART input to Doom key events.
 */

#include <stdarg.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "doom_platform.h"
#include "d_event.h"
#include "doom/d_main.h"
#include "doom/doomstat.h"
#include "doom/g_game.h"
#include "doom/m_menu.h"
#include "doomkeys.h"
#include "i_perf.h"
#include "i_sound.h"
#include "i_system.h"
#include "i_timer.h"
#include "i_video.h"
#include "z_zone.h"
#include "w_wad.h"
#include "picodoom.h"

/** Polls (one per frame) a slider zone stays pressed after it was last touched; 2 bridges one
 * missed poll. */
#define SLIDER_HOLD_POLLS (2u)

typedef struct
{
    int key;
    boolean down;
} key_state_t;

static void post_key(int slot, int key, boolean down)
{
    static key_state_t key_states[7];
    event_t event;

    if ((key_states[slot].down == down) && (key_states[slot].key == key))
    {
        return;
    }

    if (key_states[slot].down)
    {
        event.type = ev_keyup;
        event.data1 = key_states[slot].key;
        event.data2 = 0;
        event.data3 = 0;
        event.data4 = 0;
        event.data5 = 0;
        D_PostEvent(&event);
    }

    key_states[slot].key = key;
    key_states[slot].down = down;
    if (down)
    {
        event.type = ev_keydown;
        event.data1 = key;
        event.data2 = key;
        event.data3 = key;
        event.data4 = 0;
        event.data5 = 0;
        D_PostEvent(&event);
    }
}

void I_StartTic(void)
{
    doom_input_t input = {0};
    MD_PollInput(&input);

    if (input.uart_timedemo)
    {
        static char timedemo_name[] = "demo1";
        /* Close the menu and any message box, which would be drawn over every frame. */
        M_ClearMessage();
        if (menuactive)
        {
            M_ClearMenus();
        }
        /* A pending title-loop step would cancel the demo or start a different one. */
        advancedemo = false;
        G_TimeDemo(timedemo_name);
        I_PerfStart(input.uart_timedemo_dump_tic);
    }
    if (I_PerfRunning())
    {
        /* Keys would open the menu over the benchmark, or start a game that runs
           one tic per frame; ignore them until the run reports. */
        return;
    }

    static boolean previous_button0;
    static boolean capsense_menu_chord_active;
    static int button0_menu_key = KEY_ESCAPE;
    const boolean in_level = (gamestate == GS_LEVEL) && !menuactive;
    if (in_level && input.button0 && input.button1)
    {
        capsense_menu_chord_active = true;
    }
    else if (!input.button0 && !input.button1)
    {
        capsense_menu_chord_active = false;
    }
    else
    {
        // One button still held: keep the chord state until both are released.
    }

    const boolean capsense_menu_chord = capsense_menu_chord_active;
    if (in_level)
    {
        /* The slider reports one position per scan. One finger: the ends turn, the middle walks
           forward, and the two overlaps (75..124 and 176..225) do both. Two fingers make the
           position flip between them from poll to poll, so a zone stays held for a few polls
           after it was last seen and the flipping reads as both zones pressed. */
        static uint8_t zone_hold[3];
        const boolean zone_hit[3] = {
            input.slider_active && (input.slider < 125u),
            input.slider_active && (input.slider >= 75u) && (input.slider <= 225u),
            input.slider_active && (input.slider > 175u),
        };
        for (int zone = 0; zone < 3; zone++)
        {
            if (zone_hit[zone])
            {
                zone_hold[zone] = SLIDER_HOLD_POLLS;
            }
            else if (zone_hold[zone] != 0u)
            {
                zone_hold[zone]--;
            }
        }
        post_key(0, KEY_LEFTARROW, zone_hold[0] != 0u);
        post_key(1, KEY_UPARROW, zone_hold[1] != 0u);
        post_key(2, KEY_RIGHTARROW, zone_hold[2] != 0u);
    }
    else if (menuactive)
    {
        post_key(0, KEY_UPARROW, input.slider_active && (input.slider < 100u));
        post_key(1, KEY_DOWNARROW, input.slider_active && (input.slider > 200u));
        post_key(2, KEY_RIGHTARROW, false);
    }
    else
    {
        post_key(0, KEY_ESCAPE, input.slider_active);
        post_key(1, KEY_UPARROW, false);
        post_key(2, KEY_RIGHTARROW, false);
    }
    if (input.button0 && !previous_button0)
    {
        button0_menu_key = menuactive ? (int)KEY_ENTER : (int)KEY_ESCAPE;
    }
    const int button1_menu_key =
        (menuactive && M_HasPreviousMenu()) ? (int)KEY_BACKSPACE : (int)KEY_ESCAPE;
    post_key(3, in_level ? KEY_RCTRL : button0_menu_key, input.button0 && !capsense_menu_chord);
    post_key(4, in_level ? (int)' ' : button1_menu_key, input.button1 && !capsense_menu_chord);
    post_key(5, KEY_ENTER, input.uart_enter);
    post_key(6, KEY_ESCAPE, input.uart_escape || capsense_menu_chord);
    previous_button0 = input.button0;
}
