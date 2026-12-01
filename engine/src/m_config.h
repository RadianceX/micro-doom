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
//      Configuration file interface.
//

/**
 * @file
 * @brief Configuration file interface.
 */

#ifndef __M_CONFIG__
#define __M_CONFIG__

#include "doomtype.h"

#if !NO_FILE_ACCESS
/**
 * @brief Create the directory for music packs.
 */
void M_SetMusicPackDir(void);

/**
 * @brief Directory for save games.
 *
 * @param iwadname Name of the IWAD.
 * @return Path with a trailing separator.
 */
char *M_GetSaveGameDir(const char *iwadname);

/**
 * @brief Directory of the files that are loaded automatically.
 *
 * @param iwadname Name of the IWAD.
 * @return Path.
 */
char *M_GetAutoloadDir(const char *iwadname);
extern const char *configdir;
#endif
#if !NO_USE_BOUND_CONFIG
/**
 * @brief Read the settings from the configuration files.
 */
void M_LoadDefaults(void);

/**
 * @brief Write the settings to the configuration files.
 */
void M_SaveDefaults(void);

/**
 * @brief Write the settings to other configuration files.
 *
 * @param main Main file.
 * @param extra Extra file.
 */
void M_SaveDefaultsAlternate(const char *main, const char *extra);

/**
 * @brief Register an integer setting.
 *
 * @param name Setting name.
 * @param variable Where it is stored.
 */
void M_BindIntVariable(const char *name, int *variable);

/**
 * @brief Register a small integer setting.
 *
 * @param name Setting name.
 * @param location Where it is stored.
 */
void M_BindIntISB8Variable(const char *name, isb_int8_t *location);

/**
 * @brief Register a key setting.
 *
 * @param name Setting name.
 * @param variable Where it is stored.
 */
void M_BindKeyVariable(const char *name, key_type_t *variable);

/**
 * @brief Register a mouse button setting.
 *
 * @param name Setting name.
 * @param variable Where it is stored.
 */
void M_BindMouseBVariable(const char *name, mouseb_type_t *variable);

/**
 * @brief Register a floating point setting.
 *
 * @param name Setting name.
 * @param variable Where it is stored.
 */
void M_BindFloatVariable(const char *name, float *variable);

/**
 * @brief Register a string setting.
 *
 * @param name Setting name.
 * @param variable Where it is stored.
 */
void M_BindStringVariable(const char *name, constcharstar *variable);

/**
 * @brief Set a setting from text.
 *
 * @param name Setting name.
 * @param value New value.
 * @return true if the setting exists.
 */
boolean M_SetVariable(const char *name, const char *value);

/**
 * @brief Value of an integer setting.
 *
 * @param name Setting name.
 * @return Value.
 */
int M_GetIntVariable(const char *name);

/**
 * @brief Value of a string setting.
 *
 * @param name Setting name.
 * @return Value.
 */
const char *M_GetStringVariable(const char *name);

/**
 * @brief Value of a floating point setting.
 *
 * @param name Setting name.
 * @return Value.
 */
float M_GetFloatVariable(const char *name);

/**
 * @brief Set the names of the configuration files.
 *
 * @param main_config Main file.
 * @param extra_config Extra file.
 */
void M_SetConfigFilenames(const char *main_config, const char *extra_config);

/**
 * @brief Set the directory of the configuration files.
 *
 * @param dir Directory, or NULL for the default.
 */
void M_SetConfigDir(const char *dir);
#else
#define M_BindIntVariable(n, v)       ((void)0)
#define M_BindIntISB8Variable(n, v)   ((void)0)
#define M_BindKeyVariable(n, v)       ((void)0)
#define M_BindMouseBVariable(n, v)    ((void)0)
#define M_BindFloatVariable(n, v)     ((void)0)
#define M_BindStringVariable(n, v)    ((void)0)
#define M_GetIntVariable              failure_xxx
#define M_GetFloatVariable            failure_xxx
#define M_GetStringVariable           failure_xxx
#define M_LoadDefaults()              ((void)0)
#define M_SaveDefaults()              ((void)0)
#define M_SaveDefaultsAlternate(a, b) ((void)0)
#define M_SetConfigFilenames(a, b)    ((void)0)
#define M_SetConfigDir(a)             ((void)0)
#endif

#endif
