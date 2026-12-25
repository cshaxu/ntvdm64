#include "observation_interface.h"
#include <winternl.h>
DWORD lib_win32_process_observation_parent(HANDLE process,ULONG_PTR *out_parent)
{
    typedef NTSTATUS (NTAPI *lib_win32_process_observation_query_fn)(HANDLE,PROCESSINFOCLASS,PVOID,ULONG,PULONG);
    PROCESS_BASIC_INFORMATION info;
    ULONG length=0;
    lib_win32_process_observation_query_fn query;
    if(!out_parent)return ERROR_INVALID_PARAMETER;
    *out_parent=0;
    query=(lib_win32_process_observation_query_fn)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtQueryInformationProcess");
    if(!query)return ERROR_CALL_NOT_IMPLEMENTED;
    if(query(process,ProcessBasicInformation,&info,sizeof(info),&length)<0 || length!=sizeof(info))
        return ERROR_NOT_SUPPORTED;
    *out_parent=(ULONG_PTR)info.Reserved3; /* InheritedFromUniqueProcessId */
    return ERROR_SUCCESS;
}
BOOL lib_win32_process_observation_retain(HANDLE source,HANDLE *out_retained)
{
    HANDLE self=GetCurrentProcess();
    return DuplicateHandle(self,source,self,out_retained,PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,0);
}
ULONGLONG lib_win32_process_observation_created(HANDLE process)
{
    FILETIME start,end,kernel,user;
    if(!GetProcessTimes(process,&start,&end,&kernel,&user))return 0;
    return ((ULONGLONG)start.dwHighDateTime<<32)|start.dwLowDateTime;
}
static void CALLBACK lib_win32_process_observation_signal_exit(void *event,BOOLEAN timed)
{
    (void)timed;
    SetEvent(event);
}
BOOL lib_win32_process_observation_watch(HANDLE process,HANDLE event,HANDLE *out_wait)
{
    return RegisterWaitForSingleObject(out_wait,process,lib_win32_process_observation_signal_exit,event,INFINITE,WT_EXECUTEONLYONCE);
}
void lib_win32_process_observation_unwatch(HANDLE wait)
{
    if(wait)UnregisterWaitEx(wait,INVALID_HANDLE_VALUE);
}
