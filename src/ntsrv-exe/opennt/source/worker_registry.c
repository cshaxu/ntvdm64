#include <service_internal.h>

Watch *service_find_worker_watch(Service *s,DWORD generation)
{
    for(LIST_ENTRY *l=s->worker_watches.Flink;l!=&s->worker_watches;l=l->Flink){
        Watch *w=CONTAINING_RECORD(l,Watch,link);
        if(w->process.SequenceNumber==generation)return w;
    }
    return NULL;
}
void service_signal_worker_states(Service *s)
{
    WakeAllConditionVariable(&s->frontend_changed);
    SetEvent(s->frontend_lifetime_changed);

}
DWORD service_request_close(Watch *w,BOOL console)
{
    if(w->close_kind)return ERROR_NOT_READY;
    if(!SetEvent(console?w->console_close:w->shutdown))return GetLastError();
    w->close_kind=console?WORKER_CLOSE_CONSOLE:WORKER_CLOSE_WORKER;
    return 0;
}
DWORD OpenNtBaseServiceConnectionControls(Peer *p,DWORD pid,DWORD gen,HANDLE *quit,HANDLE *console,HANDLE *wow)
{
    *quit=*console=*wow=NULL;
    if(!OpenNtBaseServicePeer(p,pid,gen))return ERROR_ACCESS_DENIED;
    EnterCriticalSection(&p->service->lock);
    Watch *w=service_find_worker_watch(p->service,gen);
    DWORD error=0;
    if(w){
        HANDLE proc=GetCurrentProcess();
        if(!DuplicateHandle(proc,w->shutdown,proc,quit,SYNCHRONIZE,FALSE,0) ||
           !DuplicateHandle(proc,w->wow?w->wow_task_close:w->console_close,proc,w->wow?wow:console,SYNCHRONIZE,FALSE,0)){
            error=GetLastError();
            if(*quit)CloseHandle(*quit);
            *quit=NULL;
        }
    }
    LeaveCriticalSection(&p->service->lock);
    return error;
}
void service_free_worker_watch(Watch *w)
{
    service_clear_management_labels(w);
    service_release_frontend_association(w->frontend_association);
    HANDLE owned[]={w->shutdown,w->console_close,w->wow_task_close,w->process.ProcessHandle};
    for(unsigned i=0;i<ARRAYSIZE(owned);++i)if(owned[i])CloseHandle(owned[i]);
    HeapFree(GetProcessHeap(),0,w);
}
void CALLBACK service_worker_terminated(void *context,BOOLEAN timed)
{
    (void)timed;
    Watch *w=context;
    Service *s=w->service;
    DWORD gen=w->process.SequenceNumber;
    EnterCriticalSection(&s->lock);
    /* Registration publishes the wait under this lock. Never join our own callback. */
    UnregisterWaitEx(w->wait,NULL);
    uint64_t root=w->frontend_association?w->frontend_association->identity:0;
    RemoveEntryList(&w->link);
    Peer *peer=service_connection_by_generation(s,gen);
    if(peer && peer->native_worker)service_clear_win32records(peer);
    service_observation_dos_retire(s,gen);
    if(w->process.fVDM){
        service_preserve_parent_results(s,w->console,w->wow,TRUE);
        BaseSrvCleanupVDMResources(&w->process);
    }
    if(w->reservation)OpenNtBaseReservationReleaseWorker(s->reservations,w->reservation,
        HandleToULong(w->process.ClientId.UniqueProcess),gen);
    service_prune_cancelled_frontends(s);
    service_free_worker_watch(w);
    if(root)service_advance_terminal_root_retire(s,root);
    if(s->empty_notify)s->empty_notify(s->empty_notify_context);
    service_signal_frontend_states(s);
    service_signal_worker_states(s);
    LeaveCriticalSection(&s->lock);
}
static DWORD observe_worker(Peer *p,Watch *w)
{
    Service *s=p->service;
    FILETIME ignored;
    GetProcessTimes(w->process.ProcessHandle,&w->started,&ignored,&ignored,&ignored);
    InitializeListHead(&w->management_labels);
    InitializeListHead(&w->wow_task_closes);
    service_capture_initial_management_labels(w);
    HANDLE *events[]={&w->shutdown,&w->console_close,&w->wow_task_close};
    for(unsigned i=0;i<ARRAYSIZE(events);i++)
        if(!(*events[i]=CreateEventW(NULL,TRUE,FALSE,NULL)))return GetLastError();
    p->worker_io_release=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(!p->worker_io_release)return GetLastError();
    for(LIST_ENTRY *l=s->frontend_routes.Flink;l!=&s->frontend_routes;l=l->Flink){
        OPENNT_FRONTEND_ROUTE *r=CONTAINING_RECORD(l,OPENNT_FRONTEND_ROUTE,link);
        if(r->worker && s->compare_handles(r->worker,w->process.ProcessHandle)){
            DWORD error=r->root?service_bind_frontend_watch(w,r->root):service_request_close(w,TRUE);
            if(error)return error;
            break;
        }
    }
    if(w->kind==OPENNT_BASE_WORKER_NATIVE && !w->frontend_association && !w->close_kind){
        Peer *root;
        SERVICE_EACH_CONNECTION(root,s)if(root->frontend.registered && root->console==w->console)
            {
                DWORD bind_error=service_bind_frontend_watch(w,&root->frontend);
                if(bind_error)return bind_error;
                break;
            }
    }
    if(!RegisterWaitForSingleObject(&w->wait,w->process.ProcessHandle,service_worker_terminated,w,
        INFINITE,WT_EXECUTEONLYONCE))return GetLastError();
    InsertTailList(&s->worker_watches,&w->link);
    return 0;
}
DWORD watch_claim(Peer *p)
{
    Service *s=p->service;
    DWORD pid=HandleToULong(p->process.ClientId.UniqueProcess),gen=p->process.SequenceNumber;
    HANDLE process=NULL;
    DWORD error=OpenNtBaseReservationClaimWorkerKind(s->reservations,pid,gen,&p->reservation,&p->task,
        &p->console,&p->reservation_kind,&p->native_request_type,&process);
    if(error)return error==ERROR_NOT_FOUND?0:error;
    p->registered_worker=p->reservation_kind<OPENNT_BASE_WORKER_NATIVE;
    p->native_worker=p->reservation_kind>=OPENNT_BASE_WORKER_NATIVE;
    p->native_gui_launcher=p->reservation_kind==OPENNT_BASE_WORKER_NATIVE_GUI_LAUNCHER;
    p->wow=p->reservation_kind==OPENNT_BASE_WORKER_WOW;
    p->process.fVDM=!p->native_worker;
    Watch *w=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*w));
    if(!w){CloseHandle(process);error=ERROR_NOT_ENOUGH_MEMORY;}
    else{
        w->process=p->process;w->process.ProcessHandle=process;
        w->service=s;w->console=p->console;w->wow=p->wow;w->reservation=p->reservation;
        w->kind=p->reservation_kind;w->native_gui_launcher=p->native_gui_launcher;
        w->native_launch_type=p->native_request_type;
        if(p->process.fVDM){
            compat_base_registry_ref *prev=compat_base_bind_process_registry(&s->registry);
            NTSTATUS rc=BaseSrvUpdateVDMSequenceNumber(p->wow?BINARY_TYPE_WIN16:BINARY_TYPE_DOS,
                p->console,p->task,p->process.ClientId.UniqueProcess);
            compat_base_bind_process_registry(prev);
            if(rc)error=RtlNtStatusToDosError(rc);
        }
        if(!error){
            Peer *launcher;
            SERVICE_EACH_CONNECTION(launcher,s)if(launcher->reservation==p->reservation){
                Peer *root=service_connection_by_generation(s,launcher->execution_worker_generation);
                Frontend *f=service_frontend_by_identity(s,launcher->retained_frontend_root);
                error=service_copy_execution_console_members(p,root?root:f?f->owner:launcher);
                break;
            }
            if(error){
                if(p->process.fVDM)BaseSrvCleanupVDMResources(&p->process);
                CloseHandle(process);HeapFree(GetProcessHeap(),0,w);
                goto failed;
            }
            error=observe_worker(p,w);
            if(!error)return 0;
            service_release_console_identities(p);
            if(p->worker_io_release)CloseHandle(p->worker_io_release);
            if(p->process.fVDM)BaseSrvCleanupVDMResources(&p->process);
            service_free_worker_watch(w);
        }else{CloseHandle(process);HeapFree(GetProcessHeap(),0,w);}
    }
failed:
    OpenNtBaseReservationReleaseWorker(s->reservations,p->reservation,pid,gen);
    service_signal_worker_states(s);
    return error;
}
