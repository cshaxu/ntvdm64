#ifndef NTSRV_EXE_SERVICE_INTERNAL_H
#define NTSRV_EXE_SERVICE_INTERNAL_H
#include <base_server.h>
#include "basesrv.h"
#include <base_service.h>
#include "compat/base/base_process_interface.h"
#include <base_dispatch.h>
#include <base_reservation.h>
#include "common/base-srv/base_command_interface.h"
#include "compat/server/base_resource_scope_interface.h"
#include "compat/base/base_interactive_interface.h"
#include "compat/worker/nt_event_declarations_interface.h"
#include "compat/base/base_config_interface.h"
#include "compat/base/vdm_receipt_interface.h"
#include "ntsrv-exe/transport/worker_spawn.h"
#include "ntsrv-exe/transport/frontend_admission.h"
#include "common/protocol/frontend_lifecycle_interface.h"
#include <stdio.h>
#define NTSRV_EXE_SERVICE_OBSERVATION_MAX 1024u
DWORD ntsrv_exe_service_allocate_console(ntsrv_exe_base_service *,HANDLE *);
extern PCONSOLERECORD DOSHead;
extern RTL_CRITICAL_SECTION BaseSrvWOWCriticalSection;
extern RTL_CRITICAL_SECTION BaseSrvDOSCriticalSection;
typedef BOOL (WINAPI *ntsrv_exe_service_compare_handles)(HANDLE,HANDLE);
struct ntsrv_exe_base_service {
    compat_base_process_registry registry;
    ntsrv_exe_base_reservations *reservations;
    CRITICAL_SECTION lock;
    ntsrv_exe_service_compare_handles compare_handles;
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
    ntsrv_exe_base_empty_notify empty_notify;
    void *empty_notify_context;
    uint64_t management_epoch;
    uint64_t next_management_task;
    LIST_ENTRY observations;
    uint32_t observation_count;
    uint64_t next_observation;
};
typedef struct ntsrv_exe_frontend_association {
    uint64_t identity;
    uint64_t vm;
    DWORD owner_generation,owner_pid;
    BOOL embedded;
    ULONG references;
    struct ntsrv_exe_frontend_association *parent;
} ntsrv_exe_frontend_association;
typedef struct ntsrv_exe_frontend_instance {
    ntsrv_exe_base_connection *owner;
    LIST_ENTRY instance_link;
    common_frontend_key key;
    common_protocol_frontend_location location;
    BOOL registered,embedded;
    HANDLE console;
    ntsrv_exe_frontend_association *association;
    HANDLE capability,state_changed;
    BOOL closing,terminal_retire,close_draining,close_requested;
    struct ntsrv_exe_frontend_route *io_route;
    struct {
        uint64_t console_window;
        BOOL lease_registered,borrowed,idle;
        HANDLE restored;
        DWORD creator_generation;
        ntsrv_exe_base_connection *join_caller;
        DWORD join_nonce,join_pid;
        int join_decision;
        BOOL close_return_required,close_returned;
        HANDLE *console_member_watches;
        DWORD console_member_watch_count;
    } native;
} ntsrv_exe_frontend_instance;
DWORD ntsrv_exe_service_publish_frontend(ntsrv_exe_frontend_instance *);
ntsrv_exe_frontend_instance *ntsrv_exe_service_frontend_by_identity(ntsrv_exe_base_service *,uint64_t);
ntsrv_exe_frontend_instance *ntsrv_exe_service_frontend_by_capability(ntsrv_exe_base_service *,HANDLE);
BOOL ntsrv_exe_service_frontend_open(const ntsrv_exe_frontend_instance *);
BOOL ntsrv_exe_service_frontend_contains(const ntsrv_exe_frontend_association *,const ntsrv_exe_frontend_association *);
void ntsrv_exe_service_release_frontend_association(ntsrv_exe_frontend_association *);
struct ntsrv_exe_base_worker_watch;
DWORD ntsrv_exe_service_bind_frontend_watch(struct ntsrv_exe_base_worker_watch *,ntsrv_exe_frontend_instance *);
BOOL ntsrv_exe_service_drain_frontend(ntsrv_exe_frontend_instance *,BOOL);
ntsrv_exe_frontend_instance *ntsrv_exe_service_find_frontend(ntsrv_exe_base_connection *,const common_frontend_key *);
DWORD ntsrv_exe_service_refresh_instance_work(ntsrv_exe_frontend_instance *);
void ntsrv_exe_service_release_frontend_instances(ntsrv_exe_base_connection *);
void ntsrv_exe_service_reconcile_frontend_instances(ntsrv_exe_base_service *);
void ntsrv_exe_service_revoke_host_frontends(ntsrv_exe_base_connection *);
struct ntsrv_exe_base_connection {
    ntsrv_exe_base_service *service;
    CSR_PROCESS process;
    compat_base_broker_vdm_receipts streams;
    uint64_t reservation;
    ULONG task;
    ntsrv_exe_base_worker_kind reservation_kind;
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
    BOOL starting_native_text;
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
    ntsrv_exe_frontend_instance frontend;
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
    struct ntsrv_exe_base_win32_record *pending_win32record;
    DWORD next_win32record;
    LIST_ENTRY service_link;
};
typedef struct ntsrv_exe_base_win32_record {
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
    WCHAR image[NTSRV_EXE_BASE_WORKER_IMAGE_CHARS];
} ntsrv_exe_base_win32_record;
typedef struct ntsrv_exe_frontend_route {
    LIST_ENTRY link;
    ntsrv_exe_frontend_instance *root;
    HANDLE worker;
    HANDLE pipe;
    HANDLE ready;
    BOOL delivered;
    BOOL native_worker;
    DWORD request;
    BOOL io_requested,io_release_ordered,io_releasing,io_worker_closed,io_frontend_closed;
} ntsrv_exe_frontend_route;
typedef enum ntsrv_exe_base_worker_close_kind {
    NTSRV_EXE_WORKER_CLOSE_NONE,
    NTSRV_EXE_WORKER_CLOSE_WORKER,
    NTSRV_EXE_WORKER_CLOSE_CONSOLE
} ntsrv_exe_base_worker_close_kind;
typedef struct ntsrv_exe_base_worker_watch {
    LIST_ENTRY link;
    ntsrv_exe_base_service *service;
    CSR_PROCESS process;
    HANDLE wait;
    HANDLE console;
    BOOL wow;
    BOOL native_gui_launcher;
    uint64_t reservation;
    ntsrv_exe_base_worker_kind kind;
    DWORD native_launch_type,coverage;
    FILETIME started;
    LIST_ENTRY management_labels;
    LIST_ENTRY wow_task_closes;
    uint64_t last_dos_occurrence;
    ntsrv_exe_base_worker_close_kind close_kind;
    HANDLE shutdown;
    HANDLE console_close;
    HANDLE wow_task_close;
    ntsrv_exe_frontend_association *frontend_association;
    DWORD frontend_root_generation,frontend_root_pid;
} ntsrv_exe_base_worker_watch;
typedef struct ntsrv_exe_base_management_label {
    LIST_ENTRY link;
    PDOSRECORD record;
    HANDLE parent_wait;
    ULONG task;
    PWOWRECORD wow_record;
    uint64_t identity;
    BOOL wow_task_bound,taken;
    BOOL wow_task_close_requested;
    BOOL observation_exited;
    WCHAR image[NTSRV_EXE_BASE_WORKER_IMAGE_CHARS];
} ntsrv_exe_base_management_label;
typedef struct ntsrv_exe_base_wow_task_close {
    LIST_ENTRY link;
    uint64_t identity;
    ULONG task;
} ntsrv_exe_base_wow_task_close;
typedef struct ntsrv_exe_base_console_context {
    LIST_ENTRY link;
    ntsrv_exe_frontend_instance *root;
    HANDLE capability,console;
    DWORD worker_generation;
} ntsrv_exe_base_console_context;
typedef NTSTATUS (NTAPI *ntsrv_exe_service_query_object)(HANDLE,ULONG,PVOID,ULONG,PULONG);
void ntsrv_exe_service_signal_frontend_states(ntsrv_exe_base_service *service);
DWORD ntsrv_exe_service_refresh_frontend_work(ntsrv_exe_base_connection *root);
void ntsrv_exe_service_signal_worker_states(ntsrv_exe_base_service *service);
void ntsrv_exe_service_free_worker_watch(ntsrv_exe_base_worker_watch *watch);
VOID CALLBACK ntsrv_exe_service_worker_terminated(PVOID context,BOOLEAN fired);
void ntsrv_exe_service_delete_console_context(ntsrv_exe_base_console_context *context);
DWORD ntsrv_exe_service_acquire_console_context(ntsrv_exe_frontend_instance *root,HANDLE console,
    DWORD worker_generation,HANDLE *capability);
