#include <service_internal.h>

/* Called under the service lock before either original ExitVDM or process
 * rundown destroys records. Both paths must preserve the same parent result. */
void service_preserve_parent_results(OPENNT_BASE_SERVICE *service,
    HANDLE console,BOOL wow,BOOL fail_pending)
{
    /* Original cleanup wakes waiters and removes records; a later original
     * exit-code query then returns zero for a missing record. Preserve that
     * body; cancellation/process loss classify unsignalled tasks as failed
     * BEFORE removal. Explicit normal ExitVDM retains original completion.
     * These are original notification events (non-consuming zero wait). */
    SERVICE_EACH_CONNECTION(parent,service) {
        if (!parent->process.fVDM && parent->wow==wow &&
            parent->console==console && parent->parent_wait && !parent->parent_is_worker_exit) {
            DWORD wait=WaitForSingleObject(parent->parent_wait,0);
            if (wait==WAIT_TIMEOUT && fail_pending) parent->worker_failed=TRUE;
            else if (wait==WAIT_OBJECT_0 && parent->parent_receipt) {
                DWORD code;
                uint32_t receipt=parent->parent_receipt;
                /* Original cleanup frees DOS records. Collect a completed
                 * original result before that cleanup, retaining only its
                 * authenticated reply until the direct parent receives it. */
                if (!OpenNtBaseServiceExitCode(parent,
                        (DWORD)(ULONG_PTR)parent->process.ClientId.UniqueProcess,
                        parent->process.SequenceNumber,receipt,&code) && code!=STILL_ACTIVE) {
                    parent->completed_receipt=receipt;
                    parent->completed_exit_code=code;
                }
            }
        }
    }
}

/* Each dispatch borrows the authenticated connection for this call only.
 * Restore outer bindings before returning to a nested service caller. */
static NTSTATUS service_dispatch(OPENNT_BASE_CONNECTION *connection,BASE_API_MSG *message,
    PCSR_API_ROUTINE operation,OPENNT_BASE_RESOURCE_SCOPE *resources)
{
    CSR_THREAD thread={0};
    thread.Process=&connection->process;
    thread.ClientId.UniqueProcess=connection->process.ClientId.UniqueProcess;
    PCSR_THREAD previous_thread=OpenNtBaseBindServerRequestThread(&thread);
    OPENNT_BASE_PROCESS_REGISTRY *previous_registry=OpenNtBaseBindProcessRegistry(&connection->service->registry);
    const OPENNT_BASE_INTERACTIVE_SCOPE *interactive=NULL;
    if (operation==BaseSrvCheckVDM)
        interactive=OpenNtBaseBindInteractiveScope(&connection->service->interactive);
    OPENNT_BASE_RESOURCE_SCOPE *previous=OpenNtBaseBindResources(resources);
    NTSTATUS status=OpenNtBaseDispatchOperation((PCSR_API_MSG)message,operation);
    OpenNtBaseBindResources(previous);
    if (operation==BaseSrvCheckVDM) OpenNtBaseBindInteractiveScope(interactive);
    OpenNtBaseBindProcessRegistry(previous_registry);
    OpenNtBaseBindServerRequestThread(previous_thread);
    return status;
}

/* Check, Update, Get and rundown hold the service lock through unbind.
 * It pins the original routes and their receipt tables across dispatch. */
void service_resources_init(OPENNT_BASE_RESOURCE_SCOPE *scope,
    OPENNT_BASE_CONNECTION *connection,DWORD role,BOOL select_resident)
{
    OPENNT_BASE_SERVICE *service=connection->service;
    OpenNtBaseInitializeResourceScope(scope,
        &connection->streams,connection->process.SequenceNumber,role,&service->next_wait_receipt);
    scope->reservation=OpenNtBaseReservationBorrowStreams(service->reservations,connection->reservation);
    if (!select_resident) return;
    SERVICE_EACH_CONNECTION(candidate,service) {
        if (candidate->process.fVDM && candidate->reservation && candidate->console==connection->console) {
            scope->resident=OpenNtBaseReservationBorrowStreams(service->reservations,candidate->reservation);
            break;
        }
    }
}

