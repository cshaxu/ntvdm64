#include "compat/include/mvdm_cpu_access.h"
#include "compat/include/dpmi_services.h"
#include "compat/include/mvdm_softpc_effective_address.h"

static const mvdm_cpu_access *cpu;
static const compat_dpmi_services *debug;
static BOOL bind_once(void *volatile *slot,const void *provider)
{
    if(!provider){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    void *prior=InterlockedCompareExchangePointer(slot,(void *)provider,NULL);
    if(!prior || prior==provider)return TRUE;
    SetLastError(ERROR_ALREADY_INITIALIZED);
    return FALSE;
}
BOOL mvdm_cpu_access_install(const mvdm_cpu_access *p){return bind_once((void *volatile *)&cpu,p);}
BOOL compat_dpmi_install(const compat_dpmi_services *p){return bind_once((void *volatile *)&debug,p);}
const mvdm_cpu_access *mvdm_cpu_access_current(void){return cpu;}
const compat_dpmi_services *compat_dpmi_current_services(void){return debug;}

int mvdm_softpc_protected_segment(USHORT selector,ULONG *base,ULONG *limit,ULONG *access)
{
    ULONG where;
    USHORT rights;
    if(!base || !limit || !access || cpu->selector_outside(selector,&where))return 0;
    cpu->descriptor_fields(where,base,limit,&rights);
    *access=rights;
    return 1;
}
int mvdm_softpc_protected_address(USHORT selector,ULONG offset,ULONG *out)
{
    ULONG base,limit,rights;
    if(!out || !mvdm_softpc_protected_segment(selector,&base,&limit,&rights))return 0;
    *out=base+offset;
    return 1;
}
int mvdm_softpc_effective_address(USHORT selector,ULONG offset,ULONG *out)
{
    if(!out)return 0;
    if((cpu->machine_status()&1) && !(cpu->flags()&0x20000))
        return mvdm_softpc_protected_address(selector,offset,out);
    *out=selector*16u+offset;
    return 1;
}
ULONG c_effective_addr(USHORT s,ULONG o)
{
    ULONG address;
    return mvdm_softpc_effective_address(s,o,&address)?address:0;
}
ULONG effective_addr(USHORT s,ULONG o){return c_effective_addr(s,o);}
