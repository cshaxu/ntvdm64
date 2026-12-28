#include "frontend.h"
#include "lib-win32/process-observation/observation_interface.h"
#include "compat/include/system_root.h"
static void ntsrv_exe_close_array(HANDLE **a,DWORD *count){
    if(*a){
        while(*count)CloseHandle((*a)[--*count]);
        HeapFree(GetProcessHeap(),0,*a);*a=NULL;
    }
}
void ntsrv_exe_service_release_console_identities(ntsrv_exe_peer_t *c){
    ntsrv_exe_close_array(&c->console_member_processes,&c->console_member_count);
    ntsrv_exe_close_array(&c->execution_console_processes,&c->execution_console_member_count);
}
DWORD ntsrv_exe_service_copy_execution_console_members(ntsrv_exe_peer_t *dst,const ntsrv_exe_peer_t *src){
    HANDLE *a=src->console_member_processes;
    DWORD n=src->console_member_count;
    if(!n){a=src->execution_console_processes;n=src->execution_console_member_count;}
    if(!n)return 0;
    HANDLE *b=HeapAlloc(GetProcessHeap(),0,n*sizeof(*b));
    if(!b)return ERROR_NOT_ENOUGH_MEMORY;
    for(DWORD i=0;i<n;++i){
        DWORD e=ntsrv_exe_copy(a[i],&b[i],NTSRV_EXE_RIGHTS);
        if(e){ntsrv_exe_close_array(&b,&i);return e;}
    }
    ntsrv_exe_close_array(&dst->execution_console_processes,&dst->execution_console_member_count);
    dst->execution_console_processes=b;dst->execution_console_member_count=n;
    return 0;
}
static int ntsrv_exe_member_order(const void *a,const void *b){
    DWORD x=GetProcessId(*(HANDLE const *)a),y=GetProcessId(*(HANDLE const *)b);
    return (x>y)-(x<y);
}
static BOOL ntsrv_exe_overlap(ntsrv_exe_peer_t *c,ntsrv_exe_peer_t *p){
    ntsrv_exe_service_t *s=c->service;
    if(!p->registered_worker || p->wow || p->native_gui_launcher || !ntsrv_exe_alive(p->process.ProcessHandle))return FALSE;
    DWORD j=0;
    for(DWORD i=0;i<c->console_member_count;++i){
        HANDLE h=c->console_member_processes[i];
        if(!ntsrv_exe_alive(h))continue;
        if(s->compare_handles(h,p->process.ProcessHandle))return TRUE;
        while(j<p->execution_console_member_count && ntsrv_exe_member_order(&p->execution_console_processes[j],&h)<0)++j;
        if(j<p->execution_console_member_count && s->compare_handles(h,p->execution_console_processes[j]))return TRUE;
    }
    return FALSE;
}
DWORD ntsrv_exe_service_bind_existing_console(ntsrv_exe_peer_t *c){
    ntsrv_exe_peer_t *p;
    HANDLE selected=NULL;
    NTSRV_EXE_SERVICE_EACH_CONNECTION(p,c->service)if(p!=c && p->console && ntsrv_exe_overlap(c,p)){
        if(selected && selected!=p->console)return ERROR_RETRY;
        selected=p->console;
    }
    if(selected)c->console=selected;
    return c->console?0:ntsrv_exe_service_allocate_console(c->service,&c->console);
}
DWORD ntsrv_exe_base_service_report_console_members(NTSRV_EXE_ARGS,DWORD n,const DWORD *members){
    NTSRV_EXE_LOCK;
    if(!c->frontend.registered)NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    if(!n || n>4096 || !members)NTSRV_EXE_DONE(ERROR_INVALID_PARAMETER);
    if(c->console_member_count)NTSRV_EXE_DONE(ERROR_ALREADY_EXISTS);
    HANDLE *a=HeapAlloc(GetProcessHeap(),0,n*sizeof(*a));
    if(!a)NTSRV_EXE_DONE(ERROR_NOT_ENOUGH_MEMORY);
    DWORD i=0,e=0;
    BOOL self=FALSE;
    for(;i<n;++i){
        if(members[i]==pid)self=TRUE;


        a[i]=OpenProcess(NTSRV_EXE_RIGHTS,FALSE,members[i]);
        if(!a[i]){e=GetLastError();break;}
    }
    if(e || !self){ntsrv_exe_close_array(&a,&i);NTSRV_EXE_DONE(e?e:ERROR_ACCESS_DENIED);}
    qsort(a,n,sizeof(*a),ntsrv_exe_member_order);
    for(DWORD k=1;k<n;k++)if(!ntsrv_exe_member_order(&a[k-1],&a[k])){ntsrv_exe_close_array(&a,&i);NTSRV_EXE_DONE(ERROR_INVALID_DATA);}
    c->console_member_processes=a;c->console_member_count=n;
    e=ntsrv_exe_service_bind_existing_console(c);
    if(e)ntsrv_exe_close_array(&c->console_member_processes,&c->console_member_count);
    NTSRV_EXE_DONE(e);
}