static DWORD service_wait_resolve(OPENNT_BASE_CONNECTION *connection,DWORD generation,
    HANDLE receipt,DWORD role,HANDLE *event)
{
    if (!receipt) { *event=NULL; return ERROR_SUCCESS; }
    return broker_vdm_receipt_resolve(&connection->streams,generation,(uint32_t)(ULONG_PTR)receipt,
        role,event);
}

/* RPC rundown replaces only unavailable CSR transport. Original UndoCreation
 * still owns record/stream cleanup. A claimed VDM is no longer the launcher's
 * child resource to kill: its guest lifetime and process watch remain intact. */
void service_abandon_launch(OPENNT_BASE_CONNECTION *connection)
{
    BOOL claimed=FALSE;
    if (connection->process.fVDM || connection->native_worker) return;
    if (connection->reservation)
        claimed=OpenNtBaseReservationAbandon(connection->service->reservations,connection->reservation);
    if (claimed)
        OpenNtBaseReservationCollectAbandoned(connection->service->reservations,connection->reservation);
    if (connection->pending_creation && !claimed) {
        BASE_API_MSG message={0};
        OPENNT_BASE_RESOURCE_SCOPE resources;
        message.u.UpdateVDMEntry.ConsoleHandle=connection->wow ? (HANDLE)-1 :
            (connection->task ? NULL : connection->console);
        message.u.UpdateVDMEntry.iTask=connection->task;
        message.u.UpdateVDMEntry.BinaryType=connection->wow ? BINARY_TYPE_WIN16 : BINARY_TYPE_DOS;
        message.u.UpdateVDMEntry.EntryIndex=UPDATE_VDM_UNDO_CREATION;
        message.u.UpdateVDMEntry.VDMCreationState=connection->registered_worker ?
            VDM_FULLY_CREATED : VDM_PARTIALLY_CREATED;
        service_resources_init(&resources,connection,BROKER_VDM_PARENT_WAIT,FALSE);
        service_dispatch(connection,&message,BaseSrvUpdateVDMEntry,&resources);
    }
    if (connection->reservation && !claimed) {
        OpenNtBaseReservationRelease(connection->service->reservations,connection->reservation,
            (DWORD)(ULONG_PTR)connection->process.ClientId.UniqueProcess,connection->process.SequenceNumber);
        connection->reservation=0;
    }
    connection->pending_creation=FALSE;
}

DWORD OpenNtBaseServiceFirst(OPENNT_BASE_CONNECTION *connection,DWORD pid,DWORD generation,DWORD *first)
{
    BASE_API_MSG message={0};
    NTSTATUS status;
    if (!connection || !first) return ERROR_INVALID_PARAMETER;
    *first=0;
    if (!OpenNtBaseServicePeer(connection,pid,generation)) return ERROR_ACCESS_DENIED;
    EnterCriticalSection(&connection->service->lock);
    status=service_dispatch(connection,&message,BaseSrvIsFirstVDM,NULL);
    LeaveCriticalSection(&connection->service->lock);
    if (status) return RtlNtStatusToDosError(status);
    *first=message.u.IsFirstVDM.FirstVDM;
    return 0;
}

DWORD OpenNtBaseServiceRegisterWowExec(OPENNT_BASE_CONNECTION *connection,
    DWORD pid,DWORD generation,DWORD window)
{
    BASE_API_MSG message={0};
    DWORD window_pid=0;
    NTSTATUS status;
    if (!connection) return ERROR_INVALID_PARAMETER;
    if (!OpenNtBaseServicePeer(connection,pid,generation)) return ERROR_ACCESS_DENIED;
    EnterCriticalSection(&connection->service->lock);
    /* A copied HWND is only an untrusted identity, never authority. Only the
     * reservation-bound WOW worker may register its own native window. The
     * original server retains the window/thread/process-sequence policy. */
    if (!connection->process.fVDM || !connection->wow ||
            (window && (!GetWindowThreadProcessId((HWND)(ULONG_PTR)window,&window_pid) ||
            window_pid!=pid))) {
        LeaveCriticalSection(&connection->service->lock);
        return ERROR_ACCESS_DENIED;
    }
    message.u.RegisterWowExec.hwndWowExec=(HWND)(ULONG_PTR)window;
    message.u.RegisterWowExec.ConsoleHandle=connection->console;
    status=service_dispatch(connection,&message,BaseSrvRegisterWowExec,NULL);
    LeaveCriticalSection(&connection->service->lock);
    return status ? RtlNtStatusToDosError(status) : ERROR_SUCCESS;
}

