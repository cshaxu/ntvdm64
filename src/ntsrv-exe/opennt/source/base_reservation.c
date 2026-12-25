#include <base_reservation.h>
#include "lib-win32/process-observation/observation_interface.h"
#include <stdlib.h>

typedef OPENNT_BASE_RESERVATIONS Pool;
typedef OPENNT_BASE_WORKER_KIND Kind;
typedef struct Ticket {
    struct Ticket *next;
    uint64_t id;
    DWORD creator, generation, claimant, type;
    ULONG task;
    HANDLE console, process;
    Kind kind;
    compat_base_broker_vdm_receipts files;
} Ticket;
struct OPENNT_BASE_RESERVATIONS {
    CRITICAL_SECTION lock;
    Ticket *head;
    uint64_t issued;
};

BOOL OpenNtBaseReservationsInitialize(Pool **p)
{
    *p=calloc(1,sizeof(Pool));
    if(!*p)return FALSE;
    InitializeCriticalSection(&(*p)->lock);
    return TRUE;
}
BOOL OpenNtBaseReservationsIsEmpty(Pool *p)
{
    EnterCriticalSection(&p->lock);
    BOOL empty=!p->head;
    LeaveCriticalSection(&p->lock);
    return empty;
}
BOOL OpenNtBaseReservationsDestroy(Pool *p)
{
    if(!OpenNtBaseReservationsIsEmpty(p)){SetLastError(ERROR_BUSY);return FALSE;}
    DeleteCriticalSection(&p->lock);
    free(p);
    return TRUE;
}
static Ticket **slot(Pool *p,uint64_t id)
{
    Ticket **t=&p->head;
    while(*t && (*t)->id!=id)t=&(*t)->next;
    return t;
}
static DWORD unlock(Pool *p,DWORD error)
{
    LeaveCriticalSection(&p->lock);
    return error;
}
DWORD OpenNtBaseReservationCreateKind(Pool *p,DWORD pid,DWORD gen,ULONG task,HANDLE console,
    Kind kind,DWORD type,uint64_t *id)
{
    if(!id || !pid || !gen)return ERROR_INVALID_PARAMETER;
    *id=0;
    BOOL native=kind>=OPENNT_BASE_WORKER_NATIVE;
    if((unsigned)kind>OPENNT_BASE_WORKER_NATIVE_GUI_LAUNCHER ||
       (native ? (!common_protocol_native_launch_type_is_valid(type) || task ||
         common_protocol_native_launch_type_is_text(type)!=(kind==OPENNT_BASE_WORKER_NATIVE)) : type!=0) ||
       (!console && (kind==OPENNT_BASE_WORKER_DOS || kind==OPENNT_BASE_WORKER_NATIVE)))
        return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&p->lock);
    if(kind==OPENNT_BASE_WORKER_NATIVE)
        for(Ticket *t=p->head;t;t=t->next)
            if(t->kind==kind && t->console==console)return unlock(p,ERROR_ALREADY_EXISTS);
    Ticket *t=calloc(1,sizeof(*t));
    if(!t)return unlock(p,ERROR_NOT_ENOUGH_MEMORY);
    *t=(Ticket){p->head,++p->issued,pid,gen,0,type,task,console,NULL,kind};
    compat_base_broker_vdm_receipts_initialize(&t->files,gen);
    *id=t->id;
    p->head=t;
    return unlock(p,0);
}
DWORD OpenNtBaseReservationCreate(Pool *p,DWORD pid,DWORD gen,ULONG task,HANDLE console,BOOL wow,uint64_t *id)
{
    return OpenNtBaseReservationCreateKind(p,pid,gen,task,console,
        wow?OPENNT_BASE_WORKER_WOW:OPENNT_BASE_WORKER_DOS,0,id);
}
static DWORD duplicate_process(HANDLE process,HANDLE *out)
{
    if(!process)return ERROR_NOT_READY;
    if(WaitForSingleObject(process,0)!=WAIT_TIMEOUT)return ERROR_PROCESS_ABORTED;
    return lib_win32_process_observation_retain(process,out)?0:GetLastError();
}
static DWORD owner(Ticket *t,DWORD pid,DWORD gen)
{
    if(!t)return ERROR_NOT_FOUND;
    return t->creator==pid && t->generation==gen?0:ERROR_ACCESS_DENIED;
}
DWORD OpenNtBaseReservationPrepareWorker(Pool *p,uint64_t id,DWORD pid,DWORD gen,HANDLE h)
{
    if(!GetProcessId(h))return ERROR_INVALID_HANDLE;
    if(WaitForSingleObject(h,0)!=WAIT_TIMEOUT)return ERROR_PROCESS_ABORTED;
    EnterCriticalSection(&p->lock);
    Ticket *t=*slot(p,id);
    DWORD error=owner(t,pid,gen);
    if(!error && t->process)error=ERROR_ALREADY_EXISTS;
    if(!error && !DuplicateHandle(GetCurrentProcess(),h,GetCurrentProcess(),&t->process,0,FALSE,DUPLICATE_SAME_ACCESS))
        error=GetLastError();
    return unlock(p,error);
}
DWORD OpenNtBaseReservationClaimWorkerKind(Pool *p,DWORD pid,DWORD gen,uint64_t *id,ULONG *task,
    HANDLE *console,Kind *kind,DWORD *type,HANDLE *process)
{
    *process=NULL;
    if(!type || !gen || !pid)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&p->lock);
    for(Ticket *t=p->head;t;t=t->next){
        if(!t->process || GetProcessId(t->process)!=pid || WaitForSingleObject(t->process,0)!=WAIT_TIMEOUT)continue;
        if(t->claimant)return unlock(p,ERROR_ALREADY_EXISTS);
        DWORD error=duplicate_process(t->process,process);
        if(error)return unlock(p,error);
        t->claimant=gen;
        *id=t->id;*task=t->task;*console=t->console;*kind=t->kind;*type=t->type;
        return unlock(p,0);
    }
    return unlock(p,ERROR_NOT_FOUND);
}
DWORD OpenNtBaseReservationRetainNativeWorker(Pool *p,uint64_t id,DWORD pid,DWORD gen,Kind *kind,DWORD *type,HANDLE *h)
{
    *h=NULL;
    EnterCriticalSection(&p->lock);
    Ticket *t=*slot(p,id);
    DWORD error=owner(t,pid,gen);
    if(!error && kind && t->kind<OPENNT_BASE_WORKER_NATIVE)error=ERROR_ACCESS_DENIED;
    if(!error)error=duplicate_process(t->process,h);
    if(!error && kind){*kind=t->kind;*type=t->type;}
    return unlock(p,error);
}
DWORD OpenNtBaseReservationRetainWorker(Pool *p,uint64_t id,DWORD pid,DWORD gen,HANDLE *h)
{
    return OpenNtBaseReservationRetainNativeWorker(p,id,pid,gen,NULL,NULL,h);
}
compat_server_base_receipt_route OpenNtBaseReservationBorrowStreams(Pool *p,uint64_t id)
{
    EnterCriticalSection(&p->lock);
    Ticket *t=*slot(p,id);
    compat_server_base_receipt_route r={&p->lock,t?&t->files:NULL};
    LeaveCriticalSection(&p->lock);
    return r;
}
DWORD OpenNtBaseReservationResolveStream(Pool *p,uint64_t id,uint32_t key,HANDLE *h)
{
    EnterCriticalSection(&p->lock);
    Ticket *t=*slot(p,id);
    *h=NULL;
    return unlock(p,t?compat_base_broker_vdm_receipt_take(&t->files,t->generation,key,COMPAT_BASE_BROKER_VDM_STDIN,h):ERROR_NOT_FOUND);
}
static void discard(Ticket **link)
{
    Ticket *t=*link;
    *link=t->next;
    compat_base_broker_vdm_receipts_drain(&t->files);
    if(t->process)CloseHandle(t->process);
    free(t);
}
DWORD OpenNtBaseReservationRelease(Pool *p,uint64_t id,DWORD pid,DWORD gen)
{
    EnterCriticalSection(&p->lock);
    Ticket **link=slot(p,id);
    DWORD error=owner(*link,pid,gen);
    if(!error)discard(link);
    return unlock(p,error);
}
DWORD OpenNtBaseReservationReleaseWorker(Pool *p,uint64_t id,DWORD pid,DWORD gen)
{
    EnterCriticalSection(&p->lock);
    Ticket **link=slot(p,id);
    if(!*link)return unlock(p,ERROR_NOT_FOUND);
    if(!gen || (*link)->claimant!=gen || GetProcessId((*link)->process)!=pid)
        return unlock(p,ERROR_ACCESS_DENIED);
    discard(link);
    return unlock(p,0);
}
BOOL OpenNtBaseReservationAbandon(Pool *p,uint64_t id)
{
    EnterCriticalSection(&p->lock);
    Ticket *t=*slot(p,id);
    if(t && !t->claimant && t->process)TerminateProcess(t->process,ERROR_CANCELLED);
    return unlock(p,t && t->claimant);
}
void OpenNtBaseReservationCollectAbandoned(Pool *p,uint64_t id)
{
    EnterCriticalSection(&p->lock);
    Ticket **link=slot(p,id);
    if(*link && !(*link)->claimant)discard(link);
    LeaveCriticalSection(&p->lock);
}
