#include <base_reservation.h>
#include "lib-win32/process-observation/observation_interface.h"
#include <stdlib.h>

typedef ntsrv_exe_base_reservations ntsrv_exe_pool;
typedef ntsrv_exe_base_worker_kind ntsrv_exe_kind;
typedef struct ntsrv_exe_ticket_t {
    struct ntsrv_exe_ticket_t *next;
    uint64_t id;
    DWORD creator, generation, claimant, type;
    ULONG task;
    HANDLE console, process;
    ntsrv_exe_kind kind;
    compat_base_broker_vdm_receipts files;
} ntsrv_exe_ticket_t;
struct ntsrv_exe_base_reservations {
    CRITICAL_SECTION lock;
    ntsrv_exe_ticket_t *head;
    uint64_t issued;
};

BOOL ntsrv_exe_base_reservations_initialize(ntsrv_exe_pool **p)
{
    *p=calloc(1,sizeof(ntsrv_exe_pool));
    if(!*p)return FALSE;
    InitializeCriticalSection(&(*p)->lock);
    return TRUE;
}
BOOL ntsrv_exe_base_reservations_is_empty(ntsrv_exe_pool *p)
{
    EnterCriticalSection(&p->lock);
    BOOL empty=!p->head;
    LeaveCriticalSection(&p->lock);
    return empty;
}
BOOL ntsrv_exe_base_reservations_destroy(ntsrv_exe_pool *p)
{
    if(!ntsrv_exe_base_reservations_is_empty(p)){SetLastError(ERROR_BUSY);return FALSE;}
    DeleteCriticalSection(&p->lock);
    free(p);
    return TRUE;
}
static ntsrv_exe_ticket_t **ntsrv_exe_slot(ntsrv_exe_pool *p,uint64_t id)
{
    ntsrv_exe_ticket_t **t=&p->head;
    while(*t && (*t)->id!=id)t=&(*t)->next;
    return t;
}
static DWORD ntsrv_exe_unlock(ntsrv_exe_pool *p,DWORD error)
{
    LeaveCriticalSection(&p->lock);
    return error;
}
DWORD ntsrv_exe_base_reservation_create_kind(ntsrv_exe_pool *p,DWORD pid,DWORD gen,ULONG task,HANDLE console,
    ntsrv_exe_kind kind,DWORD type,uint64_t *id)
{
    if(!id || !pid || !gen)return ERROR_INVALID_PARAMETER;
    *id=0;
    BOOL native=kind>=NTSRV_EXE_BASE_WORKER_NATIVE;
    if((unsigned)kind>NTSRV_EXE_BASE_WORKER_NATIVE_GUI_LAUNCHER ||
       (native ? (!common_protocol_native_launch_type_is_valid(type) || task ||
         common_protocol_native_launch_type_is_text(type)!=(kind==NTSRV_EXE_BASE_WORKER_NATIVE)) : type!=0) ||
       (!console && (kind==NTSRV_EXE_BASE_WORKER_DOS || kind==NTSRV_EXE_BASE_WORKER_NATIVE)))
        return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&p->lock);
    if(kind==NTSRV_EXE_BASE_WORKER_NATIVE)
        for(ntsrv_exe_ticket_t *t=p->head;t;t=t->next)
            if(t->kind==kind && t->console==console)return ntsrv_exe_unlock(p,ERROR_ALREADY_EXISTS);
    ntsrv_exe_ticket_t *t=calloc(1,sizeof(*t));
    if(!t)return ntsrv_exe_unlock(p,ERROR_NOT_ENOUGH_MEMORY);
    *t=(ntsrv_exe_ticket_t){p->head,++p->issued,pid,gen,0,type,task,console,NULL,kind};
    compat_base_broker_vdm_receipts_initialize(&t->files,gen);
    *id=t->id;
    p->head=t;
    return ntsrv_exe_unlock(p,0);
}
DWORD ntsrv_exe_base_reservation_create(ntsrv_exe_pool *p,DWORD pid,DWORD gen,ULONG task,HANDLE console,BOOL wow,uint64_t *id)
{
    return ntsrv_exe_base_reservation_create_kind(p,pid,gen,task,console,
        wow?NTSRV_EXE_BASE_WORKER_WOW:NTSRV_EXE_BASE_WORKER_DOS,0,id);
}
static DWORD ntsrv_exe_duplicate_process(HANDLE process,HANDLE *out)
{
    if(!process)return ERROR_NOT_READY;
    if(WaitForSingleObject(process,0)!=WAIT_TIMEOUT)return ERROR_PROCESS_ABORTED;
    return lib_win32_process_observation_retain(process,out)?0:GetLastError();
}
static DWORD ntsrv_exe_owner(ntsrv_exe_ticket_t *t,DWORD pid,DWORD gen)
{
    if(!t)return ERROR_NOT_FOUND;
    return t->creator==pid && t->generation==gen?0:ERROR_ACCESS_DENIED;
}
DWORD ntsrv_exe_base_reservation_prepare_worker(ntsrv_exe_pool *p,uint64_t id,DWORD pid,DWORD gen,HANDLE h)
{
    if(!GetProcessId(h))return ERROR_INVALID_HANDLE;
    if(WaitForSingleObject(h,0)!=WAIT_TIMEOUT)return ERROR_PROCESS_ABORTED;
    EnterCriticalSection(&p->lock);
    ntsrv_exe_ticket_t *t=*ntsrv_exe_slot(p,id);
    DWORD error=ntsrv_exe_owner(t,pid,gen);
    if(!error && t->process)error=ERROR_ALREADY_EXISTS;
    if(!error && !DuplicateHandle(GetCurrentProcess(),h,GetCurrentProcess(),&t->process,0,FALSE,DUPLICATE_SAME_ACCESS))
        error=GetLastError();
    return ntsrv_exe_unlock(p,error);
}
DWORD ntsrv_exe_base_reservation_claim_worker_kind(ntsrv_exe_pool *p,DWORD pid,DWORD gen,uint64_t *id,ULONG *task,
    HANDLE *console,ntsrv_exe_kind *kind,DWORD *type,HANDLE *process)
{
    *process=NULL;
    if(!type || !gen || !pid)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&p->lock);
    for(ntsrv_exe_ticket_t *t=p->head;t;t=t->next){
        if(!t->process || GetProcessId(t->process)!=pid || WaitForSingleObject(t->process,0)!=WAIT_TIMEOUT)continue;
        if(t->claimant)return ntsrv_exe_unlock(p,ERROR_ALREADY_EXISTS);
        DWORD error=ntsrv_exe_duplicate_process(t->process,process);
        if(error)return ntsrv_exe_unlock(p,error);
        t->claimant=gen;
        *id=t->id;*task=t->task;*console=t->console;*kind=t->kind;*type=t->type;
        return ntsrv_exe_unlock(p,0);
    }
    return ntsrv_exe_unlock(p,ERROR_NOT_FOUND);
}
DWORD ntsrv_exe_base_reservation_retain_native_worker(ntsrv_exe_pool *p,uint64_t id,DWORD pid,DWORD gen,ntsrv_exe_kind *kind,DWORD *type,HANDLE *h)
{
    *h=NULL;
    EnterCriticalSection(&p->lock);
    ntsrv_exe_ticket_t *t=*ntsrv_exe_slot(p,id);
    DWORD error=ntsrv_exe_owner(t,pid,gen);
    if(!error && kind && t->kind<NTSRV_EXE_BASE_WORKER_NATIVE)error=ERROR_ACCESS_DENIED;
    if(!error)error=ntsrv_exe_duplicate_process(t->process,h);
    if(!error && kind){*kind=t->kind;*type=t->type;}
    return ntsrv_exe_unlock(p,error);
}
DWORD ntsrv_exe_base_reservation_retain_worker(ntsrv_exe_pool *p,uint64_t id,DWORD pid,DWORD gen,HANDLE *h)
{
    return ntsrv_exe_base_reservation_retain_native_worker(p,id,pid,gen,NULL,NULL,h);
}
compat_server_base_receipt_route ntsrv_exe_base_reservation_borrow_streams(ntsrv_exe_pool *p,uint64_t id)
{
    EnterCriticalSection(&p->lock);
    ntsrv_exe_ticket_t *t=*ntsrv_exe_slot(p,id);
    compat_server_base_receipt_route r={&p->lock,t?&t->files:NULL};
    LeaveCriticalSection(&p->lock);
    return r;
}
DWORD ntsrv_exe_base_reservation_resolve_stream(ntsrv_exe_pool *p,uint64_t id,uint32_t key,HANDLE *h)
{
    EnterCriticalSection(&p->lock);
    ntsrv_exe_ticket_t *t=*ntsrv_exe_slot(p,id);
    *h=NULL;
    return ntsrv_exe_unlock(p,t?compat_base_broker_vdm_receipt_take(&t->files,t->generation,key,COMPAT_BASE_BROKER_VDM_STDIN,h):ERROR_NOT_FOUND);
}
static void ntsrv_exe_discard(ntsrv_exe_ticket_t **link)
{
    ntsrv_exe_ticket_t *t=*link;
    *link=t->next;
    compat_base_broker_vdm_receipts_drain(&t->files);
    if(t->process)CloseHandle(t->process);
    free(t);
}
DWORD ntsrv_exe_base_reservation_release(ntsrv_exe_pool *p,uint64_t id,DWORD pid,DWORD gen)
{
    EnterCriticalSection(&p->lock);
    ntsrv_exe_ticket_t **link=ntsrv_exe_slot(p,id);
    DWORD error=ntsrv_exe_owner(*link,pid,gen);
    if(!error)ntsrv_exe_discard(link);
    return ntsrv_exe_unlock(p,error);
}
DWORD ntsrv_exe_base_reservation_release_worker(ntsrv_exe_pool *p,uint64_t id,DWORD pid,DWORD gen)
{
    EnterCriticalSection(&p->lock);
    ntsrv_exe_ticket_t **link=ntsrv_exe_slot(p,id);
    if(!*link)return ntsrv_exe_unlock(p,ERROR_NOT_FOUND);
    if(!gen || (*link)->claimant!=gen || GetProcessId((*link)->process)!=pid)
        return ntsrv_exe_unlock(p,ERROR_ACCESS_DENIED);
    ntsrv_exe_discard(link);
    return ntsrv_exe_unlock(p,0);
}
BOOL ntsrv_exe_base_reservation_abandon(ntsrv_exe_pool *p,uint64_t id)
{
    EnterCriticalSection(&p->lock);
    ntsrv_exe_ticket_t *t=*ntsrv_exe_slot(p,id);
    if(t && !t->claimant && t->process)TerminateProcess(t->process,ERROR_CANCELLED);
    return ntsrv_exe_unlock(p,t && t->claimant);
}
void ntsrv_exe_base_reservation_collect_abandoned(ntsrv_exe_pool *p,uint64_t id)
{
    EnterCriticalSection(&p->lock);
    ntsrv_exe_ticket_t **link=ntsrv_exe_slot(p,id);
    if(*link && !(*link)->claimant)ntsrv_exe_discard(link);
    LeaveCriticalSection(&p->lock);
}