/* A no-console DOS record receives its actual Console identity only when the
 * reserved worker makes its original ASKING_FOR_PIF request.  This finite
 * local key is the transport replacement for that unavailable handle; it is
 * not a second record list or worker scheduler. */
DWORD service_allocate_console(OPENNT_BASE_SERVICE *service,HANDLE *console)
{
    DWORD error=ERROR_SUCCESS;
    if (!service || !console) return ERROR_INVALID_PARAMETER;
    *console=NULL;
    EnterCriticalSection(&service->lock);
    if (!++service->next_console || service->next_console==MAXDWORD)
        error=ERROR_ARITHMETIC_OVERFLOW;
    else
        *console=(HANDLE)(ULONG_PTR)service->next_console;
    LeaveCriticalSection(&service->lock);
    return error;
}

DWORD OpenNtBaseServiceWowStarted(OPENNT_BASE_CONNECTION *worker,DWORD pid,DWORD generation,ULONG task)
{
    DWORD error=ERROR_ACCESS_DENIED;
    PWOWRECORD record=NULL;
    if (!worker) return error;
    EnterCriticalSection(&worker->service->lock);
    if (!OpenNtBaseServicePeer(worker,pid,generation) || !worker->process.fVDM) goto done;
    /* Shared task numbers wrap. Match the actual parent receipt. Separate
     * WOW loses its XP record on delivery and must use the reservation. */
    if (worker->wow) {
        PSHAREDWOWRECORD shared=BaseSrvFindSharedWowBySequence(generation);
        if (!shared) goto done;
        record=shared->pWOWRecord;
        while (record && record->iTask!=task) record=record->WOWRecordNext;
        if (!record || !record->fDispatched) { error=ERROR_INVALID_STATE;goto done; }
        error=ERROR_SUCCESS;
    } else if (task || !worker->reservation || !worker->separate_wow_delivered) goto done;
    SERVICE_EACH_CONNECTION(parent,worker->service) {
        if (parent->process.fVDM || !parent->parent_receipt) continue;
        if (record) {
            if (!parent->wow || parent->task!=task ||
                parent->parent_receipt!=(ULONG_PTR)record->hWaitForParentServer) continue;
        } else if (parent->reservation!=worker->reservation || parent->pending_vdm_binary!=BINARY_TYPE_SEPWOW)
            continue;
        error=parent->wow_start_event && !SetEvent(parent->wow_start_event) ? GetLastError() : ERROR_SUCCESS;
        if (!error) parent->wow_started=TRUE;
        break;
    }
done:
    LeaveCriticalSection(&worker->service->lock);
    return error;
}

DWORD OpenNtBaseServiceWowStartup(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,DWORD parent_receipt,HANDLE *event,BOOL *started)
{
    DWORD error=ERROR_ACCESS_DENIED;
    if (!event || !started) return ERROR_INVALID_PARAMETER;
    *event=NULL; *started=FALSE;
    if (!connection) return error;
    EnterCriticalSection(&connection->service->lock);
    if (!OpenNtBaseServicePeer(connection,pid,generation) || connection->process.fVDM ||
        (!connection->wow && connection->pending_vdm_binary!=BINARY_TYPE_SEPWOW) ||
        !parent_receipt || parent_receipt!=connection->parent_receipt)
        goto done;
    if (!connection->wow_start_event)
        connection->wow_start_event=CreateEventW(NULL,TRUE,connection->wow_started,NULL);
    if (!connection->wow_start_event || !DuplicateHandle(GetCurrentProcess(),
        connection->wow_start_event,GetCurrentProcess(),event,SYNCHRONIZE,FALSE,0)) {
        error=GetLastError(); goto done;
    }
    *started=connection->wow_started;
    error=ERROR_SUCCESS;
done:
    LeaveCriticalSection(&connection->service->lock);
    return error;
}

