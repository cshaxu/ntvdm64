#include "lib-win32/process-launch/attributes.h"
/* NTSRV-private frontend registry; project adaptation,
 * not an original OpenNT mirror. Instance associations use the existing service
 * lock; original task owners and direct frontend/backend I/O remain separate. */
#include <service_internal.h>
#include "common/protocol/frontend_protocol.h"
#include "common/base_srv/scope.h"
#include "common/protocol/frontend_lifecycle.h"
#include "compat/include/system_root.h"

#include <stdlib.h>
static void service_console_return_ack(OPENNT_BASE_CONNECTION *root);
static VOID CALLBACK service_frontend_exited(PVOID context,BOOLEAN fired);

/* Association lookup is service-private. A pipe lease never creates a task. */
static OPENNT_FRONTEND_ROUTE *service_worker_io_route(OPENNT_BASE_CONNECTION *connection,DWORD pid)
{
    LIST_ENTRY *link;
    for(link=connection->service->frontend_routes.Flink;
        link!=&connection->service->frontend_routes;link=link->Flink) {
        OPENNT_FRONTEND_ROUTE *route=CONTAINING_RECORD(link,OPENNT_FRONTEND_ROUTE,link);
        if(GetProcessId(route->worker)==pid)return route;
    }
    return NULL;
}
/* Caller holds the service lock and has admitted an execution/resume phase.
 * A transport acquisition never authorizes another worker's release. Native
 * parents cannot intercept an ordinary Windows child's CreateProcess, so the
 * admitted child/resume is their broker notification to finish local I/O. */
DWORD service_authorize_worker_io(OPENNT_BASE_CONNECTION *worker,DWORD pid)
{
    OPENNT_FRONTEND_ROUTE *route=service_worker_io_route(worker,pid);
    LIST_ENTRY *link;
    if(!route)return ERROR_NOT_FOUND;
    if(!route->root || route->root->closing || route->root->close_draining)
        return ERROR_PIPE_NOT_CONNECTED;
    if(route->io_release_ordered || route->io_releasing)return ERROR_BUSY;
    if(route->root->io_route && route->root->io_route!=route) {
        OPENNT_FRONTEND_ROUTE *previous=route->root->io_route;
        DWORD owner=GetProcessId(previous->worker);
        previous->io_release_ordered=TRUE;
        for(link=worker->service->connections.Flink;
            link!=&worker->service->connections;link=link->Flink) {
            OPENNT_BASE_CONNECTION *current=CONTAINING_RECORD(link,OPENNT_BASE_CONNECTION,service_link);
            if(GetProcessId(current->process.ProcessHandle)==owner && current->native_worker &&
                current->worker_io_release && !SetEvent(current->worker_io_release))
                return GetLastError();
        }
    }
    route->io_requested=TRUE;
    WakeAllConditionVariable(&worker->service->frontend_changed);
    return ERROR_SUCCESS;
}
static void service_finish_io_release(OPENNT_FRONTEND_ROUTE *route)
{
    if(!route->io_worker_closed || !route->io_frontend_closed)return;
    route->root->io_route=NULL;
    route->io_requested=route->io_release_ordered=route->io_releasing=route->delivered=FALSE;
    WakeAllConditionVariable(&route->root->owner->service->frontend_changed);
    service_signal_frontend_states(route->root->owner->service);
}
DWORD OpenNtBaseServiceWorkerIoCheckpoint(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,DWORD reason,DWORD request,DWORD *decision)
{
    OPENNT_FRONTEND_ROUTE *route;
    LIST_ENTRY *link;
    DWORD error=ERROR_ACCESS_DENIED;
    BOOL retain=FALSE,found=FALSE;
    if(!decision)return ERROR_INVALID_PARAMETER;
    *decision=WORKER_IO_KEEP;
    if(!connection)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&connection->service->lock);
    if(!OpenNtBaseServicePeer(connection,pid,generation) || connection->wow)goto done;
    if(reason==WORKER_IO_CHECKPOINT_PAUSE) {
        if(request || !connection->process.fVDM || connection->native_worker)goto done;
    } else if(reason==WORKER_IO_CHECKPOINT_COMPLETE) {
        if(!request || !connection->native_worker)goto done;
        for(link=connection->win32records.Flink;link!=&connection->win32records;link=link->Flink) {
            OPENNT_BASE_WIN32RECORD *record=CONTAINING_RECORD(link,OPENNT_BASE_WIN32RECORD,link);
            if(record->completed || record->gui)continue;
            if(record->request==request)found=TRUE;
            else retain=TRUE;
        }
        if(!found){error=ERROR_INVALID_STATE;goto done;}
    } else {error=ERROR_INVALID_PARAMETER;goto done;}
    route=service_worker_io_route(connection,pid);
    if(!route || !route->root || route->root->closing || route->root->close_draining) {
        error=ERROR_PIPE_NOT_CONNECTED;goto done;
    }
    /* A paused parent's completion cannot close a different owner's channel.
     * Same-worker direct parents remain authoritative service records. */
    if(route->root->io_route!=route || (retain && !route->io_release_ordered)) {
        error=ERROR_SUCCESS;goto done;
    }
    route->io_release_ordered=TRUE;
    *decision=WORKER_IO_RELEASE;error=ERROR_SUCCESS;
done:
    LeaveCriticalSection(&connection->service->lock);return error;
}
DWORD OpenNtBaseServiceWorkerIoTransition(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,DWORD action)
{
    OPENNT_FRONTEND_ROUTE *route;
    OPENNT_FRONTEND_INSTANCE *root;
    DWORD error=ERROR_ACCESS_DENIED;
    if(!connection)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&connection->service->lock);
    if(!OpenNtBaseServicePeer(connection,pid,generation) ||
        (!connection->process.fVDM && !connection->native_worker))goto done;
    /* Window-only workers have no character route. Their normal startup
     * skips this operation; an erroneous request is not an admission. */
    if(connection->wow)goto done;
    for(;;) {
        route=service_worker_io_route(connection,pid);
        if(!route || !(root=route->root) || root->closing || root->close_draining ||
            WaitForSingleObject(root->owner->process.ProcessHandle,0)!=WAIT_TIMEOUT) {
            error=ERROR_PIPE_NOT_CONNECTED;break;
        }
        if(action==WORKER_IO_ACQUIRE) {
            if(!route->io_requested){error=ERROR_ACCESS_DENIED;break;}
            /* A release instruction revokes acquisition, even before final
             * I/O has drained. Only a new admitted execution phase may grant
             * this route again after both endpoints acknowledge closure. */
            if(route->io_release_ordered){error=ERROR_BUSY;break;}
            if(root->io_route==route && !route->io_releasing) {
                error=ERROR_SUCCESS;break;
            }
            if(!root->io_route) {
                route->io_release_ordered=route->io_releasing=route->io_worker_closed=route->io_frontend_closed=FALSE;
                root->io_route=route;
                error=service_refresh_instance_work(root);
                if(error){root->io_route=NULL;route->io_requested=FALSE;break;}
                error=ERROR_SUCCESS;break;
            }
            /* An admitted phase waits for the old owner's acknowledged
             * release. It cannot evict that owner by asking for a pipe. */
        } else {
            if(action==WORKER_IO_RELEASED &&
                route->io_worker_closed && route->io_frontend_closed) {
                error=ERROR_SUCCESS;break;
            }
            if(root->io_route!=route) {
                error=ERROR_INVALID_STATE;break;
            }
            if(action==WORKER_IO_RELEASE_BEGIN) {
                if(!route->io_release_ordered){error=ERROR_ACCESS_DENIED;break;}
                route->io_releasing=TRUE;
                error=service_refresh_instance_work(root);break;
            }
            if(action!=WORKER_IO_RELEASED || !route->io_releasing) {
                error=ERROR_INVALID_PARAMETER;break;
            }
            route->io_worker_closed=TRUE;
            service_finish_io_release(route);
            if(root->io_route!=route){error=ERROR_SUCCESS;break;}
        }
        if(!SleepConditionVariableCS(&connection->service->frontend_changed,
            &connection->service->lock,INFINITE)) {
            error=GetLastError();break;
        }
        /* Re-resolve after every wake: rundown may have removed the route. */
    }
done:
    LeaveCriticalSection(&connection->service->lock);
    return error;
}
/* The event is a projection, not a queue. All writers and consumers hold the
 * existing service lock. Decided joins wait on frontend_changed for a lease;
 * they are not work for the frontend's authentication pump. */
static BOOL attach_pending(const OPENNT_FRONTEND_ROUTE *route)
{
    return route && route->io_requested && !route->pipe && !route->delivered &&
        WaitForSingleObject(route->worker,0)==WAIT_TIMEOUT;
}
DWORD service_refresh_instance_work(OPENNT_FRONTEND_INSTANCE *root)
{
    OPENNT_FRONTEND_ROUTE *route;
    BOOL pending;
    DWORD error;
    if(!root || !root->capability)return ERROR_SUCCESS;
    /* io_route is cleared under this same lock before unlinking a route. */
    route=root->io_route;
    pending=(root->native.join_caller && !root->native.join_decision) ||
        (route && route->io_releasing && !route->io_frontend_closed) || attach_pending(route);
    if(root->closing || root->close_draining)pending=FALSE;
    if(pending ? SetEvent(root->capability) : ResetEvent(root->capability))
        return ERROR_SUCCESS;
    error=GetLastError();
    /* A broken notification cannot authorize another successful acquisition.
     * Use the existing broker-owned failure/retirement path, not retries. */
    root->closing=TRUE;
    service_signal_frontend_states(root->owner->service);
    WakeAllConditionVariable(&root->owner->service->frontend_changed);
    return error;
}

DWORD service_refresh_frontend_work(OPENNT_BASE_CONNECTION *root)
{
    return service_refresh_instance_work(root ? &root->frontend : NULL);
}

void service_delete_console_context(OPENNT_BASE_CONSOLE_CONTEXT *context)
{
    RemoveEntryList(&context->link);
    CloseHandle(context->capability);
    HeapFree(GetProcessHeap(),0,context);
}

/* Called under the service lock. An execution Console can differ from the
 * visible root: original CheckDOS allocates a separate DosSessionId when it
 * cannot use the shared Console record. Only broker-authenticated contexts
 * establish that association; matching a PID/member count does not. */
BOOL service_root_console_matches(OPENNT_BASE_CONNECTION *root,HANDLE console)
{
    LIST_ENTRY *link;
    if(root->console==console)return TRUE;
    for(link=root->service->console_contexts.Flink;
        link!=&root->service->console_contexts;link=link->Flink) {
        OPENNT_BASE_CONSOLE_CONTEXT *context=CONTAINING_RECORD(link,
            OPENNT_BASE_CONSOLE_CONTEXT,link);
        if(context->root==&root->frontend && context->console==console)return TRUE;
    }
    return FALSE;
}

static void release_members(HANDLE *members,DWORD count,BOOL waits)
{
    if(!members)return;
    while(count) {
        HANDLE member=members[--count];
        if(!member)continue;
        if(waits)UnregisterWaitEx(member,INVALID_HANDLE_VALUE);
        else CloseHandle(member);
    }
    HeapFree(GetProcessHeap(),0,members);
}

