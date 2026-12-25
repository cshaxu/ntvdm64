#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include "compat/guest-memory/mvdm_softpc_effective_address_interface.h"

static PVOID volatile compat_guest_memory_binding;
const compat_guest_memory_cpu_access *compat_guest_memory_cpu_access_current(void){return compat_guest_memory_binding;}
BOOL compat_guest_memory_cpu_access_install(const compat_guest_memory_cpu_access *api)
{
    if(api){
        void *old=InterlockedCompareExchangePointer(&compat_guest_memory_binding,(void *)api,NULL);
        if(old==api || !old)return TRUE;
    }
    SetLastError(api?ERROR_ALREADY_INITIALIZED:ERROR_INVALID_PARAMETER);
    return FALSE;
}
int compat_guest_memory_softpc_protected_segment(USHORT sel,ULONG *start,ULONG *last,ULONG *attr)
{
    const compat_guest_memory_cpu_access *api=compat_guest_memory_cpu_access_current();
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
    if(!addr || !compat_guest_memory_softpc_protected_segment(sel,&start,&last,&flags))return 0;
    *addr=start+delta;
    return 1;
}
int mvdm_softpc_effective_address(USHORT sel,ULONG delta,ULONG *addr)
{
    const compat_guest_memory_cpu_access *api=compat_guest_memory_cpu_access_current();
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
