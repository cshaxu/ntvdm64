#pragma once
#include <windows.h>
#include "console_video.h"
typedef struct {
    console_video_description pending_description, description;
    BYTE *pending, *pixels;
    uint32_t serial, pending_serial, received, published_serial;
    BOOL pending_validated;
    console_text_configuration configuration;
    uint32_t configuration_serial;
} frontend_video;
DWORD frontend_video_begin(frontend_video *,uint32_t,const console_video_description *);
DWORD frontend_video_data(frontend_video *,uint32_t,uint32_t,const void *,uint32_t);
DWORD frontend_video_stage_data(frontend_video *,uint32_t,uint32_t,const void *,uint32_t);
DWORD frontend_video_commit_pending(frontend_video *);
void frontend_video_abort_pending(frontend_video *);
DWORD frontend_video_text(frontend_video *,uint32_t);
void frontend_video_dispose(frontend_video *);
/* Borrowed until the next mutation. Never dispose this view. */
BOOL frontend_video_preview(const frontend_video *,frontend_video *);
