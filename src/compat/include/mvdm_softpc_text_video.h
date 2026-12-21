#pragma once
#include "console_video.h"
typedef struct {
    unsigned columns,rows;
    console_text_style style;
} mvdm_softpc_text_video;
typedef struct {int (*copy)(mvdm_softpc_text_video *);void (*palette)(void);int (*local)(void);} mvdm_text_video_provider;
extern const mvdm_text_video_provider mvdm_original_text_video_provider;

int mvdm_softpc_text_video_bind(const mvdm_text_video_provider *);
int mvdm_softpc_text_video_copy(mvdm_softpc_text_video *);
void mvdm_softpc_text_video_refresh_palette(void);
int mvdm_softpc_text_video_local(void);
