#include <service_internal.h>
#include "lib-win32/process-image/native_image.h"

static void service_delete_win32record(OPENNT_BASE_WIN32RECORD *record)
{
    if (!record) return;
    RemoveEntryList(&record->link);
    /* Callback only signals a service event; it never takes the service lock
     * or retains this record, so draining under that lock is safe. */
    if(record->gui_wait)UnregisterWaitEx(record->gui_wait,INVALID_HANDLE_VALUE);
    if(record->gui_process)CloseHandle(record->gui_process);
    if(record->receipt)CloseHandle(record->receipt);
    HeapFree(GetProcessHeap(),0,record);
}

void service_clear_pending_win32record(OPENNT_BASE_CONNECTION *connection)
{
    if (connection->pending_win32record) {
        HeapFree(GetProcessHeap(),0,connection->pending_win32record);
        connection->pending_win32record=NULL;
    }
}

/* On worker loss the original result stays with the launcher until Finish.
 * When the launcher itself leaves there is no remaining consumer. */
void service_clear_win32records(OPENNT_BASE_CONNECTION *connection)
{
    while (!IsListEmpty(&connection->win32records)) {
        OPENNT_BASE_WIN32RECORD *record=CONTAINING_RECORD(connection->win32records.Flink,
            OPENNT_BASE_WIN32RECORD,link);
        OPENNT_BASE_CONNECTION *launcher=NULL;
        if (record->receipt) {
            launcher=service_connection_by_generation(connection->service,record->launcher_generation);
            if (!record->completed) {
                record->completed=TRUE;
                record->exit_code=0;
                record->completion_error=ERROR_PROCESS_ABORTED;
            }
            SetEvent(record->receipt);
        }
        if (!launcher || launcher==connection) service_delete_win32record(record);
        else {
            RemoveEntryList(&record->link);
            InsertTailList(&launcher->win32records,&record->link);
        }
    }
    connection->native_inflight=0;
}

static void drop_completed(LIST_ENTRY *records,DWORD generation)
{
    LIST_ENTRY *link=records->Flink;
    while (link!=records) {
        OPENNT_BASE_WIN32RECORD *record=CONTAINING_RECORD(link,OPENNT_BASE_WIN32RECORD,link);
        link=link->Flink;
        if (record->launcher_generation==generation && record->completed)
            service_delete_win32record(record);
    }
}

void service_release_launcher_results(OPENNT_BASE_SERVICE *service,DWORD generation)
{
    drop_completed(&service->gui_records,generation);
    SERVICE_EACH_CONNECTION(worker,service) drop_completed(&worker->win32records,generation);
}

static VOID CALLBACK service_gui_exit(PVOID context,BOOLEAN fired)
{
    OPENNT_BASE_SERVICE *service=context;
    UNREFERENCED_PARAMETER(fired);
    (void)SetEvent(service->frontend_lifetime_changed);
}

BOOL service_prune_gui_records(OPENNT_BASE_SERVICE *service)
{
    LIST_ENTRY *entry=service->gui_records.Flink;
    BOOL changed=FALSE;
    while(entry!=&service->gui_records) {
        OPENNT_BASE_WIN32RECORD *record=CONTAINING_RECORD(entry,OPENNT_BASE_WIN32RECORD,link);
        entry=entry->Flink;
        if(!record->completed && WaitForSingleObject(record->gui_process,0)==WAIT_OBJECT_0) {
            record->completion_error=GetExitCodeProcess(record->gui_process,&record->exit_code) ?
                ERROR_SUCCESS : GetLastError();
            record->completed=TRUE;
            (void)SetEvent(record->receipt);
            changed=TRUE;
        }
        if(record->completed && !service_connection_by_generation(service,record->launcher_generation)) {
            service_delete_win32record(record);changed=TRUE;
        }
    }
    return changed;
}

void service_clear_frontend_channel(OPENNT_BASE_CONNECTION *connection)
{
    native_launch_free(&connection->native_command);
    connection->native_command_pending=FALSE;
    if (connection->frontend_execution) CloseHandle(connection->frontend_execution);
    if (connection->channel_frontend) CloseHandle(connection->channel_frontend);
    connection->frontend_execution=NULL;
    connection->channel_frontend=NULL;connection->channel_worker_generation=0;
    connection->frontend_channel_root=0;
    service_clear_pending_win32record(connection);
}

