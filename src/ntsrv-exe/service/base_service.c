#include <service_internal.h>
#include "lib-win32/process-observation/observation_interface.h"

/* The typed service entries run one provider transaction at a time.
   The provider consumes a thread-local CSR view only during the call. */
#define NTSRV_EXE_BEGIN_CALL() ntsrv_exe_service_t *s=p->service; if(!ntsrv_exe_base_service_peer(p,pid,gen))return ERROR_ACCESS_DENIED; EnterCriticalSection(&s->lock)
static DWORD ntsrv_exe_leave_call(ntsrv_exe_service_t *s,DWORD error)
{
    LeaveCriticalSection(&s->lock);
    return error;
}
static DWORD ntsrv_exe_dos_status(NTSTATUS status)
{
    return NT_SUCCESS(status)?0:RtlNtStatusToDosError(status);
}
DWORD ntsrv_exe_service_dos_count(HANDLE console)
{
    DWORD count=0;
    for(PCONSOLERECORD c=DOSHead;c;c=c->Next)if(console && console==c->hConsole)
        for(PDOSRECORD d=c->DOSRecord;d;d=d->DOSRecordNext)
            if(d->VDMState==VDM_BUSY || d->VDMState==VDM_TO_TAKE_A_COMMAND)count++;
    return count;
}
static ntsrv_exe_peer_t *ntsrv_exe_resident_dos(ntsrv_exe_peer_t *p)
{
    ntsrv_exe_peer_t *other;
    NTSRV_EXE_SERVICE_EACH_CONNECTION(other,p->service)
        if(other->process.fVDM && !other->wow && p->console && other->console==p->console)return other;
    return NULL;
}
void ntsrv_exe_service_resources_init(compat_server_base_resource_scope *ctx,ntsrv_exe_peer_t *p,DWORD role,BOOL resident)
{
    ntsrv_exe_service_t *s=p->service;
    compat_server_base_initialize_resource_scope(ctx,&p->streams,p->process.SequenceNumber,role,&s->next_wait_receipt);
    if(p->reservation)ctx->reservation=ntsrv_exe_base_reservation_borrow_streams(s->reservations,p->reservation);
    ntsrv_exe_peer_t *worker=resident?ntsrv_exe_resident_dos(p):NULL;
    if(worker)ctx->resident=(compat_server_base_receipt_route){&s->lock,&worker->streams};
}
static NTSTATUS ntsrv_exe_invoke(ntsrv_exe_peer_t *p,BASE_API_MSG *m,PCSR_API_ROUTINE operation)
{
    CSR_THREAD caller={&p->process,p->process.ClientId};
    compat_server_base_resource_scope ctx;
    ntsrv_exe_service_resources_init(&ctx,p,operation==BaseSrvGetNextVDMCommand?COMPAT_BASE_BROKER_VDM_WORKER_WAIT:
        COMPAT_BASE_BROKER_VDM_PARENT_WAIT,operation==BaseSrvCheckVDM);
    ntsrv_exe_service_t *s=p->service;
    compat_base_registry_ref *registry=compat_base_bind_process_registry(&s->registry);
    PCSR_THREAD previous=compat_server_base_bind_server_request_thread(&caller);
    const compat_base_interactive_scope *scope=compat_base_bind_interactive_scope(&s->interactive);
    compat_server_base_resource_scope *resources=compat_server_base_bind_resources(&ctx);
    NTSTATUS result=ntsrv_exe_base_dispatch_operation(m,operation);
    compat_server_base_bind_resources(resources);
    compat_base_bind_interactive_scope(scope);
    compat_server_base_bind_server_request_thread(previous);
    compat_base_bind_process_registry(registry);
    return result;
}
static void ntsrv_exe_revoke_inputs(ntsrv_exe_peer_t *p)
{
    for(int i=0;i<3;i++){
        DWORD key=p->pending_standard_streams[i];
        if(key)compat_base_broker_vdm_receipt_revoke(&p->streams,p->streams.generation,key);
        p->pending_standard_streams[i]=0;
    }
}
static DWORD ntsrv_exe_parent_result(ntsrv_exe_peer_t *p,HANDLE token,HANDLE *wait,uint32_t *receipt)
{
    if(!token)return 0;
    DWORD id=HandleToULong(token);
    DWORD e=compat_base_broker_vdm_receipt_resolve(&p->streams,p->streams.generation,id,COMPAT_BASE_BROKER_VDM_PARENT_WAIT,wait);
    if(e)return e;
    p->parent_wait=*wait;
    p->parent_receipt=*receipt=id;
    return 0;
}
NTSTATUS BaseSrvFindSharedWow(PBASE_CHECKVDM_MSG,HANDLE,PSHAREDWOWRECORD *);
DWORD ntsrv_exe_base_service_check(ntsrv_exe_peer_t *p,DWORD pid,DWORD gen,VDM_CHECK *input,HANDLE *files,
    VDM_CHECK_RESULT *result,HANDLE *wait,uint32_t *receipt)
{
    BASE_API_MSG m={0};
    STARTUPINFOA si;
    BASE_CHECKVDM_MSG *q=&m.u.CheckVDM;
    *wait=NULL;*receipt=0;
    if(!common_base_srv_decode_check_command(input,&m,&si))return ERROR_INVALID_PARAMETER;
    NTSRV_EXE_BEGIN_CALL();
    BOOL wow=q->BinaryType==BINARY_TYPE_WIN16;
    DWORD e=0;
    if(wow){
        PSHAREDWOWRECORD w=NULL;
        compat_base_registry_ref *old=compat_base_bind_process_registry(&s->registry);
        NTSTATUS status=BaseSrvFindSharedWow(q,p->process.ClientId.UniqueProcess,&w);
        compat_base_bind_process_registry(old);
        if(status)return ntsrv_exe_leave_call(s,ntsrv_exe_dos_status(status));
        ntsrv_exe_watch_t *active=w?ntsrv_exe_service_find_worker_watch(s,w->SequenceNumber):NULL;
        if(active && active->close_kind)return ntsrv_exe_leave_call(s,ERROR_NOT_READY);
    }else if(q->ConsoleHandle){
        if(!p->console)e=ntsrv_exe_service_bind_existing_console(p);
        if(!e && !p->console)e=ntsrv_exe_service_allocate_console(s,&p->console);
        if(e)return ntsrv_exe_leave_call(s,e);
        ntsrv_exe_peer_t *worker=ntsrv_exe_resident_dos(p);
        ntsrv_exe_watch_t *w=worker?ntsrv_exe_service_find_worker_watch(s,worker->process.SequenceNumber):NULL;
        if(w && w->close_kind)return ntsrv_exe_leave_call(s,ERROR_NOT_READY);
        q->ConsoleHandle=p->console;
    }else if((e=ntsrv_exe_service_allocate_console(s,&p->console)))return ntsrv_exe_leave_call(s,e);
    HANDLE *fields[]={&q->StdIn,&q->StdOut,&q->StdErr};
    for(int i=0;files && i<3;i++)if(files[i]){
        int j=0;
        while(j<i && files[j]!=files[i])j++;
        if(j<i){*fields[i]=*fields[j];continue;}
        e=compat_base_broker_vdm_receipt_accept(&p->streams,COMPAT_BASE_BROKER_VDM_STDIN+i,files[i],&p->pending_standard_streams[i]);
        if(e){ntsrv_exe_revoke_inputs(p);return ntsrv_exe_leave_call(s,e);}
        *fields[i]=ULongToHandle(p->pending_standard_streams[i]);
    }
    ntsrv_exe_invoke(p,&m,BaseSrvCheckVDM);
    common_base_srv_check_result(&m,result);
    if(NT_SUCCESS(m.ReturnValue)){
        p->task=q->iTask;p->wow=wow;p->pending_vdm_binary=q->BinaryType;
        p->pending_creation=q->VDMState==VDM_NOT_PRESENT;
        p->dos_completion_read=p->worker_failed=p->wow_started=FALSE;
        p->completed_receipt=0;
        if(p->wow_start_event)ResetEvent(p->wow_start_event);
        e=ntsrv_exe_parent_result(p,q->WaitObjectForParent,wait,receipt);
        if(!e && !p->pending_creation)ntsrv_exe_service_capture_checked_management_label(s,p->console,q,p->parent_wait);
    }
    if(!NT_SUCCESS(m.ReturnValue) || !p->pending_creation)ntsrv_exe_revoke_inputs(p);
    return ntsrv_exe_leave_call(s,e);
}
DWORD ntsrv_exe_base_service_create_reservation(ntsrv_exe_peer_t *p,DWORD pid,DWORD gen,ULONG task,uint64_t *key)
{
    NTSRV_EXE_BEGIN_CALL();
    if(!p->pending_creation || p->task!=task || p->reservation)return ntsrv_exe_leave_call(s,ERROR_INVALID_STATE);
    DWORD e=ntsrv_exe_base_reservation_create(s->reservations,pid,gen,task,p->console,p->wow,key);
    if(!e)p->reservation=*key;
    return ntsrv_exe_leave_call(s,e);
}
DWORD ntsrv_exe_base_service_prepare_worker(ntsrv_exe_peer_t *p,DWORD pid,DWORD gen,uint64_t key,HANDLE h)
{
    NTSRV_EXE_BEGIN_CALL();
    return ntsrv_exe_leave_call(s,ntsrv_exe_base_reservation_prepare_worker(s->reservations,key,pid,gen,h));
}
DWORD ntsrv_exe_base_service_release_reservation(ntsrv_exe_peer_t *p,DWORD pid,DWORD gen,uint64_t key)
{
    NTSRV_EXE_BEGIN_CALL();
    DWORD e=ntsrv_exe_base_reservation_release(s->reservations,key,pid,gen);
    if(key==p->reservation)p->reservation=0;
    return ntsrv_exe_leave_call(s,e);
}
BOOL ntsrv_exe_base_service_worker_reservation(ntsrv_exe_peer_t *p,uint64_t *key,ULONG *task,HANDLE *console)
{
    if(!p->registered_worker && !p->native_worker)return FALSE;
    *key=p->reservation;*task=p->task;*console=p->console;
    return TRUE;
}
DWORD ntsrv_exe_base_service_retain_command_worker(ntsrv_exe_peer_t *p,DWORD pid,DWORD gen,HANDLE *h)
{
    *h=NULL;
    NTSRV_EXE_BEGIN_CALL();
    DWORD e=ERROR_NOT_READY;
    if(p->registered_worker || p->native_worker)return ntsrv_exe_leave_call(s,e);
    if(p->selected_native_generation)
        e=ntsrv_exe_base_service_retain_native_command_worker(p,pid,gen,h);
    else if(!p->pending_creation && (!p->parent_wait || WaitForSingleObject(p->parent_wait,0)==WAIT_TIMEOUT)){
        if(p->reservation)e=ntsrv_exe_base_reservation_retain_worker(s->reservations,p->reservation,pid,gen,h);
        else{
            ntsrv_exe_peer_t *resident=ntsrv_exe_resident_dos(p);
            if(resident && p->parent_wait)
                e=ntsrv_exe_base_service_retain_peer(resident,HandleToULong(resident->process.ClientId.UniqueProcess),
                    resident->process.SequenceNumber,h);
        }
    }
    return ntsrv_exe_leave_call(s,e);
}
static DWORD ntsrv_exe_update_entry(ntsrv_exe_peer_t *p,WORD undo,HANDLE *wait,uint32_t *receipt)
{
    BASE_API_MSG m={0};
    BASE_UPDATE_VDM_ENTRY_MSG *q=&m.u.UpdateVDMEntry;
    q->ConsoleHandle=p->console;q->BinaryType=p->pending_vdm_binary;
    q->iTask=p->task;q->VDMCreationState=undo;
    q->EntryIndex=undo?UPDATE_VDM_UNDO_CREATION:UPDATE_VDM_PROCESS_HANDLE;
    DWORD error=ntsrv_exe_dos_status(ntsrv_exe_invoke(p,&m,BaseSrvUpdateVDMEntry));
    if(!error){
        p->pending_creation=FALSE;
        if(!undo)error=ntsrv_exe_parent_result(p,q->WaitObjectForParent,wait,receipt);
    }
    ntsrv_exe_revoke_inputs(p);
    return error;
}
DWORD ntsrv_exe_base_service_update(ntsrv_exe_peer_t *p,DWORD pid,DWORD gen,DWORD type,DWORD task,WORD undo,HANDLE *wait,uint32_t *receipt)
{
    *wait=NULL;*receipt=0;
    NTSRV_EXE_BEGIN_CALL();
    if(type!=p->pending_vdm_binary || task!=p->task || (!undo && (!p->pending_creation || !p->reservation)))
        return ntsrv_exe_leave_call(s,ERROR_INVALID_PARAMETER);
    return ntsrv_exe_leave_call(s,ntsrv_exe_update_entry(p,undo,wait,receipt));
}
void ntsrv_exe_service_abandon_launch(ntsrv_exe_peer_t *p)
{
    if(p->registered_worker || p->native_worker)return;
    if(p->reservation){
        if(ntsrv_exe_base_reservation_abandon(p->service->reservations,p->reservation))return;
        ntsrv_exe_base_reservation_collect_abandoned(p->service->reservations,p->reservation);
        p->reservation=0;
    }
    if(p->pending_creation)ntsrv_exe_update_entry(p,VDM_PARTIALLY_CREATED,NULL,NULL);
}
void ntsrv_exe_release_vdm(ntsrv_exe_peer_t *p)
{
    ntsrv_exe_service_abandon_launch(p);
    if(p->wow_start_event)CloseHandle(p->wow_start_event);
    lib_win32_process_observation_unwatch(p->vdm_exit_watch);
    if(p->vdm_exit_process)CloseHandle(p->vdm_exit_process);
}
static DWORD ntsrv_exe_exclusive_parent(ntsrv_exe_peer_t *p,HANDLE process,HANDLE *parent,uint32_t *receipt)
{
    compat_server_base_resource_scope ctx;
    HANDLE event=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!event)return GetLastError();
    ntsrv_exe_service_resources_init(&ctx,p,COMPAT_BASE_BROKER_VDM_PARENT_WAIT,FALSE);
    NTSTATUS status=compat_server_base_deliver_scoped_wait(&ctx,event,receipt);
    CloseHandle(event);
    if(status)return ntsrv_exe_dos_status(status);
    DWORD error=ntsrv_exe_parent_result(p,ULongToHandle(*receipt),parent,receipt);
    if(error)return error;
    if(!lib_win32_process_observation_retain(process,&p->vdm_exit_process)
        || !lib_win32_process_observation_watch(p->vdm_exit_process,*parent,&p->vdm_exit_watch))return GetLastError();
    p->parent_is_worker_exit=TRUE;
    return 0;
}
#include "vdm_start.inc"

