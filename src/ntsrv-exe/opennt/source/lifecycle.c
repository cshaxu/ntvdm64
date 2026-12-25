#include "frontend.h"
#include "lib-win32/process-observation/observation_interface.h"
#include "compat/include/system_root.h"
static void close_array(HANDLE **a,DWORD *count){
    if(*a){
        while(*count)CloseHandle((*a)[--*count]);
        HeapFree(GetProcessHeap(),0,*a);*a=NULL;
    }
}
void service_release_console_identities(Peer *c){
    close_array(&c->console_member_processes,&c->console_member_count);
    close_array(&c->execution_console_processes,&c->execution_console_member_count);
}
DWORD service_copy_execution_console_members(Peer *dst,const Peer *src){
    HANDLE *a=src->console_member_processes;
    DWORD n=src->console_member_count;
    if(!n){a=src->execution_console_processes;n=src->execution_console_member_count;}
    if(!n)return 0;
    HANDLE *b=HeapAlloc(GetProcessHeap(),0,n*sizeof(*b));
    if(!b)return ERROR_NOT_ENOUGH_MEMORY;
    for(DWORD i=0;i<n;++i){
        DWORD e=copy(a[i],&b[i],RIGHTS);
        if(e){close_array(&b,&i);return e;}
    }
    close_array(&dst->execution_console_processes,&dst->execution_console_member_count);
    dst->execution_console_processes=b;dst->execution_console_member_count=n;
    return 0;
}
static int member_order(const void *a,const void *b){
    DWORD x=GetProcessId(*(HANDLE const *)a),y=GetProcessId(*(HANDLE const *)b);
    return (x>y)-(x<y);
}
static BOOL overlap(Peer *c,Peer *p){
    Service *s=c->service;
    if(!p->registered_worker || p->wow || p->native_gui_launcher || !alive(p->process.ProcessHandle))return FALSE;
    DWORD j=0;
    for(DWORD i=0;i<c->console_member_count;++i){
        HANDLE h=c->console_member_processes[i];
        if(!alive(h))continue;
        if(s->compare_handles(h,p->process.ProcessHandle))return TRUE;
        while(j<p->execution_console_member_count && member_order(&p->execution_console_processes[j],&h)<0)++j;
        if(j<p->execution_console_member_count && s->compare_handles(h,p->execution_console_processes[j]))return TRUE;
    }
    return FALSE;
}
DWORD service_bind_existing_console(Peer *c){
    Peer *p;
    HANDLE selected=NULL;
    SERVICE_EACH_CONNECTION(p,c->service)if(p!=c && p->console && overlap(c,p)){
        if(selected && selected!=p->console)return ERROR_RETRY;
        selected=p->console;
    }
    if(selected)c->console=selected;
    return c->console?0:service_allocate_console(c->service,&c->console);
}
DWORD OpenNtBaseServiceReportConsoleMembers(ARGS,DWORD n,const DWORD *members){
    LOCK;
    if(!c->frontend.registered)DONE(ERROR_ACCESS_DENIED);
    if(!n || n>4096 || !members)DONE(ERROR_INVALID_PARAMETER);
    if(c->console_member_count)DONE(ERROR_ALREADY_EXISTS);
    HANDLE *a=HeapAlloc(GetProcessHeap(),0,n*sizeof(*a));
    if(!a)DONE(ERROR_NOT_ENOUGH_MEMORY);
    DWORD i=0,e=0;
    BOOL self=FALSE;
    for(;i<n;++i){
        if(members[i]==pid)self=TRUE;


        a[i]=OpenProcess(RIGHTS,FALSE,members[i]);
        if(!a[i]){e=GetLastError();break;}
    }
    if(e || !self){close_array(&a,&i);DONE(e?e:ERROR_ACCESS_DENIED);}
    qsort(a,n,sizeof(*a),member_order);
    for(DWORD k=1;k<n;k++)if(!member_order(&a[k-1],&a[k])){close_array(&a,&i);DONE(ERROR_INVALID_DATA);}
    c->console_member_processes=a;c->console_member_count=n;
    e=service_bind_existing_console(c);
    if(e)close_array(&c->console_member_processes,&c->console_member_count);
    DONE(e);
}