void service_release_console_identities(OPENNT_BASE_CONNECTION *c)
{
    release_members(c->frontend.native.console_member_watches,c->frontend.native.console_member_watch_count,TRUE);
    c->frontend.native.console_member_watches=NULL;
    c->frontend.native.console_member_watch_count=0;
    release_members(c->console_member_processes,c->console_member_count,FALSE);
    release_members(c->execution_console_processes,c->execution_console_member_count,FALSE);
}

/* The worker can survive its root. Retain the authenticated objects in PID
 * order so subsequent Console matches use a linear merge. */
DWORD service_copy_execution_console_members(OPENNT_BASE_CONNECTION *dst,const OPENNT_BASE_CONNECTION *src)
{
    if(!dst || !src)return ERROR_INVALID_PARAMETER;
    HANDLE *copy=NULL,self=GetCurrentProcess();
    DWORD count=src->console_member_count;
    if(count) {
        copy=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,count*sizeof(*copy));
        if(!copy)return ERROR_NOT_ENOUGH_MEMORY;
        for(DWORD i=0;i<count;++i) {
            HANDLE member=src->console_member_processes[i];
            if(member && !DuplicateHandle(self,member,self,&copy[i],0,FALSE,DUPLICATE_SAME_ACCESS)) {
                DWORD error=GetLastError();
                release_members(copy,i,FALSE);
                return error;
            }
        }
    }
    release_members(dst->execution_console_processes,dst->execution_console_member_count,FALSE);
    dst->execution_console_processes=copy;
    dst->execution_console_member_count=count;
    return ERROR_SUCCESS;
}

void service_delete_frontend(OPENNT_FRONTEND_ROUTE *route)
{
    OPENNT_FRONTEND_INSTANCE *root=route->root;
    if(root && root->io_route==route)root->io_route=NULL;
    RemoveEntryList(&route->link);
    if (route->pipe) CloseHandle(route->pipe);
    if (route->ready) CloseHandle(route->ready);
    CloseHandle(route->worker);
    HeapFree(GetProcessHeap(),0,route);
    /* Cleanup has no caller result; notification failure is handled by the
     * helper's explicit broker retirement, never hidden as successful work. */
    (void)service_refresh_instance_work(root);
    if(root)WakeAllConditionVariable(&root->owner->service->frontend_changed);
}

void service_clear_frontend(OPENNT_BASE_CONNECTION *connection)
{
    LIST_ENTRY *link=connection->service->frontend_routes.Flink;
    LIST_ENTRY *context_link=connection->service->console_contexts.Flink;
    service_revoke_host_frontends(connection);
    service_clear_frontend_channel(connection);
    SERVICE_EACH_CONNECTION(caller,connection->service) {
        OPENNT_FRONTEND_INSTANCE *selected=service_frontend_by_identity(connection->service,caller->frontend_channel_root);
        if ((selected && selected->owner==connection) ||
            caller->channel_worker_generation==connection->process.SequenceNumber)
            service_clear_frontend_channel(caller);
    }
    /* Do not clear the worker watch's root here. Its authenticated root process
     * is its Console-session lifetime; only worker rundown releases that
     * association, so a new root cannot adopt the old hidden Console. */
    while (context_link!=&connection->service->console_contexts) {
        OPENNT_BASE_CONSOLE_CONTEXT *context=CONTAINING_RECORD(context_link,
            OPENNT_BASE_CONSOLE_CONTEXT,link);
        context_link=context_link->Flink;
        if (context->root->owner==connection) service_delete_console_context(context);
    }
    while (link!=&connection->service->frontend_routes) {
        OPENNT_FRONTEND_ROUTE *route=CONTAINING_RECORD(link,OPENNT_FRONTEND_ROUTE,link);
        link=link->Flink;
        if ((route->root && route->root->owner==connection) || (!route->native_worker && !route->pipe && !route->delivered &&
            !route->io_worker_closed && !route->io_frontend_closed &&
            route->request==connection->process.SequenceNumber)) {
            /* Root loss revokes the same physical grant for either worker.
             * Keep an undelivered cancellation marker until the exact worker
             * dies; Connect must not adopt a different root. A delivered or
             * fully closed lease has no outstanding delivery to cancel. */
            if (route->delivered || (route->io_worker_closed && route->io_frontend_closed))
                service_delete_frontend(route);
            else {
                OPENNT_FRONTEND_INSTANCE *root=route->root;
                if(root && root->io_route==route)root->io_route=NULL;
                /* Retain only the selected worker identity until its exit:
                 * a waiter must observe cancellation, not await a new root. */
                route->root=NULL;
                if (route->pipe) { CloseHandle(route->pipe);route->pipe=NULL; }
                if (route->ready) { CloseHandle(route->ready);route->ready=NULL; }
                (void)service_refresh_instance_work(root);
            }
        }
    }
    WakeAllConditionVariable(&connection->service->frontend_changed);
    service_signal_frontend_states(connection->service);
}

/* Called under the service lock on new-client admission. A startup canceled
 * before worker Connect has no worker watch. Keep its cancellation marker
 * while that exact process is live; reclaim it after exit, without a reaper
 * or PID-based ownership inference. */
void service_prune_cancelled_frontends(OPENNT_BASE_SERVICE *service)
{
    LIST_ENTRY *link=service->frontend_routes.Flink;
    while (link!=&service->frontend_routes) {
        OPENNT_FRONTEND_ROUTE *route=CONTAINING_RECORD(link,OPENNT_FRONTEND_ROUTE,link);
        link=link->Flink;
        if (!route->root && WaitForSingleObject(route->worker,0)==WAIT_OBJECT_0)
            service_delete_frontend(route);
    }
}

/* Export the private retirement wakeup before publication. Neither registration
 * can leave a live instance if the final handle duplication fails. */
static DWORD register_frontend(OPENNT_FRONTEND_INSTANCE *root,common_frontend_key *key,HANDLE *changed)
{
    HANDLE event;
    DWORD error;
    if(!DuplicateHandle(GetCurrentProcess(),root->state_changed,GetCurrentProcess(),
        &event,SYNCHRONIZE,FALSE,0))return GetLastError();
    error=service_publish_frontend(root);
    if(error)CloseHandle(event);
    else {*key=root->key;*changed=event;}
    return error;
}
DWORD OpenNtBaseServiceRegisterFrontendRoot(OPENNT_BASE_CONNECTION *connection,
    DWORD pid,DWORD generation,HANDLE capability,common_frontend_key *key,HANDLE *changed)
{
    SERVICE_COMPARE_HANDLES compare;
    SERVICE_QUERY_OBJECT query;
    EVENT_BASIC_INFORMATION event_info;
    struct { UNICODE_STRING name; WCHAR buffer[256]; } object_name;
    DWORD error=ERROR_SUCCESS;
    BOOL granted=FALSE;
    if(!connection || !key || !changed)return ERROR_INVALID_PARAMETER;
    ZeroMemory(key,sizeof(*key));*changed=NULL;
    compare=connection->service->compare_handles;
    query=(SERVICE_QUERY_OBJECT)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtQueryObject");
    if (!compare || !query) return ERROR_CALL_NOT_IMPLEMENTED;
    EnterCriticalSection(&connection->service->lock);
    if (!OpenNtBaseServicePeer(connection,pid,generation) || connection->process.fVDM) {
        error=ERROR_ACCESS_DENIED;goto done;
    }
    if (connection->frontend.capability) { error=ERROR_ALREADY_EXISTS;goto done; }
    /* Only the broker's exact created process and inherited unnamed event
     * may register a product root. Possessing some other event is not a grant. */
    SERVICE_EACH_CONNECTION(creator,connection->service) {
        if(creator->frontend_starting && creator->frontend_start_process &&
            creator->frontend_start_capability &&
            compare(creator->frontend_start_process,connection->process.ProcessHandle) &&
            compare(creator->frontend_start_capability,capability)){granted=TRUE;break;}
    }
    if(!granted){error=ERROR_ACCESS_DENIED;goto done;}
    /* A discoverable named event would turn the lease into a public name.
     * Only the broker-created inherited unnamed event is this capability. */
    ZeroMemory(&object_name,sizeof(object_name));
    if (NtQueryEvent(capability,EventBasicInformation,&event_info,sizeof(event_info),NULL)<0 ||
        event_info.EventType!=NotificationEvent ||
        query(capability,1,&object_name,sizeof(object_name),NULL)<0 || object_name.name.Length) {
        error=ERROR_INVALID_PARAMETER;goto done;
    }
    SERVICE_EACH_CONNECTION(root,connection->service) {
        if (root->frontend.capability && compare(root->frontend.capability,capability)) {
            error=ERROR_ALREADY_EXISTS;goto done;
        }
    }
    if (!DuplicateHandle(GetCurrentProcess(),capability,GetCurrentProcess(),
        &connection->frontend.capability,SYNCHRONIZE|EVENT_MODIFY_STATE,FALSE,0)) error=GetLastError();
    else if (!(connection->frontend.state_changed=CreateEventW(NULL,FALSE,FALSE,NULL))) {
        error=GetLastError();
        CloseHandle(connection->frontend.capability);
        connection->frontend.capability=NULL;
    }
    if(!error) {
        error=register_frontend(&connection->frontend,key,changed);
        if(error) {
            CloseHandle(connection->frontend.capability);connection->frontend.capability=NULL;
            CloseHandle(connection->frontend.state_changed);connection->frontend.state_changed=NULL;
        }
    }
done:
    LeaveCriticalSection(&connection->service->lock);
    return error;
}

/* The HWND identifies a local Console only for serialized selection. The
 * root must independently confirm each joining PID before any capability
 * leaves the broker. Root registration itself is authenticated as before. */
