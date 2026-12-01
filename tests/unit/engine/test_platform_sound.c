/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Tests of the silent sound and music modules (engine/platform/sound_stub.c): they
 *        accept every call and never play anything.
 */

#include <stddef.h>

#include "i_sound.h"
#include "unity.h"

void setUp(void)
{
}
void tearDown(void)
{
}

static void exercise_sound_module(sound_module_t *module)
{
    sfxinfo_t sfx = {0};

    TEST_ASSERT_TRUE(module->Init(true));
    TEST_ASSERT_TRUE(module->Init(false));
    TEST_ASSERT_EQUAL_INT(-1, module->GetSfxLumpNum(&sfx));
    TEST_ASSERT_EQUAL_INT(-1, module->StartSound(&sfx, 3, 127, 128, 100));
    TEST_ASSERT_FALSE(module->SoundIsPlaying(3));
    module->UpdateSoundParams(3, 100, 100);
    module->StopSound(3);
    module->CacheSounds(&sfx, 1);
    module->Update();
    module->Shutdown();
    TEST_ASSERT_GREATER_THAN_INT(0, module->num_sound_devices);
    TEST_ASSERT_NOT_NULL(module->sound_devices);
}

static void exercise_music_module(const music_module_t *module)
{
    TEST_ASSERT_TRUE(module->Init());
    module->SetMusicVolume(100);
    void *handle = module->RegisterSong("MUS", 3);
    TEST_ASSERT_NULL(handle);
    module->PlaySong(handle, true);
    TEST_ASSERT_FALSE(module->MusicIsPlaying());
    module->PauseMusic();
    module->ResumeMusic();
    module->StopSong();
    module->UnRegisterSong(handle);
    module->Poll();
    module->Shutdown();
    TEST_ASSERT_GREATER_THAN_INT(0, module->num_sound_devices);
    TEST_ASSERT_NOT_NULL(module->sound_devices);
}

static void test_the_sdl_sound_module_is_silent(void)
{
    exercise_sound_module(&sound_sdl_module);
}

static void test_the_pc_speaker_sound_module_is_silent(void)
{
    exercise_sound_module(&sound_pcsound_module);
}

static void test_the_sdl_music_module_is_silent(void)
{
    exercise_music_module(&music_sdl_module);
}

static void test_the_opl_music_module_is_silent(void)
{
    exercise_music_module(&music_opl_module);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_the_sdl_sound_module_is_silent);
    RUN_TEST(test_the_pc_speaker_sound_module_is_silent);
    RUN_TEST(test_the_sdl_music_module_is_silent);
    RUN_TEST(test_the_opl_music_module_is_silent);
    return UNITY_END();
}
