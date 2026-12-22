/* The launcher's reservation pins a process object until its authenticated
 * worker claims it. The reservation lock also protects borrowed XP streams. */
#include <base_reservation.h>
#include "compat/include/vdm_receipt.h"

typedef struct {
    LIST_ENTRY link;
    uint64_t id;
    DWORD launcher,process,claim;
    HANDLE console,worker;
    ULONG task;
    OPENNT_BASE_WORKER_KIND kind;
    DWORD native_type;
    BOOL abandoned;
    broker_vdm_receipts streams; /* generation belongs to the launcher */
} reservation;

struct OPENNT_BASE_RESERVATIONS {
    CRITICAL_SECTION lock;
    LIST_ENTRY list;
    uint64_t issued;
};

BOOL OpenNtBaseReservationsInitialize(OPENNT_BASE_RESERVATIONS **output)
{
    if (!output) return FALSE;
    *output=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(**output));
    if (!*output) { SetLastError(ERROR_NOT_ENOUGH_MEMORY);return FALSE; }
    InitializeCriticalSection(&(*output)->lock);
    InitializeListHead(&(*output)->list);
    return TRUE;
}

BOOL OpenNtBaseReservationsIsEmpty(OPENNT_BASE_RESERVATIONS *state)
{
    if (!state) return FALSE;
    EnterCriticalSection(&state->lock);
    BOOL empty=IsListEmpty(&state->list);
    LeaveCriticalSection(&state->lock);
    return empty;
}

BOOL OpenNtBaseReservationsDestroy(OPENNT_BASE_RESERVATIONS *state)
{
    if (!OpenNtBaseReservationsIsEmpty(state)) {
        SetLastError(state ? ERROR_BUSY : ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    DeleteCriticalSection(&state->lock);
    return HeapFree(GetProcessHeap(),0,state);
}

static reservation *lookup(OPENNT_BASE_RESERVATIONS *state,uint64_t id)
{
    for (LIST_ENTRY *p=state->list.Flink;p!=&state->list;p=p->Flink) {
        reservation *r=CONTAINING_RECORD(p,reservation,link);
        if (r->id==id) return r;
    }
    return NULL;
}

static DWORD check_launcher(reservation *r,DWORD pid,DWORD generation)
{
    if (!r) return ERROR_NOT_FOUND;
    return r->launcher==pid && r->streams.generation==generation ? ERROR_SUCCESS : ERROR_ACCESS_DENIED;
}

DWORD OpenNtBaseReservationCreate(OPENNT_BASE_RESERVATIONS *state,DWORD pid,DWORD generation,
    ULONG task,HANDLE console,BOOL wow,uint64_t *id)
{
    return OpenNtBaseReservationCreateKind(state,pid,generation,task,console,
        wow ? OPENNT_BASE_WORKER_WOW : OPENNT_BASE_WORKER_DOS,0,id);
}

DWORD OpenNtBaseReservationCreateKind(OPENNT_BASE_RESERVATIONS *state,DWORD pid,DWORD generation,
    ULONG task,HANDLE console,OPENNT_BASE_WORKER_KIND kind,DWORD type,uint64_t *id)
{
    if (!state || !pid || !generation || !id || kind<OPENNT_BASE_WORKER_DOS ||
        kind>OPENNT_BASE_WORKER_NATIVE_GUI_LAUNCHER ||
        (!console && kind!=OPENNT_BASE_WORKER_WOW && kind!=OPENNT_BASE_WORKER_NATIVE_GUI_LAUNCHER) ||
        ((kind==OPENNT_BASE_WORKER_NATIVE || kind==OPENNT_BASE_WORKER_NATIVE_GUI_LAUNCHER) !=
            OpenNtBaseNativeLaunchTypeIsValid(type))) return ERROR_INVALID_PARAMETER;
    *id=0;
    DWORD error=ERROR_SUCCESS;
    EnterCriticalSection(&state->lock);
    /* Reserve before CreateProcess. XP owns DOS/WOW cardinality. */
    if (kind==OPENNT_BASE_WORKER_NATIVE) {
        for (LIST_ENTRY *p=state->list.Flink;p!=&state->list;p=p->Flink) {
            reservation *other=CONTAINING_RECORD(p,reservation,link);
            if (other->kind==kind && other->console==console) { error=ERROR_ALREADY_EXISTS;goto done; }
        }
    }
    if (state->issued==UINT64_MAX) { error=ERROR_ARITHMETIC_OVERFLOW;goto done; }
    reservation *r=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*r));
    if (!r) { error=ERROR_NOT_ENOUGH_MEMORY;goto done; }
    error=broker_vdm_receipts_initialize(&r->streams,generation);
    if (error) { HeapFree(GetProcessHeap(),0,r);goto done; }
    r->launcher=pid;r->console=console;r->task=task;
    r->kind=kind;r->native_type=type;
    *id=r->id=++state->issued;
    InsertTailList(&state->list,&r->link);
done:
    LeaveCriticalSection(&state->lock);
    return error;
}

