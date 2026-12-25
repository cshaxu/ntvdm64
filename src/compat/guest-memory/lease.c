#include "compat/include/guest_location.h"
#include <stdlib.h>

int mvdm_guest_location_set_real_mode(mvdm_guest_location *loc,uint16_t s,uint16_t o)
{
    if(loc)*loc=(mvdm_guest_location){s,o,1};
    return loc!=NULL;
}
typedef guest_memory_lease_context compat_guest_memory_pool;
typedef guest_memory_lease compat_guest_memory_lease;
int compat_guest_memory_lease_context_valid(const compat_guest_memory_pool *pool)
{ return pool && (!pool->active || (pool->active==1 && pool->epoch)); }
int compat_guest_memory_lease_begin(compat_guest_memory_pool *pool)
{
    if(!pool || pool->active)return 0;
    if(!++pool->epoch)pool->epoch=1;
    return pool->active=1;
}
void guest_memory_lease_discard(compat_guest_memory_lease *item)
{
    free(item->bounce);
    *item=(compat_guest_memory_lease){0};
}
void compat_guest_memory_lease_end(compat_guest_memory_pool *pool)
{
    if(!pool || pool->active!=1)return;
    pool->active=0;
    for(unsigned n=COMPAT_GUEST_MEMORY_LEASE_MAXIMUM;n;)guest_memory_lease_discard(&pool->leases[--n]);
}
compat_guest_memory_lease *guest_memory_lease_prepare(compat_guest_memory_pool *pool,uint32_t start,uint32_t bytes,uint32_t mode)
{
    if(!pool || pool->active!=1 || !mode || (mode&~3u) || start>UINT32_MAX-bytes)return NULL;
    for(compat_guest_memory_lease *p=pool->leases;p!=pool->leases+COMPAT_GUEST_MEMORY_LEASE_MAXIMUM;p++){
        if(p->bounce)continue;
        p->bounce=malloc(bytes?bytes:1);
        return p->bounce?p:NULL;
    }
    return NULL;
}
void guest_memory_lease_publish(compat_guest_memory_pool *pool,compat_guest_memory_lease *p,uint32_t start,uint32_t bytes,uint32_t mode)
{ *p=(compat_guest_memory_lease){pool->epoch,start,bytes,mode,p->bounce}; }
int guest_memory_lease_validate(compat_guest_memory_pool *pool,compat_guest_memory_lease *p)
{
    if(!pool || pool->active!=1 || !pool->epoch)return 0;
    uintptr_t offset=(uintptr_t)p-(uintptr_t)pool->leases;
    return offset<sizeof pool->leases && !(offset%sizeof *p) && p->epoch==pool->epoch;
}
