//
// Copyright(C) 1993-1996 Id Software, Inc.
// Copyright(C) 2005-2014 Simon Howard
// Copyright(C) 2021-2022 Graham Sanderson
//
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// DESCRIPTION:
//	The not so system specific sound interface.
//

/**
 * @file
 * @brief The not so system specific sound interface.
 */

#ifndef __S_SOUND__
#define __S_SOUND__

#include "p_mobj.h"
#include "sounds.h"

//
// Initializes sound stuff, including volume
// Sets channels, SFX and music volume,
//  allocates channel buffer, sets S_sfx lookup.
//

/**
 * @brief Initialize the sound and music.
 *
 * @param sfxVolume Sound volume.
 * @param musicVolume Music volume.
 */
void S_Init(int sfxVolume, int musicVolume);

// Shut down sound

/**
 * @brief Shut the sound down.
 */
void S_Shutdown(void);

//
// Per level startup code.
// Kills playing sounds at start of level,
//  determines music if any, changes music.
//

/**
 * @brief Start the music of the level and stop the sounds of the last one.
 */
void S_Start(void);

//
// Start sound for thing at <origin>
//  using <sound_id> from sounds.h
//

/**
 * @brief Play a sound that does not come from a place.
 *
 * @param sound_id Sound number.
 */
void S_StartUnpositionedSound(int sound_id);

/**
 * @brief Play a sound at a position.
 *
 * @param origin Where the sound comes from, or NULL for none.
 * @param sound_id Sound number.
 */
void S_StartSound(xy_positioned_t *origin, int sound_id);

/**
 * @brief Play a sound at an object.
 *
 * @param origin Object that makes the sound.
 * @param sound_id Sound number.
 */
void S_StartObjSound(mobj_t *origin, int sound_id);

/**
 * @brief Stop the sounds of a position.
 *
 * Stop sound for thing at <origin>
 *
 * @param origin Position.
 */
void S_StopSound(xy_positioned_t *origin);

/**
 * @brief Stop the sounds of an object.
 *
 * @param origin Object.
 */
void S_StopObjSound(mobj_t *origin);

/**
 * @brief Play music once.
 *
 * Start music using <music_id> from sounds.h
 *
 * @param music_id Music number.
 */
void S_StartMusic(int music_id);

/**
 * @brief Play music; a track that is missing from the image is skipped.
 *
 * Start music using <music_id> from sounds.h,
 *  and set whether looping
 *
 * @param music_id Music number.
 * @param looping Non-zero to repeat.
 */
void S_ChangeMusic(int music_id, int looping);

/**
 * @brief Whether music is playing.
 *
 * query if music is playing
 *
 * @return true if it is.
 */
boolean S_MusicPlaying(void);

/**
 * @brief Stop the music.
 *
 * Stops the music fer sure.
 */
void S_StopMusic(void);

/**
 * @brief Pause the music and sounds.
 *
 * Stop and resume music, during game PAUSE.
 */
void S_PauseSound(void);

/**
 * @brief Resume the music and sounds.
 */
void S_ResumeSound(void);

/**
 * @brief Update the volume and stereo position of the sounds.
 *
 * Updates music & sounds
 *
 * @param listener Object that hears them.
 */
void S_UpdateSounds(mobj_t *listener);

/**
 * @brief Set the music volume.
 *
 * @param volume Volume.
 */
void S_SetMusicVolume(int volume);

/**
 * @brief Set the sound volume.
 *
 * @param volume Volume.
 */
void S_SetSfxVolume(int volume);

extern int snd_channels;

#endif