DWORD OpenNtBaseServiceAcquireFrontendRoot(OPENNT_BASE_CONNECTION *caller,DWORD pid,
    DWORD generation,uint64_t console_window,DWORD *create_root,HANDLE *process,
    HANDLE *capability,HANDLE *restored)
{
    OPENNT_BASE_SERVICE *service;
    DWORD error=ERROR_ACCESS_DENIED;
    if(!caller || !create_root || !process || !capability || !restored)
        return ERROR_INVALID_PARAMETER;
    *create_root=0;*process=*capability=*restored=NULL;
    service=caller->service;
    EnterCriticalSection(&service->lock);
    for(;;) {
        OPENNT_BASE_CONNECTION *root=NULL,*reservation=NULL;
        if(!OpenNtBaseServicePeer(caller,pid,generation) || caller->process.fVDM ||
            caller->native_worker || WaitForSingleObject(caller->process.ProcessHandle,0)!=WAIT_TIMEOUT)
            {error=ERROR_ACCESS_DENIED;break;}
        SERVICE_EACH_CONNECTION(item,service) {
            /* A real HWND can serialize reuse.  A missing HWND cannot: its
             * authenticated creator reservation is deliberately one-shot. */
            if(console_window && item->frontend.native.lease_registered &&
                item->frontend.native.console_window==console_window && item->frontend.capability &&
                service_frontend_open(&item->frontend)) {
                if(root){error=ERROR_INVALID_STATE;goto done;}
                root=item;
            }
            if(item->frontend_reserved && item->frontend_reserved_window==console_window &&
                (console_window || item==caller))reservation=item;
        }
        if(root && root->frontend.native.restored) {
            if(caller->retained_frontend_root &&
                caller->retained_frontend_root!=root->frontend.key.instance)
                {error=ERROR_ACCESS_DENIED;break;}
            if(!root->frontend.native.join_caller) {
                if(++service->next_frontend_join==0)++service->next_frontend_join;
                root->frontend.native.join_nonce=service->next_frontend_join;
                root->frontend.native.join_pid=pid;
                root->frontend.native.join_decision=0;
                root->frontend.native.join_caller=caller;
                error=service_refresh_frontend_work(root);
                if(error)break;
            }
            if(root->frontend.native.join_caller==caller) {
                if(root->frontend.native.join_decision<0){error=ERROR_ACCESS_DENIED;break;}
                if(root->frontend.native.join_decision>0 && root->frontend.native.idle) {
                    if(!DuplicateHandle(GetCurrentProcess(),root->process.ProcessHandle,
                        GetCurrentProcess(),process,PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,0) ||
                       !DuplicateHandle(GetCurrentProcess(),root->frontend.capability,
                        GetCurrentProcess(),capability,SYNCHRONIZE,FALSE,0) ||
                       !DuplicateHandle(GetCurrentProcess(),root->frontend.native.restored,
                        GetCurrentProcess(),restored,SYNCHRONIZE,FALSE,0)) {
                        error=GetLastError();break;
                    }
                    if(!ResetEvent(root->frontend.native.restored))
                        {error=GetLastError();break;}
                    root->frontend.native.idle=FALSE;
                    root->frontend.native.creator_generation=generation;
                    caller->retained_frontend_root=root->frontend.key.instance;
                    caller->frontend_return_pending=caller->frontend_return_complete=FALSE;
                    /* Match JoinFrontend: the authenticated reusable
                     * root also establishes the caller's Console identity. */
                    if(!caller->console)caller->console=root->console;
                    error=ERROR_SUCCESS;break;
                }
            }
        } else if(!root && !reservation) {
            caller->frontend_reserved_window=console_window;
            caller->frontend_reserved=TRUE;
            *create_root=1;error=ERROR_SUCCESS;break;
        }
        if(!SleepConditionVariableCS(&service->frontend_changed,&service->lock,INFINITE))
            {error=GetLastError();break;}
    }
done:
    /* Cancel only this RPC's join. */
    SERVICE_EACH_CONNECTION(item,service) {
        if(item->frontend.native.join_caller!=caller)continue;
        item->frontend.native.join_caller=NULL;
        item->frontend.native.join_nonce=item->frontend.native.join_pid=item->frontend.native.join_decision=0;
        DWORD status=service_refresh_frontend_work(item);
        if(!error)error=status;
    }
    service_signal_worker_states(service);
    LeaveCriticalSection(&service->lock);
    if(error){
        if(*process)CloseHandle(*process);if(*capability)CloseHandle(*capability);
        if(*restored)CloseHandle(*restored);
        *process=*capability=*restored=NULL;*create_root=0;
    }
    return error;
}

/* Reuses the verified restricted-inheritance bootstrap, now entirely inside
 * the broker. No caller-selected image, command, PID or Console HANDLE. */
DWORD broker_frontend_admit(OPENNT_BASE_CONNECTION *caller,DWORD pid,DWORD generation,
    HANDLE process,HANDLE capability,HANDLE restored,HANDLE startup_result)
{
    DWORD error=ERROR_ACCESS_DENIED;
    if(!caller || !process || !capability || !restored)
        return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&caller->service->lock);
    if(OpenNtBaseServicePeer(caller,pid,generation)) {
        if(caller->frontend_start_process)error=ERROR_BUSY;
        else if(WaitForSingleObject(process,0)!=WAIT_TIMEOUT)error=ERROR_PROCESS_ABORTED;
        else {
            caller->frontend_start_process=process;
            caller->frontend_start_capability=capability;
            caller->frontend_start_restored=restored;
            caller->frontend_start_result=startup_result;
            caller->frontend_start_status=0;
            caller->frontend_start_reported=FALSE;
            caller->frontend_starting=TRUE;
            error=ERROR_SUCCESS;
        }
    }
    LeaveCriticalSection(&caller->service->lock);
    return error;
}

void broker_frontend_clear_admission(OPENNT_BASE_CONNECTION *caller)
{
    EnterCriticalSection(&caller->service->lock);
    caller->frontend_start_process=NULL;
    caller->frontend_start_capability=NULL;
    caller->frontend_start_restored=NULL;
    caller->frontend_start_result=NULL;
    caller->frontend_start_status=0;
    caller->frontend_start_reported=FALSE;
    caller->frontend_starting=FALSE;
    LeaveCriticalSection(&caller->service->lock);
}

DWORD OpenNtBaseServiceFrontendStartupResult(OPENNT_BASE_CONNECTION *root,DWORD pid,
    DWORD generation,HANDLE capability,DWORD status)
{
    LIST_ENTRY *link;
    DWORD error=ERROR_ACCESS_DENIED;
    SERVICE_COMPARE_HANDLES compare=root ? root->service->compare_handles : NULL;
    if(!root || !capability)return ERROR_INVALID_PARAMETER;
    if(!compare)return ERROR_INVALID_STATE;
    EnterCriticalSection(&root->service->lock);
    if(!OpenNtBaseServicePeer(root,pid,generation))goto done;
    for(link=root->service->connections.Flink;link!=&root->service->connections;link=link->Flink) {
        OPENNT_BASE_CONNECTION *creator=CONTAINING_RECORD(link,OPENNT_BASE_CONNECTION,service_link);
        if(!creator->frontend_starting || !creator->frontend_start_process ||
            !creator->frontend_start_capability || !creator->frontend_start_result ||
            !compare(creator->frontend_start_process,root->process.ProcessHandle) ||
            !compare(creator->frontend_start_capability,capability))continue;
        if(creator->frontend_start_reported){error=ERROR_ALREADY_EXISTS;break;}
        /* Failure may precede root registration; success must prove the
         * registered Console lease, not merely possession of an event. */
        if(!status && (!root->frontend.capability || !root->frontend.native.lease_registered ||
            !compare(root->frontend.capability,capability)))break;
        creator->frontend_start_status=status;
        if(!SetEvent(creator->frontend_start_result)){error=GetLastError();break;}
        creator->frontend_start_reported=TRUE;
        error=ERROR_SUCCESS;break;
    }
done:
    LeaveCriticalSection(&root->service->lock);
    return error;
}

DWORD OpenNtBaseServiceStartFrontend(OPENNT_BASE_CONNECTION *caller,DWORD pid,
    DWORD generation,uint64_t window,BOOL borrowed,HANDLE *root,HANDLE *capability,HANDLE *restored)
{
    WCHAR image[MAX_PATH],command[1024];
    HANDLE creator=NULL;
    HANDLE notification=NULL,ack=NULL,event=NULL,verified=NULL;
    HANDLE inherited[3];
    SECURITY_ATTRIBUTES security={sizeof(security),NULL,TRUE};
    STARTUPINFOEXW startup={0};PROCESS_INFORMATION process={0};
    win32_process_attributes attributes={0};
    DWORD error,create=0,root_generation=0;
    BOOL accepted=FALSE;
    if(!caller || borrowed>1 || !root || !capability || !restored)
        return ERROR_INVALID_PARAMETER;
    *root=*capability=*restored=NULL;
    EnterCriticalSection(&caller->service->lock);
    if(!OpenNtBaseServicePeer(caller,pid,generation) || caller->process.fVDM ||
        caller->native_worker || caller->frontend.capability)error=ERROR_ACCESS_DENIED;
    else if(caller->frontend_starting)error=ERROR_BUSY;
    else {
        caller->frontend_starting=TRUE;
        caller->frontend_return_pending=caller->frontend_return_complete=FALSE;
        error=ERROR_SUCCESS;
    }
    LeaveCriticalSection(&caller->service->lock);
    if(error)return error;
    error=OpenNtBaseServiceAcquireFrontendRoot(caller,pid,generation,window,&create,
        root,capability,restored);
    if(error || !create)goto done;
    error=OpenNtBaseServiceRetainPeer(caller,pid,generation,&verified);
    if(error)goto done;
    if(!DuplicateHandle(GetCurrentProcess(),verified,GetCurrentProcess(),&creator,
        PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,TRUE,0)){error=GetLastError();goto done;}
    CloseHandle(verified);verified=NULL;
    error=compat_product_path_w(L"system32\\ntcon.exe",image,ARRAYSIZE(image));
    if(error)goto done;
    error=broker_package_check_image(image);
    if(error)goto done;
    notification=CreateEventW(&security,TRUE,FALSE,NULL);
    ack=CreateEventW(&security,TRUE,FALSE,NULL);
    event=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!notification || !ack || !event){error=GetLastError();goto done;}
    inherited[0]=creator;inherited[1]=notification;
    inherited[2]=ack;
    error=win32_process_attributes_init(&attributes,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
        inherited,sizeof(inherited));
    if(error)goto done;
    startup.lpAttributeList=attributes.list;
    startup.StartupInfo.cb=sizeof(startup);
    if(swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" --session %Ix %Ix %Ix %u %I64x --id=%lu",
        image,(UINT_PTR)creator,(UINT_PTR)notification,
        (UINT_PTR)ack,borrowed!=FALSE,window,broker_run16_id)<0){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
    if(!CreateProcessW(image,command,NULL,NULL,TRUE,
        CREATE_SUSPENDED|EXTENDED_STARTUPINFO_PRESENT|DETACHED_PROCESS,NULL,NULL,
        &startup.StartupInfo,&process)){error=GetLastError();goto done;}
    error=broker_frontend_admit(caller,pid,generation,process.hProcess,notification,ack,event);
    if(error)goto done;
    if(ResumeThread(process.hThread)==(DWORD)-1){error=GetLastError();goto done;}
    CloseHandle(process.hThread);process.hThread=NULL;
    {
        HANDLE waits[3]={event,process.hProcess,creator};
        DWORD wait=WaitForMultipleObjects(ARRAYSIZE(waits),waits,FALSE,INFINITE);
        if(wait==WAIT_OBJECT_0) {
            EnterCriticalSection(&caller->service->lock);
            error=caller->frontend_start_reported ? caller->frontend_start_status : ERROR_INVALID_STATE;
            LeaveCriticalSection(&caller->service->lock);
        }else if(wait==WAIT_FAILED)error=GetLastError();
        else error=ERROR_PROCESS_ABORTED;
    }
    if(error && WaitForSingleObject(process.hProcess,0)==WAIT_OBJECT_0) {
        DWORD status;
        if(GetExitCodeProcess(process.hProcess,&status) && status)error=status;
    }
    if(error)goto done;
    error=OpenNtBaseServiceJoinFrontend(caller,pid,generation,notification,NULL,&verified,&root_generation);
    if(error)goto done;
    if(GetProcessId(verified)!=process.dwProcessId){error=ERROR_ACCESS_DENIED;goto done;}
    if(!DuplicateHandle(GetCurrentProcess(),notification,GetCurrentProcess(),capability,
        SYNCHRONIZE,FALSE,0) || !DuplicateHandle(GetCurrentProcess(),ack,GetCurrentProcess(),restored,
        SYNCHRONIZE,FALSE,0)){error=GetLastError();goto done;}
    *root=verified;verified=NULL;accepted=TRUE;
done:
    broker_frontend_clear_admission(caller);
    if(!accepted && process.hProcess) {
        /* No task can be submitted until this RPC returns successfully. */
        TerminateProcess(process.hProcess,error);
        WaitForSingleObject(process.hProcess,INFINITE);
    }
    if(error){
        (void)OpenNtBaseServiceCancelFrontendRootReservation(caller,pid,generation);
        if(*root)CloseHandle(*root);if(*capability)CloseHandle(*capability);
        if(*restored)CloseHandle(*restored);
        *root=*capability=*restored=NULL;
    }
    if(process.hThread)CloseHandle(process.hThread);
    if(process.hProcess)CloseHandle(process.hProcess);
    if(verified)CloseHandle(verified);if(creator)CloseHandle(creator);
    if(notification)CloseHandle(notification);if(ack)CloseHandle(ack);
    if(event)CloseHandle(event);
    win32_process_attributes_destroy(&attributes);
    return error;
}

