/* RPC contexts own caller resources. Process watches outlive those contexts. */
#include <service_internal.h>
#include "lib-win32/handle/duplicate.h"

OPENNT_BASE_SERVICE *OpenNtBaseServiceStart(void)
{
    OPENNT_BASE_SERVICE *s=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*s));
    if(!s){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return NULL;}
    s->compare_handles=win32_handle_compare_provider();
    if(!s->compare_handles){SetLastError(ERROR_CALL_NOT_IMPLEMENTED);goto fail;}
    if(!OpenNtBaseProcessLogon(GetCurrentProcess(),&s->interactive.luid) ||
       !InitializeCriticalSectionEx(&s->lock,0,0))goto fail;
    s->frontend_lifetime_changed=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(!s->frontend_lifetime_changed)goto lock;
    if(!OpenNtBaseInitializeProcessRegistry(&s->registry))goto event;
    if(!OpenNtBaseReservationsInitialize(&s->reservations)) {
        OpenNtBaseDestroyProcessRegistry(&s->registry);
        goto event;
    }
    InitializeConditionVariable(&s->frontend_changed);
    LIST_ENTRY *lists[]={&s->connections,&s->retired_connections,&s->worker_watches,
        &s->frontend_routes,&s->frontend_instances,&s->console_contexts,&s->gui_records,&s->observations};
    for(unsigned i=0;i<ARRAYSIZE(lists);++i)InitializeListHead(lists[i]);
    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    s->management_epoch=(((uint64_t)now.dwHighDateTime<<32)|now.dwLowDateTime)^
        ((uint64_t)GetCurrentProcessId()<<17);
    if(!s->management_epoch)s->management_epoch=1;
    BaseSrvVDMInit();
    return s;
event:
    CloseHandle(s->frontend_lifetime_changed);
lock:
    DeleteCriticalSection(&s->lock);
fail:
    HeapFree(GetProcessHeap(),0,s);
    return NULL;
}

BOOL OpenNtBaseServiceConfigureEmptyNotify(OPENNT_BASE_SERVICE *service,
    OPENNT_BASE_EMPTY_NOTIFY notify,void *context)
{
    BOOL result=FALSE;
    if (!service || !notify) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    EnterCriticalSection(&service->lock);
    if (IsListEmpty(&service->connections) && IsListEmpty(&service->worker_watches)) {
        service->empty_notify=notify;
        service->empty_notify_context=context;
        result=TRUE;
    } else SetLastError(ERROR_BUSY);
    LeaveCriticalSection(&service->lock);
    return result;
}

/* Never join a callback while holding the service lock. */
static void release_context(OPENNT_BASE_CONNECTION *c)
{
    if(c->vdm_exit_watch)UnregisterWaitEx(c->vdm_exit_watch,INVALID_HANDLE_VALUE);
    if(c->frontend_exit_watch)UnregisterWaitEx(c->frontend_exit_watch,INVALID_HANDLE_VALUE);
    HANDLE owned[]={c->vdm_exit_process,c->frontend_exit_process,c->frontend.capability,
        c->frontend.native.restored,c->frontend.state_changed,c->worker_io_release,c->wow_start_event};
    for(unsigned i=0;i<ARRAYSIZE(owned);++i)if(owned[i])CloseHandle(owned[i]);
    service_release_console_identities(c);
    HeapFree(GetProcessHeap(),0,c);
}

BOOL OpenNtBaseServiceStop(OPENNT_BASE_SERVICE *service)
{
    LIST_ENTRY *entry;
    /* Transport has stopped and joined all calls/rundowns before stop. */
    if (!service || !IsListEmpty(&service->connections) || !IsListEmpty(&service->worker_watches) ||
        !IsListEmpty(&service->gui_records) ||
        !OpenNtBaseReservationsDestroy(service->reservations) ||
        !OpenNtBaseDestroyProcessRegistry(&service->registry)) return FALSE;
    /* A cancelled route may precede worker Connect, hence have no worker
     * exit watch. Calls and rundowns are joined; release its retained handles
     * without terminating a process or changing original DOS task policy. */
    while (!IsListEmpty(&service->frontend_routes))
        service_delete_frontend(CONTAINING_RECORD(service->frontend_routes.Flink,
            OPENNT_FRONTEND_ROUTE,link));
    while (!IsListEmpty(&service->console_contexts))
        service_delete_console_context(CONTAINING_RECORD(service->console_contexts.Flink,
            OPENNT_BASE_CONSOLE_CONTEXT,link));
    while (!IsListEmpty(&service->retired_connections)) {
        OPENNT_BASE_CONNECTION *connection;
        entry=RemoveHeadList(&service->retired_connections);
        connection=CONTAINING_RECORD(entry,OPENNT_BASE_CONNECTION,retired_link);
        service_release_frontend_instances(connection);
        release_context(connection);
    }
    service_observation_stop(service);
    CloseHandle(service->frontend_lifetime_changed);
    DeleteCriticalSection(&service->lock);
    return HeapFree(GetProcessHeap(),0,service);
}

