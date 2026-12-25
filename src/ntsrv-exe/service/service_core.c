#include <service_internal.h>
#include <stdlib.h>

ntsrv_exe_service_t *ntsrv_exe_base_service_start(void)
{
    ntsrv_exe_service_t *s=calloc(1,sizeof(*s));
    if(!s)return NULL;
    s->compare_handles=(ntsrv_exe_service_compare_handles)GetProcAddress(GetModuleHandleW(L"kernelbase.dll"),"CompareObjectHandles");
    if(!s->compare_handles || !compat_base_process_logon(GetCurrentProcess(),&s->interactive.luid))goto fail;
    s->frontend_lifetime_changed=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(!s->frontend_lifetime_changed || !ntsrv_exe_base_reservations_initialize(&s->reservations) ||
       !compat_base_initialize_process_registry(&s->registry))goto fail;
    InitializeCriticalSection(&s->lock);
    InitializeConditionVariable(&s->frontend_changed);
    LIST_ENTRY *lists[]={&s->connections,&s->observations,&s->frontend_instances,
        &s->worker_watches,&s->frontend_routes,&s->console_contexts,&s->gui_records};
    for(unsigned i=0;i<ARRAYSIZE(lists);i++)InitializeListHead(lists[i]);
    GetSystemTimeAsFileTime((FILETIME *)&s->management_epoch);
    BaseSrvVDMInit();
    return s;
fail:
    if(s->reservations)ntsrv_exe_base_reservations_destroy(s->reservations);
    if(s->frontend_lifetime_changed)CloseHandle(s->frontend_lifetime_changed);
    free(s);
    return NULL;
}
BOOL ntsrv_exe_base_service_is_empty(ntsrv_exe_service_t *s)
{
    EnterCriticalSection(&s->lock);
    ntsrv_exe_service_prune_gui_records(s);
    BOOL empty=IsListEmpty(&s->connections) && IsListEmpty(&s->worker_watches) &&
        IsListEmpty(&s->gui_records) && ntsrv_exe_base_reservations_is_empty(s->reservations);
    LeaveCriticalSection(&s->lock);
    return empty;
}
BOOL ntsrv_exe_base_service_stop(ntsrv_exe_service_t *s)
{
    if(!ntsrv_exe_base_service_is_empty(s)){SetLastError(ERROR_BUSY);return FALSE;}
    ntsrv_exe_service_observation_stop(s);
    while(!IsListEmpty(&s->frontend_routes))
        ntsrv_exe_service_delete_frontend(CONTAINING_RECORD(s->frontend_routes.Flink,ntsrv_exe_frontend_route,link));
    compat_base_destroy_process_registry(&s->registry);
    ntsrv_exe_base_reservations_destroy(s->reservations);
    DeleteCriticalSection(&BaseSrvDOSCriticalSection);
    DeleteCriticalSection(&BaseSrvWOWCriticalSection);
    DeleteCriticalSection(&s->lock);
    CloseHandle(s->frontend_lifetime_changed);
    free(s);
    return TRUE;
}
BOOL ntsrv_exe_base_service_configure_empty_notify(ntsrv_exe_service_t *s,ntsrv_exe_base_empty_notify fn,void *arg)
{
    EnterCriticalSection(&s->lock);
    s->empty_notify=fn;s->empty_notify_context=arg;
    LeaveCriticalSection(&s->lock);
    return TRUE;
}
BOOL ntsrv_exe_base_service_peer(ntsrv_exe_peer_t *p,DWORD pid,DWORD gen)
{
    return p && !p->retired && gen && gen==p->process.SequenceNumber &&
        pid==HandleToULong(p->process.ClientId.UniqueProcess);
}
DWORD ntsrv_exe_base_service_retain_peer(ntsrv_exe_peer_t *p,DWORD pid,DWORD gen,HANDLE *h)
{
    *h=NULL;
    if(!ntsrv_exe_base_service_peer(p,pid,gen))return ERROR_ACCESS_DENIED;
    return compat_base_retain_registered_process(&p->service->registry,pid,gen,h)?0:GetLastError();
}
DWORD ntsrv_exe_service_allocate_console(ntsrv_exe_service_t *s,HANDLE *out)
{
    if(s->next_console>=0x3ffffffe)return ERROR_ARITHMETIC_OVERFLOW;
    *out=ULongToHandle(++s->next_console<<2);
    return 0;
}
DWORD ntsrv_exe_base_service_connect(ntsrv_exe_service_t *s,HANDLE process,ntsrv_exe_peer_t **result,DWORD *generation)
{
    *result=NULL;*generation=0;
    ntsrv_exe_peer_t *p=calloc(1,sizeof(*p));
    if(!p)return ERROR_NOT_ENOUGH_MEMORY;
    p->service=s;
    p->frontend.owner=p;
    InitializeListHead(&p->win32records);
    InitializeListHead(&p->frontend.instance_link);
    EnterCriticalSection(&s->lock);
    DWORD error=0;
    if(!compat_base_register_process(&s->registry,&p->process,process))error=GetLastError();
    else{
        compat_base_broker_vdm_receipts_initialize(&p->streams,p->process.SequenceNumber);
        ntsrv_exe_service_prune_cancelled_frontends(s);
        error=ntsrv_exe_watch_claim(p);
        if(!error){
            InsertTailList(&s->connections,&p->service_link);
            *result=p;*generation=p->process.SequenceNumber;
            WakeAllConditionVariable(&s->frontend_changed);
        }else compat_base_remove_process(&s->registry,&p->process);
    }
    LeaveCriticalSection(&s->lock);
    if(error)free(p);
    return error;
}
DWORD ntsrv_exe_base_service_disconnect(ntsrv_exe_peer_t *p)
{
    ntsrv_exe_service_t *s=p->service;
    EnterCriticalSection(&s->lock);
    if(p->retired){LeaveCriticalSection(&s->lock);return ERROR_INVALID_HANDLE;}
    p->retired=TRUE;
    RemoveEntryList(&p->service_link);
    ntsrv_exe_service_detach_host(p);
    ntsrv_exe_service_clear_pending_win32record(p);
    ntsrv_exe_service_clear_win32records(p);
    ntsrv_exe_release_vdm(p);
    if(p->worker_io_release)CloseHandle(p->worker_io_release);
    compat_base_broker_vdm_receipts_drain(&p->streams);
    compat_base_remove_process(&s->registry,&p->process);
    ntsrv_exe_service_signal_worker_states(s);
    LeaveCriticalSection(&s->lock);
    free(p);
    return 0;
}