/* Worker request numbers are local. Launcher queries must match both keys. */
static OPENNT_BASE_WIN32RECORD *find_request(LIST_ENTRY *records,DWORD request,DWORD launcher)
{
    for (LIST_ENTRY *link=records->Flink;link!=records;link=link->Flink) {
        OPENNT_BASE_WIN32RECORD *record=CONTAINING_RECORD(link,OPENNT_BASE_WIN32RECORD,link);
        if (record->request==request && (!launcher || record->launcher_generation==launcher)) return record;
    }
    return NULL;
}

static OPENNT_BASE_WIN32RECORD *service_native_result_record(OPENNT_BASE_CONNECTION *caller,
    DWORD request,OPENNT_BASE_CONNECTION **owner)
{
    DWORD generation=caller->process.SequenceNumber;
    OPENNT_BASE_WIN32RECORD *result=find_request(&caller->service->gui_records,request,generation);
    if (result) return result;
    SERVICE_EACH_CONNECTION(worker,caller->service) {
        if (!worker->native_worker && worker!=caller) continue;
        result=find_request(&worker->win32records,request,generation);
        if (result) {
            if (owner) *owner=worker;
            return result;
        }
    }
    return NULL;
}

DWORD OpenNtBaseServiceCompleteNativeRequest(OPENNT_BASE_CONNECTION *connection,DWORD pid,DWORD generation,
    DWORD request,DWORD exit_code,DWORD io_error,DWORD io_flags)
{
    DWORD error=ERROR_ACCESS_DENIED;
    if(!connection)return ERROR_INVALID_PARAMETER;
    if(io_flags & ~NATIVE_COMPLETION_CONSOLE_EMPTY)return ERROR_INVALID_DATA;
    if(!request && (io_error || io_flags))return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&connection->service->lock);

    if (!OpenNtBaseServicePeer(connection,pid,generation) || !connection->native_worker) goto done;
    if (!request) { error=ERROR_SUCCESS;goto done; } /* parent resume */
    OPENNT_BASE_WIN32RECORD *record=find_request(&connection->win32records,request,0);
    error=ERROR_INVALID_STATE;
    if (!record || record->completed) goto done;
    /* Preflight failure has no process or receipt. */
    if (record->process_id) {
        if (!record->receipt) goto done;
        record->exit_code=exit_code;
        record->io_error=io_error;
        record->io_flags=io_flags;
        if (!SetEvent(record->receipt)) { error=GetLastError();goto done; }
        record->completed=TRUE;
    }
    if (!record->process_id || !service_connection_by_generation(connection->service,record->launcher_generation))
        service_delete_win32record(record);
    --connection->native_inflight;
    service_signal_frontend_states(connection->service);
    error=ERROR_SUCCESS;
done:
    LeaveCriticalSection(&connection->service->lock);
    return error;
}

