#include "thread_interface.h"
static DWORD WINAPI lib_win32_thread_run(void *storage)
{
    lib_win32_thread_start start=*(lib_win32_thread_start *)storage;
    HeapFree(GetProcessHeap(),0,storage);
    if(start.owner && !start.enter(start.owner,start.name))return ERROR_INVALID_STATE;
    __try {
        if(start.entry.winapi_entry)return start.entry.winapi_entry(start.argument);
        if(start.entry.cdecl_entry)return start.entry.cdecl_entry(start.argument);
        start.entry.void_parameter_entry(start.argument);
        return 0;
    } __finally {
        if(start.owner)start.finish();
    }
}
HANDLE lib_win32_thread_create(LPSECURITY_ATTRIBUTES sa,SIZE_T stack,const lib_win32_thread_start *start,DWORD flags,PDWORD out_id)
{
    lib_win32_thread_start *copy;
    HANDLE thread;
    if(!start || (!!start->entry.cdecl_entry + !!start->entry.winapi_entry + !!start->entry.void_parameter_entry)!=1 ||
        (start->owner && (!start->enter || !start->finish))) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return NULL;
    }
    copy=HeapAlloc(GetProcessHeap(),0,sizeof(*copy));
    if(!copy){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return NULL;}
    *copy=*start;
    thread=CreateThread(sa,stack,lib_win32_thread_run,copy,flags,out_id);
    if(!thread){
        DWORD error=GetLastError();
        HeapFree(GetProcessHeap(),0,copy);
        SetLastError(error);
    }
    return thread;
}