/* A restoration belongs to the admitted launcher lease, not to the lifetime
 * of a reusable root event. Preserve its acknowledgement if another launcher
 * subsequently reacquires the root and resets that event. service lock held. */
static void service_console_return_ack(OPENNT_BASE_CONNECTION *root)
{
    LIST_ENTRY *link;
    for(link=root->service->connections.Flink;link!=&root->service->connections;link=link->Flink) {
        OPENNT_BASE_CONNECTION *caller=CONTAINING_RECORD(link,OPENNT_BASE_CONNECTION,service_link);
        if(caller->retained_frontend_root==root->frontend.key.instance &&
            caller->process.SequenceNumber==root->frontend.native.creator_generation)
            caller->frontend_return_complete=TRUE;
    }
    WakeAllConditionVariable(&root->service->frontend_changed);
}

DWORD OpenNtBaseServiceWaitFrontendConsoleRestored(OPENNT_BASE_CONNECTION *caller,DWORD pid,DWORD generation)
{
    DWORD error=ERROR_ACCESS_DENIED;
    OPENNT_BASE_SERVICE *service;
    if(!caller)return error;
    service=caller->service;
    EnterCriticalSection(&service->lock);
    for(;;) {
        OPENNT_FRONTEND_INSTANCE *selected;OPENNT_BASE_CONNECTION *root=NULL;
        if(!OpenNtBaseServicePeer(caller,pid,generation))break;
        if(caller->frontend_return_complete){error=ERROR_SUCCESS;break;}
        /* Request completion is uniform at the launcher. Only the service
         * knows whether this authenticated request borrowed the outer Console.
         * GUI and inherited/nested requests have no outer lease to return. */
        if(!caller->retained_frontend_root){error=ERROR_SUCCESS;break;}
        selected=service_frontend_by_identity(service,caller->retained_frontend_root);
        if(!selected || WaitForSingleObject(selected->owner->process.ProcessHandle,0)!=WAIT_TIMEOUT)
            {error=ERROR_PIPE_NOT_CONNECTED;break;}
        root=selected->owner;
        if(caller->dos_completion_read && caller->execution_worker_generation &&
            !selected->close_draining && !selected->closing) {
            HANDLE capability=NULL,target=NULL,receipt=NULL;DWORD request=0;
            if(!DuplicateHandle(GetCurrentProcess(),selected->capability,
                GetCurrentProcess(),&capability,SYNCHRONIZE,FALSE,0))
                {error=GetLastError();break;}
            /* Original task result is already consumed. NTSRV alone decides
             * the inherited parent's reacquisition, outside the state lock. */
            LeaveCriticalSection(&service->lock);
            error=OpenNtBaseServiceSubmitNativeRequest(caller,pid,generation,
                OPENNT_BASE_NATIVE_REQUEST_PARENT_RESUME,capability,NULL,
                &target,&receipt,&request);
            CloseHandle(capability);
            if(target)CloseHandle(target);
            if(receipt)CloseHandle(receipt);
            EnterCriticalSection(&service->lock);
            if(error)break;
            continue; /* Re-resolve root after the unlocked operation. */
        }
        /* A VM frontend has no native Console lease to return. Nested task
         * resume above remains common; the host backend is not that parent. */
        if(selected->embedded){error=ERROR_SUCCESS;break;}
        if(root->frontend.native.creator_generation!=generation) {
            error=caller->frontend_return_pending ? ERROR_INVALID_STATE : ERROR_SUCCESS;
            break;
        }
        if(!caller->frontend_return_pending) {
            /* Arm before waking NTCON, including failed task/startup results.
             * A management transaction owns final return while draining. */
            caller->frontend_return_pending=TRUE;
            if(!root->frontend.closing && !root->frontend.close_draining &&
                !SetEvent(root->frontend.state_changed)) {
                error=GetLastError();
                caller->frontend_return_pending=FALSE;
                break;
            }
        }
        if(!SleepConditionVariableCS(&service->frontend_changed,&service->lock,INFINITE))
            {error=GetLastError();break;}
    }
    LeaveCriticalSection(&service->lock);return error;
}

DWORD OpenNtBaseServiceFrontendCloseQuiesced(OPENNT_BASE_CONNECTION *root,DWORD pid,DWORD generation)
{
    DWORD error=ERROR_ACCESS_DENIED;
    if(!root)return error;
    EnterCriticalSection(&root->service->lock);
    if(OpenNtBaseServicePeer(root,pid,generation) && root->frontend.capability) {
        error=ERROR_INVALID_STATE;
        if(root->frontend.close_requested && root->frontend.native.close_return_required &&
            root->frontend.close_draining) {
            root->frontend.native.close_returned=TRUE;
            service_signal_frontend_states(root->service);
            WakeAllConditionVariable(&root->service->frontend_changed);
            error=ERROR_SUCCESS;
        } else if(root->frontend.close_requested && root->frontend.native.close_returned) {
            error=ERROR_SUCCESS; /* A duplicate phase acknowledgement is not final. */
        }
    }
    LeaveCriticalSection(&root->service->lock);return error;
}

DWORD OpenNtBaseServiceFrontendConsoleRestored(OPENNT_BASE_CONNECTION *root,DWORD pid,DWORD generation)
{
    DWORD error=ERROR_ACCESS_DENIED;
    if(!root)return error;
    EnterCriticalSection(&root->service->lock);
    if(OpenNtBaseServicePeer(root,pid,generation) && root->frontend.capability) {
        if(root->frontend.close_draining) {
            /* A final acknowledgement cannot substitute for quiescence while
             * carriers can still access their old I/O route. */
            error=ERROR_INVALID_STATE;
        } else if(root->frontend.native.restored) {
            error=SetEvent(root->frontend.native.restored) ? ERROR_SUCCESS : GetLastError();
            if(!error)service_console_return_ack(root);
        }
    }
    LeaveCriticalSection(&root->service->lock);return error;
}

DWORD OpenNtBaseServiceCancelFrontendRootReservation(OPENNT_BASE_CONNECTION *caller,
    DWORD pid,DWORD generation)
{
    DWORD error=ERROR_ACCESS_DENIED;
    if(!caller)return error;
    EnterCriticalSection(&caller->service->lock);
    if(OpenNtBaseServicePeer(caller,pid,generation) && caller->frontend_reserved) {
        caller->frontend_reserved_window=0;
        caller->frontend_reserved=FALSE;
        WakeAllConditionVariable(&caller->service->frontend_changed);
        error=ERROR_SUCCESS;
    }
    LeaveCriticalSection(&caller->service->lock);
    return error;
}

static VOID CALLBACK service_frontend_exited(PVOID context,BOOLEAN fired)
{
    OPENNT_BASE_SERVICE *service=context;
    (void)fired;
    (void)SetEvent(service->frontend_lifetime_changed);
}

static DWORD service_arm_frontend_console_member_watches(OPENNT_BASE_CONNECTION *root)
{
    DWORD count=root->console_member_count;
    HANDLE *watches=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,count*sizeof(*watches));
    if(!watches)return ERROR_NOT_ENOUGH_MEMORY;
    DWORD armed=0;
    for(DWORD i=0;i<count;++i) {
        HANDLE member=root->console_member_processes[i];
        if(member && GetProcessId(member)==(DWORD)(ULONG_PTR)root->process.ClientId.UniqueProcess)continue;
        if(!member || !RegisterWaitForSingleObject(&watches[armed],member,service_frontend_exited,
            root->service,INFINITE,WT_EXECUTEONLYONCE)) {
            DWORD error=member ? GetLastError() : ERROR_INVALID_STATE;
            release_members(watches,armed,TRUE);
            return error;
        }
        ++armed;
    }
    root->frontend.native.console_member_watches=watches;
    root->frontend.native.console_member_watch_count=armed;
    if(!armed)SetEvent(root->service->frontend_lifetime_changed);
    return ERROR_SUCCESS;
}

DWORD OpenNtBaseServiceRegisterFrontendLease(OPENNT_BASE_CONNECTION *root,DWORD pid,
    DWORD generation,uint64_t console_window,DWORD creator_pid,BOOL borrowed,
    HANDLE restored)
{
    OPENNT_BASE_CONNECTION *creator=NULL;
    DWORD error=ERROR_ACCESS_DENIED;
    EVENT_BASIC_INFORMATION info;
    SERVICE_COMPARE_HANDLES compare=root ? root->service->compare_handles : NULL;
    if(!root || !creator_pid || borrowed>1)return ERROR_INVALID_PARAMETER;
    if(!compare)return ERROR_INVALID_STATE;
    if(NtQueryEvent(restored,EventBasicInformation,&info,sizeof(info),NULL)<0 ||
        info.EventType!=NotificationEvent)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&root->service->lock);
    if(!OpenNtBaseServicePeer(root,pid,generation) || !root->frontend.capability ||
        root->frontend.native.lease_registered || root->process.fVDM)goto done;
    SERVICE_EACH_CONNECTION(item,root->service) {
        if(item!=root && console_window && item->frontend.native.lease_registered &&
            item->frontend.native.console_window==console_window &&
            item->frontend.capability && !item->frontend.closing && !item->frontend.close_draining &&
            WaitForSingleObject(item->process.ProcessHandle,0)==WAIT_TIMEOUT)
            {error=ERROR_ALREADY_EXISTS;goto done;}
        /* The creator reservation, authenticated suspended NTCON process,
         * and capability are the identity proof.  HWND is deliberately not:
         * pseudoconsole attach can produce a different observation in the
         * admitted frontend.  Keep HWND only for live-root reuse above. */
        if(item->frontend_reserved &&
            (DWORD)(ULONG_PTR)item->process.ClientId.UniqueProcess==creator_pid &&
            WaitForSingleObject(item->process.ProcessHandle,0)==WAIT_TIMEOUT)creator=item;
    }
    if(!creator)goto done;
    /* A production bootstrap is accepted only from the exact suspended
     * process created by NTSRV for this authenticated caller's reservation.
     * A raw PID or possession of an arbitrary event does not grant this. */
    if(!creator->frontend_starting || !creator->frontend_start_process ||
        !creator->frontend_start_restored ||
        !compare(creator->frontend_start_process,root->process.ProcessHandle) ||
        !compare(creator->frontend_start_restored,restored))goto done;
    /* Publish the lease only after all handles and waits are owned. */
    HANDLE self=GetCurrentProcess(),ack=NULL,process=NULL,watch=NULL;
    if(!DuplicateHandle(self,restored,self,&ack,EVENT_MODIFY_STATE|SYNCHRONIZE,FALSE,0) ||
        !DuplicateHandle(self,root->process.ProcessHandle,self,&process,SYNCHRONIZE,FALSE,0) ||
        !RegisterWaitForSingleObject(&watch,process,service_frontend_exited,root->service,INFINITE,WT_EXECUTEONLYONCE))
        error=GetLastError();
    else error=borrowed && root->console_member_count ? service_arm_frontend_console_member_watches(root) : 0;
    if(error) {
        if(watch)UnregisterWaitEx(watch,INVALID_HANDLE_VALUE);
        if(process)CloseHandle(process);
        if(ack)CloseHandle(ack);
        goto done;
    }
    root->frontend_exit_watch=watch;
    root->frontend_exit_process=process;
    root->frontend.native.restored=ack;
    root->frontend.native.console_window=console_window;
    root->frontend.native.lease_registered=TRUE;
    root->frontend.native.borrowed=borrowed;
    root->frontend.native.creator_generation=creator->process.SequenceNumber;
    creator->retained_frontend_root=root->frontend.key.instance;
    creator->frontend_reserved_window=0;
    creator->frontend_reserved=FALSE;
    service_signal_frontend_states(root->service);
    WakeAllConditionVariable(&root->service->frontend_changed);
    error=ERROR_SUCCESS;