DWORD OpenNtBaseServiceBindNativeTarget(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,DWORD request,HANDLE target,HANDLE receipt)
{
    DWORD error=ERROR_ACCESS_DENIED,target_pid=0,machine=0,subsystem=0,actual_type=0;
    if(!connection || !request || !target || !receipt)return error;
    target_pid=GetProcessId(target);
    if(!target_pid)return GetLastError();
    error=win32_native_process_image(target,&machine,&subsystem);
    if(error)return error;
    actual_type=OpenNtBaseNativeLaunchTypeFromImage(machine,subsystem);
    if(!actual_type)return ERROR_BAD_EXE_FORMAT;
    error=ERROR_ACCESS_DENIED;
    EnterCriticalSection(&connection->service->lock);

    HANDLE event=NULL,process=NULL,wait=NULL;
    OPENNT_BASE_WIN32RECORD *record;
    DWORD chars=OPENNT_BASE_WORKER_IMAGE_CHARS;
    if (!OpenNtBaseServicePeer(connection,pid,generation) || !connection->native_worker ||
        connection->native_gui_launcher==OpenNtBaseNativeLaunchTypeIsText(actual_type)) goto done;
    record=find_request(&connection->win32records,request,0);
    if (!record || record->native_type!=actual_type) goto done;
    if (record->receipt || (record->process_id && record->process_id!=target_pid)) {
        error=ERROR_INVALID_STATE;goto done;
    }
    /* Install GUI observation before the suspended target can run. */
    if (!DuplicateHandle(GetCurrentProcess(),receipt,GetCurrentProcess(),&event,EVENT_MODIFY_STATE,FALSE,0) ||
        (record->gui && (!DuplicateHandle(GetCurrentProcess(),target,GetCurrentProcess(),&process,
            SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,0) ||
            !RegisterWaitForSingleObject(&wait,process,service_gui_exit,
                connection->service,INFINITE,WT_EXECUTEONLYONCE)))) {
        error=GetLastError();
        if (event) CloseHandle(event);
        if (process) CloseHandle(process);
        goto done;
    }
    record->receipt=event;
    record->gui_process=process;record->gui_wait=wait;
    record->process_id=target_pid;
    record->native_machine=machine;
    record->worker_generation=generation;
    service_observation_bind(connection->service,generation,request,target);
    if (!QueryFullProcessImageNameW(target,0,record->image,&chars))
        lstrcpynW(record->image,L"<UNKNOWN>",OPENNT_BASE_WORKER_IMAGE_CHARS);
    service_signal_frontend_states(connection->service);
    error=ERROR_SUCCESS;
done:
    LeaveCriticalSection(&connection->service->lock);
    return error;
}

static DWORD retain_command_worker(OPENNT_BASE_CONNECTION *caller,DWORD pid,DWORD generation,
    BOOL launch,HANDLE *worker)
{
    return launch ? OpenNtBaseServiceRetainNativeCommandWorker(caller,pid,generation,worker) :
        OpenNtBaseServiceRetainCommandWorker(caller,pid,generation,worker);
}

/* A queued command is private until channel_worker_generation is published.
 * On failure the same release path drops every partially materialized field. */
DWORD service_queue_native_command(OPENNT_BASE_CONNECTION *caller,DWORD pid,
    DWORD generation,DWORD operation,HANDLE capability,const VDM_NATIVE *start)
{
    if (!caller) return ERROR_ACCESS_DENIED;
    OPENNT_BASE_SERVICE *service=caller->service;
    HANDLE process=NULL,worker=NULL;
    DWORD error=ERROR_ACCESS_DENIED,peer=0;
    OPENNT_FRONTEND_INSTANCE *root=NULL;
    OPENNT_BASE_CONNECTION *selected=NULL;
    EnterCriticalSection(&service->lock);
    if (!OpenNtBaseServicePeer(caller,pid,generation) || caller->process.fVDM || caller->native_worker) goto done;
    if (caller->native_command_pending) { error=ERROR_BUSY;goto done; }
    if (start && operation==OPENNT_BASE_NATIVE_REQUEST_LAUNCH &&
        !OpenNtBaseNativeLaunchTypeIsValid(caller->native_request_type)) { error=ERROR_INVALID_STATE;goto done; }
    if (operation!=(DWORD)(start ? OPENNT_BASE_NATIVE_REQUEST_LAUNCH : OPENNT_BASE_NATIVE_REQUEST_PARENT_RESUME) ||
        (!start && !capability)) { error=ERROR_INVALID_PARAMETER;goto done; }
    if (capability) {
        error=OpenNtBaseServiceJoinFrontend(caller,pid,generation,capability,NULL,&process,&peer);
        if (error) goto done;
        if (caller->wow) { error=ERROR_ACCESS_DENIED;goto done; }
        root=service_frontend_by_capability(service,capability);
        error=service_bind_existing_console(caller);
        if (error) goto done;
    }
    /* Revalidate admission after the caller's unlocked frontend wait. */
    error=retain_command_worker(caller,pid,generation,start!=NULL,&worker);
    if (error) goto done;
    DWORD worker_pid=GetProcessId(worker);
    SERVICE_EACH_CONNECTION(candidate,service) {
        if (candidate->native_worker && GetProcessId(candidate->process.ProcessHandle)==worker_pid) {
            selected=candidate;
            break;
        }
    }
    if (!selected) { error=ERROR_NOT_READY;goto done; }
    BOOL gui=selected->native_gui_launcher;
    if (start && gui==OpenNtBaseNativeLaunchTypeIsText(caller->native_request_type))
        { error=ERROR_INVALID_STATE;goto done; }
    if (gui==(capability!=NULL)) { error=ERROR_INVALID_PARAMETER;goto done; }
    if (start) {
        OPENNT_BASE_WIN32RECORD *record=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*record));
        if (!record) { error=ERROR_NOT_ENOUGH_MEMORY;goto done; }
        caller->pending_win32record=record;
        record->launcher_generation=generation;
        record->native_type=caller->native_request_type;
        record->gui=gui;
        PCWSTR image=start->fields[0].size>1 ? start->fields[0].data : start->fields[1].data;
        lstrcpynW(record->image,image,OPENNT_BASE_WORKER_IMAGE_CHARS);
        error=native_launch_copy(&caller->native_command,start);
        if (error) goto rollback;
    }
    if (root) {
        HANDLE frontend=NULL;
        if (!DuplicateHandle(GetCurrentProcess(),capability,GetCurrentProcess(),&frontend,SYNCHRONIZE,FALSE,0))
            { error=GetLastError();goto rollback; }
        caller->channel_frontend=frontend;
        error=service_acquire_console_context(root,caller->console,selected->process.SequenceNumber,
            &caller->frontend_execution);
        if (error) goto rollback;
        caller->frontend_channel_root=root->key.instance;
    }
    caller->channel_worker_generation=selected->process.SequenceNumber;
    caller->native_command_pending=TRUE;
    WakeAllConditionVariable(&service->frontend_changed);
    service_signal_frontend_states(service);
    goto done;
