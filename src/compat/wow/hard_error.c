#include "compat/include/wow_hard_error.h"
static compat_wow_hard_error_fn *compat_wow_handler;
BOOL compat_wow_hard_error_bind(compat_wow_hard_error_fn *callback)
{
    if(callback){
        PVOID prev=InterlockedCompareExchangePointer((PVOID volatile *)&compat_wow_handler,(PVOID)callback,NULL);
        if(!prev || prev==(PVOID)callback)return TRUE;
    }
    SetLastError(callback?ERROR_ALREADY_EXISTS:ERROR_INVALID_PARAMETER);
    return FALSE;
}
LONG WINAPI wow_raise_hard_error(LONG id,ULONG n,ULONG unicode,PULONG_PTR values,ULONG action,PULONG result)
{
    if(!compat_wow_handler)return (LONG)0xc0000002;
    return compat_wow_handler(id,n,unicode,values,action,result);
}
