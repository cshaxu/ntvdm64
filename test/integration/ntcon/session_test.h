#pragma once
#include "../../compat/video_fixture.h"
#ifndef NTCON_TEST_INCLUDED_SESSION
#include "ntcon-exe/frontend_session.c"
#endif
DWORD frontend_retire_console(void *context,DWORD action)
{ (void)context;(void)action;return ERROR_INVALID_FUNCTION; }
DWORD frontend_prepare_requests(void *context)
{ (void)context;return ERROR_INVALID_FUNCTION; }

/* Drive the same request boundary as the real frontend reader. */
static inline DWORD fixture_send(frontend_session *s,const console_io_request *q,console_io_reply *r)
{
    frontend_base_result result={TRUE};
    *r=(console_io_reply){.data=r->data};
    DWORD error=ntcon_dispatch(s,NULL,q,r,&result);
    return error?error:r->error;
}
static inline DWORD fixture_attach(frontend_session *s)
{
    frontend_session_service scope={.presentation=s};
    void *io=NULL;
    return ntcon_open(&scope,&io);
}
static inline DWORD fixture_drain(frontend_session *s)
{
    return fixture_send(s,&(console_io_request){.operation=CONSOLE_IO_BARRIER},&(console_io_reply){0});
}
static inline DWORD fixture_publish(frontend_session *s,DWORD id,const console_video_description *d,const void *pixels)
{
    console_io_reply r={0};
    console_io_request q={.operation=CONSOLE_IO_VIDEO_BEGIN,.state.mode=id,.bytes=sizeof(*d),.data=(BYTE *)d};
    DWORD error=fixture_send(s,&q,&r);
    q.operation=CONSOLE_IO_VIDEO_DATA;
    for(DWORD offset=0;!error && offset<d->bytes;offset+=q.bytes){
        q.bytes=min(d->bytes-offset,CONSOLE_IO_TILE_BYTES);
        q.data=(BYTE *)pixels+offset;
        q.state.count=offset;
        error=fixture_send(s,&q,&r);
    }
    return error;
}
static inline DWORD fixture_prepare(frontend_session *s,COORD n)
{
    console_io_request q={.operation=CONSOLE_IO_PREPARE_TEXT_REGION,.state={.width=n.X,.height=n.Y}};
    return fixture_send(s,&q,&(console_io_reply){0});
}
static inline DWORD fixture_config(frontend_session *s,DWORD offset,DWORD id,console_io_reply *r)
{
    console_io_request q={.operation=CONSOLE_IO_READ_TEXT_CONFIGURATION,.state={.mode=id,.count=offset}};
    return fixture_send(s,&q,r);
}

/* Observe the real console independently of the session's borrowed page.
 * Tests retain these handles across handoff and even session destruction. */
static inline DWORD frontend_session_console(frontend_session *session,HANDLE *input,HANDLE *output)
{
    if(!session || !input || !output || input==output)return ERROR_INVALID_PARAMETER;
    DWORD access=GENERIC_READ|GENERIC_WRITE,share=FILE_SHARE_READ|FILE_SHARE_WRITE;
    *input=*output=NULL;
    HANDLE in=CreateFileW(L"CONIN$",access,share,NULL,OPEN_EXISTING,0,NULL);
    if(in==INVALID_HANDLE_VALUE)return GetLastError();
    HANDLE out=CreateFileW(L"CONOUT$",access,share,NULL,OPEN_EXISTING,0,NULL);
    if(out==INVALID_HANDLE_VALUE) {
        DWORD error=GetLastError();
        CloseHandle(in);
        return error;
    }
    *input=in;
    *output=out;
    return 0;
}

static inline DWORD frontend_session_logical_console(frontend_session *session,HANDLE *output)
{
    HANDLE process=GetCurrentProcess();
    *output=NULL;
    EnterCriticalSection(&session->lock);
    DWORD error=0;
    if(!DuplicateHandle(process,session->grid.page,process,output,0,FALSE,DUPLICATE_SAME_ACCESS))
        error=GetLastError();
    LeaveCriticalSection(&session->lock);
    return error;
}
