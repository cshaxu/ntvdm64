/* NTSRV-private lifecycle; project adaptation,
 * not an original OpenNT mirror. Instance associations use the existing service
 * lock; original task owners and direct frontend/backend I/O remain separate. */
#include <service_internal.h>
#include "common/protocol/frontend_lifecycle.h"

void service_signal_frontend_states(OPENNT_BASE_SERVICE *service)
{
    LIST_ENTRY *link;
    if(service->frontend_lifetime_changed)
        (void)SetEvent(service->frontend_lifetime_changed);
    SERVICE_EACH_CONNECTION(root,service) {
        if(root->frontend.state_changed) (void)SetEvent(root->frontend.state_changed);
    }
    for(link=service->frontend_instances.Flink;link!=&service->frontend_instances;link=link->Flink) {
        OPENNT_FRONTEND_INSTANCE *root=CONTAINING_RECORD(link,OPENNT_FRONTEND_INSTANCE,instance_link);
        if(root->embedded && root->state_changed)(void)SetEvent(root->state_changed);
    }
}

BOOL OpenNtBaseServiceIsEmpty(OPENNT_BASE_SERVICE *service)
{
    BOOL empty;
    if (!service) return FALSE;
    EnterCriticalSection(&service->lock);
    empty=IsListEmpty(&service->worker_watches) && IsListEmpty(&service->gui_records) && OpenNtBaseProcessRegistryIsEmpty(&service->registry) &&
        OpenNtBaseReservationsIsEmpty(service->reservations);
    /* A registered NTCON is the live Console during the interval between
     * Run16's authenticated frontend acquisition and worker submission.
     * It is neither a worker nor a reservation, but treating it as empty
     * lets the service's only idle grace terminate its own startup route. */
    if(empty) {
        SERVICE_EACH_CONNECTION(connection,service) {
            if(connection->frontend.capability && connection->frontend.native.lease_registered &&
                !connection->frontend.closing &&
                WaitForSingleObject(connection->process.ProcessHandle,0)==WAIT_TIMEOUT) {
                empty=FALSE;break;
            }
        }
    }
    LeaveCriticalSection(&service->lock);
    return empty;
}

/* The service owns admission identity; the WOW process owns the actual TD and
 * HTASK.  These helpers intentionally retain no mirror of either private WOW
 * object.  A label disappears with its original WOWRECORD, which makes an
 * undelivered request stale rather than redirecting it after iTask reuse. */
static OPENNT_BASE_MANAGEMENT_LABEL *service_wow_task_label(
    OPENNT_BASE_WORKER_WATCH *watch,uint64_t identity,ULONG task)
{
    LIST_ENTRY *link;
    for(link=watch->management_labels.Flink;link!=&watch->management_labels;link=link->Flink) {
        OPENNT_BASE_MANAGEMENT_LABEL *label=CONTAINING_RECORD(link,OPENNT_BASE_MANAGEMENT_LABEL,link);
        if(label->wow_record && label->identity==identity && label->task==task)return label;
    }
    return NULL;
}

/* Only the original shared-WOW record supplies a task identity.  Separate
 * WOW deliberately consumes its one-shot record before WOW32 reaches
 * InitTask, so it remains worker-close-only rather than gaining a fabricated
 * individual-task management row. */
static DWORD wow_task_watch(OPENNT_BASE_CONNECTION *connection,DWORD pid,DWORD generation,
    BOOL require_open,OPENNT_BASE_WORKER_WATCH **watch)
{
    if(!OpenNtBaseServicePeer(connection,pid,generation) || !connection->wow)return ERROR_ACCESS_DENIED;
    *watch=service_find_worker_watch(connection->service,generation);
    if(!*watch || !(*watch)->wow || (require_open && (*watch)->close_kind!=WORKER_CLOSE_NONE))
        return ERROR_INVALID_STATE;
    service_capture_wow_management_labels(connection);
    return ERROR_SUCCESS;
}

