#include <service_internal.h>
#include "lib-win32/process-observation/observation_interface.h"

/* The typed service entries run one provider transaction at a time.
   The provider consumes a thread-local CSR view only during the call. */
#define BEGIN_CALL() Service *s=p->service; if(!OpenNtBaseServicePeer(p,pid,gen))return ERROR_ACCESS_DENIED; EnterCriticalSection(&s->lock)
static DWORD leave_call(Service *s,DWORD error)
{
    LeaveCriticalSection(&s->lock);
    return error;
}
static DWORD dos_status(NTSTATUS status)
{
    return NT_SUCCESS(status)?0:RtlNtStatusToDosError(status);
}
DWORD service_dos_count(HANDLE console)
{
    DWORD count=0;
    for(PCONSOLERECORD c=DOSHead;c;c=c->Next)if(console && console==c->hConsole)
        for(PDOSRECORD d=c->DOSRecord;d;d=d->DOSRecordNext)
            if(d->VDMState==VDM_BUSY || d->VDMState==VDM_TO_TAKE_A_COMMAND)count++;
    return count;
}
static Peer *resident_dos(Peer *p)
{
    Peer *other;
    SERVICE_EACH_CONNECTION(other,p->service)
        if(other->process.fVDM && !other->wow && p->console && other->console==p->console)return other;
    return NULL;
}
void service_resources_init(compat_server_base_resource_scope *ctx,Peer *p,DWORD role,BOOL resident)
{
    Service *s=p->service;
    compat_server_base_initialize_resource_scope(ctx,&p->streams,p->process.SequenceNumber,role,&s->next_wait_receipt);
    if(p->reservation)ctx->reservation=OpenNtBaseReservationBorrowStreams(s->reservations,p->reservation);
    Peer *worker=resident?resident_dos(p):NULL;
    if(worker)ctx->resident=(compat_server_base_receipt_route){&s->lock,&worker->streams};
}
static NTSTATUS invoke(Peer *p,BASE_API_MSG *m,PCSR_API_ROUTINE operation)
{
    CSR_THREAD caller={&p->process,p->process.ClientId};
    compat_server_base_resource_scope ctx;
    service_resources_init(&ctx,p,operation==BaseSrvGetNextVDMCommand?COMPAT_BASE_BROKER_VDM_WORKER_WAIT:
        COMPAT_BASE_BROKER_VDM_PARENT_WAIT,operation==BaseSrvCheckVDM);
    Service *s=p->service;
    compat_base_registry_ref *registry=compat_base_bind_process_registry(&s->registry);
    PCSR_THREAD previous=compat_server_base_bind_server_request_thread(&caller);
    const compat_base_interactive_scope *scope=compat_base_bind_interactive_scope(&s->interactive);
    compat_server_base_resource_scope *resources=compat_server_base_bind_resources(&ctx);
    NTSTATUS result=OpenNtBaseDispatchOperation(m,operation);
    compat_server_base_bind_resources(resources);
    compat_base_bind_interactive_scope(scope);
    compat_server_base_bind_server_request_thread(previous);
    compat_base_bind_process_registry(registry);
    return result;
}
static void revoke_inputs(Peer *p)
{
    for(int i=0;i<3;i++){
        DWORD key=p->pending_standard_streams[i];
        if(key)compat_base_broker_vdm_receipt_revoke(&p->streams,p->streams.generation,key);
        p->pending_standard_streams[i]=0;
    }
}
static DWORD parent_result(Peer *p,HANDLE token,HANDLE *wait,uint32_t *receipt)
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
DWORD OpenNtBaseServiceCheck(Peer *p,DWORD pid,DWORD gen,VDM_CHECK *input,HANDLE *files,
    VDM_CHECK_RESULT *result,HANDLE *wait,uint32_t *receipt)
{
    BASE_API_MSG m={0};
    STARTUPINFOA si;
    BASE_CHECKVDM_MSG *q=&m.u.CheckVDM;
    *wait=NULL;*receipt=0;
    if(!common_base_srv_decode_check_command(input,&m,&si))return ERROR_INVALID_PARAMETER;
    BEGIN_CALL();
    BOOL wow=q->BinaryType==BINARY_TYPE_WIN16;
    DWORD e=0;
    if(wow){
        PSHAREDWOWRECORD w=NULL;
        compat_base_registry_ref *old=compat_base_bind_process_registry(&s->registry);
        NTSTATUS status=BaseSrvFindSharedWow(q,p->process.ClientId.UniqueProcess,&w);
        compat_base_bind_process_registry(old);
        if(status)return leave_call(s,dos_status(status));
        Watch *active=w?service_find_worker_watch(s,w->SequenceNumber):NULL;
        if(active && active->close_kind)return leave_call(s,ERROR_NOT_READY);
    }else if(q->ConsoleHandle){
        if(!p->console)e=service_bind_existing_console(p);
        if(!e && !p->console)e=service_allocate_console(s,&p->console);
        if(e)return leave_call(s,e);
        Peer *worker=resident_dos(p);
        Watch *w=worker?service_find_worker_watch(s,worker->process.SequenceNumber):NULL;
        if(w && w->close_kind)return leave_call(s,ERROR_NOT_READY);
        q->ConsoleHandle=p->console;
    }else if((e=service_allocate_console(s,&p->console)))return leave_call(s,e);
    HANDLE *fields[]={&q->StdIn,&q->StdOut,&q->StdErr};
    for(int i=0;files && i<3;i++)if(files[i]){
        int j=0;
        while(j<i && files[j]!=files[i])j++;
        if(j<i){*fields[i]=*fields[j];continue;}
        e=compat_base_broker_vdm_receipt_accept(&p->streams,COMPAT_BASE_BROKER_VDM_STDIN+i,files[i],&p->pending_standard_streams[i]);
        if(e){revoke_inputs(p);return leave_call(s,e);}
        *fields[i]=ULongToHandle(p->pending_standard_streams[i]);
    }
    invoke(p,&m,BaseSrvCheckVDM);
    common_base_srv_check_result(&m,result);
    if(NT_SUCCESS(m.ReturnValue)){
        p->task=q->iTask;p->wow=wow;p->pending_vdm_binary=q->BinaryType;
        p->pending_creation=q->VDMState==VDM_NOT_PRESENT;
        p->dos_completion_read=p->worker_failed=p->wow_started=FALSE;
        p->completed_receipt=0;
        if(p->wow_start_event)ResetEvent(p->wow_start_event);
        e=parent_result(p,q->WaitObjectForParent,wait,receipt);
        if(!e && !p->pending_creation)service_capture_checked_management_label(s,p->console,q,p->parent_wait);
    }
    if(!NT_SUCCESS(m.ReturnValue) || !p->pending_creation)revoke_inputs(p);
    return leave_call(s,e);
}
DWORD OpenNtBaseServiceCreateReservation(Peer *p,DWORD pid,DWORD gen,ULONG task,uint64_t *key)
{
    BEGIN_CALL();
    if(!p->pending_creation || p->task!=task || p->reservation)return leave_call(s,ERROR_INVALID_STATE);
    DWORD e=OpenNtBaseReservationCreate(s->reservations,pid,gen,task,p->console,p->wow,key);
    if(!e)p->reservation=*key;
    return leave_call(s,e);
}
DWORD OpenNtBaseServicePrepareWorker(Peer *p,DWORD pid,DWORD gen,uint64_t key,HANDLE h)
{
    BEGIN_CALL();
    return leave_call(s,OpenNtBaseReservationPrepareWorker(s->reservations,key,pid,gen,h));
}
DWORD OpenNtBaseServiceReleaseReservation(Peer *p,DWORD pid,DWORD gen,uint64_t key)
{
    BEGIN_CALL();
    DWORD e=OpenNtBaseReservationRelease(s->reservations,key,pid,gen);
    if(key==p->reservation)p->reservation=0;
    return leave_call(s,e);
}
BOOL OpenNtBaseServiceWorkerReservation(Peer *p,uint64_t *key,ULONG *task,HANDLE *console)
{
    if(!p->registered_worker && !p->native_worker)return FALSE;
    *key=p->reservation;*task=p->task;*console=p->console;
    return TRUE;
}
DWORD OpenNtBaseServiceRetainCommandWorker(Peer *p,DWORD pid,DWORD gen,HANDLE *h)
{
    *h=NULL;
    BEGIN_CALL();
    DWORD e=ERROR_NOT_READY;
    if(p->registered_worker || p->native_worker)return leave_call(s,e);
    if(p->selected_native_generation)
        e=OpenNtBaseServiceRetainNativeCommandWorker(p,pid,gen,h);
    else if(!p->pending_creation && (!p->parent_wait || WaitForSingleObject(p->parent_wait,0)==WAIT_TIMEOUT)){
        if(p->reservation)e=OpenNtBaseReservationRetainWorker(s->reservations,p->reservation,pid,gen,h);
        else{
            Peer *resident=resident_dos(p);
            if(resident && p->parent_wait)
                e=OpenNtBaseServiceRetainPeer(resident,HandleToULong(resident->process.ClientId.UniqueProcess),
                    resident->process.SequenceNumber,h);
        }
    }
    return leave_call(s,e);
}
static DWORD update_entry(Peer *p,WORD undo,HANDLE *wait,uint32_t *receipt)
{
    BASE_API_MSG m={0};
    BASE_UPDATE_VDM_ENTRY_MSG *q=&m.u.UpdateVDMEntry;
    q->ConsoleHandle=p->console;q->BinaryType=p->pending_vdm_binary;
    q->iTask=p->task;q->VDMCreationState=undo;
    q->EntryIndex=undo?UPDATE_VDM_UNDO_CREATION:UPDATE_VDM_PROCESS_HANDLE;
    DWORD error=dos_status(invoke(p,&m,BaseSrvUpdateVDMEntry));
    if(!error){
        p->pending_creation=FALSE;
        if(!undo)error=parent_result(p,q->WaitObjectForParent,wait,receipt);
    }
    revoke_inputs(p);
    return error;
}
DWORD OpenNtBaseServiceUpdate(Peer *p,DWORD pid,DWORD gen,DWORD type,DWORD task,WORD undo,HANDLE *wait,uint32_t *receipt)
{
    *wait=NULL;*receipt=0;
    BEGIN_CALL();
    if(type!=p->pending_vdm_binary || task!=p->task || (!undo && (!p->pending_creation || !p->reservation)))
        return leave_call(s,ERROR_INVALID_PARAMETER);
    return leave_call(s,update_entry(p,undo,wait,receipt));
}
void service_abandon_launch(Peer *p)
{
    if(p->registered_worker || p->native_worker)return;
    if(p->reservation){
        if(OpenNtBaseReservationAbandon(p->service->reservations,p->reservation))return;
        OpenNtBaseReservationCollectAbandoned(p->service->reservations,p->reservation);
        p->reservation=0;
    }
    if(p->pending_creation)update_entry(p,VDM_PARTIALLY_CREATED,NULL,NULL);
}
void release_vdm(Peer *p)
{
    service_abandon_launch(p);
    if(p->wow_start_event)CloseHandle(p->wow_start_event);
    lib_win32_process_observation_unwatch(p->vdm_exit_watch);
    if(p->vdm_exit_process)CloseHandle(p->vdm_exit_process);
}
static DWORD exclusive_parent(Peer *p,HANDLE process,HANDLE *parent,uint32_t *receipt)
{
    compat_server_base_resource_scope ctx;
    HANDLE event=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!event)return GetLastError();
    service_resources_init(&ctx,p,COMPAT_BASE_BROKER_VDM_PARENT_WAIT,FALSE);
    NTSTATUS status=compat_server_base_deliver_scoped_wait(&ctx,event,receipt);
    CloseHandle(event);
    if(status)return dos_status(status);
    DWORD error=parent_result(p,ULongToHandle(*receipt),parent,receipt);
    if(error)return error;
    if(!lib_win32_process_observation_retain(process,&p->vdm_exit_process)
        || !lib_win32_process_observation_watch(p->vdm_exit_process,*parent,&p->vdm_exit_watch))return GetLastError();
    p->parent_is_worker_exit=TRUE;
    return 0;
}
#include "vdm_start.inc"

