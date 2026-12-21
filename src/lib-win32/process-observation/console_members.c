#include "console_members.h"
void common_console_members_release(DWORD *members)
{
    if(members)HeapFree(GetProcessHeap(),0,members);
}
DWORD common_console_members_read(DWORD capacity,DWORD limit,DWORD attempts,DWORD **members,DWORD *count)
{
    if(!members || !count)return ERROR_INVALID_PARAMETER;
    *members=NULL;
    *count=0;
    if(!capacity || capacity>limit || limit>MAXDWORD/sizeof(DWORD))return ERROR_INVALID_PARAMETER;
    for(;;){
        DWORD n,error;
        DWORD *snapshot=HeapAlloc(GetProcessHeap(),0,capacity*sizeof(DWORD));
        if(!snapshot)return ERROR_NOT_ENOUGH_MEMORY;
        SetLastError(ERROR_SUCCESS);
        n=GetConsoleProcessList(snapshot,capacity);
        if(n && n<=capacity){
            *members=snapshot;
            *count=n;
            return ERROR_SUCCESS;
        }
        error=GetLastError();
        common_console_members_release(snapshot);
        if(!n)return error ? error : ERROR_GEN_FAILURE;
        if(attempts && !--attempts)return ERROR_RETRY;
        if(n>limit)return ERROR_BUFFER_OVERFLOW;
        capacity=n;
    }
}
