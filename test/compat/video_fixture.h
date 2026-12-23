#pragma once
#include "compat/include/console_video_buffer.h"

/* Test sinks without a dependent grid can commit the last chunk immediately. */
static inline DWORD frontend_video_data(frontend_video *v,uint32_t id,uint32_t at,const void *src,uint32_t n){
    DWORD rc=frontend_video_stage_data(v,id,at,src,n);
    return !rc && v->pending_validated?frontend_video_commit_pending(v):rc;
}
