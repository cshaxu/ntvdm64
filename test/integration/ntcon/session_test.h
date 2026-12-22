#pragma once
#include "ntcon-exe/frontend_session.h"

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
    HANDLE input,page,process=GetCurrentProcess();
    *output=NULL;
    frontend_session_snapshot_begin(session);
    DWORD error=frontend_session_borrow(session,&input,&page);
    if(!error && !DuplicateHandle(process,page,process,output,0,FALSE,DUPLICATE_SAME_ACCESS))
        error=GetLastError();
    frontend_session_snapshot_end(session);
    return error;
}