DWORD ntsrv_exe_service_prepare_parent_resume(ntsrv_exe_base_connection *caller,
    uint64_t root_identity,BOOL *native_parent);
void ntsrv_exe_service_release_console_identities(ntsrv_exe_base_connection *connection);
DWORD ntsrv_exe_service_copy_execution_console_members(ntsrv_exe_base_connection *destination,
    const ntsrv_exe_base_connection *source);
void ntsrv_exe_service_clear_pending_win32record(ntsrv_exe_base_connection *connection);
void ntsrv_exe_service_clear_win32records(ntsrv_exe_base_connection *connection);
BOOL ntsrv_exe_service_prune_gui_records(ntsrv_exe_base_service *service);
void ntsrv_exe_service_delete_frontend(ntsrv_exe_frontend_route *route);
void ntsrv_exe_service_depart_worker(ntsrv_exe_frontend_route *route);
void ntsrv_exe_service_clear_frontend_channel(ntsrv_exe_base_connection *connection);
void ntsrv_exe_service_clear_frontend(ntsrv_exe_base_connection *connection);
void ntsrv_exe_service_prune_cancelled_frontends(ntsrv_exe_base_service *service);
void ntsrv_exe_service_preserve_parent_results(ntsrv_exe_base_service *service,
    HANDLE console,BOOL wow,BOOL fail_pending);
