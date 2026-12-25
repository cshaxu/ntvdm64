#pragma once
#include "compat/console/console_video_buffer_interface.h"

/* Test sinks without a dependent grid can commit the last chunk immediately. */
static inline DWORD compat_console_test_video_data(compat_console_frontend_video *v,uint32_t id,uint32_t at,const void *src,uint32_t n){
    DWORD rc=compat_console_frontend_video_stage_data(v,id,at,src,n);
    return !rc && v->pending_validated?compat_console_frontend_video_commit_pending(v):rc;
}
