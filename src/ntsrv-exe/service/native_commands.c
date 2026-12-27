#include <service_internal.h>
#include "common/base-srv/scope_interface.h"
#include "lib-win32/process-observation/observation_interface.h"
#include "lib-win32/process-image/native_image_interface.h"

typedef ntsrv_exe_base_win32_record ntsrv_exe_record_t;
static DWORD ntsrv_exe_done(ntsrv_exe_service_t *s,DWORD error)
{
    LeaveCriticalSection(&s->lock);
    return error;
}
static BOOL ntsrv_exe_occupied(ntsrv_exe_peer_t *c)
{
    return c->reservation || c->pending_creation || c->registered_worker ||
        c->native_worker || c->parent_wait || (c->completed_receipt && !c->dos_completion_read);
}
DWORD ntsrv_exe_base_service_create_native_reservation(ntsrv_exe_peer_t *c,DWORD pid,DWORD g,DWORD type,uint64_t *id)
{
    if(!id || !common_protocol_native_launch_type_is_valid(type))return ERROR_INVALID_PARAMETER;
    *id=0;
    ntsrv_exe_service_t *s=c->service;
    EnterCriticalSection(&s->lock);
    if(!ntsrv_exe_base_service_peer(c,pid,g))return ntsrv_exe_done(s,ERROR_ACCESS_DENIED);
    if(ntsrv_exe_occupied(c) || c->selected_native_generation)return ntsrv_exe_done(s,ERROR_INVALID_STATE);
    BOOL text=common_protocol_native_launch_type_is_text(type);
    ntsrv_exe_base_worker_kind kind=text ? NTSRV_EXE_BASE_WORKER_NATIVE : NTSRV_EXE_BASE_WORKER_NATIVE_GUI_LAUNCHER;
    DWORD error=text && !c->console ? ntsrv_exe_service_allocate_console(s,&c->console) : 0;
    if(!error)error=ntsrv_exe_base_reservation_create_kind(s->reservations,pid,g,0,c->console,kind,type,id);
    if(!error){
        c->reservation=*id;
        c->reservation_kind=kind;
        c->native_request_type=type;
    }
    return ntsrv_exe_done(s,error);
}
static ntsrv_exe_peer_t *ntsrv_exe_selected(ntsrv_exe_peer_t *c)
{
    ntsrv_exe_peer_t *w;
    NTSRV_EXE_SERVICE_EACH_CONNECTION(w,c->service){
        if(!w->native_worker || w->worker_failed)continue;
        if(c->selected_native_generation ? w->process.SequenceNumber==c->selected_native_generation :
           c->reservation && w->reservation==c->reservation)return w;
    }
    return NULL;
}
static DWORD ntsrv_exe_retain(ntsrv_exe_peer_t *w,HANDLE *out)
{
    if(!w)return ERROR_NOT_READY;
    ntsrv_exe_watch_t *watch=ntsrv_exe_service_find_worker_watch(w->service,w->process.SequenceNumber);
    if((watch && watch->close_kind) || WaitForSingleObject(w->process.ProcessHandle,0)!=WAIT_TIMEOUT)
        return ERROR_PROCESS_ABORTED;
    return lib_win32_process_observation_retain(w->process.ProcessHandle,out) ? 0 : GetLastError();
}
DWORD ntsrv_exe_base_service_retain_native_command_worker(ntsrv_exe_peer_t *c,DWORD pid,DWORD g,HANDLE *out)
{
    *out=NULL;
    ntsrv_exe_service_t *s=c->service;
    EnterCriticalSection(&s->lock);
    if(!ntsrv_exe_base_service_peer(c,pid,g))return ntsrv_exe_done(s,ERROR_ACCESS_DENIED);
    ntsrv_exe_peer_t *w=ntsrv_exe_selected(c);
    if(c->selected_native_generation && (!w || w->console!=c->console ||
       (c->retained_frontend_root && ntsrv_exe_service_worker_root(w) && ntsrv_exe_service_worker_root(w)!=c->retained_frontend_root)))
        return ntsrv_exe_done(s,ERROR_PROCESS_ABORTED);
    return ntsrv_exe_done(s,ntsrv_exe_retain(w,out));
}
DWORD ntsrv_exe_base_service_select_native_worker(ntsrv_exe_peer_t *c,DWORD pid,DWORD g,HANDLE *out)
{
    *out=NULL;
    ntsrv_exe_service_t *s=c->service;
    EnterCriticalSection(&s->lock);
    if(!ntsrv_exe_base_service_peer(c,pid,g))return ntsrv_exe_done(s,ERROR_ACCESS_DENIED);
    if(ntsrv_exe_occupied(c))return ntsrv_exe_done(s,ERROR_INVALID_STATE);
    ntsrv_exe_peer_t *w;
    NTSRV_EXE_SERVICE_EACH_CONNECTION(w,s){
        if(!w->native_worker || w->native_gui_launcher || w->worker_failed ||
           !c->console || c->console!=w->console)continue;
        uint64_t root=ntsrv_exe_service_worker_root(w);
        if(root && root!=c->retained_frontend_root && root!=c->frontend.key.instance)continue;
        DWORD error=ntsrv_exe_retain(w,out);
        if(!error)c->selected_native_generation=w->process.SequenceNumber;
        return ntsrv_exe_done(s,error);
    }
    return ntsrv_exe_done(s,ERROR_NOT_FOUND);
}
static VOID CALLBACK ntsrv_exe_startup_exit(PVOID context,BOOLEAN timed)
{
    ntsrv_exe_service_t *s=context;
    (void)timed;
    EnterCriticalSection(&s->lock);
    WakeAllConditionVariable(&s->frontend_changed);
    LeaveCriticalSection(&s->lock);
}
static BOOL ntsrv_exe_start_pending(ntsrv_exe_peer_t *c)
{
    ntsrv_exe_peer_t *other;
    NTSRV_EXE_SERVICE_EACH_CONNECTION(other,c->service)
        if(other->starting_native_text && other->console==c->console)return TRUE;
    return FALSE;
}
DWORD ntsrv_exe_base_service_start_native_worker(ntsrv_exe_peer_t *c,DWORD pid,DWORD g,DWORD type,HANDLE *out)
{
    BOOL text=common_protocol_native_launch_type_is_text(type);
    *out=NULL;
    ntsrv_exe_service_t *s=c->service;
    EnterCriticalSection(&s->lock);
    /* Serialize selection and reservation per console, never the process launch. */
    while(text && c->console && ntsrv_exe_start_pending(c))
        if(!SleepConditionVariableCS(&s->frontend_changed,&s->lock,INFINITE))
            return ntsrv_exe_done(s,GetLastError());
    DWORD error=text ? ntsrv_exe_base_service_select_native_worker(c,pid,g,out) : ERROR_NOT_FOUND;
    if(!error)c->native_request_type=type;
    if(error!=ERROR_NOT_FOUND)return ntsrv_exe_done(s,error);
    uint64_t id;
    error=ntsrv_exe_base_service_create_native_reservation(c,pid,g,type,&id);
    if(error)return ntsrv_exe_done(s,error);
    c->starting_native_text=text;
    LeaveCriticalSection(&s->lock);
    WCHAR path[MAX_PATH],line[MAX_PATH+64];
    STARTUPINFOW startup={sizeof(startup)};
    startup.dwFlags=STARTF_USESHOWWINDOW;
    startup.wShowWindow=SW_HIDE;
    error=compat_guest_fs_product_path_w(L"system32\\ntvwm.exe",path,ARRAYSIZE(path));
    if(!error){
        swprintf_s(line,ARRAYSIZE(line),L"\"%ls\" --id=%lu %ls",path,common_base_srv_broker_run16_id,
            text ? L"--cui-worker" : L"--gui-launcher");
        error=ntsrv_exe_broker_worker_start(c,pid,g,id,path,line,NULL,text ? CREATE_NEW_CONSOLE : CREATE_NO_WINDOW,
            &startup,NULL,NULL,out);
    }
    if(!error){
        HANDLE wait;
        if(!RegisterWaitForSingleObject(&wait,*out,ntsrv_exe_startup_exit,s,INFINITE,WT_EXECUTEONLYONCE))error=GetLastError();
        else{
            EnterCriticalSection(&s->lock);
            while(!ntsrv_exe_selected(c)){
                if(WaitForSingleObject(*out,0)!=WAIT_TIMEOUT){error=ERROR_PROCESS_ABORTED;break;}
                if(!SleepConditionVariableCS(&s->frontend_changed,&s->lock,INFINITE)){error=GetLastError();break;}
            }
            LeaveCriticalSection(&s->lock);
            UnregisterWaitEx(wait,INVALID_HANDLE_VALUE);
        }
        if(error){CloseHandle(*out);*out=NULL;}
    }
    if(error)ntsrv_exe_base_service_release_reservation(c,pid,g,id);
    if(text){
        EnterCriticalSection(&s->lock);
        c->starting_native_text=FALSE;
        WakeAllConditionVariable(&s->frontend_changed);
        LeaveCriticalSection(&s->lock);
    }
    return error;
}
static void ntsrv_exe_release(ntsrv_exe_record_t *r)
{
    lib_win32_process_observation_unwatch(r->gui_wait);
    if(r->gui_process)CloseHandle(r->gui_process);
    if(r->receipt)CloseHandle(r->receipt);
    HeapFree(GetProcessHeap(),0,r);
}
void ntsrv_exe_service_clear_pending_win32record(ntsrv_exe_peer_t *c)
{
    if(c->pending_win32record)ntsrv_exe_release(c->pending_win32record);
    c->pending_win32record=NULL;
}
static void ntsrv_exe_report(ntsrv_exe_peer_t *c,DWORD error)
{
    if(c && c->native_start_event && !c->native_start_reported){
        c->native_start_reported=TRUE;
        c->native_start_status=error;
        SetEvent(c->native_start_event);
    }
}
static void ntsrv_exe_complete(ntsrv_exe_service_t *s,ntsrv_exe_record_t *r,DWORD error)
{
    ntsrv_exe_peer_t *c=ntsrv_exe_service_connection_by_generation(s,r->launcher_generation);
    RemoveEntryList(&r->link);
    r->completed=TRUE;
    r->completion_error=error;
    if(c){
        ntsrv_exe_service_clear_pending_win32record(c);
        c->pending_win32record=r;
        ntsrv_exe_report(c,error);
    }
    if(r->receipt)SetEvent(r->receipt);
    if(!c)ntsrv_exe_release(r);
}
void ntsrv_exe_service_clear_win32records(ntsrv_exe_peer_t *w)
{
    /* A creator can disappear between Start and Submit. Only retire its
     * exact, unbound reservation. A resident carrier belongs to its root. */
    if(!w->native_worker && w->reservation && !w->selected_native_generation &&
        w->reservation_kind>=NTSRV_EXE_BASE_WORKER_NATIVE){
        ntsrv_exe_peer_t *worker=ntsrv_exe_selected(w);
        ntsrv_exe_watch_t *watch=worker ? ntsrv_exe_service_find_worker_watch(w->service,worker->process.SequenceNumber) : NULL;
        if(watch && watch->reservation==w->reservation && !worker->native_inflight &&
            !watch->frontend_association && !watch->close_kind)ntsrv_exe_service_request_close(watch,FALSE);
    }
    common_codec_native_launch_free(&w->native_command);
    while(!IsListEmpty(&w->win32records))
        ntsrv_exe_complete(w->service,CONTAINING_RECORD(w->win32records.Flink,ntsrv_exe_record_t,link),ERROR_PROCESS_ABORTED);
    w->native_inflight=0;
    ntsrv_exe_peer_t *c;
    NTSRV_EXE_SERVICE_EACH_CONNECTION(c,w->service)
        if(c->native_start_worker==w->process.SequenceNumber)ntsrv_exe_report(c,ERROR_PROCESS_ABORTED);
}
BOOL ntsrv_exe_service_prune_gui_records(ntsrv_exe_service_t *s)
{
    LIST_ENTRY *i=s->gui_records.Flink;
    BOOL changed=FALSE;
    while(i!=&s->gui_records){
        ntsrv_exe_record_t *r=CONTAINING_RECORD(i,ntsrv_exe_record_t,link);
        i=i->Flink;
        if(WaitForSingleObject(r->gui_process,0)==WAIT_OBJECT_0){
            DWORD error=GetExitCodeProcess(r->gui_process,&r->exit_code) ? 0 : GetLastError();
            ntsrv_exe_complete(s,r,error);
            changed=TRUE;
        }
    }
    return changed;
}
static DWORD ntsrv_exe_queue(ntsrv_exe_peer_t *c,DWORD pid,DWORD g,DWORD op,HANDLE cap,const VDM_NATIVE *start)
{
    ntsrv_exe_service_t *s=c->service;
    if(!ntsrv_exe_base_service_peer(c,pid,g))return ERROR_ACCESS_DENIED;
    if(op==COMMON_CODEC_NATIVE_REQUEST_LAUNCH){
        if(!start)return ERROR_INVALID_PARAMETER;
        if(common_codec_native_launch_validate(start))return ERROR_INVALID_DATA;
    }else if(op!=COMMON_CODEC_NATIVE_REQUEST_PARENT_RESUME || start)return ERROR_INVALID_PARAMETER;
    ntsrv_exe_frontend_t *f=cap ? ntsrv_exe_service_frontend_by_capability(s,cap) : NULL;
    if(cap && (!f || f->key.instance!=c->retained_frontend_root || !ntsrv_exe_service_frontend_open(f)))
        return ERROR_ACCESS_DENIED;
    if(c->native_command_pending)return ERROR_BUSY;
    if(!start){
        BOOL needed=FALSE;
        DWORD error=ntsrv_exe_service_prepare_parent_resume(c,f ? f->key.instance : 0,&needed);
        if(error)return error;
        if(!needed){c->dos_completion_read=FALSE;return 0;}
    }
    ntsrv_exe_peer_t *w=ntsrv_exe_selected(c);
    if(!w)return ERROR_NOT_READY;
    if((!f)!=w->native_gui_launcher)return ERROR_ACCESS_DENIED;
    DWORD generation=w->process.SequenceNumber;
    DWORD error=start ? common_codec_native_launch_copy(&c->native_command,start) : 0;
    if(!error && f){
        error=ntsrv_exe_base_service_request_frontend(c,pid,g,cap);
        if(!error)error=ntsrv_exe_service_acquire_console_context(f,w->console,generation,&c->frontend_execution);
        if(!error && !DuplicateHandle(GetCurrentProcess(),cap,GetCurrentProcess(),&c->channel_frontend,
            SYNCHRONIZE,FALSE,0))error=GetLastError();
        if(!error)c->frontend_channel_root=f->key.instance;
    }
    if(error){
        common_codec_native_launch_free(&c->native_command);
        ntsrv_exe_service_clear_frontend_channel(c);
        return error;
    }
    if(!start)c->dos_completion_read=FALSE;
    c->native_start_worker=c->channel_worker_generation=generation;
    c->native_command_pending=TRUE;
    WakeAllConditionVariable(&s->frontend_changed);
    return 0;
}
DWORD ntsrv_exe_service_queue_native_command(ntsrv_exe_peer_t *c,DWORD pid,DWORD g,DWORD op,HANDLE cap,const VDM_NATIVE *start)
{
    EnterCriticalSection(&c->service->lock);
    return ntsrv_exe_done(c->service,ntsrv_exe_queue(c,pid,g,op,cap,start));
}
DWORD ntsrv_exe_base_service_submit_native_request(ntsrv_exe_peer_t *c,DWORD pid,DWORD g,DWORD op,HANDLE cap,
    VDM_NATIVE *start,HANDLE *target,HANDLE *receipt,DWORD *request)
{
    ntsrv_exe_service_t *s=c->service;
    *target=*receipt=NULL;
    *request=0;
    EnterCriticalSection(&s->lock);
    if(c->native_start_event || c->native_command_pending)return ntsrv_exe_done(s,ERROR_BUSY);
    c->native_start_event=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!c->native_start_event)return ntsrv_exe_done(s,GetLastError());
    c->native_start_reported=FALSE;
    DWORD error=ntsrv_exe_queue(c,pid,g,op,cap,start);
    if(!error && c->native_command_pending){
        ntsrv_exe_peer_t *w=ntsrv_exe_selected(c);
        HANDLE waits[]={c->native_start_event,c->process.ProcessHandle,NULL,NULL};
        DWORD count=3;
        error=ntsrv_exe_retain(w,waits+2);
        if(!error && cap){
            ntsrv_exe_frontend_t *f=ntsrv_exe_service_frontend_by_capability(s,cap);
            if(f && lib_win32_process_observation_retain(f->owner->process.ProcessHandle,waits+3))count++;
            else error=ERROR_PIPE_NOT_CONNECTED;
        }
        LeaveCriticalSection(&s->lock);
        if(!error)WaitForMultipleObjects(count,waits,FALSE,INFINITE);
        if(waits[2])CloseHandle(waits[2]);
        if(waits[3])CloseHandle(waits[3]);
        EnterCriticalSection(&s->lock);
        if(!error)error=c->native_start_reported ? c->native_start_status : ERROR_PROCESS_ABORTED;
        if(!error){
            *target=c->native_start_target;
            *receipt=c->native_start_receipt;
            *request=c->native_start_request;
            c->native_start_target=c->native_start_receipt=NULL;
        }
    }
    CloseHandle(c->native_start_event);
    c->native_start_event=NULL;
    if(error && c->native_command_pending){
        common_codec_native_launch_free(&c->native_command);
        c->native_command_pending=FALSE;
        ntsrv_exe_service_clear_frontend_channel(c);
    }
    return ntsrv_exe_done(s,error);
}
static DWORD ntsrv_exe_take(ntsrv_exe_peer_t *w,DWORD pid,DWORD g,VDM_NATIVE *start,HANDLE *sender,HANDLE *execution,
    HANDLE *frontend,DWORD *request,DWORD *caller)
{
    ntsrv_exe_service_t *s=w->service;
    if(!start || !sender || !execution || !frontend || !request || !caller)return ERROR_INVALID_PARAMETER;
    *sender=*execution=*frontend=NULL;
    *request=*caller=0;
    ZeroMemory(start,sizeof(*start));
    if(!ntsrv_exe_base_service_peer(w,pid,g) || !w->native_worker)return ERROR_ACCESS_DENIED;
    ntsrv_exe_peer_t *c;
    NTSRV_EXE_SERVICE_EACH_CONNECTION(c,s){
        if(!c->native_command_pending || c->channel_worker_generation!=g)continue;
        if(c->channel_frontend){
            if(!ntsrv_exe_service_frontend_by_capability(s,c->channel_frontend)){
                ntsrv_exe_report(c,ERROR_PIPE_NOT_CONNECTED);
                continue;
            }
            if(!c->frontend_execution)return ERROR_PIPE_NOT_CONNECTED;
            DWORD error=ntsrv_exe_service_authorize_worker_io(w,pid);
            if(error)return error;
        }
        if(!DuplicateHandle(GetCurrentProcess(),c->process.ProcessHandle,GetCurrentProcess(),sender,
           PROCESS_DUP_HANDLE|PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,0))return GetLastError();
        if(c->native_command.fields[1].data){
            ntsrv_exe_record_t *r=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*r));
            if(!r){CloseHandle(*sender);*sender=NULL;return ERROR_NOT_ENOUGH_MEMORY;}
            r->request=++w->next_win32record;
            r->worker_generation=g;
            r->launcher_generation=c->process.SequenceNumber;
            r->gui=w->native_gui_launcher;
            r->native_type=c->native_request_type;
            InsertTailList(&w->win32records,&r->link);
            *request=r->request;
            w->native_inflight++;
            w->native_activity_root=c->frontend_channel_root;
        }
        c->native_start_request=*request;
        *caller=c->process.SequenceNumber;
        *execution=c->frontend_execution;
        *frontend=c->channel_frontend;
        c->frontend_execution=c->channel_frontend=NULL;
        *start=c->native_command;
        ZeroMemory(&c->native_command,sizeof(*start));
        c->native_command_pending=FALSE;
        return 0;
    }
    return ERROR_NOT_FOUND;
}
#define NTSRV_EXE_COMMAND ntsrv_exe_peer_t *w,DWORD pid,DWORD g,VDM_NATIVE *start,HANDLE *sender,HANDLE *execution,HANDLE *frontend,DWORD *request,DWORD *caller
DWORD ntsrv_exe_service_take_native_command(NTSRV_EXE_COMMAND)
{
    EnterCriticalSection(&w->service->lock);
    return ntsrv_exe_done(w->service,ntsrv_exe_take(w,pid,g,start,sender,execution,frontend,request,caller));
}
DWORD ntsrv_exe_base_service_get_next_native_command(NTSRV_EXE_COMMAND)
{
    ntsrv_exe_service_t *s=w->service;
    EnterCriticalSection(&s->lock);
    for(;;){
        if(!ntsrv_exe_base_service_peer(w,pid,g) || !w->native_worker)return ntsrv_exe_done(s,ERROR_ACCESS_DENIED);
        ntsrv_exe_watch_t *watch=ntsrv_exe_service_find_worker_watch(s,g);
        if(!watch || WaitForSingleObject(w->process.ProcessHandle,0)!=WAIT_TIMEOUT)
            return ntsrv_exe_done(s,ERROR_PROCESS_ABORTED);
        if(watch->close_kind)return ntsrv_exe_done(s,ERROR_CANCELLED);
        DWORD error=ntsrv_exe_take(w,pid,g,start,sender,execution,frontend,request,caller);
        /* The preceding command may still be returning its presentation.
         * Preserve the queued command across the two-sided release. */
        if(error!=ERROR_NOT_FOUND && error!=ERROR_BUSY)return ntsrv_exe_done(s,error);
        if(!SleepConditionVariableCS(&s->frontend_changed,&s->lock,INFINITE))return ntsrv_exe_done(s,GetLastError());
    }
}
static ntsrv_exe_record_t *ntsrv_exe_find_record(ntsrv_exe_peer_t *w,DWORD request)
{
    for(LIST_ENTRY *i=w->win32records.Flink;i!=&w->win32records;i=i->Flink){
        ntsrv_exe_record_t *r=CONTAINING_RECORD(i,ntsrv_exe_record_t,link);
        if(r->request==request)return r;
    }
    return NULL;
}
DWORD ntsrv_exe_base_service_bind_native_target(ntsrv_exe_peer_t *w,DWORD pid,DWORD g,DWORD request,HANDLE target,HANDLE receipt)
{
    ntsrv_exe_service_t *s=w->service;
    EnterCriticalSection(&s->lock);
    if(!ntsrv_exe_base_service_peer(w,pid,g) || !w->native_worker)return ntsrv_exe_done(s,ERROR_ACCESS_DENIED);
    ntsrv_exe_record_t *r=ntsrv_exe_find_record(w,request);
    if(!r || r->receipt)return ntsrv_exe_done(s,ERROR_INVALID_STATE);
    DWORD machine,subsystem,error=lib_win32_process_image_native_process_image(target,&machine,&subsystem);
    if(error || common_protocol_native_launch_type_from_image(machine,subsystem)!=r->native_type ||
        WaitForSingleObject(receipt,0)!=WAIT_TIMEOUT)return ntsrv_exe_done(s,ERROR_ACCESS_DENIED);
    if(!lib_win32_process_observation_retain(target,&r->gui_process))return ntsrv_exe_done(s,GetLastError());
    if(!DuplicateHandle(GetCurrentProcess(),receipt,GetCurrentProcess(),&r->receipt,
        EVENT_MODIFY_STATE|SYNCHRONIZE,FALSE,0))return ntsrv_exe_done(s,GetLastError());
    r->native_machine=machine;
    r->process_id=GetProcessId(target);
    r->worker_generation=g;
    lib_win32_process_image_native_process_path(target,r->image,ARRAYSIZE(r->image));
    if(r->gui){
        if(!lib_win32_process_observation_watch(r->gui_process,s->frontend_lifetime_changed,&r->gui_wait))return ntsrv_exe_done(s,GetLastError());
    }
    ntsrv_exe_service_observation_bind(s,g,request,target);
    return ntsrv_exe_done(s,0);
}
DWORD ntsrv_exe_base_service_native_startup_result(ntsrv_exe_peer_t *w,DWORD pid,DWORD g,DWORD caller,DWORD request,
    DWORD status,HANDLE target,HANDLE receipt)
{
    ntsrv_exe_service_t *s=w->service;
    EnterCriticalSection(&s->lock);
    if(!ntsrv_exe_base_service_peer(w,pid,g) || !w->native_worker)return ntsrv_exe_done(s,ERROR_ACCESS_DENIED);
    ntsrv_exe_peer_t *c=ntsrv_exe_service_connection_by_generation(s,caller);
    ntsrv_exe_record_t *r=ntsrv_exe_find_record(w,request);
    if((request && (!r || r->launcher_generation!=caller || r->startup_delivered)) ||
        (c && (c->native_start_worker!=g || c->native_start_request!=request)))return ntsrv_exe_done(s,ERROR_INVALID_STATE);
    if(!status && r){
        if(!s->compare_handles(target,r->gui_process) || !s->compare_handles(receipt,r->receipt))
            return ntsrv_exe_done(s,ERROR_ACCESS_DENIED);
        if(c && c->native_start_event && (!lib_win32_process_observation_retain(target,&c->native_start_target) ||
            !DuplicateHandle(GetCurrentProcess(),receipt,GetCurrentProcess(),&c->native_start_receipt,SYNCHRONIZE,FALSE,0))){
            status=GetLastError();
            if(c->native_start_target)CloseHandle(c->native_start_target);
            c->native_start_target=NULL;
        }
        r->startup_delivered=TRUE;
        if(r->gui){
            RemoveEntryList(&r->link);
            InsertTailList(&s->gui_records,&r->link);
            w->native_inflight--;
            ntsrv_exe_service_prune_gui_records(s);
        }
    }
    ntsrv_exe_report(c,status);
    return ntsrv_exe_done(s,0);
}
DWORD ntsrv_exe_base_service_complete_native_request(ntsrv_exe_peer_t *w,DWORD pid,DWORD g,DWORD request,
    DWORD code,DWORD io_error,DWORD flags)
{
    ntsrv_exe_service_t *s=w->service;
    EnterCriticalSection(&s->lock);
    if(!ntsrv_exe_base_service_peer(w,pid,g) || !w->native_worker)return ntsrv_exe_done(s,ERROR_ACCESS_DENIED);
    if(flags&~COMMON_PROTOCOL_NATIVE_COMPLETION_CONSOLE_EMPTY)return ntsrv_exe_done(s,ERROR_INVALID_DATA);
    if(!request)return ntsrv_exe_done(s,0);
    ntsrv_exe_record_t *r=ntsrv_exe_find_record(w,request);
    if(!r)return ntsrv_exe_done(s,ERROR_INVALID_STATE);
    ntsrv_exe_peer_t *c=ntsrv_exe_service_connection_by_generation(s,r->launcher_generation);
    w->native_inflight--;
    if(!w->native_inflight)w->native_activity_root=0;
    r->exit_code=code;
    r->io_error=io_error;
    r->io_flags=flags;
    ntsrv_exe_complete(s,r,0);
    if(c){
        ntsrv_exe_service_clear_frontend_channel(c);
        if(flags&COMMON_PROTOCOL_NATIVE_COMPLETION_CONSOLE_EMPTY)ntsrv_exe_service_retire_completed_root(c);
    }
    ntsrv_exe_service_signal_frontend_states(s);
    return ntsrv_exe_done(s,0);
}
DWORD ntsrv_exe_base_service_finish_native_request(ntsrv_exe_peer_t *c,DWORD pid,DWORD g,DWORD request,DWORD *code,DWORD *completed)
{
    ntsrv_exe_service_t *s=c->service;
    *code=*completed=0;
    EnterCriticalSection(&s->lock);
    if(!ntsrv_exe_base_service_peer(c,pid,g))return ntsrv_exe_done(s,ERROR_ACCESS_DENIED);
    ntsrv_exe_record_t *r=c->pending_win32record;
    if(!r || r->request!=request)return ntsrv_exe_done(s,ERROR_NOT_FOUND);
    *completed=!r->completion_error;
    *code=r->exit_code;
    DWORD error=r->completion_error ? r->completion_error : r->io_error;
    ntsrv_exe_service_clear_pending_win32record(c);
    return ntsrv_exe_done(s,error);
}