void ntsrv_exe_service_resources_init(compat_server_base_resource_scope *scope,
    ntsrv_exe_base_connection *connection,DWORD role,BOOL select_resident);
void ntsrv_exe_service_abandon_launch(ntsrv_exe_base_connection *connection);
void ntsrv_exe_service_clear_management_labels(ntsrv_exe_base_worker_watch *watch);
void ntsrv_exe_service_capture_initial_management_labels(ntsrv_exe_base_worker_watch *watch);
void ntsrv_exe_service_retire_pending_wow_management_labels(ntsrv_exe_base_connection *, ULONG task);
void ntsrv_exe_service_capture_checked_management_label(ntsrv_exe_base_service *service,
    HANDLE console,const BASE_CHECKVDM_MSG *command,HANDLE parent);
ntsrv_exe_base_worker_watch *ntsrv_exe_service_find_worker_watch(ntsrv_exe_base_service *,DWORD generation);
uint64_t ntsrv_exe_service_worker_root(ntsrv_exe_base_connection *);
DWORD ntsrv_exe_service_bind_worker_root(ntsrv_exe_base_service *,HANDLE worker,
    ntsrv_exe_frontend_instance *root);
BOOL ntsrv_exe_service_root_has_worker(ntsrv_exe_base_connection *root);
DWORD ntsrv_exe_service_queue_native_command(ntsrv_exe_base_connection *connection,DWORD pid,
    DWORD generation,DWORD operation,HANDLE capability,const VDM_NATIVE *start);
DWORD ntsrv_exe_service_authorize_worker_io(ntsrv_exe_base_connection *worker,DWORD pid);
DWORD ntsrv_exe_service_take_native_command(ntsrv_exe_base_connection *root,DWORD pid,
    DWORD generation,VDM_NATIVE *start,
    HANDLE *caller_process,HANDLE *execution,HANDLE *frontend,DWORD *request,DWORD *caller_generation);
void ntsrv_exe_service_retire_completed_root(ntsrv_exe_base_connection *parent);
void ntsrv_exe_service_advance_terminal_root_retire(ntsrv_exe_base_service *service,uint64_t root_generation);
DWORD ntsrv_exe_service_bind_existing_console(ntsrv_exe_base_connection *connection);
void ntsrv_exe_service_observation_bind(ntsrv_exe_base_service *,DWORD,DWORD,HANDLE);
uint64_t ntsrv_exe_service_observation_direct_id(ntsrv_exe_base_service *,DWORD,DWORD);
void ntsrv_exe_service_observation_copy(ntsrv_exe_base_service *,DWORD,common_protocol_task_trace_node *,
    uint32_t *,uint32_t *);
void ntsrv_exe_service_observation_stop(ntsrv_exe_base_service *);
void ntsrv_exe_service_observation_prune(ntsrv_exe_base_service *);
void ntsrv_exe_service_observation_dos_forget(ntsrv_exe_base_service *,DWORD,uint64_t);
void ntsrv_exe_service_observation_dos_retire(ntsrv_exe_base_service *,DWORD);
DWORD ntsrv_exe_service_append_management(ntsrv_exe_base_worker_info **,uint32_t *,uint32_t *,
    const ntsrv_exe_base_worker_info *);
DWORD ntsrv_exe_service_observation_native_tree(ntsrv_exe_base_service *,ntsrv_exe_base_worker_info **,
    uint32_t *,uint32_t *);
uint64_t ntsrv_exe_service_dos_delivery_trace(ntsrv_exe_base_connection *);
DWORD ntsrv_exe_service_observation_dos_bind(ntsrv_exe_base_service *,DWORD,uint64_t,DWORD,PCWSTR);
typedef ntsrv_exe_base_service ntsrv_exe_service_t;
typedef ntsrv_exe_base_connection ntsrv_exe_peer_t;
typedef ntsrv_exe_frontend_instance ntsrv_exe_frontend_t;
typedef ntsrv_exe_base_worker_watch ntsrv_exe_watch_t;
DWORD ntsrv_exe_service_request_close(ntsrv_exe_watch_t *,BOOL);
void ntsrv_exe_service_detach_host(ntsrv_exe_peer_t *);
#define NTSRV_EXE_SERVICE_EACH_CONNECTION(p,s) \
    for (LIST_ENTRY *it_##p=(s)->connections.Flink; it_##p!=&(s)->connections && \
        ((p)=CONTAINING_RECORD(it_##p,ntsrv_exe_peer_t,service_link),1); it_##p=it_##p->Flink)
DWORD ntsrv_exe_service_dos_count(HANDLE);
DWORD ntsrv_exe_watch_claim(ntsrv_exe_peer_t *);
void ntsrv_exe_release_vdm(ntsrv_exe_peer_t *);
static __inline ntsrv_exe_peer_t *ntsrv_exe_service_connection_by_generation(ntsrv_exe_service_t *s,DWORD generation)
{
    ntsrv_exe_peer_t *p;
    NTSRV_EXE_SERVICE_EACH_CONNECTION(p,s)
        if (p->process.SequenceNumber==generation) return p;
    return NULL;
}
#endif