NTSTATUS BaseSrvFindSharedWow(PBASE_CHECKVDM_MSG,HANDLE,PSHAREDWOWRECORD *);
static BOOL service_wow_closing(OPENNT_BASE_CONNECTION *connection,PBASE_CHECKVDM_MSG request)
{
    PSHAREDWOWRECORD record=NULL;
    BOOL closing=FALSE;
    OPENNT_BASE_PROCESS_REGISTRY *previous=OpenNtBaseBindProcessRegistry(&connection->service->registry);
    RtlEnterCriticalSection(&BaseSrvWOWCriticalSection);
    if(NT_SUCCESS(BaseSrvFindSharedWow(request,connection->process.ClientId.UniqueProcess,&record)) && record) {
        OPENNT_BASE_WORKER_WATCH *watch=service_find_worker_watch(connection->service,record->SequenceNumber);
        closing=watch && watch->wow && watch->close_kind!=WORKER_CLOSE_NONE;
    }
    RtlLeaveCriticalSection(&BaseSrvWOWCriticalSection);
    OpenNtBaseBindProcessRegistry(previous);
    return closing;
}

/* Revoke is idempotent for issued stream receipts, including aliases. */
static void release_sources(OPENNT_BASE_CONNECTION *connection,uint32_t ids[3])
{
    for(unsigned i=0;i<3;i++)if(ids[i]) {
        broker_vdm_receipt_revoke(&connection->streams,connection->streams.generation,ids[i]);
        ids[i]=0;
    }
}

static DWORD bind_parent_wait(OPENNT_BASE_CONNECTION *caller,HANDLE token,HANDLE *event,uint32_t *receipt)
{
    *receipt=HandleToULong(token);
    DWORD error=service_wait_resolve(caller,caller->process.SequenceNumber,token,BROKER_VDM_PARENT_WAIT,event);
    if (!error) {
        caller->parent_wait=*event;
        caller->parent_receipt=*receipt;
        caller->completed_receipt=0;
        caller->dos_completion_read=FALSE;
    }
    return error;
}

/* Resolve the console and close policy under the same lock as XP CheckVDM.
 * A busy resident COMMAND has no GetNext waiter. Preserve that worker by
 * asking XP to assign a separate DOS session via the null-console path. */
static DWORD select_console(OPENNT_BASE_CONNECTION *caller,PBASE_CHECKVDM_MSG q,HANDLE *separate)
{
    OPENNT_BASE_SERVICE *service=caller->service;
    if (caller->selected_native_generation) return ERROR_INVALID_STATE;
    if (q->ConsoleHandle==OPENNT_BASE_CONSOLE_EXISTING) {
        DWORD error=service_bind_existing_console(caller);
        if (error) return error;
        q->ConsoleHandle=caller->console;
        if (q->BinaryType==BINARY_TYPE_DOS && caller->console) {
            LIST_ENTRY *head=&service->worker_watches;
            for (LIST_ENTRY *p=head->Flink;p!=head;p=p->Flink) {
                OPENNT_BASE_WORKER_WATCH *w=CONTAINING_RECORD(p,OPENNT_BASE_WORKER_WATCH,link);
                if (w->console==caller->console && w->kind==OPENNT_BASE_WORKER_DOS &&
                    w->close_kind!=WORKER_CLOSE_NONE) return ERROR_NOT_READY;
            }
            BOOL present=FALSE;
            if (!BaseSrvDOSWorkerWaitPending(caller->console,&present) && present) q->ConsoleHandle=NULL;
        }
    }
    if (q->BinaryType==BINARY_TYPE_WIN16 && service_wow_closing(caller,q)) return ERROR_NOT_READY;
    if (!q->ConsoleHandle && (q->BinaryType==BINARY_TYPE_DOS || q->BinaryType==BINARY_TYPE_SEPWOW))
        return service_allocate_console(service,separate);
    return ERROR_SUCCESS;
}