DWORD OpenNtBaseServiceBindWowTask(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,ULONG task,USHORT htask,uint64_t *identity)
{
    OPENNT_BASE_WORKER_WATCH *watch;LIST_ENTRY *link;DWORD error=ERROR_ACCESS_DENIED;
    if(!identity || !htask)return ERROR_INVALID_PARAMETER;
    *identity=0;
    if(!connection)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&connection->service->lock);
    error=wow_task_watch(connection,pid,generation,TRUE,&watch);
    if(error)goto done;
    error=ERROR_NOT_FOUND;
    if(connection->wow) {
        if(!task){error=ERROR_INVALID_PARAMETER;goto done;}
        for(link=watch->management_labels.Flink;link!=&watch->management_labels;link=link->Flink) {
            OPENNT_BASE_MANAGEMENT_LABEL *label=CONTAINING_RECORD(link,OPENNT_BASE_MANAGEMENT_LABEL,link);
            if(!label->wow_record || label->task!=task)continue;
            if(label->wow_task_bound){error=ERROR_ALREADY_EXISTS;break;}
            label->wow_task_bound=TRUE;
            *identity=label->identity;
            error=ERROR_SUCCESS;
            break;
        }
    }
    if(error==ERROR_NOT_FOUND && connection->wow) {
        /* The worker's TD is already authoritative, but BaseSrv can expose
         * its matching WOWRECORD only after the in-flight GetNext returns.
         * Preserve this authenticated pending label; management remains
         * invisible until management.c resolves it to that original record. */
        if(connection->service->next_management_task==UINT64_MAX) {
            error=ERROR_NOT_ENOUGH_MEMORY;
        } else {
            OPENNT_BASE_MANAGEMENT_LABEL *pending=HeapAlloc(GetProcessHeap(),
                HEAP_ZERO_MEMORY,sizeof(*pending));
            if(!pending) error=ERROR_NOT_ENOUGH_MEMORY;
            else {
                pending->identity=++connection->service->next_management_task;
                pending->task=task;pending->wow_task_bound=TRUE;
                InsertTailList(&watch->management_labels,&pending->link);
                *identity=pending->identity;error=ERROR_SUCCESS;
            }
        }
    }
done:
    LeaveCriticalSection(&connection->service->lock);
    return error;
}

DWORD OpenNtBaseServiceRetireWowTask(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,uint64_t identity)
{
    OPENNT_BASE_WORKER_WATCH *watch;OPENNT_BASE_MANAGEMENT_LABEL *label;DWORD error=ERROR_ACCESS_DENIED;
    if(!connection || !identity)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&connection->service->lock);
    error=wow_task_watch(connection,pid,generation,FALSE,&watch);
    if(error)goto done;
    for(LIST_ENTRY *link=watch->management_labels.Flink;link!=&watch->management_labels;link=link->Flink) {
        label=CONTAINING_RECORD(link,OPENNT_BASE_MANAGEMENT_LABEL,link);
        if(label->identity==identity && label->wow_task_bound) {
            label->wow_task_bound=FALSE;label->wow_task_close_requested=FALSE;
            error=ERROR_SUCCESS;goto done;
        }
    }
    error=ERROR_NOT_FOUND;
done:
    LeaveCriticalSection(&connection->service->lock);
    return error;
}