done:
    LeaveCriticalSection(&root->service->lock);
    return error;
}

DWORD OpenNtBaseServiceFrontendJoinCandidate(OPENNT_BASE_CONNECTION *root,DWORD pid,
    DWORD generation,DWORD *nonce,DWORD *candidate_pid)
{
    DWORD error=ERROR_NOT_FOUND;
    if(!root || !nonce || !candidate_pid)return ERROR_INVALID_PARAMETER;
    *nonce=*candidate_pid=0;
    EnterCriticalSection(&root->service->lock);
    if(!OpenNtBaseServicePeer(root,pid,generation) || !root->frontend.capability)
        error=ERROR_ACCESS_DENIED;
    else if(root->frontend.native.join_caller && !root->frontend.native.join_decision) {
        *nonce=root->frontend.native.join_nonce;*candidate_pid=root->frontend.native.join_pid;
        error=ERROR_SUCCESS;
    }
    LeaveCriticalSection(&root->service->lock);
    return error;
}

DWORD OpenNtBaseServiceFrontendJoinDecision(OPENNT_BASE_CONNECTION *root,DWORD pid,
    DWORD generation,DWORD nonce,BOOL same_console)
{
    DWORD error=ERROR_ACCESS_DENIED;
    if(!root || !nonce)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&root->service->lock);
    if(OpenNtBaseServicePeer(root,pid,generation) && root->frontend.capability &&
        root->frontend.native.join_caller && root->frontend.native.join_nonce==nonce &&
        !root->frontend.native.join_decision) {
        root->frontend.native.join_decision=same_console ? 1 : -1;
        error=service_refresh_frontend_work(root);
        WakeAllConditionVariable(&root->service->frontend_changed);
    }
    LeaveCriticalSection(&root->service->lock);
    return error;
}

DWORD OpenNtBaseServiceFrontendLeaseReady(OPENNT_BASE_CONNECTION *root,DWORD pid,DWORD generation)
{
    DWORD error=ERROR_ACCESS_DENIED;
    if(!root)return error;
    EnterCriticalSection(&root->service->lock);
    if(OpenNtBaseServicePeer(root,pid,generation) && root->frontend.capability &&
        !root->frontend.closing && !root->frontend.close_draining && root->frontend.native.restored) {
        if(SetEvent(root->frontend.native.restored)) {
            service_console_return_ack(root);
            /* Borrowed Consoles keep their frontend for the outer shell.
             * A standalone root has nobody to return to: after acknowledging
             * restoration, NTSRV must retire NTCON too, otherwise its last
             * attachment leaves a dead Console window after Run16 exits. */
            root->frontend.native.idle=root->frontend.native.borrowed;
            if(!root->frontend.native.borrowed)root->frontend.closing=TRUE;
            service_signal_frontend_states(root->service);
            WakeAllConditionVariable(&root->service->frontend_changed);
            error=ERROR_SUCCESS;
        }else error=GetLastError();
    }
    LeaveCriticalSection(&root->service->lock);
    return error;
}

DWORD OpenNtBaseServiceJoinFrontend(OPENNT_BASE_CONNECTION *connection,
    DWORD pid,DWORD generation,HANDLE capability,HANDLE execution,HANDLE *process,DWORD *root_generation)
{
    DWORD error=ERROR_ACCESS_DENIED;
    OPENNT_BASE_CONSOLE_CONTEXT *origin=NULL;
    if(!process || !root_generation)return ERROR_INVALID_PARAMETER;
    *process=NULL;*root_generation=0;
    if(!connection)return error;
    OPENNT_BASE_SERVICE *service=connection->service;
    EnterCriticalSection(&service->lock);
    if(!OpenNtBaseServicePeer(connection,pid,generation))goto done;
    OPENNT_FRONTEND_INSTANCE *root=service_frontend_by_capability(service,capability);
    if(!root)goto done;
    if(!service_frontend_open(root)){error=ERROR_PIPE_NOT_CONNECTED;goto done;}
    BOOL launcher=!connection->process.fVDM && !connection->native_worker && !connection->frontend.capability;
    HANDLE console=root->embedded ? root->console : root->owner->console;
    if(execution && (!launcher || connection->wow || connection->task || connection->reservation ||
       connection->pending_creation || connection->parent_wait || connection->selected_native_generation))goto done;
    if(launcher) {
        if(connection->retained_frontend_root && connection->retained_frontend_root!=root->key.instance)goto done;
        if(execution || root->embedded || (connection->console && connection->console!=console)) {
            LIST_ENTRY *head=&service->console_contexts;
            for(LIST_ENTRY *it=head->Flink;it!=head;it=it->Flink) {
                OPENNT_BASE_CONSOLE_CONTEXT *c=CONTAINING_RECORD(it,OPENNT_BASE_CONSOLE_CONTEXT,link);
                if(c->root!=root)continue;
                if(execution ? service->compare_handles(c->capability,execution) : c->console==connection->console) {
                    origin=c;
                    break;
                }
            }
            if(!origin || (connection->console && origin->console!=connection->console))goto done;
            console=origin->console;
        }
    }
    /* Commit both associations only after the wait/query receipt exists. */
    if(!DuplicateHandle(GetCurrentProcess(),root->owner->process.ProcessHandle,GetCurrentProcess(),
        process,PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,0)){error=GetLastError();goto done;}
    if(launcher) {
        connection->console=console;
        connection->retained_frontend_root=root->key.instance;
        if(execution)connection->execution_worker_generation=origin->worker_generation;
    }
    *root_generation=root->owner->process.SequenceNumber;
    error=ERROR_SUCCESS;
done:
    LeaveCriticalSection(&service->lock);
    return error;
}

/* Caller holds the existing service lock and has authenticated/admitted root
 * and origin. A copied inherited locator never supplies either identity. */
DWORD service_acquire_console_context(OPENNT_FRONTEND_INSTANCE *root,HANDLE console,
    DWORD worker_generation,HANDLE *capability)
{
    OPENNT_BASE_CONSOLE_CONTEXT *context=NULL;
    LIST_ENTRY *link;BOOL created=FALSE;DWORD error;
    *capability=NULL;
    for(link=root->owner->service->console_contexts.Flink;link!=&root->owner->service->console_contexts;link=link->Flink) {
        OPENNT_BASE_CONSOLE_CONTEXT *candidate=CONTAINING_RECORD(link,OPENNT_BASE_CONSOLE_CONTEXT,link);
        if(candidate->root==root && candidate->console==console &&
            candidate->worker_generation==worker_generation){context=candidate;break;}
    }
    if(!context) {
        context=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*context));
        if(!context)return ERROR_NOT_ENOUGH_MEMORY;
        context->capability=CreateEventW(NULL,TRUE,FALSE,NULL);
        if(!context->capability){error=GetLastError();HeapFree(GetProcessHeap(),0,context);return error;}
        context->root=root;context->console=console;context->worker_generation=worker_generation;
        InsertTailList(&root->owner->service->console_contexts,&context->link);created=TRUE;
    }
    if(DuplicateHandle(GetCurrentProcess(),context->capability,GetCurrentProcess(),
        capability,SYNCHRONIZE,FALSE,0))return ERROR_SUCCESS;
    error=GetLastError();if(created)service_delete_console_context(context);
    return error;
}

DWORD OpenNtBaseServiceAcquireConsoleContext(OPENNT_BASE_CONNECTION *connection,
    DWORD pid,DWORD generation,HANDLE frontend,HANDLE *capability)
{
    OPENNT_FRONTEND_INSTANCE *root;
    HANDLE retained=NULL;
    DWORD peer_generation=0,error=ERROR_ACCESS_DENIED;
    if(!capability)return ERROR_INVALID_PARAMETER;
    *capability=NULL;
    if(!connection)return error;
    EnterCriticalSection(&connection->service->lock);
    if(!OpenNtBaseServicePeer(connection,pid,generation))goto done;
    root=service_frontend_by_capability(connection->service,frontend);
    if(!root)goto done;
    if(!service_frontend_open(root)){error=ERROR_PIPE_NOT_CONNECTED;goto done;}
    if(root->embedded && root->owner==connection) {
        /* Explicit new VM chain: no inherited backend execution origin, no
         * mutation of the host's upstream console or retained association. */
        if(!root->console) {
            if(connection->service->next_console>=MAXDWORD-1){error=ERROR_ARITHMETIC_OVERFLOW;goto done;}
            ULONG value=++connection->service->next_console;
            root->console=(HANDLE)(ULONG_PTR)value;
        }
        error=service_acquire_console_context(root,root->console,0,capability);
        goto done;
    }
    error=OpenNtBaseServiceJoinFrontend(connection,pid,generation,frontend,NULL,&retained,&peer_generation);
    if(error)goto done;
    if(connection->wow){error=ERROR_ACCESS_DENIED;goto done;}
    if(connection->process.fVDM && !connection->console){error=ERROR_NOT_READY;goto done;}
    error=service_bind_existing_console(connection);
    if(!error)error=service_acquire_console_context(root,connection->console,
        connection->process.fVDM || connection->native_worker ? generation :
        connection->execution_worker_generation,capability);
done:
    if(retained)CloseHandle(retained);
    LeaveCriticalSection(&connection->service->lock);return error;
}

/* Called under the service lock, with an original-command-selected worker.
 * The route belongs to the root, not to the command submitting descendant. */

static DWORD service_attach_frontend(OPENNT_FRONTEND_INSTANCE *root,HANDLE worker,HANDLE pipe,HANDLE ready)
{
    OPENNT_FRONTEND_ROUTE *route=root->io_route;
    EVENT_BASIC_INFORMATION info;
    DWORD flags;
    HANDLE event;
    if(root->closing || root->close_draining || root->terminal_retire)return ERROR_PIPE_NOT_CONNECTED;
    if(!route || route->root!=root || !route->io_requested || route->io_releasing ||
        GetProcessId(route->worker)!=GetProcessId(worker))return ERROR_ACCESS_DENIED;
    if(route->pipe || route->ready || route->delivered)return ERROR_ALREADY_EXISTS;
    if(NtQueryEvent(ready,EventBasicInformation,&info,sizeof(info),NULL)<0 ||
        info.EventType!=NotificationEvent || GetFileType(pipe)!=FILE_TYPE_PIPE ||
        !GetNamedPipeInfo(pipe,&flags,NULL,NULL,NULL) || (flags&PIPE_TYPE_MESSAGE))return ERROR_INVALID_PARAMETER;
    HANDLE self=GetCurrentProcess(),copy;
    if(!DuplicateHandle(self,ready,self,&event,SYNCHRONIZE,FALSE,0))return GetLastError();
    if(!DuplicateHandle(self,pipe,self,&copy,0,FALSE,DUPLICATE_SAME_ACCESS)) {
        DWORD error=GetLastError();
        CloseHandle(event);
        return error;
    }
    route->pipe=copy;
    route->ready=event;
    WakeAllConditionVariable(&root->owner->service->frontend_changed);
    service_signal_frontend_states(root->owner->service);
    return 0;
}