DWORD broker_frontend_admit(ARGS,HANDLE process,HANDLE cap,HANDLE restored,HANDLE result){
    LOCK;
    if(c->frontend_start_process)DONE(ERROR_ALREADY_EXISTS);
    DWORD e=copy(process,&c->frontend_start_process,RIGHTS);
    if(e)DONE(e);
    c->frontend_start_capability=cap;
    c->frontend_start_restored=restored;c->frontend_start_result=result;
    c->frontend_start_reported=FALSE;
    DONE(0);
}
void broker_frontend_clear_admission(Peer *c){
    Service *s=c->service;
    EnterCriticalSection(&s->lock);
    lib_win32_handle_discard(&c->frontend_start_process);
    c->frontend_start_capability=c->frontend_start_restored=c->frontend_start_result=NULL;
    wake(s);
    LeaveCriticalSection(&s->lock);
}
static Peer *admission(Peer *root,HANDLE cap){
    Peer *p;Service *s=root->service;
    SERVICE_EACH_CONNECTION(p,s)if(p->frontend_start_process && s->compare_handles(root->process.ProcessHandle,p->frontend_start_process) &&
        s->compare_handles(cap,p->frontend_start_capability))return p;
    return NULL;
}
static BOOL valid_event(HANDLE cap){
    EVENT_BASIC_INFORMATION info;
    ULONG length;
    struct { USHORT length,maximum;PWSTR buffer;WCHAR data[2]; } name={0};
    SERVICE_QUERY_OBJECT query=(SERVICE_QUERY_OBJECT)(void *)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtQueryObject");
    return query && NtQueryEvent(cap,EventBasicInformation,&info,sizeof(info),NULL)>=0 &&
        info.EventType==NotificationEvent && query(cap,1,&name,sizeof(name),&length)>=0 && !name.length;
}
DWORD OpenNtBaseServiceRegisterFrontendRoot(ARGS,HANDLE cap,common_frontend_key *key,HANDLE *changed){
    *changed=NULL;*key=(common_frontend_key){0};
    LOCK;
    Frontend *f=&c->frontend;
    if(c->wow || c->registered_worker || c->native_worker || !admission(c,cap))DONE(ERROR_ACCESS_DENIED);
    if(!valid_event(cap))DONE(ERROR_INVALID_PARAMETER);
    if(f->registered || service_frontend_by_capability(s,cap))DONE(ERROR_ALREADY_EXISTS);
    f->owner=c;
    DWORD e=copy(cap,&f->capability,0);
    if(!e)e=service_publish_frontend(f);
    if(!e)e=copy(f->state_changed,changed,SYNCHRONIZE);
    if(!e && !lib_win32_process_observation_watch(c->process.ProcessHandle,s->frontend_lifetime_changed,&c->frontend_exit_watch))e=GetLastError();
    if(!e)*key=f->key;
    else {lib_win32_handle_discard(changed);if(!f->registered)lib_win32_handle_discard(&f->capability);}
    DONE(e);
}
DWORD OpenNtBaseServiceRegisterFrontendLease(ARGS,uint64_t window,DWORD creator,BOOL borrowed,HANDLE restored){
    LOCK;
    Frontend *f=&c->frontend;
    Peer *p=admission(c,f->capability);
    if(!p || !p->frontend_reserved || creator!=GetProcessId(p->process.ProcessHandle) ||
        !s->compare_handles(restored,p->frontend_start_restored))DONE(ERROR_ACCESS_DENIED);
    if(f->native.lease_registered)DONE(ERROR_ALREADY_EXISTS);
    DWORD e=copy(restored,&f->native.restored,0);
    if(e)DONE(e);
    f->native.creator_generation=id(p);f->native.borrowed=borrowed;f->native.console_window=window;
    if(borrowed && c->console_member_count){
        HANDLE *a=HeapAlloc(GetProcessHeap(),0,c->console_member_count*sizeof(*a));
        if(!a)DONE(ERROR_NOT_ENOUGH_MEMORY);
        f->native.console_member_watches=a;
        for(DWORD i=0;i<c->console_member_count;i++){
            if(!lib_win32_process_observation_watch(c->console_member_processes[i],s->frontend_lifetime_changed,&a[i]))DONE(GetLastError());
            ++f->native.console_member_watch_count;
        }
    }
    f->native.lease_registered=TRUE;p->frontend_reserved=FALSE;wake(s);
    p->retained_frontend_root=f->key.instance;p->console=c->console;
    DONE(0);
}
DWORD OpenNtBaseServiceFrontendStartupResult(ARGS,HANDLE cap,DWORD status){
    LOCK;
    Peer *p=admission(c,cap);
    if(!p || !p->frontend_start_result || (!status && !c->frontend.native.lease_registered))DONE(ERROR_ACCESS_DENIED);
    if(p->frontend_start_reported)DONE(ERROR_ALREADY_EXISTS);
    p->frontend_start_reported=TRUE;p->frontend_start_status=status;
    DONE(SetEvent(p->frontend_start_result)?0:GetLastError());
}
DWORD OpenNtBaseServiceFrontendJoinCandidate(ARGS,DWORD *nonce,DWORD *candidate){
    LOCK;
    Frontend *f=&c->frontend;
    if(!f->native.join_caller || f->native.join_decision)DONE(ERROR_NOT_FOUND);
    *nonce=f->native.join_nonce;*candidate=f->native.join_pid;
    DONE(0);
}
DWORD OpenNtBaseServiceFrontendJoinDecision(ARGS,DWORD nonce,BOOL same){
    LOCK;
    Frontend *f=&c->frontend;
    if(!f->native.join_caller || f->native.join_nonce!=nonce || f->native.join_decision)DONE(ERROR_ACCESS_DENIED);
    f->native.join_decision=same?1:-1;
    wake(s);DONE(service_refresh_instance_work(f));
}
DWORD OpenNtBaseServiceAcquireFrontendRoot(ARGS,uint64_t window,DWORD *create,HANDLE *process,HANDLE *cap,HANDLE *restored){
    *process=*cap=*restored=NULL;*create=0;
    LOCK;
    uint64_t cursor=0;
    for(;;){
        Frontend *f=NULL;
        ROOTS(item)if(!f && item->key.instance>cursor && item->native.lease_registered &&
            service_frontend_open(item))f=item;
        if(!f){
            Peer *p;BOOL pending=FALSE;
            SERVICE_EACH_CONNECTION(p,s)if(c!=p && p->frontend_reserved)pending=TRUE;
            if(pending){SleepConditionVariableCS(&s->frontend_changed,&s->lock,INFINITE);continue;}
            *create=1;c->frontend_reserved=TRUE;c->frontend_reserved_window=window;DONE(0);
        }
        if(f->native.join_caller){SleepConditionVariableCS(&s->frontend_changed,&s->lock,INFINITE);continue;}
        cursor=f->key.instance;f->native.join_caller=c;f->native.join_pid=pid;
        f->native.join_nonce=++s->next_frontend_join;f->native.join_decision=0;
        service_refresh_instance_work(f);
        while(service_frontend_open(f) && (f->native.join_decision==0 || (f->native.join_decision>0 && !f->native.idle))){
            SleepConditionVariableCS(&s->frontend_changed,&s->lock,INFINITE);
            f=service_frontend_by_identity(s,cursor);
        }
        if(!f)continue;
        f->native.join_caller=NULL;wake(s);
        if(!service_frontend_open(f))continue;
        if(f->native.join_decision<0){
            if(window && f->native.console_window==window)DONE(ERROR_ACCESS_DENIED);
            continue;
        }
        DWORD e=copy(f->owner->process.ProcessHandle,process,RIGHTS);
        if(!e)e=copy(f->capability,cap,SYNCHRONIZE);
        if(!e)e=copy(f->native.restored,restored,SYNCHRONIZE);
        if(e){lib_win32_handle_discard(process);lib_win32_handle_discard(cap);DONE(e);}
        f->native.creator_generation=gen;f->native.idle=FALSE;ResetEvent(f->native.restored);
        c->frontend_return_complete=FALSE;c->retained_frontend_root=cursor;c->console=f->owner->console;
        DONE(0);
    }
}
DWORD OpenNtBaseServiceCancelFrontendRootReservation(ARGS){
    LOCK;
    c->frontend_reserved=FALSE;wake(s);DONE(0);
}
static DWORD admit_child(void *context,HANDLE process){
    Peer *c=context;
    return broker_frontend_admit(c,GetProcessId(c->process.ProcessHandle),id(c),process,
        c->frontend_start_capability,c->frontend_start_restored,c->frontend_start_result);
}
DWORD OpenNtBaseServiceStartFrontend(ARGS,uint64_t window,BOOL borrowed,HANDLE *process,HANDLE *cap,HANDLE *restored){
    DWORD create,e=OpenNtBaseServiceAcquireFrontendRoot(c,pid,gen,window,&create,process,cap,restored);
    if(e || !create)return e;
    WCHAR image[MAX_PATH],args[200];
    STARTUPINFOEXW startup={0};SIZE_T bytes=0;
    startup.StartupInfo.cb=sizeof(startup);
    SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};
    HANDLE h[]={NULL,CreateEventW(&sa,TRUE,FALSE,NULL),CreateEventW(&sa,TRUE,FALSE,NULL)};
    HANDLE event=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!h[1] || !h[2] || !event || !DuplicateHandle(GetCurrentProcess(),c->process.ProcessHandle,GetCurrentProcess(),
        &h[0],RIGHTS,TRUE,0))e=GetLastError();
    InitializeProcThreadAttributeList(NULL,1,0,&bytes);
    if(!e && !(startup.lpAttributeList=HeapAlloc(GetProcessHeap(),0,bytes)))e=ERROR_NOT_ENOUGH_MEMORY;
    if(!e && !InitializeProcThreadAttributeList(startup.lpAttributeList,1,0,&bytes)){
        e=GetLastError();HeapFree(GetProcessHeap(),0,startup.lpAttributeList);startup.lpAttributeList=NULL;
    }
    if(!e && !UpdateProcThreadAttribute(startup.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,h,sizeof(h),NULL,NULL))e=GetLastError();
    if(!e)e=compat_guest_fs_product_path_w(L"system32\\ntcon.exe",image,ARRAYSIZE(image));
    HANDLE child=NULL;
    if(!e){
        swprintf_s(args,ARRAYSIZE(args),L"ntcon.exe --session %p %p %p %d --id=%lu",h[0],h[1],h[2],!!borrowed,common_base_srv_broker_run16_id);
        c->frontend_start_capability=h[1];c->frontend_start_restored=h[2];c->frontend_start_result=event;
        e=broker_worker_start(c,pid,gen,0,image,args,NULL,DETACHED_PROCESS|EXTENDED_STARTUPINFO_PRESENT,&startup.StartupInfo,admit_child,c,&child);
    }
    if(!e){
        HANDLE waits[]={event,child,c->process.ProcessHandle};
        DWORD wait=WaitForMultipleObjects(3,waits,FALSE,COMMON_PROTOCOL_LIFECYCLE_GRACE_MS);
        if(wait==WAIT_OBJECT_0)e=c->frontend_start_status;
        else if(wait==WAIT_OBJECT_0+1){
            if(!GetExitCodeProcess(child,&e) || !e)e=ERROR_PROCESS_ABORTED;
        }else e=wait==WAIT_TIMEOUT?ERROR_TIMEOUT:ERROR_PROCESS_ABORTED;
    }
    broker_frontend_clear_admission(c);
    OpenNtBaseServiceCancelFrontendRootReservation(c,pid,gen);
    if(!e)e=copy(h[1],cap,SYNCHRONIZE);
    if(!e)e=copy(h[2],restored,SYNCHRONIZE);
    if(!e)*process=child;
    else {lib_win32_handle_discard(cap);lib_win32_handle_discard(&child);}
    if(startup.lpAttributeList){
        DeleteProcThreadAttributeList(startup.lpAttributeList);HeapFree(GetProcessHeap(),0,startup.lpAttributeList);
    }
    for(int i=0;i<3;++i)lib_win32_handle_discard(&h[i]);
    lib_win32_handle_discard(&event);return e;
}

