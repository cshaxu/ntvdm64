#include "compat/include/mvdm_redirector_async.h"
#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include "compat/include/host_context.h"
#include <stdlib.h>
#include <string.h>

#pragma pack(push,1)
typedef struct {
    DWORD count;
    WORD size;
    DWORD buffer,status,callback;
    WORD pipe;
    DWORD semaphore;
} compat_redirector_pipe_args;
#pragma pack(pop)
typedef struct {
    compat_host_context *host;
    uint32_t session,memory;
    compat_redirector_pipe_args args;
    BOOL receive;
    BYTE bytes[ANYSIZE_ARRAY];
} compat_redirector_transfer;
static BOOL compat_redirector_fetch(const compat_guest_memory_cpu_access *api,DWORD addr,void *dest,DWORD bytes)
{
    mvdm_guest_location loc={HIWORD(addr),LOWORD(addr),1};
    mvdm_guest_location_lease lease;
    if(!api->acquire_location(&loc,bytes,GUEST_MEMORY_ACCESS_READ,&lease))return FALSE;
    memcpy(dest,lease.bytes,bytes);
    return api->release_location(&lease,FALSE);
}
static compat_host_context *compat_redirector_live_worker(void)
{
    compat_host_context *ctx=compat_host_context_current();
    return compat_host_context_active(ctx) && ctx->guest_memory && ctx->guest_memory->active?ctx:NULL;
}
BOOL mvdm_redirector_async_prepare(void **slot,DWORD *buf,DWORD *callback,BOOL *second,DWORD *sem,
    WORD seg,WORD off,BOOL receive,BOOL v2,BYTE **data,WORD *size)
{
    *slot=*data=NULL;
    *size=0;
    compat_host_context *ctx=compat_redirector_live_worker();
    const compat_guest_memory_cpu_access *api=compat_guest_memory_cpu_access_current();
    compat_redirector_pipe_args args={0};
    if(!ctx || !api || !compat_redirector_fetch(api,MAKELONG(off,seg),&args,v2?sizeof args:offsetof(compat_redirector_pipe_args,pipe)))return FALSE;
    compat_redirector_transfer *t=malloc(offsetof(compat_redirector_transfer,bytes)+args.size);
    if(!t)return FALSE;
    if(!receive && args.size && !compat_redirector_fetch(api,args.buffer,t->bytes,args.size)){
        free(t);
        return FALSE;
    }
    t->host=ctx;
    t->session=ctx->epoch;
    t->memory=ctx->guest_memory->epoch;
    t->args=args;
    t->receive=receive;
    *buf=args.buffer;
    *callback=args.callback;
    *second=v2;
    *sem=args.semaphore;
    *data=args.size?t->bytes:NULL;
    *size=args.size;
    *slot=t;
    return TRUE;
}
static BOOL compat_redirector_store_result(const compat_guest_memory_cpu_access *api,DWORD address,const void *src,WORD n)
{
    mvdm_guest_location loc={HIWORD(address),LOWORD(address),1};
    return api->copy_to_guest(&loc,src,n);
}
BOOL mvdm_redirector_async_complete(void *opaque,DWORD bytes,DWORD error)
{
    compat_redirector_transfer *t=opaque;
    compat_host_context *ctx=compat_redirector_live_worker();
    if(!ctx || !t || ctx!=t->host || t->session!=ctx->epoch ||
       ctx->guest_memory->epoch!=t->memory || bytes>t->args.size)return FALSE;
    const compat_guest_memory_cpu_access *api=compat_guest_memory_cpu_access_current();
    WORD rc=LOWORD(error),n=LOWORD(bytes);
    if(!api || (t->receive && n && !compat_redirector_store_result(api,t->args.buffer,t->bytes,n)))return FALSE;
    return compat_redirector_store_result(api,t->args.status,&rc,sizeof rc) && compat_redirector_store_result(api,t->args.count,&n,sizeof n);
}
void mvdm_redirector_async_release(void **slot)
{
    void *value=*slot;
    *slot=NULL;
    free(value);
}
