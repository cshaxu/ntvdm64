#include "wow_user_thunk_scope.h"
#include <stdio.h>
#include "wow_user_borrow_scope.h"
static const wow_thunk_provider *owner;
static __declspec(thread) DWORD depth;
static volatile LONG events;
BOOL WINAPI wow_thunk_bind(const wow_thunk_provider *p)
{
    if(!p||!p->capture||!p->restore||!p->frame){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    const wow_thunk_provider *prev=InterlockedCompareExchangePointer((PVOID volatile *)&owner,(PVOID)p,NULL);
    if(prev&&prev!=p){SetLastError(ERROR_ALREADY_INITIALIZED);return FALSE;}
    return TRUE;
}

static void trace(HANDLE file,const char *event,const wow_thunk_frame *v)
{
    char line[160];
    int n=sprintf_s(line,sizeof(line),"%s call=%lx depth=%lu task=%lx ax=%lx args=%lx ip=%lx\r\n",
        event,v->call,depth,v->task,v->ax,v->args,v->return_ip);
    DWORD written;
    if(n>0)WriteFile(file,line,n,&written,NULL);
}
ULONG WINAPI wow_user_invoke_thunk(wow_thunk_procedure thunk,struct _VDMFRAME *frame)
{
    if(!owner||!thunk||!frame){SetLastError(ERROR_INVALID_PARAMETER);return 0;}
    DWORD saved=GetLastError();
    wow_thunk_mode mode;
    wow_thunk_frame v;
    owner->capture(&mode);
    char path[MAX_PATH];
    HANDLE file=INVALID_HANDLE_VALUE;
    DWORD n=GetEnvironmentVariableA("MVDM_WOW_DISPATCH_TRACE_PATH",path,sizeof(path));
    if(n&&n<sizeof(path)&&events<2048){
        file=CreateFileA(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_ALWAYS,0,NULL);
        if(file!=INVALID_HANDLE_VALUE&&InterlockedIncrement(&events)>2048){
            CloseHandle(file);file=INVALID_HANDLE_VALUE;
        }
    }
    PVOID mark=wow_borrow_mark();
    ++depth;
    __try{
        if(file!=INVALID_HANDLE_VALUE){
            owner->frame(frame,&v);
            trace(file,"W32Dispatch",&v);
        }
        SetLastError(saved);
        ULONG result=thunk(frame);
        saved=GetLastError();
        if(file!=INVALID_HANDLE_VALUE)trace(file,"W32Return",&v);
        return result;
    } __finally {
        wow_borrow_pop(mark);
        --depth;
        if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
        owner->restore(&mode);
        SetLastError(saved);
    }
}
