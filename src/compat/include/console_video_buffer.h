#pragma once
#include <windows.h>
#include "console_io.h"
typedef struct {
    console_video_description pending_description, description;
    BYTE *pending, *pixels;
    uint32_t serial, pending_serial, received, published_serial;
    BOOL pending_validated;
    console_text_configuration configuration;
    uint32_t configuration_serial;
} frontend_video;
DWORD frontend_video_begin(frontend_video *,uint32_t,const console_video_description *);
DWORD frontend_video_stage_data(frontend_video *,uint32_t,uint32_t,const void *,uint32_t);
DWORD frontend_video_commit_pending(frontend_video *);
void frontend_video_abort_pending(frontend_video *);
DWORD frontend_video_text(frontend_video *,uint32_t);
void frontend_video_reset(frontend_video *);
DWORD frontend_video_read_config(const frontend_video *,const console_io_state *,console_io_reply *);
void frontend_video_dispose(frontend_video *);
