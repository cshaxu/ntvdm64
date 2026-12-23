#include "compat/include/guest_location.h"
#include <stdlib.h>

int mvdm_guest_location_set_real_mode(mvdm_guest_location *loc,uint16_t s,uint16_t o)
{
    if(loc)*loc=(mvdm_guest_location){s,o,1};
    return loc!=NULL;
}
typedef guest_memory_lease_context Pool;
typedef guest_memory_lease Lease;
int guest_memory_lease_context_valid(const Pool *pool)
{ return pool && (!pool->active || (pool->active==1 && pool->epoch)); }
int guest_memory_lease_begin(Pool *pool)
{
    if(!pool || pool->active)return 0;
    if(!++pool->epoch)pool->epoch=1;
    return pool->active=1;
}
void guest_memory_lease_discard(Lease *item)
{
    free(item->bounce);
    *item=(Lease){0};
}
void guest_memory_lease_end(Pool *pool)
{
    if(!pool || pool->active!=1)return;
    pool->active=0;
    for(unsigned n=GUEST_MEMORY_LEASE_MAXIMUM;n;)guest_memory_lease_discard(&pool->leases[--n]);
}
Lease *guest_memory_lease_prepare(Pool *pool,uint32_t start,uint32_t bytes,uint32_t mode)
{
    if(!pool || pool->active!=1 || !mode || (mode&~3u) || start>UINT32_MAX-bytes)return NULL;
    for(Lease *p=pool->leases;p!=pool->leases+GUEST_MEMORY_LEASE_MAXIMUM;p++){
        if(p->bounce)continue;
        p->bounce=malloc(bytes?bytes:1);
        return p->bounce?p:NULL;
    }
    return NULL;
}
void guest_memory_lease_publish(Pool *pool,Lease *p,uint32_t start,uint32_t bytes,uint32_t mode)
{ *p=(Lease){pool->epoch,start,bytes,mode,p->bounce}; }
int guest_memory_lease_validate(Pool *pool,Lease *p)
{
    if(!pool || pool->active!=1 || !pool->epoch)return 0;
    uintptr_t offset=(uintptr_t)p-(uintptr_t)pool->leases;
    return offset<sizeof pool->leases && !(offset%sizeof *p) && p->epoch==pool->epoch;
}