DWORD OpenNtBaseServiceTakeWowTaskClose(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,uint64_t *identity)
{
    OPENNT_BASE_WORKER_WATCH *watch;DWORD error=ERROR_ACCESS_DENIED;
    if(!identity)return ERROR_INVALID_PARAMETER;
    *identity=0;
    if(!connection)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&connection->service->lock);
    error=wow_task_watch(connection,pid,generation,FALSE,&watch);
    if(error)goto done;
    while(!IsListEmpty(&watch->wow_task_closes)) {
        LIST_ENTRY *entry=RemoveHeadList(&watch->wow_task_closes);
        OPENNT_BASE_WOW_TASK_CLOSE *request=CONTAINING_RECORD(entry,OPENNT_BASE_WOW_TASK_CLOSE,link);
        OPENNT_BASE_MANAGEMENT_LABEL *label=service_wow_task_label(watch,request->identity,request->task);
        if(label && label->wow_task_bound) {*identity=request->identity;error=ERROR_SUCCESS;HeapFree(GetProcessHeap(),0,request);break;}
        HeapFree(GetProcessHeap(),0,request);
    }
    if(IsListEmpty(&watch->wow_task_closes))(void)ResetEvent(watch->wow_task_close);
    if(!*identity)error=ERROR_NOT_FOUND;
done:
    LeaveCriticalSection(&connection->service->lock);
    return error;
}

DWORD OpenNtBaseServiceFailWowTaskClose(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,uint64_t identity)
{
    OPENNT_BASE_WORKER_WATCH *watch;OPENNT_BASE_MANAGEMENT_LABEL *label=NULL;
    LIST_ENTRY *link;DWORD error=ERROR_ACCESS_DENIED;
    if(!connection || !identity)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&connection->service->lock);
    error=wow_task_watch(connection,pid,generation,TRUE,&watch);
    if(error)goto done;
    for(link=watch->management_labels.Flink;link!=&watch->management_labels;link=link->Flink) {
        OPENNT_BASE_MANAGEMENT_LABEL *candidate=CONTAINING_RECORD(link,OPENNT_BASE_MANAGEMENT_LABEL,link);
        if(candidate->identity==identity){label=candidate;break;}
    }
    if(!label || !label->wow_task_bound || !label->wow_task_close_requested){error=ERROR_NOT_FOUND;goto done;}
    /* A local original-entry failure is neither a task completion nor a
     * worker failure.  Reopen the same authenticated row for an explicit
     * later operator request; never immediately self-requeue a manual event. */
    label->wow_task_close_requested=FALSE;
    error=ERROR_SUCCESS;
done:
    LeaveCriticalSection(&connection->service->lock);
    return error;
}

/* A manual-reset instruction remains visible to a worker still starting. */
static DWORD order_worker_exit(OPENNT_BASE_WORKER_WATCH *watch)
{
    if(watch->close_kind!=WORKER_CLOSE_NONE)return ERROR_SUCCESS;
    if(!watch->shutdown)return ERROR_NOT_READY;
    if(!SetEvent(watch->shutdown))return GetLastError();
    watch->close_kind=WORKER_CLOSE_WORKER;
    return ERROR_SUCCESS;
}

static DWORD service_terminate_worker(OPENNT_BASE_SERVICE *service,
    const OPENNT_BASE_MANAGEMENT_KEY *key,BOOL cancel_pending)
{
    DWORD error=ERROR_NOT_FOUND;
    if (!service || !key) return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&service->lock);
    if(key->instance!=service->management_epoch || key->category!=MANAGEMENT_WORKER ||
        !key->generation || key->object) {error=ERROR_INVALID_HANDLE;goto unlock;}
    OPENNT_BASE_WORKER_WATCH *watch=service_find_worker_watch(service,key->generation);
    if(!watch)goto unlock;
    if(!service_connection_by_generation(service,key->generation)){error=ERROR_NOT_READY;goto unlock;}
    BOOL first=watch->close_kind==WORKER_CLOSE_NONE;
    error=order_worker_exit(watch);
    if(!error && first && cancel_pending && watch->kind==OPENNT_BASE_WORKER_DOS)
        service_preserve_parent_results(service,watch->console,FALSE,TRUE);
unlock:
    LeaveCriticalSection(&service->lock);
    /* Acceptance does not wait for a worker containing the requesting task. */
    return error;
}

