#pragma once
#include <stdlib.h>
#include "../../ntcon-exe/session_fixture.h"

/* Client/codec fixture. One private active buffer lets the native API
 * independently verify grid operations. Host input is the test oracle. */
typedef struct {
    HANDLE input,output;
    compat_console_frontend_video video;
    ntcon_exe_frontend_session ntvdm_exe_session;
} frontend_console;
static BOOL dos_active,text_required;
static DWORD prepare_error,prepare_calls;

static DWORD client_input(frontend_console *c,const compat_console_io_request *q,compat_console_io_reply *r)
{
    INPUT_RECORD records[COMPAT_CONSOLE_IO_INPUT_CAPACITY]={0};
    DWORD n=0;
    if(q->operation==COMPAT_CONSOLE_IO_PREPEND_KEYS) {
        typedef BOOL (WINAPI *prepend_fn)(HANDLE,PINPUT_RECORD,DWORD,LPDWORD);
        prepend_fn put=(prepend_fn)GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"WriteConsoleInputVDMW");
        if(!put)return ERROR_CALL_NOT_IMPLEMENTED;
        const compat_console_io_input *wire=(const void *)q->data;
        for(DWORD i=0;i<q->state.count;i++)
            if(wire[i].type!=KEY_EVENT || !compat_console_ntcon_worker_decode_input(wire+i,records+i))return ERROR_INVALID_DATA;
        if(!put(c->input,records,q->state.count,&n))return GetLastError();
    }else{
        if(!GetNumberOfConsoleInputEvents(c->input,&n))return GetLastError();
        if(n && !ReadConsoleInputW(c->input,records,min(n,q->state.count),&n))return GetLastError();
        compat_console_io_input *wire=(void *)r->data;
        r->bytes=n*sizeof(*wire);
        memset(wire,0,r->bytes);
        for(DWORD i=0;i<n;i++)memcpy(wire+i,records+i,sizeof(*records));
    }
    r->state.input=text_required;
    r->state.count=n;
    return 0;
}
static DWORD client_apply(frontend_console *c,const compat_console_io_request *q,compat_console_io_reply *r)
{
    ntcon_exe_frontend_session *s=&c->session;
    if(!s->original){
        s->original=c->output;s->input_handle=c->input;
        DWORD init=ntcon_exe_grid_init(s,c->output);
        if(init)return init;
    }
    s->window=text_required;
    switch(q->operation) {
    case COMPAT_CONSOLE_IO_READ_INPUT:case COMPAT_CONSOLE_IO_PREPEND_KEYS:return client_input(c,q,r);
    case COMPAT_CONSOLE_IO_PRESENT_BARRIER:return 0;
    case COMPAT_CONSOLE_IO_SET_TITLE_A:case COMPAT_CONSOLE_IO_GET_TITLE_A:
        return ntcon_exe_metadata_op(s,q,r);
    case COMPAT_CONSOLE_IO_VIDEO_BEGIN:return compat_console_frontend_video_begin(&c->video,q->state.mode,(const void *)q->data);
    case COMPAT_CONSOLE_IO_VIDEO_TEXT:return compat_console_frontend_video_text(&c->video,q->state.mode);
    case COMPAT_CONSOLE_IO_VIDEO_DATA:return compat_console_test_video_data(&c->video,q->state.mode,q->state.count,q->data,q->bytes);
    case COMPAT_CONSOLE_IO_DOS_SNAPSHOT: {
        if(!dos_active)abort();
        ++prepare_calls;
        if(prepare_error)return prepare_error;
        break;
    }
    }
    return apply(s,q,r,&(frontend_base_result){TRUE});
}
static DWORD frontend_console_dispatch(frontend_console *c,const compat_console_io_request *q,compat_console_io_reply *r)
{
    if(!ntcon_exe_wire_shape(q))return ERROR_INVALID_DATA;
    *r=(compat_console_io_reply){.data=r->data};
    r->error=client_apply(c,q,r);
    r->result=!r->error;
    return 0;
}