OPENNT_BASE_RECEIPT_ROUTE OpenNtBaseReservationBorrowStreams(OPENNT_BASE_RESERVATIONS *state,uint64_t id)
{
    OPENNT_BASE_RECEIPT_ROUTE route={0};
    if (!state || !id) return route;
    route.lock=&state->lock;
    EnterCriticalSection(route.lock);
    reservation *r=lookup(state,id);
    if (r) route.table=&r->streams;
    LeaveCriticalSection(route.lock);
    return route;
}

DWORD OpenNtBaseReservationResolveStream(OPENNT_BASE_RESERVATIONS *state,uint64_t id,
    uint32_t receipt,HANDLE *stream)
{
    if (!state || !id || !receipt || !stream) return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&state->lock);
    reservation *r=lookup(state,id);
    DWORD error=r ? broker_vdm_receipt_take(&r->streams,r->streams.generation,
        receipt,BROKER_VDM_STDIN,stream) : ERROR_NOT_FOUND;
    LeaveCriticalSection(&state->lock);
    return error;
}

static DWORD retain_live_process(HANDLE process,HANDLE *output)
{
    if (!process || WaitForSingleObject(process,0)!=WAIT_TIMEOUT) return ERROR_PROCESS_ABORTED;
    HANDLE copy;
    if (!DuplicateHandle(GetCurrentProcess(),process,GetCurrentProcess(),&copy,0,FALSE,DUPLICATE_SAME_ACCESS))
        return GetLastError();
    *output=copy;
    return ERROR_SUCCESS;
}

DWORD OpenNtBaseReservationPrepareWorker(OPENNT_BASE_RESERVATIONS *state,uint64_t id,
    DWORD pid,DWORD generation,HANDLE worker)
{
    if (!state || !id || !pid || !generation || !worker) return ERROR_INVALID_PARAMETER;
    DWORD process=GetProcessId(worker);
    if (!process || WaitForSingleObject(worker,0)!=WAIT_TIMEOUT) return ERROR_PROCESS_ABORTED;
    EnterCriticalSection(&state->lock);
    reservation *r=lookup(state,id);
    DWORD error=check_launcher(r,pid,generation);
    if (!error) {
        if(r->worker)error=ERROR_ALREADY_EXISTS;
        else if(!DuplicateHandle(GetCurrentProcess(),worker,GetCurrentProcess(),&r->worker,0,FALSE,DUPLICATE_SAME_ACCESS))error=GetLastError();
        else r->process=process;
    }
    LeaveCriticalSection(&state->lock);
    return error;
}

DWORD OpenNtBaseReservationClaimWorkerKind(OPENNT_BASE_RESERVATIONS *state,DWORD pid,
    DWORD generation,uint64_t *id,ULONG *task,HANDLE *console,
    OPENNT_BASE_WORKER_KIND *kind,DWORD *type,HANDLE *worker)
{
    if (!state || !pid || !generation || !id || !task || !console || !kind || !type || !worker)
        return ERROR_INVALID_PARAMETER;
    *id=0;*task=0;*console=NULL;*kind=OPENNT_BASE_WORKER_DOS;*type=0;*worker=NULL;
    DWORD error=ERROR_NOT_FOUND;
    EnterCriticalSection(&state->lock);
    for (LIST_ENTRY *p=state->list.Flink;p!=&state->list;p=p->Flink) {
        reservation *r=CONTAINING_RECORD(p,reservation,link);
        if (r->process!=pid) continue;
        error=retain_live_process(r->worker,worker);
        if(!error && r->claim && r->claim!=generation) {
            CloseHandle(*worker);*worker=NULL;error=ERROR_ALREADY_EXISTS;
        }
        if (!error) {
            r->claim=generation;
            *id=r->id;*task=r->task;*console=r->console;*kind=r->kind;*type=r->native_type;
        }
        break;
    }
    LeaveCriticalSection(&state->lock);
    return error;
}

