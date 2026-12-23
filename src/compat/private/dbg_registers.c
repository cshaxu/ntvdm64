#include "compat/include/mvdm_cpu_access.h"

typedef struct DebugState {
    DWORD id;
    BOOL pending;
    ULONG registers[6];
    struct DebugState *next;
} DebugState;
static SRWLOCK mutex=SRWLOCK_INIT;
static DebugState *head;
static ULONG initial[6];

static DebugState **lookup_task(DWORD id)
{
    DebugState **link=&head;
    while(*link && (*link)->id!=id)link=&(*link)->next;
    return link;
}
static DebugState *debug_task_find(DWORD id){return *lookup_task(id);}
BOOL DpmiGetDebugRegisters(PULONG out)
{
    BOOL ignored;
    mvdm_cpu_access_current()->capture_debug(out,&ignored);
    return TRUE;
}
BOOL DpmiSetDebugRegisters(PULONG src)
{
    static const ULONG zeros[6]={0};
    const ULONG *regs=src?src:zeros;
    AcquireSRWLockExclusive(&mutex);
    mvdm_cpu_access_current()->apply_debug(regs);
    memcpy(initial,(regs[5]&15)?regs:zeros,sizeof initial);
    for(DebugState *d=head;d;d=d->next)memcpy(d->registers,regs,sizeof initial);
    ReleaseSRWLockExclusive(&mutex);
    return src!=NULL;
}
BOOL mvdm_debug_task_register(DWORD id)
{
    DWORD rc=0;
    AcquireSRWLockExclusive(&mutex);
    if(!id)rc=ERROR_INVALID_PARAMETER;
    else if(debug_task_find(id))rc=ERROR_ALREADY_EXISTS;
    else{
        DebugState *d=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof *d);
        if(d){
            d->id=id;
            memcpy(d->registers,initial,sizeof initial);
            d->next=head;
            head=d;
        }else rc=ERROR_NOT_ENOUGH_MEMORY;
    }
    ReleaseSRWLockExclusive(&mutex);
    if(rc)SetLastError(rc);
    return !rc;
}
BOOL mvdm_debug_task_exchange(DWORD before,DWORD after)
{
    AcquireSRWLockExclusive(&mutex);
    DebugState *dest=debug_task_find(after),*src=debug_task_find(before);
    BOOL ok=dest && (src || !before);
    if(ok && dest!=src){
        const mvdm_cpu_access *api=mvdm_cpu_access_current();
        if(src)api->capture_debug(src->registers,&src->pending);
        api->restore_debug(dest->registers,dest->pending);
    }
    ReleaseSRWLockExclusive(&mutex);
    if(!ok)SetLastError(ERROR_INVALID_STATE);
    return ok;
}
void mvdm_debug_task_retire(DWORD id,BOOL undo)
{
    AcquireSRWLockExclusive(&mutex);
    DebugState **link=lookup_task(id),*node=*link;
    if(node){
        *link=node->next;
        if(undo)mvdm_cpu_access_current()->restore_debug(node->registers,node->pending);
        HeapFree(GetProcessHeap(),0,node);
    }
    ReleaseSRWLockExclusive(&mutex);
}
