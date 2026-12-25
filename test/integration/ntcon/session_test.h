#pragma once
#include "../../compat/console/video_fixture_interface.h"
#ifndef NTCON_TEST_INCLUDED_SESSION
#include "ntcon-exe/frontend_session.c"
#endif
DWORD frontend_retire_console(void *context,const common_frontend_key *key,DWORD action)
{ (void)context;(void)key;(void)action;return ERROR_INVALID_FUNCTION; }
DWORD frontend_prepare_requests(const common_frontend_key *context)
{ (void)context;return ERROR_INVALID_FUNCTION; }

/* Drive the same request boundary as the real frontend reader. */
static inline DWORD fixture_send(frontend_session *s,const compat_console_io_request *q,compat_console_io_reply *r)
{
    frontend_base_result result={TRUE};
    *r=(compat_console_io_reply){.data=r->data};
    DWORD error=ntcon_dispatch(s,NULL,q,r,&result);
    return error?error:r->error;
}
static inline DWORD fixture_attach(frontend_session *s)
{
    return ntcon_open(s);
}
static inline DWORD fixture_drain(frontend_session *s)
{
    return fixture_send(s,&(compat_console_io_request){.operation=COMPAT_CONSOLE_IO_BARRIER},&(compat_console_io_reply){0});
}
static inline DWORD fixture_publish(frontend_session *s,DWORD id,const compat_console_video_description *d,const void *pixels)
{
    compat_console_io_reply r={0};
    compat_console_io_request q={.operation=COMPAT_CONSOLE_IO_VIDEO_BEGIN,.state.mode=id,.bytes=sizeof(*d),.data=(BYTE *)d};
    DWORD error=fixture_send(s,&q,&r);
    q.operation=COMPAT_CONSOLE_IO_VIDEO_DATA;
    for(DWORD offset=0;!error && offset<d->bytes;offset+=q.bytes){
        q.bytes=min(d->bytes-offset,COMPAT_CONSOLE_IO_TILE_BYTES);
        q.data=(BYTE *)pixels+offset;
        q.state.count=offset;
        error=fixture_send(s,&q,&r);
    }
    return error;
}
static inline DWORD fixture_prepare(frontend_session *s,COORD n)
{
    if(n.X<=0 || n.Y<=0)return ERROR_INVALID_DATA;
    DWORD e=grid_materialize(s);
    if(e)return e;
    CHAR_INFO *cells=malloc((size_t)n.X*n.Y*sizeof *cells);
    if(!cells)return ERROR_OUTOFMEMORY;
    e=snapshot_fit(s->original,s->grid.cells,&s->grid.state,s->grid.view,n,cells);
    if(e){free(cells);return e;}
    free(s->grid.cells);s->grid.cells=cells;s->grid.view=grid_rect(n);
    return 0;
}
static inline DWORD fixture_config(frontend_session *s,DWORD offset,DWORD id,compat_console_io_reply *r)
{
    compat_console_io_request q={.operation=COMPAT_CONSOLE_IO_READ_TEXT_CONFIGURATION,.state={.mode=id,.count=offset}};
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
