#include "compat/include/mvdm_cpu_access.h"
#include "compat/include/mvdm_softpc_effective_address.h"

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
BOOL ThreadSetDebugContext(PULONG values)
{
    if(!values)return FALSE;
    AcquireSRWLockExclusive(&guard);
    mvdm_cpu_access_current()->apply_debug(values);
    if(values[5]&15)memcpy(inherited,values,sizeof inherited);
    else ZeroMemory(inherited,sizeof inherited);
    for(bank *p=tasks;p;p=p->next)memcpy(p->registers,values,sizeof inherited);
    ReleaseSRWLockExclusive(&guard);
    return TRUE;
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
BOOL mvdm_debugger_read_debug_registers(USHORT sel,USHORT off,PULONG out)
{
    const mvdm_cpu_access *cpu=mvdm_cpu_access_current();
    ULONG desc,base,limit,phys;
    USHORT rights;
    if(!out || sel<4 || cpu->selector_outside(sel,&desc) || desc>MAXDWORD-7)return FALSE;
    /* Descriptor fetch is supervisory. The data transfer below obeys guest CPL. */
    for(ULONG i=0;i<8;i++){
        phys=desc+i;
        if(cpu->paging() && !cpu->translate(phys,0,&phys))return FALSE;
        if(phys>=cpu->memory_size())return FALSE;
    }
    cpu->descriptor_fields(desc,&base,&limit,&rights);
    if((rights&0x90)!=0x90 || (rights&10)==8 || base>MAXDWORD-off-23)return FALSE;
    if((rights&12)==4){
        if(off<=limit || (!(rights&0x4000) && off>65535-23))return FALSE;
    }else if(off+23u>limit)return FALSE;
    return cpu->copy_memory_from(base+off,(uint8_t*)out,24);
}