DWORD OpenNtBaseServiceCheck(OPENNT_BASE_CONNECTION *caller,DWORD pid,DWORD generation,
    VDM_CHECK *input,HANDLE *streams,VDM_CHECK_RESULT *output,HANDLE *parent_event,uint32_t *parent_receipt)
{
    BASE_API_MSG message={0};
    PBASE_CHECKVDM_MSG q=&message.u.CheckVDM;
    STARTUPINFOA startup;
    OPENNT_BASE_RESOURCE_SCOPE resources;
    OPENNT_BASE_CONSOLE_CONTEXT *context=NULL;
    HANDLE separate=NULL;
    uint32_t ids[3]={0};
    if (!output || !parent_event || !parent_receipt) return ERROR_INVALID_PARAMETER;
    *parent_event=NULL;*parent_receipt=0;
    if (!caller || !OpenNtBaseServicePeer(caller,pid,generation) ||
        !OpenNtBaseDecodeCheckCommand(input,&message,&startup)) return ERROR_INVALID_PARAMETER;
    OPENNT_BASE_SERVICE *service=caller->service;
    EnterCriticalSection(&service->lock);
    DWORD error=select_console(caller,q,&separate);
    if (error) goto done;
    /* Prepare but do not publish the association until XP admits a task. */
    if (separate && caller->retained_frontend_root) {
        OPENNT_FRONTEND_INSTANCE *root=service_frontend_by_identity(service,caller->retained_frontend_root);
        if (!service_frontend_open(root)) { error=ERROR_PIPE_NOT_CONNECTED;goto done; }
        context=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*context));
        if (!context) { error=ERROR_NOT_ENOUGH_MEMORY;goto done; }
        context->capability=CreateEventW(NULL,TRUE,FALSE,NULL);
        if (!context->capability) { error=GetLastError();goto done; }
        context->root=root;
        context->console=separate;
    }
    if (streams) for (unsigned i=0;i<3;++i) {
        if (!streams[i]) continue;
        unsigned j=0;
        while (j<i && streams[j]!=streams[i]) ++j;
        if (j<i) ids[i]=ids[j];
        else {
            error=broker_vdm_receipt_accept(&caller->streams,BROKER_VDM_STDIN+i,streams[i],&ids[i]);
            if (error) goto done;
        }
    }
    q->StdIn=ULongToHandle(ids[0]);q->StdOut=ULongToHandle(ids[1]);q->StdErr=ULongToHandle(ids[2]);
    service_resources_init(&resources,caller,BROKER_VDM_PARENT_WAIT,TRUE);
    NTSTATUS status=service_dispatch(caller,&message,BaseSrvCheckVDM,&resources);
    OpenNtBaseCheckResult(&message,output);
    if (status!=STATUS_SUCCESS) goto done; /* XP status travels in output */
    caller->wow=q->BinaryType==BINARY_TYPE_WIN16;
    caller->pending_vdm_binary=q->BinaryType;
    if (caller->wow) caller->task=q->iTask;
    caller->wow_started=FALSE;
    if (caller->wow_start_event) CloseHandle(caller->wow_start_event);
    caller->wow_start_event=NULL;
    if (q->VDMState==VDM_NOT_PRESENT) {
        if (separate) caller->console=separate;
        if (context) {
            InsertTailList(&service->console_contexts,&context->link);
            context=NULL;
        }
        caller->pending_creation=TRUE;
        caller->task=q->iTask;
        caller->registered_worker=caller->worker_failed=FALSE;
        caller->parent_wait=NULL;
        caller->parent_receipt=caller->completed_receipt=0;
        caller->dos_completion_read=FALSE;
        CopyMemory(caller->pending_standard_streams,ids,sizeof(ids));
        ZeroMemory(ids,sizeof(ids));
    } else if (q->VDMState==VDM_PRESENT_AND_READY) {
        error=bind_parent_wait(caller,q->WaitObjectForParent,parent_event,parent_receipt);
        if (!error) {
            caller->worker_failed=FALSE;
            if(!caller->wow && *parent_event)
                service_capture_checked_management_label(service,caller->console,q,*parent_event);
        }
    }
done:
    release_sources(caller,ids);
    if (context) {
        if (context->capability) CloseHandle(context->capability);
        HeapFree(GetProcessHeap(),0,context);
    }
    LeaveCriticalSection(&service->lock);
    return error;
}