DWORD OpenNtBaseServiceRequestParticipantExit(OPENNT_BASE_CONNECTION *participant,DWORD pid,
    DWORD generation,DWORD scope)
{
    OPENNT_BASE_SERVICE *service;
    OPENNT_BASE_MANAGEMENT_KEY key={0};
    OPENNT_BASE_WORKER_WATCH *watch;
    DWORD error=ERROR_ACCESS_DENIED;
    if(!participant)return ERROR_INVALID_PARAMETER;
    service=participant->service;
    EnterCriticalSection(&service->lock);
    if(!OpenNtBaseServicePeer(participant,pid,generation))goto done;
    if(scope!=OPENNT_EXIT_PARTICIPANT && scope!=OPENNT_EXIT_CONSOLE) {
        error=ERROR_INVALID_PARAMETER;goto done;
    }
    key.instance=service->management_epoch;
    key.generation=participant->process.SequenceNumber;
    if(participant->frontend.capability) {
        key.category=MANAGEMENT_FRONTEND;
        error=ERROR_SUCCESS;
        goto done;
    }
    watch=service_find_worker_watch(service,participant->process.SequenceNumber);
    if(!watch)goto done;
    /* A transient GUI launcher has no managed worker teardown. Its startup
     * release is a distinct service result, not a Console/worker command. */
    if(watch->native_gui_launcher){error=ERROR_NOT_SUPPORTED;goto done;}
    key.category=MANAGEMENT_WORKER;
    if(scope==OPENNT_EXIT_CONSOLE) {
        if(watch->wow){error=ERROR_NOT_SUPPORTED;goto done;}
        if(!watch->frontend_association){error=ERROR_NOT_READY;goto done;}
        OPENNT_FRONTEND_INSTANCE *selected=service_frontend_by_identity(service,watch->frontend_association->identity);
        if(selected && selected->embedded) {
            error=OpenNtBaseServiceCloseFrontendInstance(selected->owner,
                GetProcessId(selected->owner->process.ProcessHandle),selected->owner->process.SequenceNumber,&selected->key);
            LeaveCriticalSection(&service->lock);return error;
        }
        if(!watch->frontend_root_generation){error=ERROR_NOT_READY;goto done;}
        /* Never accept a caller-supplied frontend identity. The retained
         * authenticated association selects the existing close transaction. */
        key.category=MANAGEMENT_FRONTEND;
        key.generation=watch->frontend_root_generation;
    }
    error=ERROR_SUCCESS;
done:
    LeaveCriticalSection(&service->lock);
    /* Re-resolve by generation, never by PID after dropping the lock. Reuse
     * management arbitration: a pending Console close keeps its quiescence
     * barrier, and repeated intent cannot send a competing worker command. */
    if(error)return error;
    if(key.category==MANAGEMENT_WORKER)
        return service_terminate_worker(service,&key,FALSE);
    return OpenNtBaseServiceCloseManagementNode(service,&key);
}

