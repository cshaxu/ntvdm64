#pragma once
#include "console_video.h"
typedef struct {
    unsigned columns,rows,font_height,attribute_font_select;
    int cursor_column,cursor_row,cursor_start,cursor_height,cursor_start1,cursor_height1,cursor_visible;
    unsigned char fonts[2][256][32];
} mvdm_softpc_text_video;
typedef struct {int (*copy)(mvdm_softpc_text_video *);void (*palette)(void);int (*local)(void);} mvdm_text_video_provider;
extern const mvdm_text_video_provider mvdm_original_text_video_provider;

int mvdm_softpc_text_video_bind(const mvdm_text_video_provider *);
int mvdm_softpc_text_video_copy(mvdm_softpc_text_video *);
void mvdm_softpc_text_video_refresh_palette(void);
int mvdm_softpc_text_video_local(void);