static void remember(Peer *p,DWORD code,BOOL failure)
{
    p->completed_receipt=p->parent_receipt;
    p->completed_exit_code=code;
    p->worker_failed=failure;
    p->parent_wait=NULL;
}
void service_preserve_parent_results(Service *s,HANDLE console,BOOL wow,BOOL fail)
{
    Peer *p;
    SERVICE_EACH_CONNECTION(p,s){
        if(!p->parent_wait || p->parent_is_worker_exit || p->wow!=wow || p->console!=console)continue;
        if(!wow){
            for(PCONSOLERECORD c=DOSHead;c;c=c->Next)if(c->hConsole==console)
                for(PDOSRECORD d=c->DOSRecord;d;d=d->DOSRecordNext)
                    if(HandleToULong(d->hWaitForParentServer)==p->parent_receipt &&
                        d->VDMState==VDM_HAS_RETURNED_ERROR_CODE)remember(p,d->ErrorCode,FALSE);
        }
        if(p->parent_wait && fail && WaitForSingleObject(p->parent_wait,0)==WAIT_TIMEOUT)
            remember(p,0,TRUE);
    }
}
DWORD OpenNtBaseServiceExitCode(Peer *p,DWORD pid,DWORD gen,uint32_t key,DWORD *code)
{
    *code=0;
    BEGIN_CALL();
    if(!key || key!=p->parent_receipt || p->dos_completion_read)return leave_call(s,0);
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
        error=dos_status(invoke(p,&m,BaseSrvGetVDMExitCode));
        *code=m.u.GetVDMExitCode.ExitCode;
    }
    if(!error && (*code!=STILL_ACTIVE || !p->parent_wait || WaitForSingleObject(p->parent_wait,0)==WAIT_OBJECT_0)){
        p->dos_completion_read=TRUE;
        p->parent_wait=NULL;
        p->reservation=0;
        service_retire_completed_root(p);
    }
    return leave_call(s,error);
}
DWORD OpenNtBaseServiceGet(Peer *p,DWORD pid,DWORD gen,VDM_GET *input,VDM_GET_RESULT *out,
    HANDLE *wait,HANDLE files[3],ULONG *count)
{
    *wait=NULL;*count=0;
    ZeroMemory(files,sizeof(HANDLE)*3);
    BEGIN_CALL();
    if(!p->reservation || p->native_worker)return leave_call(s,ERROR_ACCESS_DENIED);
    BASE_API_MSG m={0};
    STARTUPINFOA si;
    DWORD e=common_base_srv_prepare_get_command(input,&m,&si,out);
    if(e)return leave_call(s,e);
    BASE_GET_NEXT_VDM_COMMAND_MSG *q=&m.u.GetNextVDMCommand;
    q->ConsoleHandle=p->console;
    invoke(p,&m,BaseSrvGetNextVDMCommand);
    common_base_srv_finish_get_command(&m,out);
    if(NT_SUCCESS(m.ReturnValue)){
        HANDLE keys[]={q->StdIn,q->StdOut,q->StdErr};
        for(int i=0;!e && i<3;i++)if(keys[i]){
            int j=0;
            while(j<i && keys[j]!=keys[i])j++;
            if(j<i)files[i]=files[j];
            else{
                DWORD id=HandleToULong(keys[i]);
                e=OpenNtBaseReservationResolveStream(s->reservations,p->reservation,id,&files[i]);
                if(e==ERROR_NOT_FOUND)e=compat_base_broker_vdm_receipt_take(&p->streams,gen,id,COMPAT_BASE_BROKER_VDM_STDIN,&files[i]);
            }
            *count=3;
        }
        if(!e && q->WaitObjectForVDM)
            e=compat_base_broker_vdm_receipt_resolve(&p->streams,gen,HandleToULong(q->WaitObjectForVDM),COMPAT_BASE_BROKER_VDM_WORKER_WAIT,wait);
        if(!e && *wait && !p->wow)service_dos_delivery_trace(p);
        if(!e && !*wait && !(q->VDMState&(ASKING_FOR_PIF|ASKING_FOR_ENVIRONMENT|RETURN_ON_NO_COMMAND))){
            if(q->VDMState&ASKING_FOR_SEPWOW_BINARY)p->separate_wow_delivered=TRUE;
            else if(!p->wow)out->direct=service_dos_delivery_trace(p);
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
    service_signal_frontend_states(s);
    return leave_call(s,e);
}
DWORD OpenNtBaseServiceExit(Peer *p,DWORD pid,DWORD gen,BOOL wow,ULONG task,BOOL *close)
{
    *close=FALSE;
    BEGIN_CALL();
    if(wow && p->separate_wow_delivered)wow=FALSE;
    if(!p->process.fVDM || wow!=p->wow)return leave_call(s,ERROR_ACCESS_DENIED);
    BASE_API_MSG m={0};
    m.u.ExitVDM.ConsoleHandle=p->console;
    m.u.ExitVDM.iWowTask=wow?task:0;
    if(!wow){
        /* ExitVDM can race the frontend process wait. A lost presentation
           cannot turn a pending command into a successful zero exit. */
        uint64_t root=service_worker_root(p);
        Frontend *f=service_frontend_by_identity(s,root);
        service_preserve_parent_results(s,p->console,FALSE,root && (!f ||
            WaitForSingleObject(f->owner->process.ProcessHandle,0)!=WAIT_TIMEOUT));
    }
    DWORD e=dos_status(invoke(p,&m,BaseSrvExitVDM));
    if(!e){
        *close=m.u.ExitVDM.WaitObjectForVDM!=NULL;
        if(wow)service_retire_pending_wow_management_labels(p,task);
        service_signal_frontend_states(s);
    }
    return leave_call(s,e);
}
DWORD OpenNtBaseServiceFirst(Peer *p,DWORD pid,DWORD gen,DWORD *first)
{
    BEGIN_CALL();
    BASE_API_MSG m={0};
    DWORD e=dos_status(invoke(p,&m,BaseSrvIsFirstVDM));
    *first=m.u.IsFirstVDM.FirstVDM;
    return leave_call(s,e);
}
DWORD OpenNtBaseServiceReenter(Peer *p,DWORD pid,DWORD gen,uint32_t increment)
{
    BEGIN_CALL();
    BASE_API_MSG m={0};
    m.u.SetReenterCount.ConsoleHandle=p->console;
    m.u.SetReenterCount.fIncDec=increment;
    return leave_call(s,dos_status(invoke(p,&m,BaseSrvSetReenterCount)));
}
DWORD OpenNtBaseServiceRegisterWowExec(Peer *p,DWORD pid,DWORD gen,DWORD window)
{
    BEGIN_CALL();
    HWND h=(HWND)(ULONG_PTR)window;
    DWORD owner=0;
    if(!p->process.fVDM || !p->wow || (h && (!GetWindowThreadProcessId(h,&owner) || owner!=pid)))
        return leave_call(s,ERROR_ACCESS_DENIED);
    BASE_API_MSG m={0};
    m.u.RegisterWowExec.ConsoleHandle=p->console;
    m.u.RegisterWowExec.hwndWowExec=h;
    return leave_call(s,dos_status(invoke(p,&m,BaseSrvRegisterWowExec)));
}
DWORD OpenNtBaseServiceWowStartup(Peer *p,DWORD pid,DWORD gen,DWORD receipt,HANDLE *out,BOOL *started)
{
    *out=NULL;*started=FALSE;
    BEGIN_CALL();
    if(!receipt || receipt!=p->parent_receipt || (!p->wow && p->pending_vdm_binary!=BINARY_TYPE_SEPWOW))
        return leave_call(s,ERROR_ACCESS_DENIED);
    if(!p->wow_start_event)p->wow_start_event=CreateEventW(NULL,TRUE,p->wow_started,NULL);
    HANDLE self=GetCurrentProcess();
    if(!p->wow_start_event || !DuplicateHandle(self,p->wow_start_event,self,out,SYNCHRONIZE,FALSE,0))
        return leave_call(s,GetLastError());
    *started=p->wow_started;
    return leave_call(s,0);
}
DWORD OpenNtBaseServiceWowStarted(Peer *p,DWORD pid,DWORD gen,ULONG task)
{
    BEGIN_CALL();
    if(!p->process.fVDM)return leave_call(s,ERROR_ACCESS_DENIED);
    DWORD token=0;
    if(p->wow){
        PSHAREDWOWRECORD w=BaseSrvFindSharedWowBySequence(gen);
        PWOWRECORD t=w?w->pWOWRecord:NULL;
        while(t && t->iTask!=task)t=t->WOWRecordNext;
        if(!t || !t->fDispatched)return leave_call(s,ERROR_INVALID_STATE);
        token=HandleToULong(t->hWaitForParentServer);
    }else if(task || !p->separate_wow_delivered)return leave_call(s,ERROR_ACCESS_DENIED);
    Peer *parent;
    SERVICE_EACH_CONNECTION(parent,s){
        if(p->wow?(parent->task!=task || !parent->wow):parent->reservation!=p->reservation)continue;
        if(parent==p || !parent->parent_receipt || (p->wow && parent->parent_receipt!=token))continue;
        parent->wow_started=TRUE;
        if(parent->wow_start_event)SetEvent(parent->wow_start_event);
    }
    return leave_call(s,0);
}
