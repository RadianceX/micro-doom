//
// Copyright(C) 1993-1996 Id Software, Inc.
// Copyright(C) 2005-2014 Simon Howard
// Copyright(C) 2021-2022 Graham Sanderson
// Copyright(C) 2026 RadianceX (modified for micro-doom)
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
//	Cheat code checking.
//

/**
 * @file
 * @brief Cheat code checking.
 */

#ifndef __M_CHEAT__
#define __M_CHEAT__

//
// CHEAT SEQUENCE PACKAGE
//

// declaring a cheat

#define CHEAT(value, parameters)                   \
    {                                              \
        value, sizeof(value) - 1, parameters, 0, 0 \
    }

#define MAX_CHEAT_LEN    25
#define MAX_CHEAT_PARAMS 5

typedef struct
{
    // settings for this cheat

    // char sequence[MAX_CHEAT_LEN];
    should_be_const char *sequence;
    isb_uint8_t sequence_len;
    isb_uint8_t parameter_chars;

    // state used during the game

    isb_uint8_t chars_read;
    isb_int8_t param_chars_read;
} cheatseq_t;

/**
 * @brief Feed a key to a cheat sequence.
 *
 * @param cht Cheat sequence.
 * @param key Key.
 * @return 1 if the sequence is complete, otherwise 0.
 */
int cht_CheckCheat(cheatseq_t *cht, char key);

/**
 * @brief Get the parameter characters entered after a cheat.
 *
 * @param cht Cheat sequence.
 * @param buffer Receives the parameter.
 */
void cht_GetParam(cheatseq_t *cht, char *buffer);

#endif