rollback:
    service_clear_frontend_channel(caller);
done:
    if (process) CloseHandle(process);
    if (worker) CloseHandle(worker);
    LeaveCriticalSection(&service->lock);
    return error;
}

DWORD OpenNtBaseServiceNativeStartupResult(OPENNT_BASE_CONNECTION *worker,DWORD pid,DWORD generation,
    DWORD caller_generation,DWORD request,DWORD status,HANDLE target,HANDLE receipt)
{
    DWORD error=ERROR_ACCESS_DENIED;
    OPENNT_BASE_CONNECTION *caller;
    HANDLE owned_target=NULL,owned_receipt=NULL;
    if(!worker || !caller_generation)return error;
    EnterCriticalSection(&worker->service->lock);
    if(!OpenNtBaseServicePeer(worker,pid,generation) || !worker->native_worker)goto done;
    caller=service_connection_by_generation(worker->service,caller_generation);
    if (!caller) goto done;
    OPENNT_BASE_WIN32RECORD *record=NULL;
    SERVICE_COMPARE_HANDLES compare;
    if(!caller->native_start_event || caller->native_start_worker!=generation ||
        caller->native_start_request!=request)goto done;
    if(caller->native_start_reported){error=ERROR_ALREADY_EXISTS;goto done;}
    if(status || !request) {
        if(target || receipt){error=ERROR_INVALID_DATA;goto done;}
    } else {
        record=service_native_result_record(caller,request,NULL);
        compare=worker->service->compare_handles;
        if(!record || record->startup_delivered || !compare || !target || !receipt ||
            record->process_id!=GetProcessId(target) || !compare(record->receipt,receipt)) {
            error=ERROR_INVALID_DATA;goto done;
        }
        if(!DuplicateHandle(GetCurrentProcess(),target,GetCurrentProcess(),&owned_target,
                SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,0) ||
            !DuplicateHandle(GetCurrentProcess(),receipt,GetCurrentProcess(),&owned_receipt,
                SYNCHRONIZE,FALSE,0)){error=GetLastError();goto done;}
        if(record->gui) {
            /* The actual target was bound while suspended. Its exit wait
             * must already exist before the worker resumes it. */
            if(!record->gui_process || !record->gui_wait){error=ERROR_INVALID_STATE;goto done;}
        }
    }
    caller->native_start_status=status;
    caller->native_start_reported=TRUE;
    if(!SetEvent(caller->native_start_event)) {
        error=GetLastError();caller->native_start_reported=FALSE;
        if(record && record->gui_wait) {
            UnregisterWaitEx(record->gui_wait,INVALID_HANDLE_VALUE);
            record->gui_wait=NULL;
        }
        goto done;
    }
    if(record && record->gui) {
        /* Commit request release only after startup notification succeeds.
         * The caller re-enters under this same lock before consuming it.
         * Transfer the existing record, not a second task/receipt. */
        RemoveEntryList(&record->link);
        InsertTailList(&worker->service->gui_records,&record->link);
        --worker->native_inflight;
        service_signal_frontend_states(worker->service);
    }
    caller->native_start_target=owned_target;owned_target=NULL;
    caller->native_start_receipt=owned_receipt;owned_receipt=NULL;
    error=ERROR_SUCCESS;
done:
    LeaveCriticalSection(&worker->service->lock);
    if(owned_target)CloseHandle(owned_target);if(owned_receipt)CloseHandle(owned_receipt);
    return error;
}