DWORD ntsrv_exe_broker_frontend_admit(NTSRV_EXE_ARGS,HANDLE process,HANDLE cap,HANDLE restored,HANDLE result){
    NTSRV_EXE_LOCK;
    if(c->frontend_start_process)NTSRV_EXE_DONE(ERROR_ALREADY_EXISTS);
    DWORD e=ntsrv_exe_copy(process,&c->frontend_start_process,NTSRV_EXE_RIGHTS);
    if(e)NTSRV_EXE_DONE(e);
    c->frontend_start_capability=cap;
    c->frontend_start_restored=restored;c->frontend_start_result=result;
    c->frontend_start_reported=FALSE;
    NTSRV_EXE_DONE(0);
}
void ntsrv_exe_broker_frontend_clear_admission(ntsrv_exe_peer_t *c){
    ntsrv_exe_service_t *s=c->service;
    EnterCriticalSection(&s->lock);
    lib_win32_handle_discard(&c->frontend_start_process);
    c->frontend_start_capability=c->frontend_start_restored=c->frontend_start_result=NULL;
    ntsrv_exe_wake(s);
    LeaveCriticalSection(&s->lock);
}
static ntsrv_exe_peer_t *ntsrv_exe_admission(ntsrv_exe_peer_t *root,HANDLE cap){
    ntsrv_exe_peer_t *p;ntsrv_exe_service_t *s=root->service;
    NTSRV_EXE_SERVICE_EACH_CONNECTION(p,s)if(p->frontend_start_process && s->compare_handles(root->process.ProcessHandle,p->frontend_start_process) &&
        s->compare_handles(cap,p->frontend_start_capability))return p;
    return NULL;
}
static BOOL ntsrv_exe_valid_event(HANDLE cap){
    EVENT_BASIC_INFORMATION info;
    ULONG length;
    struct { USHORT length,maximum;PWSTR buffer;WCHAR data[2]; } name={0};
    ntsrv_exe_service_query_object query=(ntsrv_exe_service_query_object)(void *)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtQueryObject");
    return query && NtQueryEvent(cap,EventBasicInformation,&info,sizeof(info),NULL)>=0 &&
        info.EventType==NotificationEvent && query(cap,1,&name,sizeof(name),&length)>=0 && !name.length;
}
DWORD ntsrv_exe_base_service_register_frontend_root(NTSRV_EXE_ARGS,HANDLE cap,common_frontend_key *key,HANDLE *changed){
    *changed=NULL;*key=(common_frontend_key){0};
    NTSRV_EXE_LOCK;
    ntsrv_exe_frontend_t *f=&c->frontend;
    if(c->wow || c->registered_worker || c->native_worker || !ntsrv_exe_admission(c,cap))NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    if(!ntsrv_exe_valid_event(cap))NTSRV_EXE_DONE(ERROR_INVALID_PARAMETER);
    if(f->registered || ntsrv_exe_service_frontend_by_capability(s,cap))NTSRV_EXE_DONE(ERROR_ALREADY_EXISTS);
    f->owner=c;
    DWORD e=ntsrv_exe_copy(cap,&f->capability,0);
    if(!e)e=ntsrv_exe_service_publish_frontend(f);
    if(!e)e=ntsrv_exe_copy(f->state_changed,changed,SYNCHRONIZE);
    if(!e && !lib_win32_process_observation_watch(c->process.ProcessHandle,s->frontend_lifetime_changed,&c->frontend_exit_watch))e=GetLastError();
    if(!e)*key=f->key;
    else {lib_win32_handle_discard(changed);if(!f->registered)lib_win32_handle_discard(&f->capability);}
    NTSRV_EXE_DONE(e);
}
DWORD ntsrv_exe_base_service_register_frontend_lease(NTSRV_EXE_ARGS,uint64_t window,DWORD creator,BOOL borrowed,HANDLE restored){
    NTSRV_EXE_LOCK;
    ntsrv_exe_frontend_t *f=&c->frontend;
    ntsrv_exe_peer_t *p=ntsrv_exe_admission(c,f->capability);
    if(!p || !p->frontend_reserved || creator!=GetProcessId(p->process.ProcessHandle) ||
        !s->compare_handles(restored,p->frontend_start_restored))NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    if(f->native.lease_registered)NTSRV_EXE_DONE(ERROR_ALREADY_EXISTS);
    DWORD e=ntsrv_exe_copy(restored,&f->native.restored,0);
    if(e)NTSRV_EXE_DONE(e);
    f->native.creator_generation=ntsrv_exe_id(p);f->native.borrowed=borrowed;f->native.console_window=window;
    if(borrowed && c->console_member_count){
        HANDLE *a=HeapAlloc(GetProcessHeap(),0,c->console_member_count*sizeof(*a));
        if(!a)NTSRV_EXE_DONE(ERROR_NOT_ENOUGH_MEMORY);
        f->native.console_member_watches=a;
        for(DWORD i=0;i<c->console_member_count;i++){
            if(!lib_win32_process_observation_watch(c->console_member_processes[i],s->frontend_lifetime_changed,&a[i]))NTSRV_EXE_DONE(GetLastError());
            ++f->native.console_member_watch_count;
        }
    }
    f->native.lease_registered=TRUE;p->frontend_reserved=FALSE;ntsrv_exe_wake(s);
    p->retained_frontend_root=f->key.instance;p->console=c->console;
    NTSRV_EXE_DONE(0);
}
DWORD ntsrv_exe_base_service_frontend_startup_result(NTSRV_EXE_ARGS,HANDLE cap,DWORD status){
    NTSRV_EXE_LOCK;
    ntsrv_exe_peer_t *p=ntsrv_exe_admission(c,cap);
    if(!p || !p->frontend_start_result || (!status && !c->frontend.native.lease_registered))NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    if(p->frontend_start_reported)NTSRV_EXE_DONE(ERROR_ALREADY_EXISTS);
    p->frontend_start_reported=TRUE;p->frontend_start_status=status;
    NTSRV_EXE_DONE(SetEvent(p->frontend_start_result)?0:GetLastError());
}
DWORD ntsrv_exe_base_service_frontend_join_candidate(NTSRV_EXE_ARGS,DWORD *nonce,DWORD *candidate){
    NTSRV_EXE_LOCK;
    ntsrv_exe_frontend_t *f=&c->frontend;
    if(!f->native.join_caller || f->native.join_decision)NTSRV_EXE_DONE(ERROR_NOT_FOUND);
    *nonce=f->native.join_nonce;*candidate=f->native.join_pid;
    NTSRV_EXE_DONE(0);
}
DWORD ntsrv_exe_base_service_frontend_join_decision(NTSRV_EXE_ARGS,DWORD nonce,BOOL same){
    NTSRV_EXE_LOCK;
    ntsrv_exe_frontend_t *f=&c->frontend;
    if(!f->native.join_caller || f->native.join_nonce!=nonce || f->native.join_decision)NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    f->native.join_decision=same?1:-1;
    ntsrv_exe_wake(s);NTSRV_EXE_DONE(ntsrv_exe_service_refresh_instance_work(f));
}
DWORD ntsrv_exe_base_service_acquire_frontend_root(NTSRV_EXE_ARGS,uint64_t window,DWORD *create,HANDLE *process,HANDLE *cap,HANDLE *restored){
    *process=*cap=*restored=NULL;*create=0;
    NTSRV_EXE_LOCK;
    uint64_t cursor=0;
    for(;;){
        ntsrv_exe_frontend_t *f=NULL;
        NTSRV_EXE_ROOTS(item)if(!f && item->key.instance>cursor && item->native.lease_registered &&
            ntsrv_exe_service_frontend_open(item))f=item;
        if(!f){
            ntsrv_exe_peer_t *p;BOOL pending=FALSE;
            NTSRV_EXE_SERVICE_EACH_CONNECTION(p,s)if(c!=p && p->frontend_reserved)pending=TRUE;
            if(pending){SleepConditionVariableCS(&s->frontend_changed,&s->lock,INFINITE);continue;}
            *create=1;c->frontend_reserved=TRUE;c->frontend_reserved_window=window;NTSRV_EXE_DONE(0);
        }
        if(f->native.join_caller){SleepConditionVariableCS(&s->frontend_changed,&s->lock,INFINITE);continue;}
        cursor=f->key.instance;f->native.join_caller=c;f->native.join_pid=pid;
        f->native.join_nonce=++s->next_frontend_join;f->native.join_decision=0;
        ntsrv_exe_service_refresh_instance_work(f);
        while(ntsrv_exe_service_frontend_open(f) && (f->native.join_decision==0 || (f->native.join_decision>0 && !f->native.idle))){
            SleepConditionVariableCS(&s->frontend_changed,&s->lock,INFINITE);
            f=ntsrv_exe_service_frontend_by_identity(s,cursor);
        }
        if(!f)continue;
        f->native.join_caller=NULL;ntsrv_exe_wake(s);
        if(!ntsrv_exe_service_frontend_open(f))continue;
        if(f->native.join_decision<0){
            if(window && f->native.console_window==window)NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
            continue;
        }
        DWORD e=ntsrv_exe_copy(f->owner->process.ProcessHandle,process,NTSRV_EXE_RIGHTS);
        if(!e)e=ntsrv_exe_copy(f->capability,cap,SYNCHRONIZE);
        if(!e)e=ntsrv_exe_copy(f->native.restored,restored,SYNCHRONIZE);
        if(e){lib_win32_handle_discard(process);lib_win32_handle_discard(cap);NTSRV_EXE_DONE(e);}
        f->native.creator_generation=gen;f->native.idle=FALSE;ResetEvent(f->native.restored);
        c->frontend_return_complete=FALSE;c->retained_frontend_root=cursor;c->console=f->owner->console;
        NTSRV_EXE_DONE(0);
    }
}
DWORD ntsrv_exe_base_service_cancel_frontend_root_reservation(NTSRV_EXE_ARGS){
    NTSRV_EXE_LOCK;
    c->frontend_reserved=FALSE;ntsrv_exe_wake(s);NTSRV_EXE_DONE(0);
}
static DWORD ntsrv_exe_admit_child(void *context,HANDLE process){
    ntsrv_exe_peer_t *c=context;
    return ntsrv_exe_broker_frontend_admit(c,GetProcessId(c->process.ProcessHandle),ntsrv_exe_id(c),process,
        c->frontend_start_capability,c->frontend_start_restored,c->frontend_start_result);
}
DWORD ntsrv_exe_base_service_start_frontend(NTSRV_EXE_ARGS,uint64_t window,BOOL borrowed,HANDLE *process,HANDLE *cap,HANDLE *restored){
    DWORD create,e=ntsrv_exe_base_service_acquire_frontend_root(c,pid,gen,window,&create,process,cap,restored);
    if(e || !create)return e;
    WCHAR image[MAX_PATH],args[200];
    STARTUPINFOEXW startup={0};SIZE_T bytes=0;
    startup.StartupInfo.cb=sizeof(startup);
    SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};
    HANDLE h[]={NULL,CreateEventW(&sa,TRUE,FALSE,NULL),CreateEventW(&sa,TRUE,FALSE,NULL)};
    HANDLE event=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!h[1] || !h[2] || !event || !DuplicateHandle(GetCurrentProcess(),c->process.ProcessHandle,GetCurrentProcess(),
        &h[0],NTSRV_EXE_RIGHTS,TRUE,0))e=GetLastError();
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
        e=ntsrv_exe_broker_worker_start(c,pid,gen,0,image,args,NULL,DETACHED_PROCESS|EXTENDED_STARTUPINFO_PRESENT,&startup.StartupInfo,ntsrv_exe_admit_child,c,&child);
    }
    if(!e){
        HANDLE waits[]={event,child,c->process.ProcessHandle};
        DWORD wait=WaitForMultipleObjects(3,waits,FALSE,COMMON_PROTOCOL_LIFECYCLE_GRACE_MS);
        if(wait==WAIT_OBJECT_0)e=c->frontend_start_status;
        else if(wait==WAIT_OBJECT_0+1){
            if(!GetExitCodeProcess(child,&e) || !e)e=ERROR_PROCESS_ABORTED;
        }else e=wait==WAIT_TIMEOUT?ERROR_TIMEOUT:ERROR_PROCESS_ABORTED;
    }
    ntsrv_exe_broker_frontend_clear_admission(c);
    ntsrv_exe_base_service_cancel_frontend_root_reservation(c,pid,gen);
    if(!e)e=ntsrv_exe_copy(h[1],cap,SYNCHRONIZE);
    if(!e)e=ntsrv_exe_copy(h[2],restored,SYNCHRONIZE);
    if(!e)*process=child;
    else {lib_win32_handle_discard(cap);lib_win32_handle_discard(&child);}
    if(startup.lpAttributeList){
        DeleteProcThreadAttributeList(startup.lpAttributeList);HeapFree(GetProcessHeap(),0,startup.lpAttributeList);
    }
    for(int i=0;i<3;++i)lib_win32_handle_discard(&h[i]);
    lib_win32_handle_discard(&event);return e;
}

