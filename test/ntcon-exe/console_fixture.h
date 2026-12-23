#pragma once
#include <stdlib.h>
#include "../integration/ntcon/session_test.h"

/* Client/codec fixture. One private active buffer lets the native API
 * independently verify grid operations. Host input is the test oracle. */
typedef struct {
    HANDLE input,output;
    frontend_video video;
    frontend_session session;
} frontend_console;
static BOOL dos_active,text_required;
static DWORD prepare_error,prepare_calls;

static DWORD client_input(frontend_console *c,const console_io_request *q,console_io_reply *r)
{
    INPUT_RECORD records[CONSOLE_IO_INPUT_CAPACITY]={0};
    DWORD n=0;
    if(q->operation==CONSOLE_IO_PREPEND_KEYS) {
        typedef BOOL (WINAPI *prepend_fn)(HANDLE,PINPUT_RECORD,DWORD,LPDWORD);
        prepend_fn put=(prepend_fn)GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"WriteConsoleInputVDMW");
        if(!put)return ERROR_CALL_NOT_IMPLEMENTED;
        const console_io_input *wire=(const void *)q->data;
        for(DWORD i=0;i<q->state.count;i++){
            records[i].EventType=KEY_EVENT;
            if(wire[i].type!=KEY_EVENT || !console_decode_key(wire+i,&records[i].Event.KeyEvent))return ERROR_INVALID_DATA;
        }
        if(!put(c->input,records,q->state.count,&n))return GetLastError();
    }else{
        if(!(q->operation==CONSOLE_IO_PEEK_INPUT?PeekConsoleInputW:ReadConsoleInputW)(c->input,records,q->state.count,&n))return GetLastError();
        console_io_input *wire=(void *)r->data;
        r->bytes=n*sizeof(*wire);
        memset(wire,0,r->bytes);
        for(DWORD i=0;i<n;i++)memcpy(wire+i,records+i,sizeof(*records));
    }
    r->state.count=n;
    return 0;
}
static DWORD client_apply(frontend_console *c,const console_io_request *q,console_io_reply *r)
{
    frontend_session *s=&c->session;
    if(!s->batch){
        CONSOLE_SCREEN_BUFFER_INFO info;
        if(!GetConsoleScreenBufferInfo(c->output,&info) || !GetConsoleMode(c->input,&s->grid.input_mode))return GetLastError();
        s->grid.pending=info.srWindow;
        s->grid.candidate=c->output;
        s->batch=TRUE;
    }
    switch(q->operation) {
    case CONSOLE_IO_READ_INPUT:case CONSOLE_IO_PEEK_INPUT:case CONSOLE_IO_PREPEND_KEYS:return client_input(c,q,r);
    case CONSOLE_IO_WINDOW_QUERY:s->window=text_required;return metadata_op(s,q,r);
    case CONSOLE_IO_BARRIER:case CONSOLE_IO_PRESENT_BARRIER:return 0;
    case CONSOLE_IO_SET_TITLE_A:case CONSOLE_IO_GET_TITLE_A:case CONSOLE_IO_KEYBOARD_LAYOUT:
        return metadata_op(s,q,r);
    case CONSOLE_IO_VIDEO_BEGIN:return frontend_video_begin(&c->video,q->state.mode,(const void *)q->data);
    case CONSOLE_IO_VIDEO_TEXT:return frontend_video_text(&c->video,q->state.mode);
    case CONSOLE_IO_VIDEO_DATA:return frontend_video_data(&c->video,q->state.mode,q->state.count,q->data,q->bytes);
    case CONSOLE_IO_PREPARE_TEXT_REGION: {
        if(!dos_active)abort();
        ++prepare_calls;
        if(prepare_error)return prepare_error;
        COORD n={(SHORT)q->state.width,(SHORT)q->state.height};
        if(!opennt_console_resize_grid(c->output,&n,GRID_FIT,NULL))return GetLastError();
        s->grid.pending=grid_rect(n);
        return 0;
    }
    default:return grid_op(s,q,r);
    }
}
static DWORD frontend_console_dispatch(frontend_console *c,const console_io_request *q,console_io_reply *r)
{
    if(!wire_shape(q))return ERROR_INVALID_DATA;
    *r=(console_io_reply){.data=r->data};
    r->error=client_apply(c,q,r);
    r->result=!r->error;
    return 0;
}