/* Caller holds the service lock. Completion is original DOS receipt state;
 * origin is the existing inherited context, never physical PID membership. */
DWORD service_prepare_parent_resume(OPENNT_BASE_CONNECTION *caller,
    uint64_t root_generation,BOOL *native_parent)
{

    OPENNT_BASE_CONNECTION *parent;
    *native_parent=FALSE;
    if (!caller->dos_completion_read || !caller->execution_worker_generation)
        return ERROR_INVALID_STATE;
    parent=service_connection_by_generation(caller->service,caller->execution_worker_generation);
    if (!parent || parent->worker_failed || WaitForSingleObject(parent->process.ProcessHandle,0)!=WAIT_TIMEOUT)
        return ERROR_PROCESS_ABORTED;
    if (!parent->native_worker)
        return parent->process.fVDM && !parent->wow ? ERROR_SUCCESS : ERROR_ACCESS_DENIED;
    if (service_worker_root(parent)!=root_generation || !parent->native_inflight)
        return ERROR_INVALID_STATE;
    /* A nested PIF may have temporarily selected its own console. */
    caller->selected_native_generation=parent->process.SequenceNumber;
    caller->console=parent->console;
    *native_parent=TRUE;
    return ERROR_SUCCESS;
}

DWORD OpenNtBaseServiceSubmitNativeRequest(OPENNT_BASE_CONNECTION *caller,DWORD pid,
    DWORD generation,DWORD operation,HANDLE frontend,VDM_NATIVE *start,
    HANDLE *target,HANDLE *receipt,DWORD *request)
{
    HANDLE startup=NULL,worker=NULL;
    HANDLE root=NULL;
    DWORD root_generation=0;
    DWORD error;
    if(!target || !receipt || !request ||
        (operation!=OPENNT_BASE_NATIVE_REQUEST_LAUNCH &&
         operation!=OPENNT_BASE_NATIVE_REQUEST_PARENT_RESUME))return ERROR_INVALID_PARAMETER;
    *target=*receipt=NULL;*request=0;
    if(!caller || !OpenNtBaseServicePeer(caller,pid,generation))return ERROR_ACCESS_DENIED;
    /* Authenticate the root before interpreting launch data or selecting a
     * worker. The copied request never supplies a worker pipe or its owner. */
    if(frontend) {
        error=OpenNtBaseServiceJoinFrontend(caller,pid,generation,frontend,NULL,&root,&root_generation);
        if(error)return error;
        CloseHandle(root);
    } else if(operation==OPENNT_BASE_NATIVE_REQUEST_PARENT_RESUME)return ERROR_INVALID_PARAMETER;
    if(operation==OPENNT_BASE_NATIVE_REQUEST_PARENT_RESUME) {
        BOOL native_parent=FALSE;
        if(start)return ERROR_INVALID_PARAMETER;
        EnterCriticalSection(&caller->service->lock);
        error=service_prepare_parent_resume(caller,caller->retained_frontend_root,&native_parent);
        if(!error && !native_parent)caller->dos_completion_read=FALSE;
        LeaveCriticalSection(&caller->service->lock);
        if(error || !native_parent)return error;
    }
    if(operation==OPENNT_BASE_NATIVE_REQUEST_LAUNCH) {
        if(!start)return ERROR_INVALID_PARAMETER;
        error=native_launch_validate(start);
        if(error)return error;
        if(start->fields[0].size>OPENNT_BASE_WORKER_IMAGE_CHARS)return ERROR_INVALID_DATA;
    }
    OPENNT_BASE_SERVICE *service=caller->service;
    EnterCriticalSection(&service->lock);
    for (;;) {
        error=retain_command_worker(caller,pid,generation,start!=NULL,&worker);
        if (error!=ERROR_NOT_READY || !start || !caller->reservation || caller->selected_native_generation) break;
        if (WaitForSingleObject(caller->process.ProcessHandle,0)!=WAIT_TIMEOUT)
            { error=ERROR_PROCESS_ABORTED;break; }
        if (!SleepConditionVariableCS(&service->frontend_changed,&service->lock,INFINITE))
            { error=GetLastError();break; }
    }
    LeaveCriticalSection(&service->lock);
    if (error) return error;
    if (frontend && start) {
        error=OpenNtBaseServiceRequestFrontend(caller,pid,generation,frontend);
        if (error && error!=ERROR_ALREADY_EXISTS) goto done;
    }
    startup=CreateEventW(NULL,TRUE,FALSE,NULL);
    if (!startup) { error=GetLastError();goto done; }
    EnterCriticalSection(&service->lock);
    error=caller->native_start_event ? ERROR_BUSY :
        service_queue_native_command(caller,pid,generation,operation,frontend,start);
    if (error) { LeaveCriticalSection(&service->lock);goto done; }
    caller->native_start_event=startup;
    caller->native_start_worker=caller->channel_worker_generation;
    caller->native_start_request=MAXDWORD;
    caller->native_start_reported=FALSE;
    LeaveCriticalSection(&service->lock);

    HANDLE waits[]={startup,worker,caller->process.ProcessHandle};
    DWORD wait=WaitForMultipleObjects(3,waits,FALSE,INFINITE);
    if (wait!=WAIT_OBJECT_0) error=wait==WAIT_FAILED ? GetLastError() : ERROR_PROCESS_ABORTED;
    /* Commit the reply and release the startup slot in the same transaction.
     * A failed wait may roll back an undelivered command, never a live target. */
    EnterCriticalSection(&service->lock);
    if (!error) error=caller->native_start_reported ? caller->native_start_status : ERROR_INVALID_STATE;
    if (!error && start) {
        OPENNT_BASE_WIN32RECORD *record=service_native_result_record(caller,caller->native_start_request,NULL);
        if (!record || record->startup_delivered || !caller->native_start_target || !caller->native_start_receipt)
            error=ERROR_INVALID_DATA;
        else {
            record->startup_delivered=TRUE;
            *target=caller->native_start_target;
            *receipt=caller->native_start_receipt;
            *request=caller->native_start_request;
        }
    }
    if (!error && !start) caller->dos_completion_read=FALSE;
    if (error) {
        if (caller->native_start_target) CloseHandle(caller->native_start_target);
        if (caller->native_start_receipt) CloseHandle(caller->native_start_receipt);
        service_clear_frontend_channel(caller);
    }
    caller->native_start_target=caller->native_start_receipt=NULL;
    caller->native_start_event=NULL;
    caller->native_start_worker=caller->native_start_request=0;
    caller->native_start_reported=FALSE;
    LeaveCriticalSection(&service->lock);
done:
    if (startup) CloseHandle(startup);
    CloseHandle(worker);
    return error;
}

