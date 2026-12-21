#include "compat/include/wow_hard_error.h"
static wow_hard_error_fn *present;
BOOL wow_hard_error_bind(wow_hard_error_fn *fn)
{
    if(!fn){ SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    wow_hard_error_fn *prior=InterlockedCompareExchangePointer((void *volatile *)&present,fn,NULL);
    if(prior && prior!=fn){ SetLastError(ERROR_ALREADY_EXISTS); return FALSE; }
    return TRUE;
}
LONG WINAPI wow_raise_hard_error(LONG code,ULONG count,ULONG mask,PULONG_PTR args,ULONG options,PULONG response)
{
    return present ? present(code,count,mask,args,options,response) : (LONG)0xc0000002;
}