DWORD OpenNtBaseServiceUpdate(OPENNT_BASE_CONNECTION *connection,DWORD pid,DWORD generation,
    DWORD binary,DWORD task,WORD undo_state,HANDLE *parent_event,uint32_t *parent_receipt)
{
    BASE_API_MSG message={0};
    BASE_UPDATE_VDM_ENTRY_MSG *update=&message.u.UpdateVDMEntry;
    OPENNT_BASE_RESOURCE_SCOPE resources;
    HANDLE retained_worker=NULL;
    NTSTATUS status;
    DWORD error;
    if (!parent_event || !parent_receipt) return ERROR_INVALID_PARAMETER;
    *parent_event=NULL;*parent_receipt=0;
    if (!connection || !OpenNtBaseServicePeer(connection,pid,generation))
        return ERROR_INVALID_PARAMETER;
    update->EntryIndex=undo_state ? UPDATE_VDM_UNDO_CREATION : UPDATE_VDM_PROCESS_HANDLE;
    update->BinaryType=binary;
    update->iTask=task;
    update->VDMCreationState=undo_state;
    EnterCriticalSection(&connection->service->lock);
    if (update->BinaryType==BINARY_TYPE_WIN16)
        update->ConsoleHandle=(HANDLE)-1;
    else if (update->iTask)
        update->ConsoleHandle=NULL;
    else if (connection->console)
        update->ConsoleHandle=connection->console;
    else { error=ERROR_INVALID_HANDLE; goto done; }
    service_resources_init(&resources,connection,BROKER_VDM_PARENT_WAIT,
        !undo_state);
    if (!undo_state) {
        update->VDMProcessHandle=NtCurrentProcess();
        error=OpenNtBaseReservationRetainWorker(connection->service->reservations,
            connection->reservation,pid,generation,&retained_worker);
        if (error) goto done;
    }
    status=service_dispatch(connection,&message,BaseSrvUpdateVDMEntry,&resources);
    if (retained_worker) CloseHandle(retained_worker);
    if (NT_SUCCESS(status)) {
        if (!undo_state) {
            connection->registered_worker=TRUE;
        }
        /* The worker has independent copies after registration. Undo abandons
         * the reservation and must release the same source receipts. */
        release_sources(connection,connection->pending_standard_streams);
        if (undo_state)
            connection->pending_creation=FALSE;
    }
    error=bind_parent_wait(connection,update->WaitObjectForParent,parent_event,parent_receipt);
    if (error) goto done;
    error=NT_SUCCESS(status) ? ERROR_SUCCESS : RtlNtStatusToDosError(status);
done:
    LeaveCriticalSection(&connection->service->lock);
    return error;
}

DWORD OpenNtBaseServiceExitCode(OPENNT_BASE_CONNECTION *connection,DWORD pid,DWORD generation,
    uint32_t parent_receipt,DWORD *exit_code)
{
    BASE_API_MSG message={0};
    NTSTATUS status;
    DWORD error;
    if (!connection || !exit_code || !parent_receipt ||
        !OpenNtBaseServicePeer(connection,pid,generation)) return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&connection->service->lock);
    if (connection->worker_failed) { error=ERROR_PROCESS_ABORTED; goto done; }
    if (connection->completed_receipt==parent_receipt) {
        *exit_code=connection->completed_exit_code;
        connection->completed_receipt=0;
        connection->dos_completion_read=!connection->wow;
        error=ERROR_SUCCESS;goto done;
    }
    /* Original BaseSrvGetVDMExitCode accepts the shared-WOW sentinel and
     * returns its source-defined zero result without looking up a DOS
     * ConsoleRecord.  The standalone connection likewise has no DOS Console
     * for WOW; preserve that original branch rather than rejecting a normal
     * WOW worker completion as ERROR_INVALID_HANDLE. */
    if (!connection->console && !connection->wow) { error=ERROR_INVALID_HANDLE; goto done; }
    message.u.GetVDMExitCode.ConsoleHandle=connection->wow ? (HANDLE)-1 : connection->console;
    /* srvvdm.c owns this exact receipt-shaped hWaitForParent value. */
    message.u.GetVDMExitCode.hParent=(HANDLE)(ULONG_PTR)parent_receipt;
    status=service_dispatch(connection,&message,BaseSrvGetVDMExitCode,NULL);
    if (!NT_SUCCESS(status)) { error=RtlNtStatusToDosError(status); goto done; }
    *exit_code=(DWORD)message.u.GetVDMExitCode.ExitCode;
    if (parent_receipt==connection->parent_receipt && *exit_code!=STILL_ACTIVE) {
        connection->parent_receipt=0;
        connection->dos_completion_read=!connection->wow;
    }
    error=ERROR_SUCCESS;
done:
    LeaveCriticalSection(&connection->service->lock);
    return error;
}