DWORD OpenNtBaseServiceFinishNativeRequest(OPENNT_BASE_CONNECTION *caller,DWORD pid,
    DWORD generation,DWORD request,DWORD *exit_code,DWORD *target_completed)
{

    OPENNT_BASE_CONNECTION *owner=NULL;
    OPENNT_BASE_WIN32RECORD *record;
    DWORD error=ERROR_ACCESS_DENIED;
    if (!exit_code || !target_completed) return ERROR_INVALID_PARAMETER;
    *exit_code=*target_completed=0;
    if (!caller || !request) return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&caller->service->lock);
    if (!OpenNtBaseServicePeer(caller,pid,generation) || caller->native_worker || caller->process.fVDM)
        goto done;
    record=service_native_result_record(caller,request,&owner);
    if (!record) { error=ERROR_NOT_FOUND;goto done; }
    if (!record->completed) { error=ERROR_NOT_READY;goto done; }
    /* An I/O failure cannot undo a real exit. A failed worker has no exit. */
    *exit_code=record->exit_code;
    *target_completed=!record->completion_error;
    error=record->completion_error ? record->completion_error : record->io_error;
    BOOL retire=!error && owner && owner->native_worker && (record->io_flags & NATIVE_COMPLETION_CONSOLE_EMPTY);
    service_delete_win32record(record);
    if (retire) service_retire_completed_root(caller);
