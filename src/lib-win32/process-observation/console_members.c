#include "console_members_interface.h"
void lib_win32_process_observation_console_members_release(DWORD *members)
{
    if(members)HeapFree(GetProcessHeap(),0,members);
}
DWORD lib_win32_process_observation_console_members_read(DWORD capacity,DWORD limit,DWORD attempts,DWORD **out_members,DWORD *out_count)
{
    if(!out_members || !out_count)return ERROR_INVALID_PARAMETER;
    *out_members=NULL;
    *out_count=0;
    if(!capacity || capacity>limit || limit>MAXDWORD/sizeof(DWORD))return ERROR_INVALID_PARAMETER;
    for(;;){
        DWORD n,error;
        DWORD *snapshot=HeapAlloc(GetProcessHeap(),0,capacity*sizeof(DWORD));
        if(!snapshot)return ERROR_NOT_ENOUGH_MEMORY;
        SetLastError(ERROR_SUCCESS);
        n=GetConsoleProcessList(snapshot,capacity);
        if(n && n<=capacity){
            *out_members=snapshot;
            *out_count=n;
            return ERROR_SUCCESS;
        }
        error=GetLastError();
        lib_win32_process_observation_console_members_release(snapshot);
        if(!n)return error ? error : ERROR_GEN_FAILURE;
        if(attempts && !--attempts)return ERROR_RETRY;
        if(n>limit)return ERROR_BUFFER_OVERFLOW;
        capacity=n;
    }
}
