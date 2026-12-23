#include "compat/include/mvdm_cpu_access.h"
#include "compat/include/mvdm_softpc_effective_address.h"

static PVOID volatile binding;
const mvdm_cpu_access *mvdm_cpu_access_current(void){return binding;}
BOOL mvdm_cpu_access_install(const mvdm_cpu_access *api)
{
    if(api){
        void *old=InterlockedCompareExchangePointer(&binding,(void *)api,NULL);
        if(old==api || !old)return TRUE;
    }
    SetLastError(api?ERROR_ALREADY_INITIALIZED:ERROR_INVALID_PARAMETER);
    return FALSE;
}
int mvdm_softpc_protected_segment(USHORT sel,ULONG *start,ULONG *last,ULONG *attr)
{
    const mvdm_cpu_access *api=mvdm_cpu_access_current();
    ULONG record;
    USHORT flags;
    if(!start || !last || !attr || api->selector_outside(sel,&record))return 0;
    api->descriptor_fields(record,start,last,&flags);
    *attr=flags;
    return 1;
}
int mvdm_softpc_protected_address(USHORT sel,ULONG delta,ULONG *addr)
{
    ULONG start,last,flags;
    if(!addr || !mvdm_softpc_protected_segment(sel,&start,&last,&flags))return 0;
    *addr=start+delta;
    return 1;
}
int mvdm_softpc_effective_address(USHORT sel,ULONG delta,ULONG *addr)
{
    const mvdm_cpu_access *api=mvdm_cpu_access_current();
    if(!addr)return 0;
    if(!(api->machine_status()&1) || (api->flags()&0x20000)){
        *addr=delta+((ULONG)sel<<4);
        return 1;
    }
    return mvdm_softpc_protected_address(sel,delta,addr);
}
ULONG c_effective_addr(USHORT selector,ULONG delta)
{
    ULONG linear=0;
    mvdm_softpc_effective_address(selector,delta,&linear);
    return linear;
}
ULONG effective_addr(USHORT selector,ULONG delta){return c_effective_addr(selector,delta);}
