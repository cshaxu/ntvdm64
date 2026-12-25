#ifndef NTSRV_SERVICE_INTERNAL_H
#define NTSRV_SERVICE_INTERNAL_H
#include <base_server.h>
#include "basesrv.h"
#include <base_service.h>
#include "compat/base/base_process_interface.h"
#include <base_dispatch.h>
#include <base_reservation.h>
#include "common/base-srv/base_command_interface.h"
#include "compat/server/base_resource_scope_interface.h"
#include "../../../compat/base/base_interactive_interface.h"
#include "../../../compat/worker/nt_event_declarations_interface.h"
#include "../../../compat/base/base_config_interface.h"
#include "compat/base/vdm_receipt_interface.h"
#include "ntsrv-exe/transport/worker_spawn.h"
#include "ntsrv-exe/transport/frontend_admission.h"
#include "common/protocol/frontend_lifecycle_interface.h"
#include <stdio.h>
#define SERVICE_OBSERVATION_MAX 1024u
DWORD service_allocate_console(OPENNT_BASE_SERVICE *,HANDLE *);
extern PCONSOLERECORD DOSHead;
extern RTL_CRITICAL_SECTION BaseSrvWOWCriticalSection;
extern RTL_CRITICAL_SECTION BaseSrvDOSCriticalSection;
typedef BOOL (WINAPI *SERVICE_COMPARE_HANDLES)(HANDLE,HANDLE);
struct OPENNT_BASE_SERVICE {
    compat_base_process_registry registry;
    OPENNT_BASE_RESERVATIONS *reservations;
    CRITICAL_SECTION lock;
    SERVICE_COMPARE_HANDLES compare_handles;
    CONDITION_VARIABLE frontend_changed;
    ULONG next_console;
    ULONG next_wait_receipt;
    ULONG next_frontend_join;
    uint64_t next_frontend_instance;
    LIST_ENTRY frontend_instances;
    compat_base_interactive_scope interactive;
    LIST_ENTRY connections;
    LIST_ENTRY worker_watches;
    LIST_ENTRY frontend_routes;
    LIST_ENTRY console_contexts;
    LIST_ENTRY gui_records;
    HANDLE frontend_lifetime_changed;
    OPENNT_BASE_EMPTY_NOTIFY empty_notify;
    void *empty_notify_context;
    uint64_t management_epoch;
    uint64_t next_management_task;
    LIST_ENTRY observations;
    uint32_t observation_count;
    uint64_t next_observation;
};
typedef struct OPENNT_FRONTEND_ASSOCIATION {
    uint64_t identity;
    uint64_t vm;
    DWORD owner_generation,owner_pid;
    BOOL embedded;
    ULONG references;
    struct OPENNT_FRONTEND_ASSOCIATION *parent;
} OPENNT_FRONTEND_ASSOCIATION;
typedef struct OPENNT_FRONTEND_INSTANCE {
    OPENNT_BASE_CONNECTION *owner;
    LIST_ENTRY instance_link;
    common_frontend_key key;
    common_protocol_frontend_location location;
    BOOL registered,embedded;
    HANDLE console;
    OPENNT_FRONTEND_ASSOCIATION *association;
    HANDLE capability,state_changed;
    BOOL closing,terminal_retire,close_draining,close_requested;
    struct OPENNT_FRONTEND_ROUTE *io_route;
    struct {
        uint64_t console_window;
        BOOL lease_registered,borrowed,idle;
        HANDLE restored;
        DWORD creator_generation;
        OPENNT_BASE_CONNECTION *join_caller;
        DWORD join_nonce,join_pid;
        int join_decision;
        BOOL close_return_required,close_returned;
        HANDLE *console_member_watches;
        DWORD console_member_watch_count;
    } native;
} OPENNT_FRONTEND_INSTANCE;
DWORD service_publish_frontend(OPENNT_FRONTEND_INSTANCE *);
OPENNT_FRONTEND_INSTANCE *service_frontend_by_identity(OPENNT_BASE_SERVICE *,uint64_t);
OPENNT_FRONTEND_INSTANCE *service_frontend_by_capability(OPENNT_BASE_SERVICE *,HANDLE);
BOOL service_frontend_open(const OPENNT_FRONTEND_INSTANCE *);
BOOL service_frontend_contains(const OPENNT_FRONTEND_ASSOCIATION *,const OPENNT_FRONTEND_ASSOCIATION *);
void service_release_frontend_association(OPENNT_FRONTEND_ASSOCIATION *);
struct OPENNT_BASE_WORKER_WATCH;
DWORD service_bind_frontend_watch(struct OPENNT_BASE_WORKER_WATCH *,OPENNT_FRONTEND_INSTANCE *);
BOOL service_drain_frontend(OPENNT_FRONTEND_INSTANCE *,BOOL);
OPENNT_FRONTEND_INSTANCE *service_find_frontend(OPENNT_BASE_CONNECTION *,const common_frontend_key *);
DWORD service_refresh_instance_work(OPENNT_FRONTEND_INSTANCE *);
void service_release_frontend_instances(OPENNT_BASE_CONNECTION *);
void service_reconcile_frontend_instances(OPENNT_BASE_SERVICE *);
void service_revoke_host_frontends(OPENNT_BASE_CONNECTION *);
struct OPENNT_BASE_CONNECTION {
    OPENNT_BASE_SERVICE *service;
    CSR_PROCESS process;
    compat_base_broker_vdm_receipts streams;
    uint64_t reservation;
    ULONG task;
    OPENNT_BASE_WORKER_KIND reservation_kind;
    HANDLE console;
    HANDLE *console_member_processes;
    DWORD console_member_count;
    HANDLE *execution_console_processes;
    DWORD execution_console_member_count;
    BOOL wow;
    BOOL retired;
    BOOL pending_creation;
    ULONG pending_vdm_binary;
    BOOL registered_worker;
    BOOL native_worker;
    BOOL native_gui_launcher;
    DWORD native_request_type;
    DWORD selected_native_generation;
    uint32_t pending_standard_streams[3];
    HANDLE parent_wait;
    uint32_t parent_receipt,completed_receipt;
    DWORD completed_exit_code;
    BOOL dos_completion_read;
    DWORD execution_worker_generation;
    BOOL worker_failed;
    BOOL parent_is_worker_exit;
    HANDLE vdm_exit_watch,vdm_exit_process;
    HANDLE wow_start_event;
    BOOL wow_started;
    BOOL separate_wow_delivered;
    OPENNT_FRONTEND_INSTANCE frontend;
    uint64_t frontend_reserved_window;
    BOOL frontend_reserved;
    HANDLE frontend_start_process;
    HANDLE frontend_start_capability,frontend_start_restored;
    HANDLE frontend_start_result;
    DWORD frontend_start_status;
    BOOL frontend_start_reported;
    BOOL frontend_return_pending,frontend_return_complete;
    HANDLE frontend_exit_watch;
    uint64_t retained_frontend_root;
    HANDLE worker_io_release;
    uint64_t frontend_channel_root;
    HANDLE frontend_execution;
    VDM_NATIVE native_command;
    BOOL native_command_pending;
    DWORD channel_worker_generation;
    HANDLE channel_frontend;
    HANDLE native_start_event,native_start_target,native_start_receipt;
    DWORD native_start_worker,native_start_request,native_start_status;
    BOOL native_start_reported;
    BOOL native_frontend_registered;
    DWORD native_inflight;
    uint64_t native_activity_root;
    LIST_ENTRY win32records;
    struct OPENNT_BASE_WIN32RECORD *pending_win32record;
    DWORD next_win32record;
    LIST_ENTRY service_link;
};
typedef struct OPENNT_BASE_WIN32RECORD {
    LIST_ENTRY link;
    DWORD request;
    DWORD process_id;
    DWORD native_machine;
    DWORD native_type;
    DWORD worker_generation;
    DWORD launcher_generation,exit_code,completion_error;
    BOOL completed;
    BOOL observation_exited;
    BOOL gui;
    HANDLE gui_process,gui_wait;
    HANDLE receipt;
    DWORD io_error,io_flags;
    BOOL startup_delivered;
    WCHAR image[OPENNT_BASE_WORKER_IMAGE_CHARS];
} OPENNT_BASE_WIN32RECORD;
typedef struct OPENNT_FRONTEND_ROUTE {
    LIST_ENTRY link;
    OPENNT_FRONTEND_INSTANCE *root;
    HANDLE worker;
    HANDLE pipe;
    HANDLE ready;
    BOOL delivered;
    BOOL native_worker;
    DWORD request;
    BOOL io_requested,io_release_ordered,io_releasing,io_worker_closed,io_frontend_closed;
} OPENNT_FRONTEND_ROUTE;
typedef enum OPENNT_BASE_WORKER_CLOSE_KIND {
    WORKER_CLOSE_NONE,
    WORKER_CLOSE_WORKER,
    WORKER_CLOSE_CONSOLE
} OPENNT_BASE_WORKER_CLOSE_KIND;
typedef struct OPENNT_BASE_WORKER_WATCH {
    LIST_ENTRY link;
    OPENNT_BASE_SERVICE *service;
    CSR_PROCESS process;
    HANDLE wait;
    HANDLE console;
    BOOL wow;
    BOOL native_gui_launcher;
    uint64_t reservation;
    OPENNT_BASE_WORKER_KIND kind;
    DWORD native_launch_type,coverage;
    FILETIME started;
    LIST_ENTRY management_labels;
    LIST_ENTRY wow_task_closes;
    uint64_t last_dos_occurrence;
    OPENNT_BASE_WORKER_CLOSE_KIND close_kind;
    HANDLE shutdown;
    HANDLE console_close;
    HANDLE wow_task_close;
    OPENNT_FRONTEND_ASSOCIATION *frontend_association;
    DWORD frontend_root_generation,frontend_root_pid;
} OPENNT_BASE_WORKER_WATCH;
typedef struct OPENNT_BASE_MANAGEMENT_LABEL {
    LIST_ENTRY link;
    PDOSRECORD record;
    HANDLE parent_wait;
    ULONG task;
    PWOWRECORD wow_record;
    uint64_t identity;
    BOOL wow_task_bound,taken;
    BOOL wow_task_close_requested;
    BOOL observation_exited;
    WCHAR image[OPENNT_BASE_WORKER_IMAGE_CHARS];
} OPENNT_BASE_MANAGEMENT_LABEL;
typedef struct OPENNT_BASE_WOW_TASK_CLOSE {
    LIST_ENTRY link;
    uint64_t identity;
    ULONG task;
} OPENNT_BASE_WOW_TASK_CLOSE;
typedef struct OPENNT_BASE_CONSOLE_CONTEXT {
    LIST_ENTRY link;
    OPENNT_FRONTEND_INSTANCE *root;
    HANDLE capability,console;
    DWORD worker_generation;
} OPENNT_BASE_CONSOLE_CONTEXT;
typedef NTSTATUS (NTAPI *SERVICE_QUERY_OBJECT)(HANDLE,ULONG,PVOID,ULONG,PULONG);
void service_signal_frontend_states(OPENNT_BASE_SERVICE *service);
DWORD service_refresh_frontend_work(OPENNT_BASE_CONNECTION *root);
void service_signal_worker_states(OPENNT_BASE_SERVICE *service);
void service_free_worker_watch(OPENNT_BASE_WORKER_WATCH *watch);
VOID CALLBACK service_worker_terminated(PVOID context,BOOLEAN fired);
void service_delete_console_context(OPENNT_BASE_CONSOLE_CONTEXT *context);
DWORD service_acquire_console_context(OPENNT_FRONTEND_INSTANCE *root,HANDLE console,
    DWORD worker_generation,HANDLE *capability);
