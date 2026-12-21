#include "compat/include/mvdm_cpu_access.h"

typedef struct bank {
    struct bank *next;
    DWORD task;
    ULONG registers[6];
    BOOL pending;
} bank;
static bank *tasks;
static ULONG inherited[6];
static SRWLOCK guard=SRWLOCK_INIT;
static bank *debug_task_find(DWORD id)
{
    for(bank *p=tasks;p;p=p->next)if(p->task==id)return p;
    return NULL;
}
BOOL DpmiGetDebugRegisters(PULONG values)
{
    BOOL pending;
    mvdm_cpu_access_current()->capture_debug(values,&pending);
    return TRUE;
}
BOOL DpmiSetDebugRegisters(PULONG input)
{
    /* A failed DPMI set clears all six registers, including suspended tasks. */
    static const ULONG clear[6]={0};
    const ULONG *values=input ? input : clear;
    AcquireSRWLockExclusive(&guard);
    mvdm_cpu_access_current()->apply_debug(values);
    if(values[5]&15)memcpy(inherited,values,sizeof inherited);
    else ZeroMemory(inherited,sizeof inherited);
    for(bank *p=tasks;p;p=p->next)memcpy(p->registers,values,sizeof inherited);
    ReleaseSRWLockExclusive(&guard);
    return input!=NULL;
}
BOOL mvdm_debug_task_register(DWORD task)
{
    if(!task){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    DWORD error=ERROR_SUCCESS;
    AcquireSRWLockExclusive(&guard);
    if(debug_task_find(task))error=ERROR_ALREADY_EXISTS;
    else {
        bank *p=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof *p);
        if(!p)error=ERROR_NOT_ENOUGH_MEMORY;
        else {
            p->task=task;
            memcpy(p->registers,inherited,sizeof inherited);
            p->next=tasks;
            tasks=p;
        }
    }
    ReleaseSRWLockExclusive(&guard);
    if(error)SetLastError(error);
    return !error;
}
BOOL mvdm_debug_task_exchange(DWORD old,DWORD next)
{
    const mvdm_cpu_access *cpu=mvdm_cpu_access_current();
    AcquireSRWLockExclusive(&guard);
    bank *from=debug_task_find(old),*to=debug_task_find(next);
    BOOL valid=to && (!old || from);
    if(valid && from!=to){
        if(from)cpu->capture_debug(from->registers,&from->pending);
        cpu->restore_debug(to->registers,to->pending);
    }
    ReleaseSRWLockExclusive(&guard);
    if(!valid)SetLastError(ERROR_INVALID_STATE);
    return valid;
}
void mvdm_debug_task_retire(DWORD task,BOOL rollback)
{
    AcquireSRWLockExclusive(&guard);
    bank **pp=&tasks;
    while(*pp && (*pp)->task!=task)pp=&(*pp)->next;
    if(*pp){
        bank *p=*pp;
        *pp=p->next;
        if(rollback)mvdm_cpu_access_current()->restore_debug(p->registers,p->pending);
        HeapFree(GetProcessHeap(),0,p);
    }
    ReleaseSRWLockExclusive(&guard);
}
