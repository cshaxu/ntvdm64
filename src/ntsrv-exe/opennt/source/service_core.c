#include <service_internal.h>
#include <stdlib.h>

Service *OpenNtBaseServiceStart(void)
{
    Service *s=calloc(1,sizeof(*s));
    if(!s)return NULL;
    s->compare_handles=(SERVICE_COMPARE_HANDLES)GetProcAddress(GetModuleHandleW(L"kernelbase.dll"),"CompareObjectHandles");
    if(!s->compare_handles || !compat_base_process_logon(GetCurrentProcess(),&s->interactive.luid))goto fail;
    s->frontend_lifetime_changed=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(!s->frontend_lifetime_changed || !OpenNtBaseReservationsInitialize(&s->reservations) ||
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
    if(s->reservations)OpenNtBaseReservationsDestroy(s->reservations);
    if(s->frontend_lifetime_changed)CloseHandle(s->frontend_lifetime_changed);
    free(s);
    return NULL;
}
BOOL OpenNtBaseServiceIsEmpty(Service *s)
{
    EnterCriticalSection(&s->lock);
    service_prune_gui_records(s);
    BOOL empty=IsListEmpty(&s->connections) && IsListEmpty(&s->worker_watches) &&
        IsListEmpty(&s->gui_records) && OpenNtBaseReservationsIsEmpty(s->reservations);
    LeaveCriticalSection(&s->lock);
    return empty;
}
BOOL OpenNtBaseServiceStop(Service *s)
{
    if(!OpenNtBaseServiceIsEmpty(s)){SetLastError(ERROR_BUSY);return FALSE;}
    service_observation_stop(s);
    while(!IsListEmpty(&s->frontend_routes))
        service_delete_frontend(CONTAINING_RECORD(s->frontend_routes.Flink,OPENNT_FRONTEND_ROUTE,link));
    compat_base_destroy_process_registry(&s->registry);
    OpenNtBaseReservationsDestroy(s->reservations);
    DeleteCriticalSection(&BaseSrvDOSCriticalSection);
    DeleteCriticalSection(&BaseSrvWOWCriticalSection);
    DeleteCriticalSection(&s->lock);
    CloseHandle(s->frontend_lifetime_changed);
    free(s);
    return TRUE;
}
BOOL OpenNtBaseServiceConfigureEmptyNotify(Service *s,OPENNT_BASE_EMPTY_NOTIFY fn,void *arg)
{
    EnterCriticalSection(&s->lock);
    s->empty_notify=fn;s->empty_notify_context=arg;
    LeaveCriticalSection(&s->lock);
    return TRUE;
}
BOOL OpenNtBaseServicePeer(Peer *p,DWORD pid,DWORD gen)
{
    return p && !p->retired && gen && gen==p->process.SequenceNumber &&
        pid==HandleToULong(p->process.ClientId.UniqueProcess);
}
DWORD OpenNtBaseServiceRetainPeer(Peer *p,DWORD pid,DWORD gen,HANDLE *h)
{
    *h=NULL;
    if(!OpenNtBaseServicePeer(p,pid,gen))return ERROR_ACCESS_DENIED;
    return compat_base_retain_registered_process(&p->service->registry,pid,gen,h)?0:GetLastError();
}
DWORD service_allocate_console(Service *s,HANDLE *out)
{
    if(s->next_console>=0x3ffffffe)return ERROR_ARITHMETIC_OVERFLOW;
    *out=ULongToHandle(++s->next_console<<2);
    return 0;
}
DWORD OpenNtBaseServiceConnect(Service *s,HANDLE process,Peer **result,DWORD *generation)
{
    *result=NULL;*generation=0;
    Peer *p=calloc(1,sizeof(*p));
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
        service_prune_cancelled_frontends(s);
        error=watch_claim(p);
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
DWORD OpenNtBaseServiceDisconnect(Peer *p)
{
    Service *s=p->service;
    EnterCriticalSection(&s->lock);
    if(p->retired){LeaveCriticalSection(&s->lock);return ERROR_INVALID_HANDLE;}
    p->retired=TRUE;
    RemoveEntryList(&p->service_link);
    service_detach_host(p);
    service_clear_pending_win32record(p);
    service_clear_win32records(p);
    release_vdm(p);
    if(p->worker_io_release)CloseHandle(p->worker_io_release);
    compat_base_broker_vdm_receipts_drain(&p->streams);
    compat_base_remove_process(&s->registry,&p->process);
    service_signal_worker_states(s);
    LeaveCriticalSection(&s->lock);
    free(p);
    return 0;
}
