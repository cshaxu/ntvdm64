#include "compat/include/wow_hard_error.h"
static wow_hard_error_fn *handler;
BOOL wow_hard_error_bind(wow_hard_error_fn *callback)
{
    if(callback){
        PVOID prev=InterlockedCompareExchangePointer((PVOID volatile *)&handler,(PVOID)callback,NULL);
        if(!prev || prev==(PVOID)callback)return TRUE;
    }
    SetLastError(callback?ERROR_ALREADY_EXISTS:ERROR_INVALID_PARAMETER);
    return FALSE;
}
LONG WINAPI wow_raise_hard_error(LONG id,ULONG n,ULONG unicode,PULONG_PTR values,ULONG action,PULONG result)
{
    if(!handler)return (LONG)0xc0000002;
    return handler(id,n,unicode,values,action,result);
}