DWORD OpenNtBaseServiceAttachFrontend(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,HANDLE pipe,HANDLE ready)
{
    HANDLE worker=NULL;
    DWORD error;
    if (!connection) return ERROR_ACCESS_DENIED;
    EnterCriticalSection(&connection->service->lock);
    error=OpenNtBaseServiceRetainCommandWorker(connection,pid,generation,&worker);
    if (!error) error=service_attach_frontend(&connection->frontend,worker,pipe,ready);
    if (worker) CloseHandle(worker);
    LeaveCriticalSection(&connection->service->lock);
    return error;
}

/* The reservation may predate worker registration. Its process handle
 * transfers only on first association. I/O acquisition is a separate grant. */
static DWORD associate_worker(OPENNT_BASE_CONNECTION *caller,OPENNT_FRONTEND_INSTANCE *root,
    HANDLE *worker,DWORD generation)
{
    DWORD pid=GetProcessId(*worker),error=0;
    OPENNT_FRONTEND_ROUTE *route=service_worker_io_route(caller,pid);
    BOOL fresh=!route;
    if(fresh) {
        route=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*route));
        if(!route)return ERROR_NOT_ENOUGH_MEMORY;
        route->worker=*worker;
        *worker=NULL;
        route->root=root;
        route->request=generation;
        route->native_worker=caller->selected_native_generation ||
            caller->reservation_kind==OPENNT_BASE_WORKER_NATIVE;
        InsertTailList(&caller->service->frontend_routes,&route->link);
    } else if(!route->root)return ERROR_PIPE_NOT_CONNECTED;
    else if(route->root!=root)return ERROR_ACCESS_DENIED;

    if(!route->native_worker)error=service_authorize_worker_io(caller,pid);
    if(!error)error=service_bind_worker_root(caller->service,route->worker,root);
    if(fresh) {
        if(!error)error=service_refresh_instance_work(root);
        if(error)service_delete_frontend(route);
        else service_signal_frontend_states(caller->service);
    } else if(!error && (route->pipe || route->delivered))return ERROR_ALREADY_EXISTS;
    return error;
}

DWORD OpenNtBaseServiceRequestFrontend(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,HANDLE capability)
{
    HANDLE process=NULL,worker=NULL;
    DWORD owner,error;
    if(!connection)return ERROR_ACCESS_DENIED;
    OPENNT_BASE_SERVICE *service=connection->service;
    EnterCriticalSection(&service->lock);
    error=OpenNtBaseServiceJoinFrontend(connection,pid,generation,capability,NULL,&process,&owner);
    if(!error) {
        OPENNT_FRONTEND_INSTANCE *root=service_frontend_by_capability(service,capability);
        if(!service_frontend_open(root))error=ERROR_PIPE_NOT_CONNECTED;
        else error=OpenNtBaseServiceRetainCommandWorker(connection,pid,generation,&worker);
        if(!error)error=associate_worker(connection,root,&worker,generation);
    }
    if(process)CloseHandle(process);
    if(worker)CloseHandle(worker);
    LeaveCriticalSection(&service->lock);
    return error;
}

static DWORD worker_route(OPENNT_BASE_CONNECTION *c,DWORD pid,DWORD generation,
    OPENNT_FRONTEND_ROUTE **out,DWORD missing)
{
    if(!OpenNtBaseServicePeer(c,pid,generation) || c->wow ||
        (!c->process.fVDM && !c->native_worker))return ERROR_ACCESS_DENIED;
    OPENNT_FRONTEND_ROUTE *route=service_worker_io_route(c,pid);
    if(!route)return missing;
    if(!route->root || WaitForSingleObject(route->root->owner->process.ProcessHandle,0)!=WAIT_TIMEOUT)
        return ERROR_PIPE_NOT_CONNECTED;
    *out=route;
    return 0;
}

DWORD OpenNtBaseServiceWorkerFrontendCapability(OPENNT_BASE_CONNECTION *c,DWORD pid,
    DWORD generation,HANDLE *capability)
{
    OPENNT_FRONTEND_ROUTE *route;
    if(!capability)return ERROR_INVALID_PARAMETER;
    *capability=NULL;
    if(!c)return ERROR_ACCESS_DENIED;
    EnterCriticalSection(&c->service->lock);
    DWORD error=worker_route(c,pid,generation,&route,ERROR_NOT_FOUND);
    if(!error) {
        HANDLE source=route->root->capability;
        if(!source)error=ERROR_PIPE_NOT_CONNECTED;
        else if(!DuplicateHandle(GetCurrentProcess(),source,GetCurrentProcess(),capability,SYNCHRONIZE,FALSE,0))
            error=GetLastError();
    }
    LeaveCriticalSection(&c->service->lock);
    return error;
}

static DWORD deliver_route(OPENNT_FRONTEND_ROUTE *route,HANDLE *pipe,HANDLE *frontend,
    DWORD *frontend_generation,HANDLE *ready)
{
    if(route!=route->root->io_route || !route->io_requested || route->io_releasing)return ERROR_NOT_READY;
    if(!route->pipe)return route->delivered ? ERROR_ALREADY_EXISTS : ERROR_NOT_READY;
    OPENNT_BASE_CONNECTION *owner=route->root->owner;
    if(!DuplicateHandle(GetCurrentProcess(),owner->process.ProcessHandle,GetCurrentProcess(),
        frontend,PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,0))return GetLastError();
    *frontend_generation=owner->process.SequenceNumber;
    *pipe=route->pipe;
    *ready=route->ready;
    route->ready=route->pipe=NULL;
    route->delivered=TRUE;
    return 0;
}

static DWORD take_frontend(OPENNT_BASE_CONNECTION *c,DWORD pid,DWORD generation,
    HANDLE *pipe,HANDLE *frontend,DWORD *frontend_generation,HANDLE *ready,BOOL wait)
{
    DWORD error;
    if(!pipe || !frontend || !frontend_generation || !ready)return ERROR_INVALID_PARAMETER;
    *pipe=*frontend=*ready=NULL;
    *frontend_generation=0;
    if(!c)return ERROR_ACCESS_DENIED;
    OPENNT_BASE_SERVICE *service=c->service;
    EnterCriticalSection(&service->lock);
    for(;;) {
        OPENNT_FRONTEND_ROUTE *route;
        error=worker_route(c,pid,generation,&route,ERROR_NOT_READY);
        if(!error)error=deliver_route(route,pipe,frontend,frontend_generation,ready);
        if(!wait || error!=ERROR_NOT_READY)break;
        if(!SleepConditionVariableCS(&service->frontend_changed,&service->lock,INFINITE)) {
            error=GetLastError();break;
        }
    }
    LeaveCriticalSection(&service->lock);
    return error;
}
DWORD OpenNtBaseServiceTakeFrontend(OPENNT_BASE_CONNECTION *c,DWORD pid,DWORD generation,
    HANDLE *pipe,HANDLE *frontend,DWORD *frontend_generation,HANDLE *ready)
{
    return take_frontend(c,pid,generation,pipe,frontend,frontend_generation,ready,FALSE);
}
DWORD OpenNtBaseServiceWaitFrontend(OPENNT_BASE_CONNECTION *c,DWORD pid,DWORD generation,
    HANDLE *pipe,HANDLE *frontend,DWORD *frontend_generation,HANDLE *ready)
{
    if(!c)return ERROR_ACCESS_DENIED;
    return take_frontend(c,pid,generation,pipe,frontend,frontend_generation,ready,TRUE);
}

/* srvvdm.c retains READY/BUSY admission and command-record ownership. */

/* PIDs order the search. Only live, identical process objects prove reuse. */
static BOOL shared_member(OPENNT_BASE_CONNECTION *c,const HANDLE *others,DWORD count)
{
    DWORD i=0,j=0;
    while(i<c->console_member_count && j<count) {
        HANDLE a=c->console_member_processes[i],b=others[j];
        if(!a){++i;continue;}
        if(!b){++j;continue;}
        DWORD x=GetProcessId(a),y=GetProcessId(b);
        if(x==y && WaitForSingleObject(a,0)==WAIT_TIMEOUT && c->service->compare_handles(a,b))return TRUE;
        if(x<=y)++i;
        if(y<=x)++j;
    }
    return FALSE;
}

DWORD service_bind_existing_console(OPENNT_BASE_CONNECTION *connection)
{
    if(!connection)return ERROR_INVALID_PARAMETER;
    OPENNT_BASE_SERVICE *service=connection->service;
    if(!service->compare_handles)return ERROR_INVALID_STATE;
    HANDLE selected=NULL;
    DWORD error=0;
    EnterCriticalSection(&service->lock);
    if(connection->console)goto done;
    SERVICE_EACH_CONNECTION(other,service) {
        if(other==connection || !other->console ||
            (!other->frontend.capability && !other->native_worker && !other->process.fVDM) ||
            WaitForSingleObject(other->process.ProcessHandle,0)!=WAIT_TIMEOUT)continue;
        BOOL match=other->execution_console_member_count ?
            shared_member(connection,other->execution_console_processes,other->execution_console_member_count) :
            shared_member(connection,other->console_member_processes,other->console_member_count);
        if(!match && !(other->process.fVDM && !other->wow &&
            shared_member(connection,&other->process.ProcessHandle,1)))continue;
        if(selected && selected!=other->console){error=ERROR_RETRY;goto done;}
        selected=other->console;
    }
    if(selected)connection->console=selected;
    else if(!++service->next_console || service->next_console==MAXDWORD)error=ERROR_ARITHMETIC_OVERFLOW;
    else connection->console=(HANDLE)(ULONG_PTR)service->next_console;
done:
    LeaveCriticalSection(&service->lock);
    return error;
}

static int __cdecl pid_order(const void *a,const void *b)
{
    DWORD x=*(const DWORD *)a,y=*(const DWORD *)b;
    return (x>y)-(x<y);
}