DWORD OpenNtBaseServiceCloseManagementNode(OPENNT_BASE_SERVICE *service,
    const OPENNT_BASE_MANAGEMENT_KEY *key)
{
    LIST_ENTRY *link;
    DWORD error=ERROR_NOT_FOUND;
    if(!service || !key)return ERROR_INVALID_PARAMETER;
    if(key->category==MANAGEMENT_WORKER)return service_terminate_worker(service,key,TRUE);
    EnterCriticalSection(&service->lock);
    if(key->instance!=service->management_epoch || !key->generation) {
        error=ERROR_INVALID_HANDLE;goto done;
    }
    if(key->category==MANAGEMENT_VM_FRONTEND) {
        error=ERROR_NOT_SUPPORTED;
    } else if(key->category==MANAGEMENT_FRONTEND && !key->object) {
        OPENNT_BASE_CONNECTION *root=service_connection_by_generation(service,key->generation);
        if(!root || !root->frontend.capability)goto done;
        if(root->frontend.close_requested){error=ERROR_SUCCESS;goto done;}
        if(root->frontend.closing){error=ERROR_BUSY;goto done;}
        if(WaitForSingleObject(root->process.ProcessHandle,0)!=WAIT_TIMEOUT)goto done;
        root->frontend.close_requested=TRUE;
        root->frontend.close_draining=TRUE;
        root->frontend.native.close_return_required=TRUE;
        root->frontend.native.close_returned=FALSE;
        for(link=service->worker_watches.Flink;link!=&service->worker_watches;link=link->Flink) {
            OPENNT_BASE_WORKER_WATCH *watch=CONTAINING_RECORD(link,OPENNT_BASE_WORKER_WATCH,link);
            if(!watch->wow && !watch->native_gui_launcher && watch->frontend_root_generation==key->generation &&
                watch->close_kind==WORKER_CLOSE_NONE)watch->close_kind=WORKER_CLOSE_CONSOLE;
        }
        service_signal_frontend_states(service);
        service_signal_worker_states(service);
        error=ERROR_SUCCESS;
    } else if(key->category==MANAGEMENT_GUI_TARGET && key->object) {
        for(link=service->gui_records.Flink;link!=&service->gui_records;link=link->Flink) {
            OPENNT_BASE_WIN32RECORD *record=CONTAINING_RECORD(link,OPENNT_BASE_WIN32RECORD,link);
            if(record->worker_generation==key->generation && record->request==key->object) {
                error=ERROR_NOT_SUPPORTED;break;
            }
        }
    } else if(key->category==MANAGEMENT_WOW_TASK && key->object) {
        OPENNT_BASE_WORKER_WATCH *watch=service_find_worker_watch(service,key->generation);
        OPENNT_BASE_MANAGEMENT_LABEL *label;
        OPENNT_BASE_WOW_TASK_CLOSE *request;
        if(!watch || !watch->wow || watch->close_kind!=WORKER_CLOSE_NONE) {error=ERROR_NOT_FOUND;goto done;}
        service_capture_initial_management_labels(watch);
        /* The opaque management identity is the only caller input that
         * survives original-record address and iTask reuse.  The original
         * scalar is retained only with the queued local delivery record. */
        label=NULL;
        for(link=watch->management_labels.Flink;link!=&watch->management_labels;link=link->Flink) {
            OPENNT_BASE_MANAGEMENT_LABEL *candidate=CONTAINING_RECORD(link,OPENNT_BASE_MANAGEMENT_LABEL,link);
            if(candidate->wow_record && candidate->identity==key->object){label=candidate;break;}
        }
        /* An extant original WOW row that has not authenticated a local
         * HTASK is visible but deliberately not terminable.  Preserve the
         * management API's existing capability result rather than treating
         * an unbound row as a stale management key. */
        if(!label){error=ERROR_INVALID_HANDLE;goto done;}
        if(!label->wow_task_bound){error=ERROR_NOT_SUPPORTED;goto done;}
        if(label->wow_task_close_requested){error=ERROR_SUCCESS;goto done;}
        request=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*request));
        if(!request){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
        request->identity=label->identity;request->task=label->task;
        label->wow_task_close_requested=TRUE;
        InsertTailList(&watch->wow_task_closes,&request->link);
        if(!SetEvent(watch->wow_task_close)) {
            RemoveEntryList(&request->link);label->wow_task_close_requested=FALSE;
            HeapFree(GetProcessHeap(),0,request);error=GetLastError();goto done;
        }
        error=ERROR_SUCCESS;
    } else error=ERROR_NOT_SUPPORTED;
done:
    LeaveCriticalSection(&service->lock);
    /* Accepted, not completed. The lifecycle owner advances the retained
     * root operation even if this ordinary management task immediately exits. */
    return error;
}