static void ntsrv_exe_remember(ntsrv_exe_peer_t *p,DWORD code,BOOL failure)
{
    p->completed_receipt=p->parent_receipt;
    p->completed_exit_code=code;
    p->worker_failed=failure;
    p->parent_wait=NULL;
}
void ntsrv_exe_service_preserve_parent_results(ntsrv_exe_service_t *s,HANDLE console,BOOL wow,BOOL fail)
{
    ntsrv_exe_peer_t *p;
    NTSRV_EXE_SERVICE_EACH_CONNECTION(p,s){
        if(!p->parent_wait || p->parent_is_worker_exit || p->wow!=wow || p->console!=console)continue;
        if(!wow){
            for(PCONSOLERECORD c=DOSHead;c;c=c->Next)if(c->hConsole==console)
                for(PDOSRECORD d=c->DOSRecord;d;d=d->DOSRecordNext)
                    if(HandleToULong(d->hWaitForParentServer)==p->parent_receipt &&
                        d->VDMState==VDM_HAS_RETURNED_ERROR_CODE)ntsrv_exe_remember(p,d->ErrorCode,FALSE);
        }
        if(p->parent_wait && fail && WaitForSingleObject(p->parent_wait,0)==WAIT_TIMEOUT)
            ntsrv_exe_remember(p,0,TRUE);
    }
}
DWORD ntsrv_exe_base_service_exit_code(ntsrv_exe_peer_t *p,DWORD pid,DWORD gen,uint32_t key,DWORD *code)
{
    *code=0;
    NTSRV_EXE_BEGIN_CALL();
    if(!key || key!=p->parent_receipt || p->dos_completion_read)return ntsrv_exe_leave_call(s,0);
    DWORD error=0;
    if(p->completed_receipt==key){
        *code=p->completed_exit_code;
        if(p->worker_failed)error=ERROR_PROCESS_ABORTED;
    }else if(p->parent_is_worker_exit){
        if(!GetExitCodeProcess(p->vdm_exit_process,code))error=GetLastError();
    }else if(!p->wow){
        BASE_API_MSG m={0};
        m.u.GetVDMExitCode.ConsoleHandle=p->console;
        m.u.GetVDMExitCode.hParent=ULongToHandle(key);
        error=ntsrv_exe_dos_status(ntsrv_exe_invoke(p,&m,BaseSrvGetVDMExitCode));
        *code=m.u.GetVDMExitCode.ExitCode;
    }
    if(!error && (*code!=STILL_ACTIVE || !p->parent_wait || WaitForSingleObject(p->parent_wait,0)==WAIT_OBJECT_0)){
        p->dos_completion_read=TRUE;
        p->parent_wait=NULL;
        p->reservation=0;
        ntsrv_exe_service_retire_completed_root(p);
    }
    return ntsrv_exe_leave_call(s,error);
}
DWORD ntsrv_exe_base_service_get(ntsrv_exe_peer_t *p,DWORD pid,DWORD gen,VDM_GET *input,VDM_GET_RESULT *out,
    HANDLE *wait,HANDLE files[3],ULONG *count)
{
    *wait=NULL;*count=0;
    ZeroMemory(files,sizeof(HANDLE)*3);
    NTSRV_EXE_BEGIN_CALL();
    if(!p->reservation || p->native_worker)return ntsrv_exe_leave_call(s,ERROR_ACCESS_DENIED);
    BASE_API_MSG m={0};
    STARTUPINFOA si;
    DWORD e=common_base_srv_prepare_get_command(input,&m,&si,out);
    if(e)return ntsrv_exe_leave_call(s,e);
    BASE_GET_NEXT_VDM_COMMAND_MSG *q=&m.u.GetNextVDMCommand;
    q->ConsoleHandle=p->console;
    ntsrv_exe_invoke(p,&m,BaseSrvGetNextVDMCommand);
    common_base_srv_finish_get_command(&m,out);
    if(NT_SUCCESS(m.ReturnValue)){
        HANDLE keys[]={q->StdIn,q->StdOut,q->StdErr};
        for(int i=0;!e && i<3;i++)if(keys[i]){
            int j=0;
            while(j<i && keys[j]!=keys[i])j++;
            if(j<i)files[i]=files[j];
            else{
                DWORD id=HandleToULong(keys[i]);
                e=ntsrv_exe_base_reservation_resolve_stream(s->reservations,p->reservation,id,&files[i]);
                if(e==ERROR_NOT_FOUND)e=compat_base_broker_vdm_receipt_take(&p->streams,gen,id,COMPAT_BASE_BROKER_VDM_STDIN,&files[i]);
            }
            *count=3;
        }
        if(!e && q->WaitObjectForVDM)
            e=compat_base_broker_vdm_receipt_resolve(&p->streams,gen,HandleToULong(q->WaitObjectForVDM),COMPAT_BASE_BROKER_VDM_WORKER_WAIT,wait);
        if(!e && *wait && !p->wow)ntsrv_exe_service_dos_delivery_trace(p);
        if(!e && !*wait && !(q->VDMState&(ASKING_FOR_PIF|ASKING_FOR_ENVIRONMENT|RETURN_ON_NO_COMMAND))){
            if(q->VDMState&ASKING_FOR_SEPWOW_BINARY)p->separate_wow_delivered=TRUE;
            else if(!p->wow)out->direct=ntsrv_exe_service_dos_delivery_trace(p);
        }
    }
    if(e){
        for(int i=2;i>=0;i--){
            if(files[i] && (i==0 || (files[i]!=files[0] && (i!=2 || files[i]!=files[1]))))CloseHandle(files[i]);
            files[i]=NULL;
        }
        *count=0;
        common_base_srv_release_get_command(out);
    }
    ntsrv_exe_service_signal_frontend_states(s);
    return ntsrv_exe_leave_call(s,e);
}
DWORD ntsrv_exe_base_service_exit(ntsrv_exe_peer_t *p,DWORD pid,DWORD gen,BOOL wow,ULONG task,BOOL *close)
{
    *close=FALSE;
    NTSRV_EXE_BEGIN_CALL();
    if(wow && p->separate_wow_delivered)wow=FALSE;
    if(!p->process.fVDM || wow!=p->wow)return ntsrv_exe_leave_call(s,ERROR_ACCESS_DENIED);
    BASE_API_MSG m={0};
    m.u.ExitVDM.ConsoleHandle=p->console;
    m.u.ExitVDM.iWowTask=wow?task:0;
    if(!wow){
        /* ExitVDM can race the frontend process wait. A lost presentation
           cannot turn a pending command into a successful zero exit. */
        uint64_t root=ntsrv_exe_service_worker_root(p);
        ntsrv_exe_frontend_t *f=ntsrv_exe_service_frontend_by_identity(s,root);
        ntsrv_exe_service_preserve_parent_results(s,p->console,FALSE,root && (!f ||
            WaitForSingleObject(f->owner->process.ProcessHandle,0)!=WAIT_TIMEOUT));
    }
    DWORD e=ntsrv_exe_dos_status(ntsrv_exe_invoke(p,&m,BaseSrvExitVDM));
    if(!e){
        *close=m.u.ExitVDM.WaitObjectForVDM!=NULL;
        if(wow)ntsrv_exe_service_retire_pending_wow_management_labels(p,task);
        ntsrv_exe_service_signal_frontend_states(s);
    }
    return ntsrv_exe_leave_call(s,e);
}
DWORD ntsrv_exe_base_service_first(ntsrv_exe_peer_t *p,DWORD pid,DWORD gen,DWORD *first)
{
    NTSRV_EXE_BEGIN_CALL();
    BASE_API_MSG m={0};
    DWORD e=ntsrv_exe_dos_status(ntsrv_exe_invoke(p,&m,BaseSrvIsFirstVDM));
    *first=m.u.IsFirstVDM.FirstVDM;
    return ntsrv_exe_leave_call(s,e);
}
DWORD ntsrv_exe_base_service_reenter(ntsrv_exe_peer_t *p,DWORD pid,DWORD gen,uint32_t increment)
{
    NTSRV_EXE_BEGIN_CALL();
    BASE_API_MSG m={0};
    m.u.SetReenterCount.ConsoleHandle=p->console;
    m.u.SetReenterCount.fIncDec=increment;
    return ntsrv_exe_leave_call(s,ntsrv_exe_dos_status(ntsrv_exe_invoke(p,&m,BaseSrvSetReenterCount)));
}
DWORD ntsrv_exe_base_service_register_wow_exec(ntsrv_exe_peer_t *p,DWORD pid,DWORD gen,DWORD window)
{
    NTSRV_EXE_BEGIN_CALL();
    HWND h=(HWND)(ULONG_PTR)window;
    DWORD owner=0;
    if(!p->process.fVDM || !p->wow || (h && (!GetWindowThreadProcessId(h,&owner) || owner!=pid)))
        return ntsrv_exe_leave_call(s,ERROR_ACCESS_DENIED);
    BASE_API_MSG m={0};
    m.u.RegisterWowExec.ConsoleHandle=p->console;
    m.u.RegisterWowExec.hwndWowExec=h;
    return ntsrv_exe_leave_call(s,ntsrv_exe_dos_status(ntsrv_exe_invoke(p,&m,BaseSrvRegisterWowExec)));
}
DWORD ntsrv_exe_base_service_wow_startup(ntsrv_exe_peer_t *p,DWORD pid,DWORD gen,DWORD receipt,HANDLE *out,BOOL *started)
{
    *out=NULL;*started=FALSE;
    NTSRV_EXE_BEGIN_CALL();
    if(!receipt || receipt!=p->parent_receipt || (!p->wow && p->pending_vdm_binary!=BINARY_TYPE_SEPWOW))
        return ntsrv_exe_leave_call(s,ERROR_ACCESS_DENIED);
    if(!p->wow_start_event)p->wow_start_event=CreateEventW(NULL,TRUE,p->wow_started,NULL);
    HANDLE self=GetCurrentProcess();
    if(!p->wow_start_event || !DuplicateHandle(self,p->wow_start_event,self,out,SYNCHRONIZE,FALSE,0))
        return ntsrv_exe_leave_call(s,GetLastError());
    *started=p->wow_started;
    return ntsrv_exe_leave_call(s,0);
}
DWORD ntsrv_exe_base_service_wow_started(ntsrv_exe_peer_t *p,DWORD pid,DWORD gen,ULONG task)
{
    NTSRV_EXE_BEGIN_CALL();
    if(!p->process.fVDM)return ntsrv_exe_leave_call(s,ERROR_ACCESS_DENIED);
    DWORD token=0;
    if(p->wow){
        PSHAREDWOWRECORD w=BaseSrvFindSharedWowBySequence(gen);
        PWOWRECORD t=w?w->pWOWRecord:NULL;
        while(t && t->iTask!=task)t=t->WOWRecordNext;
        if(!t || !t->fDispatched)return ntsrv_exe_leave_call(s,ERROR_INVALID_STATE);
        token=HandleToULong(t->hWaitForParentServer);
    }else if(task || !p->separate_wow_delivered)return ntsrv_exe_leave_call(s,ERROR_ACCESS_DENIED);
    ntsrv_exe_peer_t *parent;
    NTSRV_EXE_SERVICE_EACH_CONNECTION(parent,s){
        if(p->wow?(parent->task!=task || !parent->wow):parent->reservation!=p->reservation)continue;
        if(parent==p || !parent->parent_receipt || (p->wow && parent->parent_receipt!=token))continue;
        parent->wow_started=TRUE;
        if(parent->wow_start_event)SetEvent(parent->wow_start_event);
    }
    return ntsrv_exe_leave_call(s,0);
}