/* An explicit grant always wins, even when its root is already draining. */
static OPENNT_FRONTEND_INSTANCE *resolve_root(OPENNT_BASE_WORKER_WATCH *w)
{
    OPENNT_BASE_SERVICE *s=w->service;
    LIST_ENTRY *head=&s->frontend_routes;
    for(LIST_ENTRY *it=head->Flink;it!=head;it=it->Flink) {
        OPENNT_FRONTEND_ROUTE *route=CONTAINING_RECORD(it,OPENNT_FRONTEND_ROUTE,link);
        if(!s->compare_handles(route->worker,w->process.ProcessHandle))continue;
        OPENNT_FRONTEND_INSTANCE *f=route->root;
        if(!f || f->closing || f->close_draining || f->terminal_retire) {
            w->close_kind=WORKER_CLOSE_CONSOLE;
            if(!f || !f->close_draining || f->embedded || f->native.close_returned ||
               WaitForSingleObject(f->owner->process.ProcessHandle,0)!=WAIT_TIMEOUT)
                SetEvent(w->console_close);
        }
        return f;
    }
    SERVICE_EACH_CONNECTION(c,s) {
        OPENNT_FRONTEND_INSTANCE *f=&c->frontend;
        if(f->capability && c->console_member_count && !f->closing && !f->close_draining &&
           !f->terminal_retire && service_root_console_matches(c,w->console) &&
           WaitForSingleObject(c->process.ProcessHandle,0)==WAIT_TIMEOUT)return f;
    }
    return NULL;
}

static DWORD publish_watch(OPENNT_BASE_CONNECTION *c,OPENNT_BASE_WORKER_WATCH *w)
{
    service_capture_initial_management_labels(w);
    if(!(w->shutdown=CreateEventW(NULL,TRUE,FALSE,NULL)) ||
       !(w->console_close=CreateEventW(NULL,TRUE,FALSE,NULL)) ||
       !(w->wow_task_close=CreateEventW(NULL,TRUE,FALSE,NULL)))return GetLastError();
    FILETIME ignored;
    if(!GetProcessTimes(w->process.ProcessHandle,&w->started,&ignored,&ignored,&ignored))
        ZeroMemory(&w->started,sizeof(w->started));
    if(!w->wow && w->console) {
        OPENNT_FRONTEND_INSTANCE *root=resolve_root(w);
        if(root) {
            DWORD error=root->embedded ? 0 : service_copy_execution_console_members(c,root->owner);
            if(!error)error=service_bind_frontend_watch(w,root);
            if(error)return error;
        }
    }
    if(!RegisterWaitForSingleObject(&w->wait,w->process.ProcessHandle,service_worker_terminated,
        w,INFINITE,WT_EXECUTEONLYONCE))return GetLastError();
    InsertTailList(&c->service->worker_watches,&w->link);
    return 0;
}

static DWORD bind_vdm(OPENNT_BASE_CONNECTION *c)
{
    if(c->wow) {
        DWORD error=service_allocate_console(c->service,&c->console);
        if(error)return error;
    }
    OPENNT_BASE_PROCESS_REGISTRY *previous=OpenNtBaseBindProcessRegistry(&c->service->registry);
    NTSTATUS status=BaseSrvUpdateVDMSequenceNumber(c->wow ? BINARY_TYPE_WIN16 : BINARY_TYPE_DOS,
        !c->wow && c->task ? NULL : c->console,c->task,c->process.ClientId.UniqueProcess);
    OpenNtBaseBindProcessRegistry(previous);
    return NT_SUCCESS(status) ? 0 : RtlNtStatusToDosError(status);
}

static DWORD claim_worker(OPENNT_BASE_CONNECTION *c)
{
    DWORD type=0;
    HANDLE process=NULL;
    DWORD error=OpenNtBaseReservationClaimWorkerKind(c->service->reservations,
        HandleToULong(c->process.ClientId.UniqueProcess),c->process.SequenceNumber,
        &c->reservation,&c->task,&c->console,&c->reservation_kind,&type,&process);
    if(error)return error==ERROR_NOT_FOUND ? 0 : error;
    c->wow=c->reservation_kind==OPENNT_BASE_WORKER_WOW;
    c->native_gui_launcher=c->reservation_kind==OPENNT_BASE_WORKER_NATIVE_GUI_LAUNCHER;
    c->native_worker=c->native_gui_launcher || c->reservation_kind==OPENNT_BASE_WORKER_NATIVE;
    c->process.fVDM=!c->native_worker;
    if(!c->native_worker && (error=bind_vdm(c))) {
        if(process)CloseHandle(process);
        return error;
    }
    OPENNT_BASE_WORKER_WATCH *w=process ? HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*w)) : NULL;
    if(w) {
        w->process.ProcessHandle=process;
        w->process.ClientId=c->process.ClientId;
        w->process.SequenceNumber=c->process.SequenceNumber;
        w->process.fVDM=c->process.fVDM;
        w->service=c->service;
        w->kind=c->reservation_kind;
        w->console=c->console;
        w->wow=c->wow;
        w->native_gui_launcher=c->native_gui_launcher;
        w->reservation=c->reservation;
        w->native_launch_type=type;
        InitializeListHead(&w->management_labels);
        InitializeListHead(&w->wow_task_closes);
        error=publish_watch(c,w);
        if(!error)return 0;
        service_release_frontend_association(w->frontend_association);
        service_free_worker_watch(w);
    } else {
        error=process ? ERROR_NOT_ENOUGH_MEMORY : ERROR_INVALID_HANDLE;
        if(process)CloseHandle(process);
    }
    if(!c->native_worker)BaseSrvCleanupVDMResources(&c->process);
    return error;
}