static DWORD retain(OPENNT_BASE_RESERVATIONS *state,uint64_t id,DWORD pid,DWORD generation,
    OPENNT_BASE_WORKER_KIND *kind,DWORD *type,HANDLE *worker)
{
    if (!state || !id || !pid || !generation || !worker) return ERROR_INVALID_PARAMETER;
    *worker=NULL;
    EnterCriticalSection(&state->lock);
    reservation *r=lookup(state,id);
    DWORD error=check_launcher(r,pid,generation);
    if (!error && kind && (!OpenNtBaseNativeLaunchTypeIsValid(r->native_type) ||
        (r->kind==OPENNT_BASE_WORKER_NATIVE)!=OpenNtBaseNativeLaunchTypeIsText(r->native_type)))
        error=ERROR_INVALID_STATE;
    if (!error) error=retain_live_process(r->worker,worker);
    if (!error && kind) { *kind=r->kind;*type=r->native_type; }
    LeaveCriticalSection(&state->lock);
    return error;
}

DWORD OpenNtBaseReservationRetainWorker(OPENNT_BASE_RESERVATIONS *state,uint64_t id,
    DWORD pid,DWORD generation,HANDLE *worker)
{
    return retain(state,id,pid,generation,NULL,NULL,worker);
}

DWORD OpenNtBaseReservationRetainNativeWorker(OPENNT_BASE_RESERVATIONS *state,uint64_t id,
    DWORD pid,DWORD generation,OPENNT_BASE_WORKER_KIND *kind,DWORD *type,HANDLE *worker)
{
    if (!kind || !type) return ERROR_INVALID_PARAMETER;
    *kind=OPENNT_BASE_WORKER_DOS;*type=0;
    return retain(state,id,pid,generation,kind,type,worker);
}

BOOL OpenNtBaseReservationAbandon(OPENNT_BASE_RESERVATIONS *state,uint64_t id)
{
    EnterCriticalSection(&state->lock);
    reservation *r=lookup(state,id);
    BOOL claimed=r && r->claim;
    if (r) {
        r->abandoned=TRUE;
        if (!claimed && r->worker) TerminateProcess(r->worker,ERROR_PROCESS_ABORTED);
    }
    LeaveCriticalSection(&state->lock);
    return claimed;
}

static void discard(reservation *r)
{
    RemoveEntryList(&r->link);
    broker_vdm_receipts_drain(&r->streams);
    if (r->worker) CloseHandle(r->worker);
    HeapFree(GetProcessHeap(),0,r);
}

void OpenNtBaseReservationCollectAbandoned(OPENNT_BASE_RESERVATIONS *state,uint64_t id)
{
    EnterCriticalSection(&state->lock);
    reservation *r=lookup(state,id);
    if (r && r->abandoned && r->worker && WaitForSingleObject(r->worker,0)==WAIT_OBJECT_0) discard(r);
    LeaveCriticalSection(&state->lock);
}

static DWORD release(OPENNT_BASE_RESERVATIONS *state,uint64_t id,DWORD pid,DWORD generation,BOOL worker)
{
    if (!state || !id || !pid || !generation) return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&state->lock);
    reservation *r=lookup(state,id);
    DWORD error=ERROR_NOT_FOUND;
    if (r) {
        if (!worker) error=check_launcher(r,pid,generation);
        else error=r->process==pid && r->claim==generation ? ERROR_SUCCESS : ERROR_ACCESS_DENIED;
        if (!error) discard(r);
    }
    LeaveCriticalSection(&state->lock);
    return error;
}

DWORD OpenNtBaseReservationRelease(OPENNT_BASE_RESERVATIONS *state,uint64_t id,DWORD pid,DWORD generation)
{
    return release(state,id,pid,generation,FALSE);
}

DWORD OpenNtBaseReservationReleaseWorker(OPENNT_BASE_RESERVATIONS *state,uint64_t id,DWORD pid,DWORD generation)
{
    return release(state,id,pid,generation,TRUE);
}
