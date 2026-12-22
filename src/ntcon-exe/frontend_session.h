#pragma once
#include <windows.h>
#include "compat/include/console_video_buffer.h"
#include "compat/include/console_io.h"
#include "frontend-base/channel.h"
typedef struct frontend_session frontend_session;
DWORD frontend_session_create(frontend_session **);
// Borrowed input and logical output, valid only through dispatch leave.
DWORD frontend_session_borrow(frontend_session *,HANDLE *,HANDLE *);
DWORD frontend_session_project_text(frontend_session *);
DWORD frontend_session_clone_text(frontend_session *,HANDLE *,SMALL_RECT *);
DWORD frontend_session_commit_text(frontend_session *,HANDLE,SMALL_RECT);
SMALL_RECT *frontend_session_text_region(frontend_session *);
DWORD frontend_session_display(frontend_session *,BOOL window);
void frontend_session_console_title_changed(frontend_session *);
void frontend_session_worker_title(frontend_session *,const void *,const char *);
DWORD frontend_session_handoff_title(frontend_session *,char *,DWORD);
uint32_t frontend_session_title_epoch(frontend_session *);
DWORD frontend_session_destroy(frontend_session *);
void frontend_session_cancel(frontend_session *);
DWORD frontend_session_park(frontend_session *);
DWORD frontend_session_return_console(frontend_session *);
DWORD frontend_session_bind(frontend_session *,const void *,BOOL);
DWORD frontend_session_prepare_text(frontend_session *,const void *,COORD,BOOL *);
DWORD frontend_session_video(frontend_session *,const void *,frontend_video *,BOOL import_text);
DWORD frontend_session_present_barrier(frontend_session *,const void *,const frontend_video *,uint32_t,const frontend_base_cancel *);
DWORD frontend_session_publish_text(frontend_session *,const void *,
    frontend_video *,HANDLE,SMALL_RECT,BOOL *committed);
DWORD frontend_session_enter(frontend_session *,const void *);
void frontend_session_leave(frontend_session *);
void frontend_session_snapshot_begin(frontend_session *);
void frontend_session_snapshot_end(frontend_session *);
BOOL frontend_session_text_frame_required(frontend_session *);
BOOL frontend_session_window_clip_owned(frontend_session *);
DWORD frontend_session_window_modal(frontend_session *,BOOL acquire,DWORD count);
DWORD frontend_session_read_text_configuration(frontend_session *,DWORD,DWORD,console_io_reply *);
HANDLE frontend_session_ready(frontend_session *);
DWORD frontend_session_read_owned(frontend_session *,BOOL,BOOL,INPUT_RECORD *,uint64_t *,DWORD,DWORD *);
DWORD frontend_session_input_live(frontend_session *,const uint64_t *,DWORD);
DWORD frontend_session_prepend_tagged(frontend_session *,const INPUT_RECORD *,const uint64_t *,DWORD);
void frontend_session_forget(frontend_session *,const void *);
