#pragma once
#include <windows.h>
#include "console_io_interface.h"
typedef struct {
    compat_console_video_description pending_description, description;
    BYTE *pending, *pixels;
    uint32_t serial, pending_serial, received, published_serial;
    BOOL pending_validated;
    compat_console_text_configuration configuration;
    uint32_t configuration_serial;
} compat_console_frontend_video;
DWORD compat_console_frontend_video_begin(compat_console_frontend_video *,uint32_t,const compat_console_video_description *);
DWORD compat_console_frontend_video_stage_data(compat_console_frontend_video *,uint32_t,uint32_t,const void *,uint32_t);
DWORD compat_console_frontend_video_commit_pending(compat_console_frontend_video *);
void compat_console_frontend_video_abort_pending(compat_console_frontend_video *);
DWORD compat_console_frontend_video_text(compat_console_frontend_video *,uint32_t);
void compat_console_frontend_video_reset(compat_console_frontend_video *);
DWORD compat_console_frontend_video_read_config(const compat_console_frontend_video *,const compat_console_io_state *,compat_console_io_reply *);
void compat_console_frontend_video_dispose(compat_console_frontend_video *);
