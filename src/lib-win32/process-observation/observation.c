#include "observation.h"
#include <winternl.h>
DWORD win32_process_observation_parent(HANDLE process,ULONG_PTR *parent)
{
    typedef NTSTATUS (NTAPI *query_fn)(HANDLE,PROCESSINFOCLASS,PVOID,ULONG,PULONG);
    PROCESS_BASIC_INFORMATION info;
    ULONG length=0;
    query_fn query;
    if(!parent)return ERROR_INVALID_PARAMETER;
    *parent=0;
    query=(query_fn)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtQueryInformationProcess");
    if(!query)return ERROR_CALL_NOT_IMPLEMENTED;
    if(query(process,ProcessBasicInformation,&info,sizeof(info),&length)<0 || length!=sizeof(info))
        return ERROR_NOT_SUPPORTED;
    *parent=(ULONG_PTR)info.Reserved3; /* InheritedFromUniqueProcessId */
    return ERROR_SUCCESS;
}
BOOL win32_process_observation_retain(HANDLE source,HANDLE *retained)
{
    HANDLE self=GetCurrentProcess();
    return DuplicateHandle(self,source,self,retained,PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,0);
}
ULONGLONG win32_process_observation_created(HANDLE process)
{
    FILETIME start,end,kernel,user;
    if(!GetProcessTimes(process,&start,&end,&kernel,&user))return 0;
    return ((ULONGLONG)start.dwHighDateTime<<32)|start.dwLowDateTime;
}
static void CALLBACK signal_exit(void *event,BOOLEAN timed)
{
    (void)timed;
    SetEvent(event);
}
BOOL win32_process_watch(HANDLE process,HANDLE event,HANDLE *wait)
{
    return RegisterWaitForSingleObject(wait,process,signal_exit,event,INFINITE,WT_EXECUTEONLYONCE);
}
void win32_process_unwatch(HANDLE wait)
{
    if(wait)UnregisterWaitEx(wait,INVALID_HANDLE_VALUE);
}