done:
    LeaveCriticalSection(&caller->service->lock);
    return error;
}

DWORD service_take_native_command(OPENNT_BASE_CONNECTION *root,DWORD pid,
    DWORD generation,VDM_NATIVE *start,
    HANDLE *caller_process,HANDLE *execution,HANDLE *frontend,DWORD *request,DWORD *caller_generation)
{
    DWORD error=ERROR_ACCESS_DENIED;
    if (!start || !caller_generation || !caller_process || !execution || !frontend || !request) return ERROR_INVALID_PARAMETER;
    *caller_process=NULL;*execution=NULL;*frontend=NULL;*request=0;
    ZeroMemory(start,sizeof(*start));*caller_generation=0;
    if (!root) return error;
    EnterCriticalSection(&root->service->lock);
    if (!OpenNtBaseServicePeer(root,pid,generation) ||
        !root->native_worker) goto done;
    SERVICE_EACH_CONNECTION(caller,root->service) {
        if (caller->channel_worker_generation!=generation) continue;
        if (WaitForSingleObject(caller->process.ProcessHandle,0)!=WAIT_TIMEOUT) {
            service_clear_frontend_channel(caller);continue;
        }
        if(caller->pending_win32record && (root->native_inflight==MAXDWORD ||
            (caller->channel_frontend && root->native_inflight && root->native_activity_root!=caller->frontend_channel_root))) {
            error=ERROR_BUSY;goto done;
        }
        /* The visible frontend belongs to the authenticated root. A direct
         * DOS CheckVDM may, however, give its nested launcher a distinct
         * broker-authenticated execution Console. Do not reduce that proven
         * association back to raw Console equality at delivery time. */
        if(caller->channel_frontend) {
            OPENNT_FRONTEND_INSTANCE *selected=service_frontend_by_identity(root->service,caller->frontend_channel_root);
            BOOL matches=FALSE;
            LIST_ENTRY *entry;
            if(!service_frontend_open(selected)){error=ERROR_PIPE_NOT_CONNECTED;goto done;}
            if(selected->embedded) {
                for(entry=root->service->console_contexts.Flink;entry!=&root->service->console_contexts;entry=entry->Flink) {
                    OPENNT_BASE_CONSOLE_CONTEXT *context=CONTAINING_RECORD(entry,OPENNT_BASE_CONSOLE_CONTEXT,link);
                    if(context->root==selected && context->console==caller->console){matches=TRUE;break;}
                }
                error=matches ? ERROR_SUCCESS : ERROR_ACCESS_DENIED;
            } else {
                if(!service_root_console_matches(selected->owner,caller->console) ||
                    !selected->owner->console_member_count){error=ERROR_PIPE_NOT_CONNECTED;goto done;}
                error=service_copy_execution_console_members(root,selected->owner);
            }
        } else error=ERROR_SUCCESS;
        if(error)goto done;
        /* The pinned sender process permits only this direct channel's finite
         * stream/capability exchange, never an arbitrary broker duplication API. */
        if (!DuplicateHandle(GetCurrentProcess(),caller->process.ProcessHandle,GetCurrentProcess(),
                caller_process,SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_DUP_HANDLE,FALSE,0) ||
            (caller->channel_frontend && (!DuplicateHandle(GetCurrentProcess(),caller->frontend_execution,GetCurrentProcess(),
                execution,SYNCHRONIZE,FALSE,0) ||
            !DuplicateHandle(GetCurrentProcess(),caller->channel_frontend,GetCurrentProcess(),
                frontend,SYNCHRONIZE,FALSE,0)))) { error=GetLastError();goto done; }
        if(caller->pending_win32record) {
            if (root->next_win32record==MAXDWORD) { error=ERROR_ARITHMETIC_OVERFLOW;goto done; }
        }
        if(caller->channel_frontend) {
            error=service_authorize_worker_io(root,pid);
            /* A service-ordered release is not a launch failure. Leave this
             * pending command intact and wait for the existing both-endpoint
             * acknowledgement condition before another admission. */
            if(error==ERROR_BUSY)error=ERROR_NOT_FOUND;
            if(error)goto done;
        }
        if(caller->pending_win32record) {
            caller->pending_win32record->request=++root->next_win32record;
            InsertTailList(&root->win32records,&caller->pending_win32record->link);
            *request=caller->pending_win32record->request;
            caller->pending_win32record=NULL;
            ++root->native_inflight;
            if(caller->channel_frontend)root->native_activity_root=caller->frontend_channel_root;
        }
        if(caller->native_start_event)caller->native_start_request=*request;
        /* Transfer to the RPC reply only after every admission step succeeds. */
        *start=caller->native_command;
        ZeroMemory(&caller->native_command,sizeof(caller->native_command));
        *caller_generation=caller->process.SequenceNumber;
        service_clear_frontend_channel(caller);
        service_signal_frontend_states(root->service);
        error=ERROR_SUCCESS;goto done;
    }
    error=ERROR_NOT_FOUND;
done:
    if (error) {
        if (*caller_process) CloseHandle(*caller_process);
        if (*execution) CloseHandle(*execution);
        if (*frontend) { CloseHandle(*frontend);*frontend=NULL; }
        *caller_process=NULL;*execution=NULL;
        *request=0;*caller_generation=0;
    }
    LeaveCriticalSection(&root->service->lock);
    return error;
}