HANDLE ntsrv_exe_base_service_frontend_lifetime_changed(ntsrv_exe_service_t *s){return s->frontend_lifetime_changed;}
void ntsrv_exe_service_signal_frontend_states(ntsrv_exe_service_t *s){
    NTSRV_EXE_ROOTS(f)SetEvent(f->state_changed);
    ntsrv_exe_wake(s);
}
static BOOL ntsrv_exe_member_alive(ntsrv_exe_frontend_t *f){
    ntsrv_exe_peer_t *p=f->owner;
    for(DWORD i=0;i<p->console_member_count;i++){
        HANDLE h=p->console_member_processes[i];
        if(GetProcessId(h)!=f->association->owner_pid && ntsrv_exe_alive(h))return TRUE;
    }
    return FALSE;
}
static void ntsrv_exe_complete(ntsrv_exe_frontend_t *f){
    ntsrv_exe_service_t *s=f->owner->service;
    ntsrv_exe_peer_t *p=ntsrv_exe_service_connection_by_generation(s,f->native.creator_generation);
    if(p){p->frontend_return_pending=FALSE;p->frontend_return_complete=TRUE;}
    if(f->native.restored)SetEvent(f->native.restored);
    ntsrv_exe_wake(s);
}
BOOL ntsrv_exe_service_drain_frontend(ntsrv_exe_frontend_t *f,BOOL console){
    ntsrv_exe_service_t *s=f->owner->service;
    BOOL live=FALSE;
    NTSRV_EXE_WATCHES(w)if(ntsrv_exe_service_frontend_contains(f->association,w->frontend_association) && ntsrv_exe_alive(w->process.ProcessHandle)){
        live=TRUE;
        ntsrv_exe_peer_t *p=ntsrv_exe_service_connection_by_generation(s,w->process.SequenceNumber);
        if(!console && f->io_route && f->io_route->native_worker &&
            s->compare_handles(f->io_route->worker,w->process.ProcessHandle))continue;
        if(!console && ((p && p->native_inflight) || (!w->wow && !w->native_gui_launcher &&
            w->kind==NTSRV_EXE_BASE_WORKER_DOS && ntsrv_exe_service_dos_count(w->console))))continue;
        if(!w->close_kind)ntsrv_exe_service_request_close(w,console);
        else if(console && w->close_kind==NTSRV_EXE_WORKER_CLOSE_CONSOLE)SetEvent(w->console_close);
    }
    ntsrv_exe_wake(s);return !live;
}
void ntsrv_exe_service_advance_terminal_root_retire(ntsrv_exe_service_t *s,uint64_t instance){
    ntsrv_exe_frontend_t *f=ntsrv_exe_service_frontend_by_identity(s,instance);
    if(f && f->terminal_retire && ntsrv_exe_service_drain_frontend(f,FALSE)){
        f->terminal_retire=FALSE;SetEvent(f->state_changed);
    }
}
void ntsrv_exe_service_retire_completed_root(ntsrv_exe_peer_t *c){
    ntsrv_exe_service_t *s=c->service;
    ntsrv_exe_frontend_t *f=ntsrv_exe_service_frontend_by_identity(s,c->retained_frontend_root);
    if(!f || f->native.borrowed || f->native.creator_generation!=ntsrv_exe_id(c))return;
    f->terminal_retire=TRUE;
    ntsrv_exe_service_advance_terminal_root_retire(s,f->key.instance);
}
static void ntsrv_exe_reconcile(ntsrv_exe_frontend_t *f){
    ntsrv_exe_service_t *s=f->owner->service;
    BOOL lost=!ntsrv_exe_alive(f->owner->process.ProcessHandle) || (f->native.borrowed &&
        f->owner->console_member_count && !ntsrv_exe_member_alive(f));
    if(lost || f->embedded || f->closing){
        if(lost || f->close_requested || f->closing){
            if(ntsrv_exe_service_drain_frontend(f,TRUE) || lost){
                if(!f->closing)SetEvent(f->state_changed);
                f->closing=TRUE;
            }
        }
    }else if(f->close_requested){
        if(!f->close_draining){
            f->native.close_return_required=f->close_draining=TRUE;
            NTSRV_EXE_WATCHES(w)if(ntsrv_exe_service_frontend_contains(f->association,w->frontend_association) && !w->close_kind)
                w->close_kind=NTSRV_EXE_WORKER_CLOSE_CONSOLE;
            SetEvent(f->state_changed);ntsrv_exe_wake(s);
        }
        if(f->native.close_returned && ntsrv_exe_service_drain_frontend(f,TRUE)){
            f->native.close_return_required=f->close_draining=FALSE;
            f->closing=TRUE;SetEvent(f->state_changed);
        }
    }else if(f->terminal_retire)ntsrv_exe_service_advance_terminal_root_retire(s,f->key.instance);
}
void ntsrv_exe_service_reconcile_frontend_instances(ntsrv_exe_service_t *s){NTSRV_EXE_ROOTS(f)ntsrv_exe_reconcile(f);}
DWORD ntsrv_exe_base_service_reconcile_frontends(ntsrv_exe_service_t *s){
    EnterCriticalSection(&s->lock);
    ntsrv_exe_service_prune_gui_records(s);
    ntsrv_exe_service_observation_prune(s);
    ntsrv_exe_service_prune_cancelled_frontends(s);
    ntsrv_exe_service_reconcile_frontend_instances(s);
    NTSRV_EXE_DONE(0);
}
DWORD ntsrv_exe_base_service_request_participant_exit(NTSRV_EXE_ARGS,DWORD scope){
    NTSRV_EXE_LOCK;
    if(scope>COMMON_PROTOCOL_EXIT_CONSOLE)NTSRV_EXE_DONE(ERROR_INVALID_PARAMETER);
    ntsrv_exe_watch_t *w=ntsrv_exe_service_find_worker_watch(s,gen);
    if(w && scope==COMMON_PROTOCOL_EXIT_PARTICIPANT)NTSRV_EXE_DONE(w->close_kind?0:ntsrv_exe_service_request_close(w,FALSE));
    if(w && (w->wow || w->native_gui_launcher))NTSRV_EXE_DONE(ERROR_NOT_SUPPORTED);
    ntsrv_exe_frontend_t *f=w?ntsrv_exe_service_frontend_by_identity(s,ntsrv_exe_service_worker_root(c)):&c->frontend;
    if(!f || !f->registered)NTSRV_EXE_DONE(ERROR_NOT_READY);
    f->close_requested=TRUE;ntsrv_exe_reconcile(f);ntsrv_exe_wake(s);NTSRV_EXE_DONE(0);
}
DWORD ntsrv_exe_base_service_frontend_usage(NTSRV_EXE_ARGS,DWORD *pending,DWORD *tasks){
    NTSRV_EXE_LOCK;
    if(!c->frontend.registered)NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    *pending=*tasks=0;
    NTSRV_EXE_ROUTES(r)if(r->root==&c->frontend && r->io_requested && !r->delivered)*pending=1;
    NTSRV_EXE_WATCHES(w)if(w->frontend_association==c->frontend.association){
        if(w->kind==NTSRV_EXE_BASE_WORKER_DOS)*tasks+=ntsrv_exe_service_dos_count(w->console);
        else{
            ntsrv_exe_peer_t *p=ntsrv_exe_service_connection_by_generation(s,w->process.SequenceNumber);
            if(p && p->native_inflight)*pending=1;
        }
    }
    NTSRV_EXE_DONE(0);
}
DWORD ntsrv_exe_base_service_wait_frontend_console_restored(NTSRV_EXE_ARGS){
    NTSRV_EXE_LOCK;
    ntsrv_exe_frontend_t *f=ntsrv_exe_service_frontend_by_identity(s,c->retained_frontend_root);
    if(!f || c->frontend_return_complete)NTSRV_EXE_DONE(0);
    if(f->native.creator_generation!=gen){
        ntsrv_exe_peer_t *parent=ntsrv_exe_service_connection_by_generation(s,c->execution_worker_generation);
        if(c->wow || !c->dos_completion_read || !parent || !parent->native_worker || !parent->native_inflight)NTSRV_EXE_DONE(0);
        /* Submit waits for the parent carrier's presentation acknowledgment.
         * Only a private capability copy may outlive the locked root lookup. */
        HANDLE cap=NULL,target=NULL,receipt=NULL;
        DWORD request=0,error=ntsrv_exe_copy(f->capability,&cap,SYNCHRONIZE);
        if(error)NTSRV_EXE_DONE(error);
        LeaveCriticalSection(&s->lock);
        error=ntsrv_exe_base_service_submit_native_request(c,pid,gen,COMMON_CODEC_NATIVE_REQUEST_PARENT_RESUME,
            cap,NULL,&target,&receipt,&request);
        lib_win32_handle_discard(&cap);lib_win32_handle_discard(&target);lib_win32_handle_discard(&receipt);
        return error;
    }
    c->frontend_return_pending=TRUE;
    ntsrv_exe_service_retire_completed_root(c);SetEvent(f->state_changed);
    while(!c->frontend_return_complete && ntsrv_exe_service_frontend_by_identity(s,c->retained_frontend_root))
        SleepConditionVariableCS(&s->frontend_changed,&s->lock,INFINITE);
    NTSRV_EXE_DONE(0);
}
DWORD ntsrv_exe_base_service_frontend_console_restored(NTSRV_EXE_ARGS){
    NTSRV_EXE_LOCK;
    if(!c->frontend.closing || c->frontend.close_draining)NTSRV_EXE_DONE(ERROR_INVALID_STATE);
    ntsrv_exe_complete(&c->frontend);NTSRV_EXE_DONE(0);
}
DWORD ntsrv_exe_base_service_frontend_close_quiesced(NTSRV_EXE_ARGS){
    NTSRV_EXE_LOCK;
    if(!c->frontend.close_requested)NTSRV_EXE_DONE(ERROR_INVALID_STATE);
    c->frontend.native.close_returned=TRUE;SetEvent(s->frontend_lifetime_changed);
    NTSRV_EXE_DONE(0);
}
DWORD ntsrv_exe_base_service_frontend_lease_ready(NTSRV_EXE_ARGS){
    NTSRV_EXE_LOCK;
    ntsrv_exe_frontend_t *f=&c->frontend;
    if(!f->registered)NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    f->native.idle=f->native.borrowed;
    if(!f->native.borrowed){f->closing=TRUE;SetEvent(f->state_changed);}
    ntsrv_exe_complete(f);NTSRV_EXE_DONE(0);
}
DWORD ntsrv_exe_base_service_retire_frontend_instance(NTSRV_EXE_ARGS,const common_frontend_key *key,DWORD *action){
    *action=0;
    NTSRV_EXE_INSTANCE;
    if(f->closing)*action=COMMON_PROTOCOL_FRONTEND_RETIRE_FINAL_CLOSE;
    else if(f->close_draining){
        if(!f->native.close_returned)*action=COMMON_PROTOCOL_FRONTEND_RETIRE_RETURN_CONSOLE;
    }else if(f->native.lease_registered && !f->native.idle && !f->terminal_retire && !f->close_requested){
        ntsrv_exe_peer_t *p=ntsrv_exe_service_connection_by_generation(s,f->native.creator_generation);
        if((!p || p->frontend_return_pending) && !f->io_route)*action=COMMON_PROTOCOL_FRONTEND_RETIRE_PARK;
    }
    NTSRV_EXE_DONE(0);
}
DWORD ntsrv_exe_base_service_retire_workerless_frontend(NTSRV_EXE_ARGS,DWORD *action){
    return ntsrv_exe_base_service_retire_frontend_instance(c,pid,gen,&c->frontend.key,action);
}
DWORD ntsrv_exe_base_service_close_frontend_instance(NTSRV_EXE_ARGS,const common_frontend_key *key){
    NTSRV_EXE_INSTANCE;
    f->close_requested=TRUE;
    if(!f->embedded)f->closing=TRUE;
    ntsrv_exe_reconcile(f);NTSRV_EXE_DONE(0);
}
static void ntsrv_exe_discard(ntsrv_exe_frontend_t *f){
    ntsrv_exe_service_t *s=f->owner->service;
    NTSRV_EXE_ROUTES(r)if(r->root==f)ntsrv_exe_service_delete_frontend(r);
    NTSRV_EXE_CONTEXTS(ctx)if(ctx->root==f)ntsrv_exe_service_delete_console_context(ctx);
    for(DWORD i=0;i<f->native.console_member_watch_count;i++)lib_win32_process_observation_unwatch(f->native.console_member_watches[i]);
    if(f->native.console_member_watches)HeapFree(GetProcessHeap(),0,f->native.console_member_watches);
    RemoveEntryList(&f->instance_link);
    ntsrv_exe_service_release_frontend_association(f->association);
    lib_win32_handle_discard(&f->capability);lib_win32_handle_discard(&f->state_changed);lib_win32_handle_discard(&f->native.restored);
    if(f->embedded)HeapFree(GetProcessHeap(),0,f);
    else f->registered=FALSE;
    ntsrv_exe_wake(s);
}
DWORD ntsrv_exe_base_service_unregister_frontend_instance(NTSRV_EXE_ARGS,const common_frontend_key *key){
    NTSRV_EXE_INSTANCE;
    if(!f->embedded)NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    if(!f->closing)NTSRV_EXE_DONE(ERROR_BUSY);
    ntsrv_exe_discard(f);NTSRV_EXE_DONE(0);
}
void ntsrv_exe_service_revoke_host_frontends(ntsrv_exe_peer_t *c){
    ntsrv_exe_service_t *s=c->service;
    NTSRV_EXE_ROOTS(f)if(f->owner==c)ntsrv_exe_service_drain_frontend(f,TRUE);
}
void ntsrv_exe_service_release_frontend_instances(ntsrv_exe_peer_t *c){
    ntsrv_exe_service_t *s=c->service;
    NTSRV_EXE_ROOTS(f)if(f->owner==c)ntsrv_exe_discard(f);
}
void ntsrv_exe_service_detach_host(ntsrv_exe_peer_t *c){
    ntsrv_exe_service_t *s=c->service;
    lib_win32_handle_discard(&c->frontend_start_process);
    ntsrv_exe_service_clear_frontend_channel(c);
    ntsrv_exe_service_clear_frontend(c);
    ntsrv_exe_service_revoke_host_frontends(c);
    ntsrv_exe_service_release_frontend_instances(c);
    lib_win32_process_observation_unwatch(c->frontend_exit_watch);
    ntsrv_exe_service_release_console_identities(c);
    NTSRV_EXE_ROUTES(r)if(r->worker && s->compare_handles(c->process.ProcessHandle,r->worker))ntsrv_exe_service_depart_worker(r);
    ntsrv_exe_service_signal_frontend_states(s);
}