/* Service lock held. The original DOS task record outlives its launcher. */
static DWORD active_dos_tasks(OPENNT_BASE_SERVICE *service,DWORD pid)
{
    for(LIST_ENTRY *it=service->worker_watches.Flink;it!=&service->worker_watches;it=it->Flink) {
        OPENNT_BASE_WORKER_WATCH *watch=CONTAINING_RECORD(it,OPENNT_BASE_WORKER_WATCH,link);
        if(watch->kind!=OPENNT_BASE_WORKER_DOS || GetProcessId(watch->process.ProcessHandle)!=pid)continue;
        DWORD count=0;
        RtlEnterCriticalSection(&BaseSrvDOSCriticalSection);
        for(PCONSOLERECORD console=DOSHead;console;console=console->Next) {
            if(console->SequenceNumber!=watch->process.SequenceNumber)continue;
            for(PDOSRECORD r=console->DOSRecord;r;r=r->DOSRecordNext)
                if(r->VDMState==VDM_BUSY || r->VDMState==VDM_TO_TAKE_A_COMMAND)++count;
            break;
        }
        RtlLeaveCriticalSection(&BaseSrvDOSCriticalSection);
        return count;
    }
    return 0;
}

static void frontend_usage(OPENNT_BASE_CONNECTION *root,DWORD *pending,DWORD *tasks)
{
    OPENNT_BASE_SERVICE *service=root->service;
    uint64_t id=root->frontend.key.instance;
    *pending=*tasks=0;
    SERVICE_EACH_CONNECTION(c,service) {
        if(c->frontend_channel_root==id || (c->native_activity_root==id && c->native_inflight &&
            WaitForSingleObject(c->process.ProcessHandle,0)==WAIT_TIMEOUT)) {
            *pending=1;
            break;
        }
    }
    for(LIST_ENTRY *it=service->frontend_routes.Flink;it!=&service->frontend_routes;it=it->Flink) {
        OPENNT_FRONTEND_ROUTE *route=CONTAINING_RECORD(it,OPENNT_FRONTEND_ROUTE,link);
        if(route->root!=&root->frontend || WaitForSingleObject(route->worker,0)!=WAIT_TIMEOUT)continue;
        if(route->io_requested && !route->delivered)*pending=1;
        *tasks+=active_dos_tasks(service,GetProcessId(route->worker));
    }
}

DWORD OpenNtBaseServiceFrontendUsage(OPENNT_BASE_CONNECTION *root,DWORD pid,
    DWORD generation,DWORD *pending,DWORD *tasks)
{
    DWORD error=ERROR_ACCESS_DENIED;
    if(!root || !pending || !tasks)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&root->service->lock);
    if(OpenNtBaseServicePeer(root,pid,generation) && root->frontend.capability) {
        frontend_usage(root,pending,tasks);
        error=ERROR_SUCCESS;
    }
    LeaveCriticalSection(&root->service->lock);
    return error;
}

DWORD OpenNtBaseServiceRetireWorkerlessFrontend(OPENNT_BASE_CONNECTION *root,DWORD pid,
    DWORD generation,DWORD *retired)
{
    DWORD error=ERROR_ACCESS_DENIED;
    if(!root || !retired)return ERROR_INVALID_PARAMETER;
    *retired=0;
    EnterCriticalSection(&root->service->lock);
    if(OpenNtBaseServicePeer(root,pid,generation) && root->frontend.capability) {
        /* The scalar wire shape is retained; only NTCON consumes the
         * management pre-close return action. */
        *retired=root->frontend.closing ? OPENNT_FRONTEND_RETIRE_FINAL_CLOSE :
            (root->frontend.close_draining && root->frontend.native.close_return_required &&
             !root->frontend.native.close_returned ? OPENNT_FRONTEND_RETIRE_RETURN_CONSOLE :
             OPENNT_FRONTEND_RETIRE_NONE);
        if(*retired==OPENNT_FRONTEND_RETIRE_NONE && !root->frontend.close_draining &&
            !root->frontend.terminal_retire &&
            root->frontend.native.creator_generation &&
            root->frontend.native.restored && WaitForSingleObject(root->frontend.native.restored,0)==WAIT_TIMEOUT) {
            OPENNT_BASE_CONNECTION *caller=service_connection_by_generation(root->service,root->frontend.native.creator_generation);
            if(!caller || caller->frontend_return_pending || WaitForSingleObject(caller->process.ProcessHandle,0)!=WAIT_TIMEOUT) {
                DWORD pending,tasks;
                frontend_usage(root,&pending,&tasks);
                if(!pending && !tasks)*retired=OPENNT_FRONTEND_RETIRE_PARK;
            }
        }
        error=ERROR_SUCCESS;
    }
    LeaveCriticalSection(&root->service->lock);
    return error;
}

