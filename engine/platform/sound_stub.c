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
 * @brief Silent sound and music modules (audio is not supported yet).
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
#include "doom/m_menu.h"
#include "doomkeys.h"
#include "i_sound.h"
#include "i_system.h"
#include "i_timer.h"
#include "i_video.h"
#include "z_zone.h"
#include "w_wad.h"
#include "picodoom.h"

static boolean silent_init(boolean use_sfx_prefix)
{
    (void)use_sfx_prefix;
    return true;
}

static boolean silent_music_init(void)
{
    return true;
}

static int silent_get_lump(should_be_const sfxinfo_t *sfxinfo)
{
    (void)sfxinfo;
    return -1;
}

static int silent_start(should_be_const sfxinfo_t *sfxinfo, int channel, int volume, int separation,
                        int pitch)
{
    (void)sfxinfo;
    (void)channel;
    (void)volume;
    (void)separation;
    (void)pitch;
    return -1;
}

static boolean silent_playing(int channel)
{
    (void)channel;
    return false;
}

static void silent_void(void)
{
}

static void silent_update_params(int channel, int volume, int separation)
{
    (void)channel;
    (void)volume;
    (void)separation;
}

static void silent_stop(int channel)
{
    (void)channel;
}

static void silent_cache(should_be_const sfxinfo_t *sounds, int count)
{
    (void)sounds;
    (void)count;
}

static void silent_music_volume(int volume)
{
    (void)volume;
}

static void silent_music_handle(void *handle)
{
    (void)handle;
}

static void *silent_register_song(should_be_const void *data, int length)
{
    (void)data;
    (void)length;
    return NULL;
}

static void silent_play_song(void *handle, boolean looping)
{
    (void)handle;
    (void)looping;
}

static boolean silent_music_playing(void)
{
    return false;
}

static snddevice_t silent_sound_devices[] = {SNDDEVICE_SB, SNDDEVICE_ADLIB};
static const snddevice_t silent_music_devices[] = {SNDDEVICE_SB, SNDDEVICE_ADLIB};

sound_module_t sound_sdl_module = {
    .sound_devices = silent_sound_devices,
    .num_sound_devices = sizeof(silent_sound_devices) / sizeof(silent_sound_devices[0]),
    .Init = silent_init,
    .Shutdown = silent_void,
    .GetSfxLumpNum = silent_get_lump,
    .Update = silent_void,
    .UpdateSoundParams = silent_update_params,
    .StartSound = silent_start,
    .StopSound = silent_stop,
    .SoundIsPlaying = silent_playing,
    .CacheSounds = silent_cache,
};

sound_module_t sound_pcsound_module = {
    .sound_devices = silent_sound_devices,
    .num_sound_devices = sizeof(silent_sound_devices) / sizeof(silent_sound_devices[0]),
    .Init = silent_init,
    .Shutdown = silent_void,
    .GetSfxLumpNum = silent_get_lump,
    .Update = silent_void,
    .UpdateSoundParams = silent_update_params,
    .StartSound = silent_start,
    .StopSound = silent_stop,
    .SoundIsPlaying = silent_playing,
    .CacheSounds = silent_cache,
};

music_module_t music_sdl_module = {
    .sound_devices = silent_sound_devices,
    .num_sound_devices = sizeof(silent_sound_devices) / sizeof(silent_sound_devices[0]),
    .Init = silent_music_init,
    .Shutdown = silent_void,
    .SetMusicVolume = silent_music_volume,
    .PauseMusic = silent_void,
    .ResumeMusic = silent_void,
    .RegisterSong = silent_register_song,
    .UnRegisterSong = silent_music_handle,
    .PlaySong = silent_play_song,
    .StopSong = silent_void,
    .MusicIsPlaying = silent_music_playing,
    .Poll = silent_void,
};

const music_module_t music_opl_module = {
    .sound_devices = silent_music_devices,
    .num_sound_devices = sizeof(silent_music_devices) / sizeof(silent_music_devices[0]),
    .Init = silent_music_init,
    .Shutdown = silent_void,
    .SetMusicVolume = silent_music_volume,
    .PauseMusic = silent_void,
    .ResumeMusic = silent_void,
    .RegisterSong = silent_register_song,
    .UnRegisterSong = silent_music_handle,
    .PlaySong = silent_play_song,
    .StopSong = silent_void,
    .MusicIsPlaying = silent_music_playing,
    .Poll = silent_void,
};