DWORD service_prepare_parent_resume(OPENNT_BASE_CONNECTION *caller,
    uint64_t root_identity,BOOL *native_parent);
void service_release_console_identities(OPENNT_BASE_CONNECTION *connection);
DWORD service_copy_execution_console_members(OPENNT_BASE_CONNECTION *destination,
    const OPENNT_BASE_CONNECTION *source);
void service_clear_pending_win32record(OPENNT_BASE_CONNECTION *connection);
void service_clear_win32records(OPENNT_BASE_CONNECTION *connection);
BOOL service_prune_gui_records(OPENNT_BASE_SERVICE *service);
void service_delete_frontend(OPENNT_FRONTEND_ROUTE *route);
void service_depart_worker(OPENNT_FRONTEND_ROUTE *route);
void service_clear_frontend_channel(OPENNT_BASE_CONNECTION *connection);
void service_clear_frontend(OPENNT_BASE_CONNECTION *connection);
void service_prune_cancelled_frontends(OPENNT_BASE_SERVICE *service);
void service_preserve_parent_results(OPENNT_BASE_SERVICE *service,
    HANDLE console,BOOL wow,BOOL fail_pending);
void service_resources_init(compat_server_base_resource_scope *scope,
    OPENNT_BASE_CONNECTION *connection,DWORD role,BOOL select_resident);
