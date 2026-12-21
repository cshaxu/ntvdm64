#include "compat/include/mvdm_redirector_async.h"
#include "compat/include/mvdm_cpu_access.h"
#include "compat/include/host_context.h"
#include <stdlib.h>
#include <string.h>

#pragma pack(push,1)
typedef struct {
    DWORD count;
    WORD length;
    DWORD buffer,error,anr;
    WORD pipe;
    DWORD semaphore;
} pipe_request;
#pragma pack(pop)

typedef struct {
    compat_host_context *owner;
    uint32_t epoch,memory_epoch;
    pipe_request request;
    BOOL read;
    BYTE data[1];
} pending_pipe;

static mvdm_guest_location far_location(DWORD address)
{
    return (mvdm_guest_location){HIWORD(address),LOWORD(address),1};
}
static BOOL load(const mvdm_cpu_access *cpu,mvdm_guest_location where,void *to,DWORD n)
{
    mvdm_guest_location_lease view;
    if(!cpu->acquire_location(&where,n,GUEST_MEMORY_ACCESS_READ,&view))return FALSE;
    memcpy(to,view.bytes,n);
    return cpu->release_location(&view,0);
}

BOOL mvdm_redirector_async_prepare(void **state,DWORD *buffer,DWORD *anr,BOOL *second,DWORD *semaphore,
    WORD segment,WORD offset,BOOL read,BOOL extended,BYTE **data,WORD *length)
{
    pipe_request r={0};
    compat_host_context *owner=compat_host_context_current();
    const mvdm_cpu_access *cpu=mvdm_cpu_access_current();
    *state=NULL; *data=NULL; *length=0;
    if(!compat_host_context_active(owner) || !owner->guest_memory || !owner->guest_memory->active ||
        !cpu || !load(cpu,(mvdm_guest_location){segment,offset,1},&r,
            extended?sizeof(r):offsetof(pipe_request,pipe)))return FALSE;
    pending_pipe *p=malloc(sizeof(*p)+r.length);
    if(!p)return FALSE;
    if(!read && r.length && !load(cpu,far_location(r.buffer),p->data,r.length)){
        free(p);
        return FALSE;
    }
    p->owner=owner;
    p->epoch=owner->epoch;
    p->memory_epoch=owner->guest_memory->epoch;
    p->read=read;
    p->request=r;
    *state=p; *buffer=r.buffer; *anr=r.anr; *second=extended; *semaphore=r.semaphore;
    *data=r.length?p->data:NULL;
    *length=r.length;
    return TRUE;
}
BOOL mvdm_redirector_async_complete(void *state,DWORD transferred,DWORD error)
{
    pending_pipe *p=state;
    compat_host_context *owner=compat_host_context_current();
    if(!p || p->owner!=owner || !compat_host_context_active(owner) || p->epoch!=owner->epoch ||
        !owner->guest_memory || !owner->guest_memory->active || p->memory_epoch!=owner->guest_memory->epoch ||
        transferred>p->request.length)return FALSE;
    const mvdm_cpu_access *cpu=mvdm_cpu_access_current();
    mvdm_guest_location data=far_location(p->request.buffer),status=far_location(p->request.error),
        count=far_location(p->request.count);
    WORD code=(WORD)error,n=(WORD)transferred;
    return cpu && (!p->read || !n || cpu->copy_to_guest(&data,p->data,n)) &&
        cpu->copy_to_guest(&status,(BYTE *)&code,sizeof(code)) &&
        cpu->copy_to_guest(&count,(BYTE *)&n,sizeof(n));
}
void mvdm_redirector_async_release(void **state)
{
    free(*state);
    *state=NULL;
}
