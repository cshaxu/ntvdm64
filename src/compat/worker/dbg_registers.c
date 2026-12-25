#include "compat/guest-memory/mvdm_cpu_access_interface.h"

typedef struct compat_worker_debug_state {
    DWORD id;
    BOOL pending;
    ULONG registers[6];
    struct compat_worker_debug_state *next;
} compat_worker_debug_state;
static SRWLOCK compat_worker_mutex=SRWLOCK_INIT;
static compat_worker_debug_state *compat_worker_head;
static ULONG compat_worker_initial[6];

static compat_worker_debug_state **compat_worker_lookup_task(DWORD id)
{
    compat_worker_debug_state **link=&compat_worker_head;
    while(*link && (*link)->id!=id)link=&(*link)->next;
    return link;
}
static compat_worker_debug_state *compat_worker_debug_task_find(DWORD id){return *compat_worker_lookup_task(id);}
BOOL DpmiGetDebugRegisters(PULONG out)
{
    BOOL ignored;
    compat_guest_memory_cpu_access_current()->capture_debug(out,&ignored);
    return TRUE;
}
BOOL DpmiSetDebugRegisters(PULONG src)
{
    static const ULONG zeros[6]={0};
    const ULONG *regs=src?src:zeros;
    AcquireSRWLockExclusive(&compat_worker_mutex);
    compat_guest_memory_cpu_access_current()->apply_debug(regs);
    memcpy(compat_worker_initial,(regs[5]&15)?regs:zeros,sizeof compat_worker_initial);
    for(compat_worker_debug_state *d=compat_worker_head;d;d=d->next)memcpy(d->registers,regs,sizeof compat_worker_initial);
    ReleaseSRWLockExclusive(&compat_worker_mutex);
    return src!=NULL;
}
BOOL mvdm_debug_task_register(DWORD id)
{
    DWORD rc=0;
    AcquireSRWLockExclusive(&compat_worker_mutex);
    if(!id)rc=ERROR_INVALID_PARAMETER;
    else if(compat_worker_debug_task_find(id))rc=ERROR_ALREADY_EXISTS;
    else{
        compat_worker_debug_state *d=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof *d);
        if(d){
            d->id=id;
            memcpy(d->registers,compat_worker_initial,sizeof compat_worker_initial);
            d->next=compat_worker_head;
            compat_worker_head=d;
        }else rc=ERROR_NOT_ENOUGH_MEMORY;
    }
    ReleaseSRWLockExclusive(&compat_worker_mutex);
    if(rc)SetLastError(rc);
    return !rc;
}
BOOL mvdm_debug_task_exchange(DWORD before,DWORD after)
{
    AcquireSRWLockExclusive(&compat_worker_mutex);
    compat_worker_debug_state *dest=compat_worker_debug_task_find(after),*src=compat_worker_debug_task_find(before);
    BOOL ok=dest && (src || !before);
    if(ok && dest!=src){
        const compat_guest_memory_cpu_access *api=compat_guest_memory_cpu_access_current();
        if(src)api->capture_debug(src->registers,&src->pending);
        api->restore_debug(dest->registers,dest->pending);
    }
    ReleaseSRWLockExclusive(&compat_worker_mutex);
    if(!ok)SetLastError(ERROR_INVALID_STATE);
    return ok;
}
void mvdm_debug_task_retire(DWORD id,BOOL undo)
{
    AcquireSRWLockExclusive(&compat_worker_mutex);
    compat_worker_debug_state **link=compat_worker_lookup_task(id),*node=*link;
    if(node){
        *link=node->next;
        if(undo)compat_guest_memory_cpu_access_current()->restore_debug(node->registers,node->pending);
        HeapFree(GetProcessHeap(),0,node);
    }
    ReleaseSRWLockExclusive(&compat_worker_mutex);
}