/* The broker alone owns the worker census and bounded startup admission.
 * This is a Console-root lifetime check, never a DOS/native task scheduler. */
BOOL service_root_has_worker(OPENNT_BASE_CONNECTION *root)
{
    return service_drain_frontend(&root->frontend,FALSE);
}

/* The root process is NTCON, so its continued attachment must never count as
 * proof that a borrowed user Console still exists.  The identity is fixed at
 * authenticated root registration: later processes cannot revive an orphaned
 * frontend merely by attaching to the Console object NTCON kept alive. */
static BOOL service_root_borrowed_console_lost(const OPENNT_BASE_CONNECTION *root)
{
    DWORD index,root_pid;
    if(!root || !root->frontend.native.borrowed || !root->frontend.native.lease_registered ||
        !root->console_member_processes ||
        !root->console_member_count)return FALSE;
    root_pid=(DWORD)(ULONG_PTR)root->process.ClientId.UniqueProcess;
    for(index=0;index<root->console_member_count;++index) {
        HANDLE member=root->console_member_processes[index];
        DWORD wait;
        if(!member)return FALSE;
        if(GetProcessId(member)==root_pid)continue;
        wait=WaitForSingleObject(member,0);
        if(wait==WAIT_TIMEOUT || wait==WAIT_FAILED)return FALSE;
    }
    return TRUE;
}

HANDLE OpenNtBaseServiceFrontendLifetimeChanged(OPENNT_BASE_SERVICE *service)
{
    return service ? service->frontend_lifetime_changed : NULL;
}

DWORD OpenNtBaseServiceReconcileFrontends(OPENNT_BASE_SERVICE *service)
{
    LIST_ENTRY *link;
    BOOL changed=FALSE,gui_changed;
    if(!service)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&service->lock);
    service_reconcile_frontend_instances(service);
    gui_changed=service_prune_gui_records(service);
    service_observation_prune(service);
    SERVICE_EACH_CONNECTION(owner,service) {
        OPENNT_FRONTEND_INSTANCE *root=&owner->frontend;
        if(root->close_draining) {
            /* No Console-close instruction before return acknowledgement or owner death. */
            if(!root->native.close_returned && WaitForSingleObject(owner->process.ProcessHandle,0)==WAIT_TIMEOUT)continue;
            if(service_drain_frontend(root,TRUE))continue;
            root->close_draining=FALSE;
            root->native.close_return_required=FALSE;
        } else if(!service_root_borrowed_console_lost(owner))continue;
        root->closing=TRUE;
        changed=TRUE;
    }
    /* Only NTSRV translates lost frontend ownership into Console-close.
     * An admitted GUI-only carrier has no character frontend by design;
     * like shared WOW, it remains resident rather than timing out as startup. */
    for(link=service->worker_watches.Flink;link!=&service->worker_watches;link=link->Flink) {
        OPENNT_BASE_WORKER_WATCH *watch=CONTAINING_RECORD(link,OPENNT_BASE_WORKER_WATCH,link);
        OPENNT_FRONTEND_INSTANCE *root;
        if(watch->wow || !watch->frontend_association ||
            WaitForSingleObject(watch->process.ProcessHandle,0)!=WAIT_TIMEOUT)continue;
        root=service_frontend_by_identity(service,watch->frontend_association->identity);
        if(root && (root->close_draining || (!root->closing &&
            WaitForSingleObject(root->owner->process.ProcessHandle,0)==WAIT_TIMEOUT)))continue;
        if(watch->close_kind==WORKER_CLOSE_NONE)watch->close_kind=WORKER_CLOSE_CONSOLE;
        if(watch->close_kind==WORKER_CLOSE_CONSOLE && watch->console_close &&
            WaitForSingleObject(watch->console_close,0)==WAIT_TIMEOUT) {
            SetEvent(watch->console_close);
            changed=TRUE;
        }
    }
    if(changed) {
        service_signal_frontend_states(service);
        WakeAllConditionVariable(&service->frontend_changed);
    }
    LeaveCriticalSection(&service->lock);
    if(gui_changed && service->empty_notify && OpenNtBaseServiceIsEmpty(service))
        service->empty_notify(service->empty_notify_context);
    return ERROR_SUCCESS;
}