HANDLE OpenNtBaseServiceFrontendLifetimeChanged(Service *s){return s->frontend_lifetime_changed;}
void service_signal_frontend_states(Service *s){
    ROOTS(f)SetEvent(f->state_changed);
    wake(s);
}
static BOOL member_alive(Frontend *f){
    Peer *p=f->owner;
    for(DWORD i=0;i<p->console_member_count;i++){
        HANDLE h=p->console_member_processes[i];
        if(GetProcessId(h)!=f->association->owner_pid && alive(h))return TRUE;
    }
    return FALSE;
}
static void complete(Frontend *f){
    Service *s=f->owner->service;
    Peer *p=service_connection_by_generation(s,f->native.creator_generation);
    if(p){p->frontend_return_pending=FALSE;p->frontend_return_complete=TRUE;}
    if(f->native.restored)SetEvent(f->native.restored);
    wake(s);
}
BOOL service_drain_frontend(Frontend *f,BOOL console){
    Service *s=f->owner->service;
    BOOL live=FALSE;
    WATCHES(w)if(service_frontend_contains(f->association,w->frontend_association) && alive(w->process.ProcessHandle)){
        live=TRUE;
        Peer *p=service_connection_by_generation(s,w->process.SequenceNumber);
        if(!console && ((p && p->native_inflight) || (!w->wow && !w->native_gui_launcher &&
            w->kind==OPENNT_BASE_WORKER_DOS && service_dos_count(w->console))))continue;
        if(!w->close_kind)service_request_close(w,console);
        else if(console && w->close_kind==WORKER_CLOSE_CONSOLE)SetEvent(w->console_close);
    }
    wake(s);return !live;
}
void service_advance_terminal_root_retire(Service *s,uint64_t instance){
    Frontend *f=service_frontend_by_identity(s,instance);
    if(f && f->terminal_retire && service_drain_frontend(f,FALSE)){
        f->terminal_retire=FALSE;SetEvent(f->state_changed);
    }
}
void service_retire_completed_root(Peer *c){
    Service *s=c->service;
    Frontend *f=service_frontend_by_identity(s,c->retained_frontend_root);
    if(!f || f->native.borrowed || f->native.creator_generation!=id(c))return;
    f->terminal_retire=TRUE;
    service_advance_terminal_root_retire(s,f->key.instance);
}
static void reconcile(Frontend *f){
    Service *s=f->owner->service;
    BOOL lost=!alive(f->owner->process.ProcessHandle) || (f->native.borrowed &&
        f->owner->console_member_count && !member_alive(f));
    if(lost || f->embedded || f->closing){
        if(lost || f->close_requested || f->closing){
            if(service_drain_frontend(f,TRUE) || lost){
                if(!f->closing)SetEvent(f->state_changed);
                f->closing=TRUE;
            }
        }
    }else if(f->close_requested){
        if(!f->close_draining){
            f->native.close_return_required=f->close_draining=TRUE;
            WATCHES(w)if(service_frontend_contains(f->association,w->frontend_association) && !w->close_kind)
                w->close_kind=WORKER_CLOSE_CONSOLE;
            SetEvent(f->state_changed);wake(s);
        }
        if(f->native.close_returned && service_drain_frontend(f,TRUE)){
            f->native.close_return_required=f->close_draining=FALSE;
            f->closing=TRUE;SetEvent(f->state_changed);
        }
    }else if(f->terminal_retire)service_advance_terminal_root_retire(s,f->key.instance);
}
void service_reconcile_frontend_instances(Service *s){ROOTS(f)reconcile(f);}
DWORD OpenNtBaseServiceReconcileFrontends(Service *s){
    EnterCriticalSection(&s->lock);
    service_prune_gui_records(s);
    service_observation_prune(s);
    service_prune_cancelled_frontends(s);
    service_reconcile_frontend_instances(s);
    DONE(0);
}
DWORD OpenNtBaseServiceRequestParticipantExit(ARGS,DWORD scope){
    LOCK;
    if(scope>COMMON_PROTOCOL_EXIT_CONSOLE)DONE(ERROR_INVALID_PARAMETER);
    Watch *w=service_find_worker_watch(s,gen);
    if(w && scope==COMMON_PROTOCOL_EXIT_PARTICIPANT)DONE(w->close_kind?0:service_request_close(w,FALSE));
    if(w && (w->wow || w->native_gui_launcher))DONE(ERROR_NOT_SUPPORTED);
    Frontend *f=w?service_frontend_by_identity(s,service_worker_root(c)):&c->frontend;
    if(!f || !f->registered)DONE(ERROR_NOT_READY);
    f->close_requested=TRUE;reconcile(f);wake(s);DONE(0);
}
DWORD OpenNtBaseServiceFrontendUsage(ARGS,DWORD *pending,DWORD *tasks){
    LOCK;
    if(!c->frontend.registered)DONE(ERROR_ACCESS_DENIED);
    *pending=*tasks=0;
    ROUTES(r)if(r->root==&c->frontend && r->io_requested && !r->delivered)*pending=1;
    WATCHES(w)if(w->frontend_association==c->frontend.association){
        if(w->kind==OPENNT_BASE_WORKER_DOS)*tasks+=service_dos_count(w->console);
        else{
            Peer *p=service_connection_by_generation(s,w->process.SequenceNumber);
            if(p && p->native_inflight)*pending=1;
        }
    }
    DONE(0);
}
DWORD OpenNtBaseServiceWaitFrontendConsoleRestored(ARGS){
    LOCK;
    Frontend *f=service_frontend_by_identity(s,c->retained_frontend_root);
    if(!f || c->frontend_return_complete)DONE(0);
    if(f->native.creator_generation!=gen){
        Peer *parent=service_connection_by_generation(s,c->execution_worker_generation);
        if(!c->dos_completion_read || !parent || !parent->native_worker || !parent->native_inflight)DONE(0);
        /* Submit waits for the parent carrier's presentation acknowledgment.
         * Only a private capability copy may outlive the locked root lookup. */
        HANDLE cap=NULL,target=NULL,receipt=NULL;
        DWORD request=0,error=copy(f->capability,&cap,SYNCHRONIZE);
        if(error)DONE(error);
        LeaveCriticalSection(&s->lock);
        error=OpenNtBaseServiceSubmitNativeRequest(c,pid,gen,COMMON_CODEC_NATIVE_REQUEST_PARENT_RESUME,
            cap,NULL,&target,&receipt,&request);
        lib_win32_handle_discard(&cap);lib_win32_handle_discard(&target);lib_win32_handle_discard(&receipt);
        return error;
    }
    c->frontend_return_pending=TRUE;
    service_retire_completed_root(c);SetEvent(f->state_changed);
    while(!c->frontend_return_complete && service_frontend_by_identity(s,c->retained_frontend_root))
        SleepConditionVariableCS(&s->frontend_changed,&s->lock,INFINITE);
    DONE(0);
}
DWORD OpenNtBaseServiceFrontendConsoleRestored(ARGS){
    LOCK;
    if(!c->frontend.closing || c->frontend.close_draining)DONE(ERROR_INVALID_STATE);
    complete(&c->frontend);DONE(0);
}
DWORD OpenNtBaseServiceFrontendCloseQuiesced(ARGS){
    LOCK;
    if(!c->frontend.close_requested)DONE(ERROR_INVALID_STATE);
    c->frontend.native.close_returned=TRUE;SetEvent(s->frontend_lifetime_changed);
    DONE(0);
}
DWORD OpenNtBaseServiceFrontendLeaseReady(ARGS){
    LOCK;
    Frontend *f=&c->frontend;
    if(!f->registered)DONE(ERROR_ACCESS_DENIED);
    f->native.idle=f->native.borrowed;
    if(!f->native.borrowed){f->closing=TRUE;SetEvent(f->state_changed);}
    complete(f);DONE(0);
}
DWORD OpenNtBaseServiceRetireFrontendInstance(ARGS,const common_frontend_key *key,DWORD *action){
    *action=0;
    INSTANCE;
    if(f->closing)*action=COMMON_PROTOCOL_FRONTEND_RETIRE_FINAL_CLOSE;
    else if(f->close_draining){
        if(!f->native.close_returned)*action=COMMON_PROTOCOL_FRONTEND_RETIRE_RETURN_CONSOLE;
    }else if(f->native.lease_registered && !f->native.idle && !f->terminal_retire && !f->close_requested){
        Peer *p=service_connection_by_generation(s,f->native.creator_generation);
        if((!p || p->frontend_return_pending) && !f->io_route)*action=COMMON_PROTOCOL_FRONTEND_RETIRE_PARK;
    }
    DONE(0);
}
DWORD OpenNtBaseServiceRetireWorkerlessFrontend(ARGS,DWORD *action){
    return OpenNtBaseServiceRetireFrontendInstance(c,pid,gen,&c->frontend.key,action);
}
DWORD OpenNtBaseServiceCloseFrontendInstance(ARGS,const common_frontend_key *key){
    INSTANCE;
    f->close_requested=TRUE;
    if(!f->embedded)f->closing=TRUE;
    reconcile(f);DONE(0);
}
static void discard(Frontend *f){
    Service *s=f->owner->service;
    ROUTES(r)if(r->root==f)service_delete_frontend(r);
    CONTEXTS(ctx)if(ctx->root==f)service_delete_console_context(ctx);
    for(DWORD i=0;i<f->native.console_member_watch_count;i++)lib_win32_process_observation_unwatch(f->native.console_member_watches[i]);
    if(f->native.console_member_watches)HeapFree(GetProcessHeap(),0,f->native.console_member_watches);
    RemoveEntryList(&f->instance_link);
    service_release_frontend_association(f->association);
    lib_win32_handle_discard(&f->capability);lib_win32_handle_discard(&f->state_changed);lib_win32_handle_discard(&f->native.restored);
    if(f->embedded)HeapFree(GetProcessHeap(),0,f);
    else f->registered=FALSE;
    wake(s);
}
DWORD OpenNtBaseServiceUnregisterFrontendInstance(ARGS,const common_frontend_key *key){
    INSTANCE;
    if(!f->embedded)DONE(ERROR_ACCESS_DENIED);
    if(!f->closing)DONE(ERROR_BUSY);
    discard(f);DONE(0);
}
void service_revoke_host_frontends(Peer *c){
    Service *s=c->service;
    ROOTS(f)if(f->owner==c)service_drain_frontend(f,TRUE);
}
void service_release_frontend_instances(Peer *c){
    Service *s=c->service;
    ROOTS(f)if(f->owner==c)discard(f);
}
void service_detach_host(Peer *c){
    Service *s=c->service;
    lib_win32_handle_discard(&c->frontend_start_process);
    service_clear_frontend_channel(c);
    service_clear_frontend(c);
    service_revoke_host_frontends(c);
    service_release_frontend_instances(c);
    lib_win32_process_observation_unwatch(c->frontend_exit_watch);
    service_release_console_identities(c);
    ROUTES(r)if(r->worker && s->compare_handles(c->process.ProcessHandle,r->worker))service_depart_worker(r);
    service_signal_frontend_states(s);
}
