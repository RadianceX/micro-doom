// Modified for micro-doom (2026, RadianceX): added the <stdint.h> include and
// pd_compose_status_bar(). Upstream copyright and license: see ../COPYING.md. Copyright(C) 2026
// RadianceX (modified for micro-doom)

/**
 * @file
 * @brief Interface of the PicoDoom renderer.
 */

#ifndef _PICODOOM_H
#define _PICODOOM_H

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>

#include "m_fixed.h"

    typedef enum
    {
        PDCOL_NONE = 0,
        PDCOL_TOP,
        PDCOL_MID,
        PDCOL_BOTTOM,
        PDCOL_SKY,
        PDCOL_MASKED,
        PDCOL_FLOOR,
        PDCOL_CEILING,
    } pd_column_type;

    extern volatile uint8_t interp_in_use;
    extern uint8_t restart_song_state;
    void pd_init();
    void pd_core1_loop();
    void pd_begin_frame();
    void pd_add_column(pd_column_type type);
    void pd_add_masked_columns(uint8_t *ys, int seg_count);
    void pd_add_plane_column(int x, int yl, int yh, fixed_t scale, int floor, int fd_num);
    void pd_end_frame(int wipe_start);
    /** @brief Compose the status bar for the frame just ended; returns its 32 rows (320 pixels
     * each). */
    const uint8_t *pd_compose_status_bar(void);
    uint8_t *pd_get_work_area(uint32_t *size);
    extern int pd_flag;
    extern fixed_t pd_scale;
#ifdef __cplusplus
}
#endif

#endif