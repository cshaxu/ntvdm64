#include <service_internal.h>

ntsrv_exe_watch_t *ntsrv_exe_service_find_worker_watch(ntsrv_exe_service_t *s,DWORD generation)
{
    for(LIST_ENTRY *l=s->worker_watches.Flink;l!=&s->worker_watches;l=l->Flink){
        ntsrv_exe_watch_t *w=CONTAINING_RECORD(l,ntsrv_exe_watch_t,link);
        if(w->process.SequenceNumber==generation)return w;
    }
    return NULL;
}
void ntsrv_exe_service_signal_worker_states(ntsrv_exe_service_t *s)
{
    WakeAllConditionVariable(&s->frontend_changed);
    SetEvent(s->frontend_lifetime_changed);

}
DWORD ntsrv_exe_service_request_close(ntsrv_exe_watch_t *w,BOOL console)
{
    if(w->close_kind)return ERROR_NOT_READY;
    if(!SetEvent(console?w->console_close:w->shutdown))return GetLastError();
    w->close_kind=console?NTSRV_EXE_WORKER_CLOSE_CONSOLE:NTSRV_EXE_WORKER_CLOSE_WORKER;
    return 0;
}
DWORD ntsrv_exe_base_service_connection_controls(ntsrv_exe_peer_t *p,DWORD pid,DWORD gen,HANDLE *quit,HANDLE *console,HANDLE *wow)
{
    *quit=*console=*wow=NULL;
    if(!ntsrv_exe_base_service_peer(p,pid,gen))return ERROR_ACCESS_DENIED;
    EnterCriticalSection(&p->service->lock);
    ntsrv_exe_watch_t *w=ntsrv_exe_service_find_worker_watch(p->service,gen);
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
void ntsrv_exe_service_free_worker_watch(ntsrv_exe_watch_t *w)
{
    ntsrv_exe_service_clear_management_labels(w);
    ntsrv_exe_service_release_frontend_association(w->frontend_association);
    HANDLE owned[]={w->shutdown,w->console_close,w->wow_task_close,w->process.ProcessHandle};
    for(unsigned i=0;i<ARRAYSIZE(owned);++i)if(owned[i])CloseHandle(owned[i]);
    HeapFree(GetProcessHeap(),0,w);
}
void CALLBACK ntsrv_exe_service_worker_terminated(void *context,BOOLEAN timed)
{
    (void)timed;
    ntsrv_exe_watch_t *w=context;
    ntsrv_exe_service_t *s=w->service;
    DWORD gen=w->process.SequenceNumber;
    EnterCriticalSection(&s->lock);
    /* Registration publishes the wait under this lock. Never join our own callback. */
    UnregisterWaitEx(w->wait,NULL);
    uint64_t root=w->frontend_association?w->frontend_association->identity:0;
    RemoveEntryList(&w->link);
    ntsrv_exe_peer_t *peer=ntsrv_exe_service_connection_by_generation(s,gen);
    if(peer && peer->native_worker)ntsrv_exe_service_clear_win32records(peer);
    ntsrv_exe_service_observation_dos_retire(s,gen);
    if(w->process.fVDM){
        ntsrv_exe_service_preserve_parent_results(s,w->console,w->wow,TRUE);
        BaseSrvCleanupVDMResources(&w->process);
    }
    if(w->reservation)ntsrv_exe_base_reservation_release_worker(s->reservations,w->reservation,
        HandleToULong(w->process.ClientId.UniqueProcess),gen);
    ntsrv_exe_service_prune_cancelled_frontends(s);
    ntsrv_exe_service_free_worker_watch(w);
    if(root)ntsrv_exe_service_advance_terminal_root_retire(s,root);
    if(s->empty_notify)s->empty_notify(s->empty_notify_context);
    ntsrv_exe_service_signal_frontend_states(s);
    ntsrv_exe_service_signal_worker_states(s);
    LeaveCriticalSection(&s->lock);
}
static DWORD ntsrv_exe_observe_worker(ntsrv_exe_peer_t *p,ntsrv_exe_watch_t *w)
{
    ntsrv_exe_service_t *s=p->service;
    FILETIME ignored;
    GetProcessTimes(w->process.ProcessHandle,&w->started,&ignored,&ignored,&ignored);
    InitializeListHead(&w->management_labels);
    InitializeListHead(&w->wow_task_closes);
    ntsrv_exe_service_capture_initial_management_labels(w);
    HANDLE *events[]={&w->shutdown,&w->console_close,&w->wow_task_close};
    for(unsigned i=0;i<ARRAYSIZE(events);i++)
        if(!(*events[i]=CreateEventW(NULL,TRUE,FALSE,NULL)))return GetLastError();
    p->worker_io_release=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(!p->worker_io_release)return GetLastError();
    for(LIST_ENTRY *l=s->frontend_routes.Flink;l!=&s->frontend_routes;l=l->Flink){
        ntsrv_exe_frontend_route *r=CONTAINING_RECORD(l,ntsrv_exe_frontend_route,link);
        if(r->worker && s->compare_handles(r->worker,w->process.ProcessHandle)){
            DWORD error=r->root?ntsrv_exe_service_bind_frontend_watch(w,r->root):ntsrv_exe_service_request_close(w,TRUE);
            if(error)return error;
            break;
        }
    }
    if(w->kind==NTSRV_EXE_BASE_WORKER_NATIVE && !w->frontend_association && !w->close_kind){
        ntsrv_exe_peer_t *root;
        NTSRV_EXE_SERVICE_EACH_CONNECTION(root,s)if(root->frontend.registered && root->console==w->console)
            {
                DWORD bind_error=ntsrv_exe_service_bind_frontend_watch(w,&root->frontend);
                if(bind_error)return bind_error;
                break;
            }
    }
    if(!RegisterWaitForSingleObject(&w->wait,w->process.ProcessHandle,ntsrv_exe_service_worker_terminated,w,
        INFINITE,WT_EXECUTEONLYONCE))return GetLastError();
    InsertTailList(&s->worker_watches,&w->link);
    return 0;
}
DWORD ntsrv_exe_watch_claim(ntsrv_exe_peer_t *p)
{
    ntsrv_exe_service_t *s=p->service;
    DWORD pid=HandleToULong(p->process.ClientId.UniqueProcess),gen=p->process.SequenceNumber;
    HANDLE process=NULL;
    DWORD error=ntsrv_exe_base_reservation_claim_worker_kind(s->reservations,pid,gen,&p->reservation,&p->task,
        &p->console,&p->reservation_kind,&p->native_request_type,&process);
    if(error)return error==ERROR_NOT_FOUND?0:error;
    p->registered_worker=p->reservation_kind<NTSRV_EXE_BASE_WORKER_NATIVE;
    p->native_worker=p->reservation_kind>=NTSRV_EXE_BASE_WORKER_NATIVE;
    p->native_gui_launcher=p->reservation_kind==NTSRV_EXE_BASE_WORKER_NATIVE_GUI_LAUNCHER;
    p->wow=p->reservation_kind==NTSRV_EXE_BASE_WORKER_WOW;
    p->process.fVDM=!p->native_worker;
    ntsrv_exe_watch_t *w=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*w));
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
            ntsrv_exe_peer_t *launcher;
            NTSRV_EXE_SERVICE_EACH_CONNECTION(launcher,s)if(launcher->reservation==p->reservation){
                ntsrv_exe_peer_t *root=ntsrv_exe_service_connection_by_generation(s,launcher->execution_worker_generation);
                ntsrv_exe_frontend_t *f=ntsrv_exe_service_frontend_by_identity(s,launcher->retained_frontend_root);
                error=ntsrv_exe_service_copy_execution_console_members(p,root?root:f?f->owner:launcher);
                break;
            }
            if(error){
                if(p->process.fVDM)BaseSrvCleanupVDMResources(&p->process);
                CloseHandle(process);HeapFree(GetProcessHeap(),0,w);
                goto failed;
            }
            error=ntsrv_exe_observe_worker(p,w);
            if(!error)return 0;
            ntsrv_exe_service_release_console_identities(p);
            if(p->worker_io_release)CloseHandle(p->worker_io_release);
            if(p->process.fVDM)BaseSrvCleanupVDMResources(&p->process);
            ntsrv_exe_service_free_worker_watch(w);
        }else{CloseHandle(process);HeapFree(GetProcessHeap(),0,w);}
    }
failed:
    ntsrv_exe_base_reservation_release_worker(s->reservations,p->reservation,pid,gen);
    ntsrv_exe_service_signal_worker_states(s);
    return error;
}