DWORD OpenNtBaseServiceGetNextNativeCommand(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,VDM_NATIVE *start,HANDLE *caller_process,
    HANDLE *execution,HANDLE *frontend,DWORD *request,DWORD *caller_generation)
{
    DWORD error;
    if (!connection) return ERROR_ACCESS_DENIED;
    if(!start ||
        !caller_process || !execution || !frontend || !request || !caller_generation)return ERROR_INVALID_PARAMETER;
    ZeroMemory(start,sizeof(*start));*caller_generation=0;
    *caller_process=*execution=*frontend=NULL;*request=0;
    EnterCriticalSection(&connection->service->lock);
    for (;;) {
        if(!OpenNtBaseServicePeer(connection,pid,generation)){error=ERROR_ACCESS_DENIED;break;}
        /* Close is authoritative even before the first presentation binding;
         * never deliver another queued command after this broker instruction. */
        OPENNT_BASE_WORKER_WATCH *watch=service_find_worker_watch(connection->service,generation);
        if (watch && (WaitForSingleObject(watch->shutdown,0)==WAIT_OBJECT_0 ||
            (watch->console_close && WaitForSingleObject(watch->console_close,0)==WAIT_OBJECT_0))) {
            error=ERROR_CANCELLED;break;
        }
        error=service_take_native_command(connection,pid,generation,start,
            caller_process,execution,frontend,request,caller_generation);
        if (error!=ERROR_NOT_FOUND) break;
        /* Same arrival/rundown condition as worker frontend attachment. This
         * waits for a capability, not for task completion or a scheduler. */
        if (!SleepConditionVariableCS(&connection->service->frontend_changed,
                &connection->service->lock,INFINITE)) { error=GetLastError();break; }
    }
    LeaveCriticalSection(&connection->service->lock);
    return error;
}