/* Retire only the creator's top-level Console. Nested launchers retain the
 * same identity but must return to their still-live parent. */
static OPENNT_BASE_CONNECTION *terminal_owner(OPENNT_BASE_SERVICE *service,uint64_t id)
{
    SERVICE_EACH_CONNECTION(owner,service) if(owner->frontend.key.instance==id)return owner;
    return NULL;
}

void service_retire_completed_root(OPENNT_BASE_CONNECTION *parent)
{
    OPENNT_BASE_CONNECTION *owner=terminal_owner(parent->service,parent->retained_frontend_root);
    if(!owner || !owner->frontend.capability || owner->frontend.closing || owner->frontend.native.borrowed ||
        owner->frontend.native.creator_generation!=parent->process.SequenceNumber ||
        !service_root_console_matches(owner,parent->console))return;
    owner->frontend.terminal_retire=TRUE;
    service_advance_terminal_root_retire(parent->service,parent->retained_frontend_root);
}

void service_advance_terminal_root_retire(OPENNT_BASE_SERVICE *service,uint64_t root_generation)
{
    LIST_ENTRY *link;
    BOOL live=FALSE;
    if(!service || !root_generation)return;
    OPENNT_BASE_CONNECTION *root=terminal_owner(service,root_generation);
    if(!root || !root->frontend.terminal_retire || root->frontend.closing)return;
    SERVICE_EACH_CONNECTION(other,service) {
        if(other->retained_frontend_root!=root_generation)continue;
        if((other->pending_creation && !other->registered_worker) ||
            (other->parent_wait && WaitForSingleObject(other->parent_wait,0)==WAIT_TIMEOUT) ||
            other->frontend_channel_root==root_generation)return;
    }
    for(link=service->worker_watches.Flink;link!=&service->worker_watches;link=link->Flink) {
        OPENNT_BASE_WORKER_WATCH *watch=CONTAINING_RECORD(link,OPENNT_BASE_WORKER_WATCH,link);
        if((!watch->frontend_association || watch->frontend_association->identity!=root_generation) ||
            WaitForSingleObject(watch->process.ProcessHandle,0)!=WAIT_TIMEOUT)continue;
        if(watch->wow || watch->native_gui_launcher)continue;
        live=TRUE;
        OPENNT_BASE_CONNECTION *worker=service_connection_by_generation(service,watch->process.SequenceNumber);
        if(!worker ||
            (watch->kind!=OPENNT_BASE_WORKER_DOS && watch->kind!=OPENNT_BASE_WORKER_NATIVE) ||
            (worker->native_worker && (worker->native_gui_launcher || worker->native_inflight ||
                !IsListEmpty(&worker->win32records))))return;
        if(order_worker_exit(watch))return;
    }
    if(live)return;
    /* Leave FINAL_CLOSE to the Console return barrier after NTCON parks. */
    root->frontend.terminal_retire=FALSE;
    service_signal_frontend_states(service);
    WakeAllConditionVariable(&service->frontend_changed);
}
