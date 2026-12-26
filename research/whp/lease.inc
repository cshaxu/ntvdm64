BYTE *whp_physical(ULONG);
#include "compat/include/guest_location.h"
#include "compat/include/guest_memory_access.h"
static guest_memory_lease_context leases;
static int transfer(uint32_t a, uint32_t n, int write, BYTE *dst, BYTE const *src){
    if(!leases.active || n>UINT32_MAX-a)return 0;
    while(n){
        WHV_TRANSLATE_GVA_RESULT result;
        WHV_GUEST_PHYSICAL_ADDRESS gpa;
        ULONG chunk=4096-(a&4095);
        if(chunk>n)chunk=n;
        if(FAILED(WHvTranslateGva(whp_partition,0,a,write?WHvTranslateGvaFlagValidateWrite:
              WHvTranslateGvaFlagValidateRead,&result,&gpa)) ||
              result.ResultCode!=WHvTranslateGvaResultSuccess || gpa>=VdmSize)return 0;
        BYTE *ptr=whp_physical((ULONG)gpa);
        if(!ptr || (write && type[(ptr-memory)>>12]==2))return 0;
        if(dst){memcpy(dst,ptr,chunk);dst+=chunk;}
        if(src){memcpy(ptr,src,chunk);src+=chunk;}
        a+=chunk;
        n-=chunk;
    }
    return 1;
}
int mvdm_softpc_guest_memory_copy_from(uint32_t a,BYTE *b,uint32_t n){
    return (!n||b) && transfer(a,n,0,b,NULL);
}
int mvdm_softpc_guest_memory_copy_to(uint32_t a,BYTE const *b,uint32_t n){
    return (!n||b) && transfer(a,n,1,NULL,NULL) && transfer(a,n,1,NULL,b);
}
int mvdm_guest_location_acquire_vm(const mvdm_guest_location *loc,uint32_t base,
        uint32_t n,uint32_t mode,mvdm_guest_location_lease *out){
    *out=(mvdm_guest_location_lease){0};
    if(!loc||loc->valid!=1)return 0;
    uint32_t a=loc->segment*16u+loc->offset;
    if(base>UINT32_MAX-a)return 0;
    a+=base;
    guest_memory_lease *item=guest_memory_lease_prepare(&leases,a,n,mode);
    if(!item)return 0;
    if(!transfer(a,n,mode&GUEST_MEMORY_ACCESS_WRITE,item->bounce,NULL)){
        guest_memory_lease_discard(item);
        return 0;
    }
    guest_memory_lease_publish(&leases,item,a,n,mode);
    *out=(mvdm_guest_location_lease){item,item->bounce};
    return 1;
}
int mvdm_guest_location_acquire(const mvdm_guest_location *loc,uint32_t n,uint32_t mode,mvdm_guest_location_lease *out){
    return mvdm_guest_location_acquire_vm(loc,0,n,mode,out);
}
int mvdm_guest_location_release(mvdm_guest_location_lease *l,int commit){
    guest_memory_lease *item=l->lease;
    if(!guest_memory_lease_validate(&leases,item))return 0;
    int ok=!commit||!(item->access&GUEST_MEMORY_ACCESS_WRITE)||
        mvdm_softpc_guest_memory_copy_to(item->address,item->bounce,item->byte_count);
    guest_memory_lease_discard(item);
    *l=(mvdm_guest_location_lease){0};
    return ok;
}
int mvdm_guest_location_copy_to_guest(const mvdm_guest_location *loc,const BYTE *b,uint32_t n){
    return loc && loc->valid==1 && mvdm_softpc_guest_memory_copy_to(loc->segment*16u+loc->offset,b,n);
}