DWORD OpenNtBaseServiceReportConsoleMembers(OPENNT_BASE_CONNECTION *c,
    DWORD pid,DWORD generation,DWORD count,const DWORD *members)
{
    if(!count || count>4096 || !members)return ERROR_INVALID_PARAMETER;
    if(!c)return ERROR_ACCESS_DENIED;
    DWORD *ids=HeapAlloc(GetProcessHeap(),0,count*sizeof(*ids));
    HANDLE *pins=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,count*sizeof(*pins));
    DWORD error=ERROR_NOT_ENOUGH_MEMORY;
    if(!ids || !pins)goto done;
    memcpy(ids,members,count*sizeof(*ids));
    qsort(ids,count,sizeof(*ids),pid_order);
    BOOL self=FALSE;
    DWORD access=SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION;
    for(DWORD i=0;i<count;++i) {
        if(!ids[i] || (i && ids[i]==ids[i-1])){error=ERROR_INVALID_DATA;goto done;}
        if(ids[i]==pid) {
            HANDLE current=GetCurrentProcess();
            if(!DuplicateHandle(current,c->process.ProcessHandle,current,&pins[i],access,FALSE,0)) {
                error=GetLastError();goto done;
            }
            self=GetProcessId(pins[i])==pid;
        } else {
            pins[i]=OpenProcess(access,FALSE,ids[i]);
            if(!pins[i]){error=GetLastError();goto done;}
        }
    }
    EnterCriticalSection(&c->service->lock);
    if(!OpenNtBaseServicePeer(c,pid,generation) || !c->frontend.capability || c->process.fVDM ||
        c->native_worker || WaitForSingleObject(c->process.ProcessHandle,0)!=WAIT_TIMEOUT)error=ERROR_ACCESS_DENIED;
    else if(c->console_member_processes)error=ERROR_ALREADY_EXISTS;
    else if(!self)error=ERROR_INVALID_DATA;
    else {
        c->console_member_processes=pins;
        c->console_member_count=count;
        pins=NULL;
        error=service_bind_existing_console(c);
        if(!error && c->frontend.native.borrowed && c->frontend.native.lease_registered &&
            !c->frontend.native.console_member_watches)error=service_arm_frontend_console_member_watches(c);
    }
    LeaveCriticalSection(&c->service->lock);
done:
    release_members(pins,count,FALSE);
    if(ids)HeapFree(GetProcessHeap(),0,ids);
    return error;
}

/* Identity selection is local to each call. No ambient current-instance slot,
 * fake process connection or fallback from a missing key is permitted. */
OPENNT_FRONTEND_INSTANCE *service_find_frontend(OPENNT_BASE_CONNECTION *owner,
    const common_frontend_key *key)
{
    if(!owner || !key || !key->instance || !key->generation || key->generation!=owner->process.SequenceNumber)return NULL;
    OPENNT_FRONTEND_INSTANCE *root=&owner->frontend;
    if(!root->registered || root->key.instance!=key->instance)
        root=service_frontend_by_identity(owner->service,key->instance);
    return root && root->owner==owner && root->key.generation==key->generation ? root : NULL;
}
DWORD service_publish_frontend(OPENNT_FRONTEND_INSTANCE *root)
{
    OPENNT_BASE_SERVICE *service=root->owner->service;
    if(root->registered)return ERROR_ALREADY_EXISTS;
    if(service->next_frontend_instance==UINT64_MAX)return ERROR_ARITHMETIC_OVERFLOW;
    OPENNT_FRONTEND_ASSOCIATION *association=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*association));
    if(!association)return ERROR_NOT_ENOUGH_MEMORY;
    root->key.instance=++service->next_frontend_instance;
    association->identity=root->key.instance;association->references=1;
    association->owner_generation=root->owner->process.SequenceNumber;
    association->owner_pid=GetProcessId(root->owner->process.ProcessHandle);
    association->embedded=root->embedded;association->vm=root->location.vm;
    if(root->embedded) {
        OPENNT_BASE_WORKER_WATCH *host=service_find_worker_watch(service,root->owner->process.SequenceNumber);
        association->parent=host ? host->frontend_association : NULL;
        if(association->parent)++association->parent->references;
    }
    root->association=association;
    /* IDs never repeat within a broker lifetime; the authenticated owner
     * incarnation additionally rejects reused PID/control identities. */
    root->key.generation=root->owner->process.SequenceNumber;
    InsertTailList(&service->frontend_instances,&root->instance_link);
    root->registered=TRUE;
    return ERROR_SUCCESS;
}
DWORD OpenNtBaseServiceRegisterEmbeddedFrontend(OPENNT_BASE_CONNECTION *connection,
    DWORD pid,DWORD generation,const common_frontend_location *location,
    common_frontend_key *key,HANDLE *notification,HANDLE *changed)
{
    OPENNT_FRONTEND_INSTANCE *root=NULL;
    OPENNT_BASE_WORKER_WATCH *watch;
    LIST_ENTRY *link;
    DWORD error=ERROR_ACCESS_DENIED;
    if(!connection || !location || !key || !notification || !changed)return ERROR_INVALID_PARAMETER;
    ZeroMemory(key,sizeof(*key));*notification=*changed=NULL;
    if(!location->incarnation)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&connection->service->lock);
    if(!OpenNtBaseServicePeer(connection,pid,generation))goto done;
    watch=service_find_worker_watch(connection->service,generation);
    /* fVDM alone is not admission. Only the broker-created live worker watch
     * grants a host this role; ordinary launchers and shared WOW cannot register. */
    if(!watch || watch->wow || watch->native_gui_launcher ||
        (watch->kind!=OPENNT_BASE_WORKER_DOS && watch->kind!=OPENNT_BASE_WORKER_NATIVE) ||
        watch->close_kind!=WORKER_CLOSE_NONE ||
        !connection->service->compare_handles(watch->process.ProcessHandle,connection->process.ProcessHandle))goto done;
    for(link=connection->service->frontend_instances.Flink;
        link!=&connection->service->frontend_instances;link=link->Flink) {
        OPENNT_FRONTEND_INSTANCE *other=CONTAINING_RECORD(link,OPENNT_FRONTEND_INSTANCE,instance_link);
        if(other->owner==connection && other->embedded &&
            other->location.vm==location->vm) {
            error=ERROR_ALREADY_EXISTS;goto done;
        }
    }
    root=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*root));
    if(!root){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
    root->owner=connection;root->embedded=TRUE;root->location=*location;
    root->capability=CreateEventW(NULL,TRUE,FALSE,NULL);
    root->state_changed=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(!root->capability || !root->state_changed){error=GetLastError();goto done;}
    if(!DuplicateHandle(GetCurrentProcess(),root->capability,GetCurrentProcess(),notification,SYNCHRONIZE,FALSE,0)) {
        error=GetLastError();goto done;
    }
    error=register_frontend(root,key,changed);
    if(!error)root=NULL;
done:
    if(root) {
        if(root->capability)CloseHandle(root->capability);
        if(root->state_changed)CloseHandle(root->state_changed);
        HeapFree(GetProcessHeap(),0,root);
    }
    if(error) {
        if(*notification)CloseHandle(*notification);
        *notification=NULL;
    }
    LeaveCriticalSection(&connection->service->lock);
    return error;
}
DWORD OpenNtBaseServiceValidateNativeFrontend(OPENNT_BASE_CONNECTION *connection,
    DWORD pid,DWORD generation,const common_frontend_key *key)
{
    DWORD error=ERROR_ACCESS_DENIED;
    if(!connection)return error;
    EnterCriticalSection(&connection->service->lock);
    if(OpenNtBaseServicePeer(connection,pid,generation) &&
        service_find_frontend(connection,key)==&connection->frontend)error=ERROR_SUCCESS;
    LeaveCriticalSection(&connection->service->lock);
    return error;
}
static void remove_instance(OPENNT_FRONTEND_INSTANCE *root)
{
    RemoveEntryList(&root->instance_link);
    root->registered=FALSE;
    service_release_frontend_association(root->association);
    root->association=NULL;
    if(root->embedded) {
        CloseHandle(root->capability);
        CloseHandle(root->state_changed);
        HeapFree(GetProcessHeap(),0,root);
    }
}
/* Called only after routes/contexts have been revoked under the service lock.
 * Native event handles still follow their existing connection teardown. */
void service_release_frontend_instances(OPENNT_BASE_CONNECTION *connection)
{
    LIST_ENTRY *link=connection->service->frontend_instances.Flink;
    while(link!=&connection->service->frontend_instances) {
        OPENNT_FRONTEND_INSTANCE *root=CONTAINING_RECORD(link,OPENNT_FRONTEND_INSTANCE,instance_link);
        link=link->Flink;
        if(root->owner==connection)remove_instance(root);
    }
}
DWORD OpenNtBaseServiceFrontendIoDisconnectedInstance(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,const common_frontend_key *key)
{
    OPENNT_FRONTEND_INSTANCE *root;
    DWORD error=ERROR_ACCESS_DENIED;
    if(!connection)return error;
    EnterCriticalSection(&connection->service->lock);
    root=service_find_frontend(connection,key);
    if(root && root->capability && OpenNtBaseServicePeer(connection,pid,generation)) {
        OPENNT_FRONTEND_ROUTE *route=root->io_route;
        /* Unexpected EOF cannot release a live owner. */
        if(!route)error=ERROR_INVALID_STATE;
        else if(!route->io_releasing)error=ERROR_PIPE_NOT_CONNECTED;
        else {
            route->io_frontend_closed=TRUE;
            service_finish_io_release(route);
            error=ERROR_SUCCESS;
        }
    }
    LeaveCriticalSection(&connection->service->lock);
    return error;
}
DWORD OpenNtBaseServiceFrontendRequestInstance(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,const common_frontend_key *key,DWORD *request,HANDLE *worker)
{
    OPENNT_FRONTEND_INSTANCE *root;
    DWORD error=ERROR_ACCESS_DENIED;
    if(!request || !worker)return ERROR_INVALID_PARAMETER;
    *request=0;*worker=NULL;
    if(!connection)return error;
    EnterCriticalSection(&connection->service->lock);
    root=service_find_frontend(connection,key);
    if(root && root->capability && OpenNtBaseServicePeer(connection,pid,generation)) {
        OPENNT_FRONTEND_ROUTE *route=root->io_route;
        if(root->closing || root->close_draining)error=ERROR_NOT_FOUND;
        /* A zero pair orders detach. Release still requires both acknowledgements. */
        else if(route && route->io_releasing && !route->io_frontend_closed)error=ERROR_SUCCESS;
        else if(attach_pending(route)) {
            if(DuplicateHandle(GetCurrentProcess(),route->worker,GetCurrentProcess(),worker,
                PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,0)) {
                *request=route->request;
                error=ERROR_SUCCESS;
            } else error=GetLastError();
        } else {
            error=service_refresh_instance_work(root);
            if(!error)error=ERROR_NOT_FOUND;
        }
    }
    LeaveCriticalSection(&connection->service->lock);
    return error;
}
DWORD OpenNtBaseServiceAttachFrontendRequestInstance(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,const common_frontend_key *key,DWORD request,HANDLE pipe,HANDLE ready)
{
    OPENNT_FRONTEND_INSTANCE *root;
    DWORD error=ERROR_ACCESS_DENIED;
    if(!connection)return error;
    EnterCriticalSection(&connection->service->lock);
    root=service_find_frontend(connection,key);
    if(root && root->capability && OpenNtBaseServicePeer(connection,pid,generation)) {
        OPENNT_FRONTEND_ROUTE *route=root->io_route;
        if(route && route->request==request && route->io_requested && !route->io_releasing)
            error=service_attach_frontend(root,route->worker,pipe,ready);
        DWORD notification_error=service_refresh_instance_work(root);
        if(notification_error && (!error || error==ERROR_ALREADY_EXISTS))error=notification_error;
    }
    LeaveCriticalSection(&connection->service->lock);
    return error;
}

/* A registered embedded endpoint has no borrowed Windows Console to restore.
 * It closes only its own downstream carriers through the same Console-close
 * instruction used by native frontend lifetime arbitration. */