void service_abandon_launch(OPENNT_BASE_CONNECTION *connection);
void service_clear_management_labels(OPENNT_BASE_WORKER_WATCH *watch);
void service_capture_initial_management_labels(OPENNT_BASE_WORKER_WATCH *watch);
void service_retire_pending_wow_management_labels(OPENNT_BASE_CONNECTION *, ULONG task);
void service_capture_checked_management_label(OPENNT_BASE_SERVICE *service,
    HANDLE console,const BASE_CHECKVDM_MSG *command,HANDLE parent);
OPENNT_BASE_WORKER_WATCH *service_find_worker_watch(OPENNT_BASE_SERVICE *,DWORD generation);
uint64_t service_worker_root(OPENNT_BASE_CONNECTION *);
DWORD service_bind_worker_root(OPENNT_BASE_SERVICE *,HANDLE worker,
    OPENNT_FRONTEND_INSTANCE *root);
BOOL service_root_has_worker(OPENNT_BASE_CONNECTION *root);
DWORD service_queue_native_command(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,DWORD operation,HANDLE capability,const VDM_NATIVE *start);
DWORD service_authorize_worker_io(OPENNT_BASE_CONNECTION *worker,DWORD pid);
DWORD service_take_native_command(OPENNT_BASE_CONNECTION *root,DWORD pid,
    DWORD generation,VDM_NATIVE *start,
    HANDLE *caller_process,HANDLE *execution,HANDLE *frontend,DWORD *request,DWORD *caller_generation);