DWORD OpenNtBaseServiceReenter(OPENNT_BASE_CONNECTION *connection,DWORD pid,DWORD generation,
    uint32_t increment)
{
    BASE_API_MSG message={0};
    NTSTATUS status;
    DWORD error;

    if (increment!=INCREMENT_REENTER_COUNT && increment!=DECREMENT_REENTER_COUNT)
        return ERROR_INVALID_PARAMETER;
    if (!connection || !OpenNtBaseServicePeer(connection,pid,generation))
        return ERROR_ACCESS_DENIED;
    EnterCriticalSection(&connection->service->lock);
    if (!connection->console) { error=ERROR_INVALID_HANDLE; goto done; }
    message.u.SetReenterCount.ConsoleHandle=connection->console;
    message.u.SetReenterCount.fIncDec=increment;
    status=service_dispatch(connection,&message,BaseSrvSetReenterCount,NULL);
    error=NT_SUCCESS(status) ? ERROR_SUCCESS :
        RtlNtStatusToDosError(status);
done:
    LeaveCriticalSection(&connection->service->lock);
    return error;
}

/* Alias receipts are materialized once. The reservation owns first delivery,
 * the authenticated worker owns subsequent commands. */
static DWORD take_standard_handles(OPENNT_BASE_CONNECTION *worker,BASE_GET_NEXT_VDM_COMMAND_MSG *command,
    HANDLE standard[3],ULONG *count)
{
    HANDLE ids[3]={command->StdIn,command->StdOut,command->StdErr};
    for (DWORD i=0;i<3;++i) {
        if (!ids[i]) continue;
        *count=3;
        DWORD j=0;
        while (j<i && ids[j]!=ids[i]) ++j;
        if (j<i) { standard[i]=standard[j];continue; }
        uint32_t receipt=(uint32_t)(ULONG_PTR)ids[i];
        DWORD error=OpenNtBaseReservationResolveStream(worker->service->reservations,
            worker->reservation,receipt,&standard[i]);
        if (error==ERROR_NOT_FOUND)
            error=broker_vdm_receipt_take(&worker->streams,worker->process.SequenceNumber,receipt,
                BROKER_VDM_STDIN+i,&standard[i]);
        if (error) return ERROR_INVALID_HANDLE;
    }
    return ERROR_SUCCESS;
}

DWORD OpenNtBaseServiceGet(OPENNT_BASE_CONNECTION *connection,DWORD pid,DWORD generation,
    VDM_GET *input,VDM_GET_RESULT *output,HANDLE *wait_event,HANDLE standard[3],ULONG *standard_count)
{
    BASE_API_MSG message={0};
    BASE_GET_NEXT_VDM_COMMAND_MSG *command=&message.u.GetNextVDMCommand;
    STARTUPINFOA startup;
    OPENNT_BASE_RESOURCE_SCOPE resources;
    if (!output || !wait_event || !standard || !standard_count) return ERROR_INVALID_PARAMETER;
    *wait_event=NULL;
    standard[0]=standard[1]=standard[2]=NULL;*standard_count=0;
    if (!connection || !OpenNtBaseServicePeer(connection,pid,generation)) {
        ZeroMemory(output,sizeof(*output));
        return ERROR_ACCESS_DENIED;
    }
    DWORD error=OpenNtBasePrepareGetCommand(input,&message,&startup,output);
    if (error) return error;
    DWORD requested=command->VDMState;
    EnterCriticalSection(&connection->service->lock);
    if (!connection->console) { error=ERROR_INVALID_HANDLE; goto done; }
    command->ConsoleHandle=connection->console;
    service_resources_init(&resources,connection,BROKER_VDM_WORKER_WAIT,FALSE);
    /* Capture labels before XP frees VDMINFO, then reconcile after dispatch. */
    if (requested & ASKING_FOR_WOW_BINARY) service_capture_wow_management_labels(connection);
    NTSTATUS status=service_dispatch(connection,&message,BaseSrvGetNextVDMCommand,&resources);
    if (connection->wow) service_capture_wow_management_labels(connection);
    command->StartupInfo=&startup;
    OpenNtBaseFinishGetCommand(&message,output);
    error=take_standard_handles(connection,command,standard,standard_count);
    if (!error) error=service_wait_resolve(connection,generation,command->WaitObjectForVDM,
        BROKER_VDM_WORKER_WAIT,wait_event);
    if (error || *wait_event) goto done;
    /* XP resumes cmdExec32 with STATUS_NO_MEMORY and no command. Publish
     * delivery only once the transport and all typed attachments are ready. */
    BOOL resume=(command->VDMState & RETURN_ON_NO_COMMAND)!=0;
    if (!connection->wow && !(command->VDMState &
        (ASKING_FOR_ENVIRONMENT|ASKING_FOR_PIF|ASKING_FOR_WOW_BINARY)) &&
        (status==STATUS_SUCCESS || (resume && status==STATUS_NO_MEMORY))) {
        if (connection->process.fVDM) {
            error=service_authorize_worker_io(connection,pid);
            if (error==ERROR_NOT_FOUND) error=ERROR_SUCCESS; /* redirected */
            if (error) goto done;
        }
        if (command->CmdLen || resume) output->direct=service_dos_delivery_trace(connection);
    }
    if (status==STATUS_SUCCESS && command->CmdLen && (requested & ASKING_FOR_SEPWOW_BINARY) &&
        !(requested & (ASKING_FOR_PIF|ASKING_FOR_ENVIRONMENT)))
        connection->separate_wow_delivered=TRUE;
done:
    LeaveCriticalSection(&connection->service->lock);
    if (error) {
        for (DWORD i=0;i<3;++i) if (standard[i]) {
            DWORD j=0;
            while (j<i && standard[j]!=standard[i]) ++j;
            if (j==i) CloseHandle(standard[i]);
        }
        standard[0]=standard[1]=standard[2]=NULL;
        *standard_count=0;
        OpenNtBaseReleaseGetCommand(output);
    }
    return error;
}

