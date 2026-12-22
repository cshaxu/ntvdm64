#pragma once
#include <stdlib.h>
static BOOL dos_active;
#include "ntcon-exe/console_frontend.h"

// A private Console stands in for the live session in client/codec fixtures.
static BOOL window_clip_owned,text_required;
static DWORD prepare_error,prepare_calls;
DWORD frontend_channel_enter(frontend_console *c,BOOL screen)
{
    (void)c;(void)screen;
    return 0;
}
DWORD frontend_channel_leave(frontend_console *c,BOOL screen,BOOL write)
{
    (void)c;(void)screen;(void)write;
    return 0;
}
DWORD frontend_channel_input(frontend_console *c,const console_io_request *q,INPUT_RECORD *records,uint64_t *tags,DWORD *n)
{
    (void)tags;
    if(q->operation==CONSOLE_IO_PREPEND_KEYS) {
        typedef BOOL (WINAPI *prepend_fn)(HANDLE,PINPUT_RECORD,DWORD,LPDWORD);
        prepend_fn put=(prepend_fn)GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"WriteConsoleInputVDMW");
        if(!put)return ERROR_CALL_NOT_IMPLEMENTED;
        return put(c->input,records,q->state.count,n) ? 0 : GetLastError();
    }
    BOOL ok=q->operation==CONSOLE_IO_PEEK_INPUT ? PeekConsoleInputW(c->input,records,q->state.count,n) :
        ReadConsoleInputW(c->input,records,q->state.count,n);
    return ok ? 0 : GetLastError();
}
DWORD frontend_channel_control(frontend_console *c,const console_io_request *q,console_io_reply *r)
{
    static SMALL_RECT logical;
    switch(q->operation) {
    case CONSOLE_IO_SET_POINTER_CLIP:return window_clip_owned ? ERROR_BUSY : 0;
    case CONSOLE_IO_WINDOW_QUERY:r->state.left=text_required;return 0;
    case CONSOLE_IO_SET_TITLE_A:return 0;
    case CONSOLE_IO_VIDEO_DATA:return frontend_video_data(&c->video,q->state.mode,q->state.count,q->data,q->bytes);
    case CONSOLE_IO_PREPARE_TEXT_REGION: {
        if(!dos_active)abort();
        ++prepare_calls;
        if(prepare_error)return prepare_error;
        if(!c->logical_window) {
            CONSOLE_SCREEN_BUFFER_INFO info;
            if(!GetConsoleScreenBufferInfo(c->output,&info))return GetLastError();
            logical=info.srWindow;
            c->logical_window=&logical;
        }
        return frontend_console_prepare_text(c->output,c->logical_window,(COORD){(SHORT)q->state.width,(SHORT)q->state.height});
    }
    default:return ERROR_INVALID_FUNCTION;
    }
}
