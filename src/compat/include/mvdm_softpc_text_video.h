#ifndef MVDM_SOFTPC_TEXT_VIDEO_H
#define MVDM_SOFTPC_TEXT_VIDEO_H

#include <stdint.h>

/* Copy on the original video-update owner under its existing synchronization.
 * No EGA-plane or PCDisplay pointer crosses to the presentation thread. */
typedef struct mvdm_softpc_text_video {
    uint8_t fonts[2][256][32];
    unsigned font_height;
    unsigned columns, rows;
    int attribute_font_select;
    int cursor_column, cursor_row;
    int cursor_start, cursor_height, cursor_start1, cursor_height1;
    int cursor_visible;
} mvdm_softpc_text_video;

typedef struct mvdm_text_video_provider {
    int (*copy)(mvdm_softpc_text_video *);
    void (*refresh_palette)(void);
    int (*local)(void);
} mvdm_text_video_provider;
int mvdm_softpc_text_video_bind(const mvdm_text_video_provider *provider);

int mvdm_softpc_text_video_copy(mvdm_softpc_text_video *copy);
/* Original video owner; use the original VGA resolver after graphics
 * retirement instead of depending on the retired GDI palette handle. */
void mvdm_softpc_text_video_refresh_palette(void);
/* DIV-326: original-owner extraction; dedicated copied-state publisher. */
int mvdm_softpc_text_video_local(void);

#endif
