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
//	System specific interface stuff.
//

/**
 * @file
 * @brief Column and span drawing.
 */

#ifndef __R_DRAW__
#define __R_DRAW__

#if !NO_USE_DC_COLORMAP
extern const lighttable_t *dc_colormap;
#else
extern int8_t dc_colormap_index;
#endif
extern int dc_x;
extern int dc_yl;
extern int dc_yh;
extern fixed_t dc_iscale;
extern fixed_t dc_texturemid;

// first pixel in a column (possibly virtual) - (graham: now refers to a whole column)
extern texturecolumn_t dc_source;

#if !NO_RDRAW
/**
 * @brief Draw a wall or sprite column in full detail.
 *
 * The span blitting interface.
 * Hook in assembler or system specific BLT
 *  here.
 */
void R_DrawColumn(void);

/**
 * @brief Draw a wall or sprite column in low detail.
 */
void R_DrawColumnLow(void);

/**
 * @brief Draw a column with the partial invisibility effect.
 *
 * The Spectre/Invisibility effect.
 */
void R_DrawFuzzColumn(void);

/**
 * @brief Draw a low detail column with the partial invisibility effect.
 */
void R_DrawFuzzColumnLow(void);

/**
 * @brief Draw a column with translated colours.
 *
 * Draw with color translation tables,
 *  for player sprite rendering,
 *  Green/Red/Blue/Indigo shirts.
 */
void R_DrawTranslatedColumn(void);

/**
 * @brief Draw a low detail column with translated colours.
 */
void R_DrawTranslatedColumnLow(void);

/**
 * @brief Copy the background to the screen.
 *
 * @param ofs Offset in the screen buffer.
 * @param count Number of bytes.
 */
void R_VideoErase(unsigned ofs, int count);

/**
 * @brief Clear the view.
 */
void R_VideoClear();
#endif
extern int ds_y;
extern int ds_x1;
extern int ds_x2;

#if !NO_USE_DS_COLORMAP
extern const lighttable_t *ds_colormap;
#else
extern int8_t ds_colormap_index;
#endif

extern fixed_t ds_xfrac;
extern fixed_t ds_yfrac;
extern fixed_t ds_xstep;
extern fixed_t ds_ystep;

// start of a 64*64 tile image
extern byte *ds_source;

extern byte dc_translation_index;

#if !NO_RDRAW
/**
 * @brief Draw a floor or ceiling span in full detail.
 *
 * Span blitting for rows, floor/ceiling.
 * No Sepctre effect needed.
 */
void R_DrawSpan(void);

/**
 * @brief Draw a floor or ceiling span in low detail.
 *
 * Low resolution mode, 160x200?
 */
void R_DrawSpanLow(void);

/**
 * @brief Set up the view window buffers.
 *
 * @param width View width.
 * @param height View height.
 */
void R_InitBuffer(int width, int height);

/**
 * @brief Fill the border background.
 *
 * Rendering function.
 */
void R_FillBackScreen(void);

/**
 * @brief Draw the border around the view.
 *
 * If the view size is not full screen, draws a border around it.
 */
void R_DrawViewBorder(void);

/**
 * @brief Draw one pixel.
 *
 * @param x Column.
 * @param y Row.
 * @param color Palette index.
 */
void R_DrawPixel(int x, int y, int color);
#endif

/**
 * @brief Build the colour translation tables.
 *
 * todo graham this should go
 * Initialize color translation tables,
 *  for player rendering etc.
 */
void R_InitTranslationTables(void);

/**
 * @brief Restart the fuzz pattern.
 *
 * Restart the fuzz (partial invisibility) pattern.
 */
void R_ResetFuzz(void);

#endif