void service_retire_completed_root(OPENNT_BASE_CONNECTION *parent);
void service_advance_terminal_root_retire(OPENNT_BASE_SERVICE *service,uint64_t root_generation);
DWORD service_bind_existing_console(OPENNT_BASE_CONNECTION *connection);
void service_observation_bind(OPENNT_BASE_SERVICE *,DWORD,DWORD,HANDLE);
uint64_t service_observation_direct_id(OPENNT_BASE_SERVICE *,DWORD,DWORD);
void service_observation_copy(OPENNT_BASE_SERVICE *,DWORD,common_protocol_task_trace_node *,
    uint32_t *,uint32_t *);
void service_observation_stop(OPENNT_BASE_SERVICE *);
void service_observation_prune(OPENNT_BASE_SERVICE *);
void service_observation_dos_forget(OPENNT_BASE_SERVICE *,DWORD,uint64_t);
void service_observation_dos_retire(OPENNT_BASE_SERVICE *,DWORD);
DWORD service_append_management(OPENNT_BASE_WORKER_INFO **,uint32_t *,uint32_t *,
    const OPENNT_BASE_WORKER_INFO *);
DWORD service_observation_native_tree(OPENNT_BASE_SERVICE *,OPENNT_BASE_WORKER_INFO **,
    uint32_t *,uint32_t *);
uint64_t service_dos_delivery_trace(OPENNT_BASE_CONNECTION *);
DWORD service_observation_dos_bind(OPENNT_BASE_SERVICE *,DWORD,uint64_t,DWORD,PCWSTR);
typedef OPENNT_BASE_SERVICE Service;
typedef OPENNT_BASE_CONNECTION Peer;
typedef OPENNT_FRONTEND_INSTANCE Frontend;
typedef OPENNT_BASE_WORKER_WATCH Watch;
DWORD service_request_close(Watch *,BOOL);
void service_detach_host(Peer *);
#define SERVICE_EACH_CONNECTION(p,s) \
    for (LIST_ENTRY *it_##p=(s)->connections.Flink; it_##p!=&(s)->connections && \
        ((p)=CONTAINING_RECORD(it_##p,Peer,service_link),1); it_##p=it_##p->Flink)
DWORD service_dos_count(HANDLE);
DWORD watch_claim(Peer *);
void release_vdm(Peer *);
static __inline Peer *service_connection_by_generation(Service *s,DWORD generation)
{
    Peer *p;
    SERVICE_EACH_CONNECTION(p,s)
        if (p->process.SequenceNumber==generation) return p;
    return NULL;
}
#endif