DWORD OpenNtBaseServiceConnect(OPENNT_BASE_SERVICE *s,HANDLE process,OPENNT_BASE_CONNECTION **out,DWORD *id)
{
    if(!s || !out || !id)return ERROR_INVALID_PARAMETER;
    *out=NULL;
    *id=0;
    OPENNT_BASE_CONNECTION *c=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*c));
    if(!c)return ERROR_NOT_ENOUGH_MEMORY;
    c->service=s;
    c->frontend.owner=c;
    InitializeListHead(&c->win32records);
    EnterCriticalSection(&s->lock);
    DWORD error;
    if(!OpenNtBaseRegisterProcess(&s->registry,&c->process,process))error=GetLastError();
    else {
        broker_vdm_receipts_initialize(&c->streams,c->process.SequenceNumber);
        error=claim_worker(c);
        if(error) {
            /* A rejected worker has no exit watch to release its claim. */
            if(c->reservation) {
                OpenNtBaseReservationReleaseWorker(s->reservations,c->reservation,
                    HandleToULong(c->process.ClientId.UniqueProcess),c->process.SequenceNumber);
                service_signal_worker_states(s);
            }
            OpenNtBaseRemoveProcess(&s->registry,&c->process);
        } else {
            service_prune_cancelled_frontends(s);
            InsertTailList(&s->connections,&c->service_link);
            if(c->reservation)service_signal_frontend_states(s);
            if(c->native_worker)service_signal_worker_states(s);
            *out=c;
            *id=c->process.SequenceNumber;
        }
    }
    LeaveCriticalSection(&s->lock);
    if(error)release_context(c);
    return error;
}

DWORD OpenNtBaseServiceDisconnect(OPENNT_BASE_CONNECTION *c)
{
    if(!c)return ERROR_INVALID_PARAMETER;
    OPENNT_BASE_SERVICE *s=c->service;
    EnterCriticalSection(&s->lock);
    c->vdm_exit_cancelled=TRUE;
    service_abandon_launch(c);
    if(c->retired)RemoveEntryList(&c->retired_link);
    else {
        if(!OpenNtBaseRemoveProcess(&s->registry,&c->process)) {
            DWORD error=GetLastError();
            LeaveCriticalSection(&s->lock);
            return error;
        }
        RemoveEntryList(&c->service_link);
        broker_vdm_receipts_drain(&c->streams);
        service_release_launcher_results(s,c->process.SequenceNumber);
    }
    service_clear_frontend(c);
    service_release_frontend_instances(c);
    service_clear_pending_win32record(c);
    service_clear_win32records(c);
    SERVICE_EACH_CONNECTION(root,s) {
        if(root->frontend.native.join_caller!=c)continue;
        root->frontend.native.join_caller=NULL;
        root->frontend.native.join_decision=-1;
        service_refresh_frontend_work(root);
    }
    WakeAllConditionVariable(&s->frontend_changed);
    LeaveCriticalSection(&s->lock);
    release_context(c);
    return 0;
}

BOOL OpenNtBaseServicePeer(OPENNT_BASE_CONNECTION *connection,DWORD pid,DWORD generation)
{
    if(!connection || !pid || !generation)return FALSE;
    /* Registration owns this handle until removal under the service lock.
     * Only a user that outlives the lock needs RetainPeer. */
    EnterCriticalSection(&connection->service->lock);
    PCSR_PROCESS p=&connection->process;
    BOOL live=!connection->retired && p->ProcessHandle &&
        HandleToULong(p->ClientId.UniqueProcess)==pid && p->SequenceNumber==generation &&
        WaitForSingleObject(p->ProcessHandle,0)==WAIT_TIMEOUT;
    LeaveCriticalSection(&connection->service->lock);
    return live;
}

DWORD OpenNtBaseServiceRetainPeer(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,HANDLE *output)
{
    DWORD error=0;
    if (!output) return ERROR_INVALID_PARAMETER;
    *output=NULL;
    if (!connection || !pid || !generation) return ERROR_ACCESS_DENIED;
    EnterCriticalSection(&connection->service->lock);
    if ((DWORD)(ULONG_PTR)connection->process.ClientId.UniqueProcess!=pid ||
        connection->process.SequenceNumber!=generation) error=ERROR_ACCESS_DENIED;
    else if (!OpenNtBaseRetainRegisteredProcess(&connection->service->registry,pid,generation,output))
        error=GetLastError();
    LeaveCriticalSection(&connection->service->lock);
    return error;
}