BOOL service_drain_frontend(OPENNT_FRONTEND_INSTANCE *root,BOOL close)
{
    OPENNT_BASE_SERVICE *service=root->owner->service;
    LIST_ENTRY *link;
    BOOL live=FALSE;
    if(close) {
        /* Revoke descendant admission before delivering any close commands. */
        for(link=service->frontend_instances.Flink;link!=&service->frontend_instances;link=link->Flink) {
            OPENNT_FRONTEND_INSTANCE *child=CONTAINING_RECORD(link,OPENNT_FRONTEND_INSTANCE,instance_link);
            if(child->closing || !service_frontend_contains(root->association,child->association))continue;
            child->close_requested=TRUE;child->close_draining=TRUE;
            (void)service_refresh_instance_work(child);
        }
    }
    for(link=service->worker_watches.Flink;link!=&service->worker_watches;link=link->Flink) {
        OPENNT_BASE_WORKER_WATCH *watch=CONTAINING_RECORD(link,OPENNT_BASE_WORKER_WATCH,link);
        if(!service_frontend_contains(root->association,watch->frontend_association) ||
            WaitForSingleObject(watch->process.ProcessHandle,0)!=WAIT_TIMEOUT)continue;
        live=TRUE;
        if(!close)continue;
        if(watch->close_kind==WORKER_CLOSE_NONE)watch->close_kind=WORKER_CLOSE_CONSOLE;
        if(watch->close_kind==WORKER_CLOSE_CONSOLE && watch->console_close &&
            WaitForSingleObject(watch->console_close,0)==WAIT_TIMEOUT && SetEvent(watch->console_close)) {
            service_signal_frontend_states(service);
            service_signal_worker_states(service);
        }
    }
    /* Prepared processes have no watch yet. Their authenticated pending route
     * must survive close until Connect accepts the terminal instruction, or
     * actual process exit lets normal cancellation reclaim it. */
    for(link=service->frontend_routes.Flink;link!=&service->frontend_routes;link=link->Flink) {
        OPENNT_FRONTEND_ROUTE *route=CONTAINING_RECORD(link,OPENNT_FRONTEND_ROUTE,link);
        if(route->root && service_frontend_contains(root->association,route->root->association) &&
            WaitForSingleObject(route->worker,0)==WAIT_TIMEOUT)live=TRUE;
    }
    return live;
}
void service_reconcile_frontend_instances(OPENNT_BASE_SERVICE *service)
{
    LIST_ENTRY *link;
    for(link=service->frontend_instances.Flink;link!=&service->frontend_instances;link=link->Flink) {
        OPENNT_FRONTEND_INSTANCE *root=CONTAINING_RECORD(link,OPENNT_FRONTEND_INSTANCE,instance_link);
        if(!root->embedded || !root->close_draining)continue;
        if(!service_drain_frontend(root,TRUE)) {
            root->close_draining=FALSE;root->closing=TRUE;
            (void)SetEvent(root->state_changed);
        }
    }
}
DWORD OpenNtBaseServiceCloseFrontendInstance(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,const common_frontend_key *key)
{
    OPENNT_FRONTEND_INSTANCE *root;
    DWORD error=ERROR_ACCESS_DENIED;
    if(!connection)return error;
    EnterCriticalSection(&connection->service->lock);
    if(!OpenNtBaseServicePeer(connection,pid,generation))goto done;
    root=service_find_frontend(connection,key);
    if(!root)goto done;
    if(!root->embedded) {
        /* The same native management transaction retains its return ordering. */
        OPENNT_BASE_MANAGEMENT_KEY management={0};
        management.instance=connection->service->management_epoch;
        management.category=MANAGEMENT_FRONTEND;management.generation=generation;
        error=OpenNtBaseServiceCloseManagementNode(connection->service,&management);
        goto done;
    }
    root->close_requested=TRUE;root->close_draining=TRUE;
    (void)service_refresh_instance_work(root);
    service_reconcile_frontend_instances(connection->service);
    service_signal_frontend_states(connection->service);
    WakeAllConditionVariable(&connection->service->frontend_changed);
    error=ERROR_SUCCESS;
done:
    LeaveCriticalSection(&connection->service->lock);return error;
}
DWORD OpenNtBaseServiceRetireFrontendInstance(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,const common_frontend_key *key,DWORD *action)
{
    OPENNT_FRONTEND_INSTANCE *root;
    DWORD error=ERROR_ACCESS_DENIED;
    if(!connection || !action)return ERROR_INVALID_PARAMETER;
    *action=OPENNT_FRONTEND_RETIRE_NONE;
    EnterCriticalSection(&connection->service->lock);
    if(!OpenNtBaseServicePeer(connection,pid,generation))goto done;
    root=service_find_frontend(connection,key);
    if(!root)goto done;
    if(!root->embedded)error=OpenNtBaseServiceRetireWorkerlessFrontend(connection,pid,generation,action);
    else {
        service_reconcile_frontend_instances(connection->service);
        *action=root->closing ? OPENNT_FRONTEND_RETIRE_FINAL_CLOSE : OPENNT_FRONTEND_RETIRE_NONE;
        error=ERROR_SUCCESS;
    }
done:
    LeaveCriticalSection(&connection->service->lock);return error;
}
DWORD OpenNtBaseServiceUnregisterFrontendInstance(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,const common_frontend_key *key)
{
    OPENNT_FRONTEND_INSTANCE *root;
    LIST_ENTRY *link;
    DWORD error=ERROR_ACCESS_DENIED;
    if(!connection)return error;
    EnterCriticalSection(&connection->service->lock);
    if(!OpenNtBaseServicePeer(connection,pid,generation))goto done;
    root=service_find_frontend(connection,key);
    if(!root || !root->embedded)goto done;
    if(!root->closing || service_drain_frontend(root,FALSE)){error=ERROR_BUSY;goto done;}
    link=connection->service->frontend_routes.Flink;
    while(link!=&connection->service->frontend_routes) {
        OPENNT_FRONTEND_ROUTE *route=CONTAINING_RECORD(link,OPENNT_FRONTEND_ROUTE,link);
        link=link->Flink;
        if(route->root==root)service_delete_frontend(route);
    }
    link=connection->service->console_contexts.Flink;
    while(link!=&connection->service->console_contexts) {
        OPENNT_BASE_CONSOLE_CONTEXT *context=CONTAINING_RECORD(link,OPENNT_BASE_CONSOLE_CONTEXT,link);
        link=link->Flink;
        if(context->root==root)service_delete_console_context(context);
    }
    remove_instance(root);
    error=ERROR_SUCCESS;
done:
    LeaveCriticalSection(&connection->service->lock);return error;
}

void service_revoke_host_frontends(OPENNT_BASE_CONNECTION *connection)
{
    LIST_ENTRY *link;
    for(link=connection->service->frontend_instances.Flink;
        link!=&connection->service->frontend_instances;link=link->Flink) {
        OPENNT_FRONTEND_INSTANCE *root=CONTAINING_RECORD(link,OPENNT_FRONTEND_INSTANCE,instance_link);
        if(root->owner!=connection || !root->embedded)continue;
        root->close_requested=TRUE;root->closing=TRUE;
        (void)service_drain_frontend(root,TRUE);
        (void)SetEvent(root->state_changed);
    }
}

BOOL service_frontend_open(const OPENNT_FRONTEND_INSTANCE *root)
{
    return root && root->registered && !root->closing && !root->close_draining &&
        !root->terminal_retire && WaitForSingleObject(root->owner->process.ProcessHandle,0)==WAIT_TIMEOUT;
}
OPENNT_FRONTEND_INSTANCE *service_frontend_by_identity(OPENNT_BASE_SERVICE *service,uint64_t identity)
{
    LIST_ENTRY *link;
    if(!identity)return NULL;
    for(link=service->frontend_instances.Flink;link!=&service->frontend_instances;link=link->Flink) {
        OPENNT_FRONTEND_INSTANCE *root=CONTAINING_RECORD(link,OPENNT_FRONTEND_INSTANCE,instance_link);
        if(root->key.instance==identity)return root;
    }
    return NULL;
}
OPENNT_FRONTEND_INSTANCE *service_frontend_by_capability(OPENNT_BASE_SERVICE *service,HANDLE capability)
{
    LIST_ENTRY *link;
    if(!capability)return NULL;
    for(link=service->frontend_instances.Flink;link!=&service->frontend_instances;link=link->Flink) {
        OPENNT_FRONTEND_INSTANCE *root=CONTAINING_RECORD(link,OPENNT_FRONTEND_INSTANCE,instance_link);
        if(service->compare_handles(root->capability,capability))return root;
    }
    return NULL;
}
BOOL service_frontend_contains(const OPENNT_FRONTEND_ASSOCIATION *ancestor,
    const OPENNT_FRONTEND_ASSOCIATION *node)
{
    if(!ancestor)return FALSE;
    for(;node;node=node->parent)if(node==ancestor)return TRUE;
    return FALSE;
}
void service_release_frontend_association(OPENNT_FRONTEND_ASSOCIATION *node)
{
    while(node && !--node->references) {
        OPENNT_FRONTEND_ASSOCIATION *parent=node->parent;
        HeapFree(GetProcessHeap(),0,node);node=parent;
    }
}
DWORD service_bind_frontend_watch(OPENNT_BASE_WORKER_WATCH *watch,OPENNT_FRONTEND_INSTANCE *root)
{
    LIST_ENTRY *link;
    OPENNT_BASE_SERVICE *service=watch->service;
    if(!root || !root->association || watch->wow)return ERROR_INVALID_STATE;
    if(watch->frontend_association)
        return watch->frontend_association==root->association ? ERROR_SUCCESS : ERROR_ACCESS_DENIED;
    if(service->compare_handles(watch->process.ProcessHandle,root->owner->process.ProcessHandle))
        return ERROR_ACCESS_DENIED;
    /* A host may register endpoints before its upstream association arrives.
     * Validate every edge first; no partial parent change on a cyclic grant. */
    for(link=service->frontend_instances.Flink;link!=&service->frontend_instances;link=link->Flink) {
        OPENNT_FRONTEND_INSTANCE *child=CONTAINING_RECORD(link,OPENNT_FRONTEND_INSTANCE,instance_link);
        if(!child->embedded || child->owner->process.SequenceNumber!=watch->process.SequenceNumber)continue;
        if(service_frontend_contains(child->association,root->association) ||
            (child->association->parent && child->association->parent!=root->association))
            return ERROR_ACCESS_DENIED;
    }
    watch->frontend_association=root->association;++root->association->references;
    /* Native management keys remain process-generation based. VM parents use
     * the retained instance association rather than a process-only key. */
    watch->frontend_root_generation=root->embedded ? 0 : root->owner->process.SequenceNumber;
    watch->frontend_root_pid=root->embedded ? 0 : GetProcessId(root->owner->process.ProcessHandle);
    for(link=service->frontend_instances.Flink;link!=&service->frontend_instances;link=link->Flink) {
        OPENNT_FRONTEND_INSTANCE *child=CONTAINING_RECORD(link,OPENNT_FRONTEND_INSTANCE,instance_link);
        if(child->embedded && child->owner->process.SequenceNumber==watch->process.SequenceNumber &&
            !child->association->parent) {
            child->association->parent=root->association;++root->association->references;
        }
    }
    return ERROR_SUCCESS;
}