DWORD OpenNtBaseServiceExit(OPENNT_BASE_CONNECTION *connection,DWORD pid,DWORD generation,
    BOOL is_wow,ULONG wow_task,BOOL *close_worker_wait)
{
    BASE_API_MSG message={0};
    NTSTATUS status;
    DWORD error=ERROR_SUCCESS;
    HANDLE worker_wait;

    if (!close_worker_wait) return ERROR_INVALID_PARAMETER;
    *close_worker_wait=FALSE;
    if (!connection || !OpenNtBaseServicePeer(connection,pid,generation))
        return ERROR_ACCESS_DENIED;
    /* XP ExitVDM selects the WOW branch by task ID.
     * Do not let a copied client bit switch an authenticated DOS connection
     * to WOW (or vice versa). */
    if (!!is_wow!=!!connection->wow) return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&connection->service->lock);
    if (is_wow) {
        message.u.ExitVDM.ConsoleHandle=connection->console;
        message.u.ExitVDM.iWowTask=wow_task;
    } else {
        if (!connection->console) { error=ERROR_INVALID_HANDLE; goto done; }
        message.u.ExitVDM.ConsoleHandle=connection->console;
        message.u.ExitVDM.iWowTask=0;
        if (connection->process.fVDM) {
            OPENNT_BASE_WORKER_WATCH *watch=service_find_worker_watch(connection->service,generation);
            /* Original explicit ExitVDM completes an active permanent shell.
             * Console loss remains abnormal; management cancellation was
             * latched when its shutdown instruction was accepted. */
            service_preserve_parent_results(connection->service,connection->console,FALSE,
                watch && watch->close_kind==WORKER_CLOSE_CONSOLE);
        }
    }
    status=service_dispatch(connection,&message,BaseSrvExitVDM,NULL);
    if (connection->wow) {
        if (NT_SUCCESS(status))
            service_retire_pending_wow_management_labels(connection, wow_task);
        service_capture_wow_management_labels(connection);
    }
    if (!NT_SUCCESS((NTSTATUS)message.ReturnValue)) {
        error=RtlNtStatusToDosError((NTSTATUS)message.ReturnValue); goto done;
    }
    /* BaseSrvExitDOSTask returns the same client-side wait identity it had
     * published through Get.  Here it is a broker receipt, never a native
     * handle.  Revoke the broker copy only after original record cleanup;
     * the worker still owns its typed local duplicate and closes it below. */
    worker_wait=message.u.ExitVDM.WaitObjectForVDM;
    if (worker_wait) {
        error=broker_vdm_receipt_revoke(&connection->streams,generation,
            (uint32_t)(ULONG_PTR)worker_wait);
        if (error) goto done;
        *close_worker_wait=TRUE;
    }
done:
    LeaveCriticalSection(&connection->service->lock);
    return error;
}
