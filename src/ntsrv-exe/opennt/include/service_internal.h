/* NTSRV-private project adaptation state. Not a wire/public ABI.
 * One instance owns all lists and the existing recursive service lock.
 * Public service entries retain their original locking; service_* helpers
 * retain caller-held lock contracts. No new lock, registry or scheduler.
 * srvvdm owns DOS/WOW lists and locks; acquire service lock before those locks.
 * Process watches hold their own process copies. Connection rundown joins
 * connection-owned watches outside the lock before freeing the connection.
 * Service Stop requires RPC calls/rundowns and worker watches drained. */
#ifndef NTSRV_SERVICE_INTERNAL_H
#define NTSRV_SERVICE_INTERNAL_H
#include <base_server.h>
#include "basesrv.h"
#include <base_service.h>
#include "compat/include/base_process.h"
#include <base_dispatch.h>
#include <base_reservation.h>
#include "common/base_srv/base_command.h"
#include "compat/include/base_resource_scope.h"
#include <base_interactive.h>
#include <nt_event_declarations.h>
#include <base_config.h>
#include "compat/include/vdm_receipt.h"
#include "ntsrv-exe/transport/worker_spawn.h"
#include "ntsrv-exe/transport/frontend_admission.h"
#include "common/codec/native_launch.h"
#include "common/protocol/frontend_lifecycle.h"
#include <stdio.h>
#define SERVICE_OBSERVATION_MAX 1024u
typedef NTSTATUS (*OPENNT_USER_TEST_TOKEN_FOR_INTERACTIVE)(HANDLE,PLUID);
extern OPENNT_USER_TEST_TOKEN_FOR_INTERACTIVE UserTestTokenForInteractive;
/* srvvdm.c owns these source-shaped lists and their lock objects.  They are
 * intentionally not re-declared in a public product ABI: this binding only
 * reads them while constructing a bounded management projection. */
extern NTSTATUS (NTAPI *BaseSrvUserResolveDesktopForWow)(PUNICODE_STRING);
extern BOOL (WINAPI *BaseSrvPostMessageA)(HWND,UINT,WPARAM,LPARAM);
extern BOOL (WINAPI *BaseSrvGetWindowThreadProcessId)(HWND,LPDWORD);
DWORD service_allocate_console(OPENNT_BASE_SERVICE *,HANDLE *);
extern PCONSOLERECORD DOSHead;
extern RTL_CRITICAL_SECTION BaseSrvWOWCriticalSection;
extern RTL_CRITICAL_SECTION BaseSrvDOSCriticalSection;
typedef BOOL (WINAPI *SERVICE_COMPARE_HANDLES)(HANDLE,HANDLE);

struct OPENNT_BASE_SERVICE {
    OPENNT_BASE_PROCESS_REGISTRY registry;
    OPENNT_BASE_RESERVATIONS *reservations;
    CRITICAL_SECTION lock;
    SERVICE_COMPARE_HANDLES compare_handles; /* Startup-checked host capability. */
    CONDITION_VARIABLE frontend_changed;
    ULONG next_console;
    ULONG next_wait_receipt;
    ULONG next_frontend_join;
    uint64_t next_frontend_instance;
    LIST_ENTRY frontend_instances;
    OPENNT_BASE_INTERACTIVE_SCOPE interactive;
    LIST_ENTRY connections;
    LIST_ENTRY retired_connections;
    LIST_ENTRY worker_watches;
    LIST_ENTRY frontend_routes;
    LIST_ENTRY console_contexts;
    LIST_ENTRY gui_records; /* Same direct record, independent of worker occupancy. */
    HANDLE frontend_lifetime_changed;
    OPENNT_BASE_EMPTY_NOTIFY empty_notify;
    void *empty_notify_context;
    uint64_t management_epoch;
    uint64_t next_management_task; /* Label admission identity, never scheduling. */
    LIST_ENTRY observations; /* Live/terminal-unconfirmed facts only, not tasks. */
    uint32_t observation_count;
    uint64_t next_observation;
};
/* The native frontend occupies one stable slot in its host.
 * This is frontend state, not a second process/connection. Routes borrow this
 * record until service_clear_frontend revokes them under the service lock. */
/* Reference-counted containment identity. Holds no process, task or scheduling
 * state. Watch/child references preserve ancestry after a host disconnects. */
typedef struct OPENNT_FRONTEND_ASSOCIATION {
    uint64_t identity;
    /* Immutable display identity survives endpoint removal with its watches. */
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
    common_frontend_location location;
    BOOL registered,embedded;
    HANDLE console; /* Broker discriminator for a VM task chain, not a host Console. */
    OPENNT_FRONTEND_ASSOCIATION *association;
    /* Capability is independent of command lifetime. state_changed is a
     * private auto-reset retirement wake, not an execution event. */
    HANDLE capability,retire,state_changed;
    /* Admission/close barriers, never task state. terminal_retire first
     * closes idle carriers through existing worker commands and real exit.
     * close_draining preserves the worker reset / Console return ordering. */
    BOOL closing,terminal_retire,close_draining,close_requested;
    struct OPENNT_FRONTEND_ROUTE *io_route; /* Borrowed under the service lock. */
    struct {
        /* HWND is an observation, not identity; zero remains a valid value.
         * lease_registered is the separate registration discriminator. */
        uint64_t console_window;
        BOOL lease_registered,borrowed,idle;
        HANDLE restored;
        DWORD creator_generation;
        OPENNT_BASE_CONNECTION *join_caller;
        DWORD join_nonce,join_pid;
        int join_decision;
        /* Management's return-to-Console acknowledgement is local to close;
         * it does not complete the launcher's return receipt. */
        BOOL close_return_required,close_returned;
        /* One-shot waits on initially authenticated external Console members
         * only wake lifecycle arbitration; they do not observe tasks. */
        HANDLE *console_member_watches;
        DWORD console_member_watch_count;
    } native;
} OPENNT_FRONTEND_INSTANCE;

/* All instance helpers require the existing service lock. */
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
    broker_vdm_receipts streams;
    uint64_t reservation;
    ULONG task;
    OPENNT_BASE_WORKER_KIND reservation_kind;
    HANDLE console;
    DWORD *console_members;
    HANDLE *console_member_processes; /* Pinned process identities, not task state. */
    DWORD console_member_count;
    /* A resident worker outlives its direct launcher. Retain the
     * authenticated frontend root's visible-Console identity separately
     * from the worker's own hidden Console membership. This is only a local
     * Console discriminator, never task or process authority. */
    DWORD *execution_console_members;
    HANDLE *execution_console_processes;
    DWORD execution_console_member_count;
    BOOL wow;
    BOOL retired;
    BOOL pending_creation;
    ULONG pending_vdm_binary; /* Original Check result, not caller-selected creation. */
    BOOL vdm_starting;
    BOOL registered_worker;
    BOOL native_worker;
    BOOL native_gui_launcher;
    DWORD native_request_type; /* Launcher admission; copied into each queued direct request. */
    DWORD selected_native_generation; /* Explicit launcher grant, not membership alone. */
    /* The original BaseSrvDupStandardHandles copies these caller streams
     * into the suspended worker during UpdateDOSEntry.  The standalone
     * broker temporarily owns receipt-backed duplicates until that point;
     * it must release them afterwards so a pipe reader can observe EOF. */
    uint32_t pending_standard_streams[3];
    HANDLE parent_wait; /* Borrowed from this connection's receipt table. */
    uint32_t parent_receipt,completed_receipt;
    DWORD completed_exit_code;
    BOOL dos_completion_read;
    DWORD execution_worker_generation; /* Authenticated inherited execution origin. */
    BOOL worker_failed;
    /* Only the original nonzero-DosSesId branch completes on real worker exit.
     * The broker transports that existing result; it does not synthesize a DOS
     * task event or add another task registry. Other branches keep srvvdm waits. */
    BOOL parent_is_worker_exit,vdm_exit_cancelled;
    HANDLE vdm_exit_watch,vdm_exit_process;
    HANDLE wow_start_event;
    BOOL wow_started;
    BOOL separate_wow_delivered; /* Original GetNext consumed the one-shot record. */
    OPENNT_FRONTEND_INSTANCE frontend; /* Existing native registration slot. */
    /* Startup reservation is owned by the launcher transaction, not by its
     * eventual frontend instance. Process-exit watches remain host-owned. */
    uint64_t frontend_reserved_window;
    BOOL frontend_reserved;
    HANDLE frontend_start_process; /* Borrowed during the active Start RPC. */
    HANDLE frontend_start_capability,frontend_start_retire,frontend_start_restored;
    HANDLE frontend_start_result; /* Start RPC owns event; never exported. */
    DWORD frontend_start_status;
    BOOL frontend_start_reported,frontend_starting;
    BOOL frontend_return_pending,frontend_return_complete; /* Launcher return receipt. */
    HANDLE frontend_exit_watch,frontend_exit_process;
    uint64_t retained_frontend_root; /* Authenticated association, not a task. */
    HANDLE worker_io_release; /* Auto-reset I/O instruction, not a task. */
    uint64_t frontend_request_root; /* Original pending command asks this root for I/O. */
    uint64_t frontend_channel_root; /* One pending direct launcher-to-root attachment. */
    HANDLE frontend_execution;
    BYTE *native_command_payload;
    DWORD native_command_bytes;
    BOOL native_command_pending;
    DWORD channel_worker_generation; /* Zero selects the retained frontend route. */
    HANDLE channel_frontend; /* Authenticated I/O association for worker delivery. */
    /* One Submit RPC owns the event until its scope is cleared under lock.
     * Result resources are owned here until moved to its typed RPC outputs. */
    HANDLE native_start_event,native_start_target,native_start_receipt;
    DWORD native_start_worker,native_start_request,native_start_status;
    BOOL native_start_reported;
    BOOL native_frontend_registered; /* Control registration, not root identity. */
    DWORD native_inflight;
    uint64_t native_activity_root;
    /* Project-owned native-text counterpart to BaseSrv's original DOSRECORD
     * projection.  The broker, not the native Console process list, owns
     * logical request depth and the active task label exposed to NTMON. */
    LIST_ENTRY win32records;
    struct OPENNT_BASE_WIN32RECORD *pending_win32record;
    DWORD next_win32record;
    LIST_ENTRY service_link;
    LIST_ENTRY retired_link;
};
typedef struct OPENNT_BASE_WIN32RECORD {
    LIST_ENTRY link;
    DWORD request;
    /* Bind only the admitted direct target's actual CreateProcess identity. */
    DWORD process_id;
    DWORD native_machine; /* Verified actual direct target, never worker width. */
    DWORD native_type; /* Immutable admitted type of this request, not the carrier's first target. */
    DWORD worker_generation; /* Retained when a GUI record leaves its carrier. */
    DWORD launcher_generation,exit_code,completion_error;
    BOOL completed;
    BOOL observation_exited; /* Display fact only; never a completion receipt. */
    BOOL gui;
    HANDLE gui_process,gui_wait; /* Query/wait-only observation reference; event-only watch. */
    HANDLE receipt; /* Signalled after NTVWM reports exit and I/O release. */
    DWORD io_error,io_flags; /* Final I/O precedes receipt under the service lock. */
    BOOL startup_delivered;
    WCHAR image[OPENNT_BASE_WORKER_IMAGE_CHARS];
} OPENNT_BASE_WIN32RECORD;
typedef struct OPENNT_FRONTEND_ROUTE {
    LIST_ENTRY link;
    OPENNT_FRONTEND_INSTANCE *root; /* Revoked before its owner is freed. */
    HANDLE worker;
    HANDLE pipe;
    HANDLE ready;
    BOOL delivered;
    BOOL native_worker; /* I/O route survives its native launcher, not its root. */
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
    DWORD native_launch_type; /* Copied from the claimed reservation. */
    FILETIME started;
    /* The original GetNextVDMCommand body frees VDMINFO immediately after
     * copying it to the worker.  These are labels keyed to surviving original
     * DOSRECORD identities.  They never model execution lifetime: srvvdm.c's
     * DOSRecord chain remains the sole source of task depth and state. */
    LIST_ENTRY management_labels;
    /* Targeted WOW termination is a broker-owned instruction queue.  Its
     * entries select a retained management label; they are not a second task
     * registry and never carry a native process/thread handle. */
    LIST_ENTRY wow_task_closes;
    uint64_t last_dos_occurrence; /* Ordered source replay watermark, not history. */
    OPENNT_BASE_WORKER_CLOSE_KIND close_kind;
    /* `shutdown` is worker close; `console_close` is Console-close. The
     * broker owns the command and the worker owns the semantic implementation. */
    HANDLE shutdown;
    HANDLE console_close;
    HANDLE wow_task_close;
    OPENNT_FRONTEND_ASSOCIATION *frontend_association;
    DWORD frontend_root_generation,frontend_root_pid; /* Native management projection only. */
} OPENNT_BASE_WORKER_WATCH;
typedef struct OPENNT_BASE_MANAGEMENT_LABEL {
    LIST_ENTRY link;
    PDOSRECORD record;
    HANDLE parent_wait;
    ULONG task;
    PWOWRECORD wow_record;
    uint64_t identity;
    /* The WOW worker has bound this service-issued identity to one live
     * original TD/HTASK pair.  Only then may a management row be deleted. */
    BOOL wow_task_bound;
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
    OPENNT_FRONTEND_INSTANCE *root; /* Borrowed under the service lock. */
    HANDLE capability,console;
    DWORD worker_generation; /* Origin only; not a task or lifetime owner. */
} OPENNT_BASE_CONSOLE_CONTEXT;
typedef NTSTATUS (NTAPI *SERVICE_QUERY_OBJECT)(HANDLE,ULONG,PVOID,ULONG,PULONG);

/* Finite internal linkage only; resource init/release transport original calls,
 * not DOS/WOW policy. Cross-module calls never acquire a second service state. */
void service_signal_frontend_states(OPENNT_BASE_SERVICE *service);
/* Service lock held; project frontend work notification only. */
DWORD service_refresh_frontend_work(OPENNT_BASE_CONNECTION *root);
void service_signal_worker_states(OPENNT_BASE_SERVICE *service);
/* Process-watch callback is cross-module even without a direct call. */
void service_free_worker_watch(OPENNT_BASE_WORKER_WATCH *watch);
VOID CALLBACK service_worker_terminated(PVOID context,BOOLEAN fired);
void service_delete_console_context(OPENNT_BASE_CONSOLE_CONTEXT *context);
DWORD service_acquire_console_context(OPENNT_FRONTEND_INSTANCE *root,HANDLE console,
    DWORD worker_generation,HANDLE *capability);
DWORD service_prepare_parent_resume(OPENNT_BASE_CONNECTION *caller,
    uint64_t root_identity,BOOL *native_parent);
BOOL service_root_console_matches(OPENNT_BASE_CONNECTION *root,HANDLE console);
void service_release_console_identities(OPENNT_BASE_CONNECTION *connection);
DWORD service_copy_execution_console_members(OPENNT_BASE_CONNECTION *destination,
    const OPENNT_BASE_CONNECTION *source);
void service_clear_pending_win32record(OPENNT_BASE_CONNECTION *connection);
void service_clear_win32records(OPENNT_BASE_CONNECTION *connection);
void service_release_launcher_results(OPENNT_BASE_SERVICE *service,DWORD generation);
BOOL service_prune_gui_records(OPENNT_BASE_SERVICE *service); /* Service lock held. */
void service_delete_frontend(OPENNT_FRONTEND_ROUTE *route);
void service_clear_frontend_channel(OPENNT_BASE_CONNECTION *connection);
void service_clear_frontend(OPENNT_BASE_CONNECTION *connection);
void service_prune_cancelled_frontends(OPENNT_BASE_SERVICE *service);
void service_preserve_parent_results(OPENNT_BASE_SERVICE *service,
    HANDLE console,BOOL wow,BOOL fail_pending);
void service_resources_init(OPENNT_BASE_RESOURCE_SCOPE *scope,
    OPENNT_BASE_CONNECTION *connection,DWORD role,BOOL select_resident);
void service_abandon_launch(OPENNT_BASE_CONNECTION *connection);
void service_clear_management_labels(OPENNT_BASE_WORKER_WATCH *watch);
void service_capture_initial_management_labels(OPENNT_BASE_WORKER_WATCH *watch);
void service_capture_wow_management_labels(OPENNT_BASE_CONNECTION *);
void service_retire_pending_wow_management_labels(OPENNT_BASE_CONNECTION *, ULONG task);
void service_capture_checked_management_label(OPENNT_BASE_SERVICE *service,
    HANDLE console,const BASE_CHECKVDM_MSG *command);
/* Caller holds service lock; capture only an already authenticated binding. */
OPENNT_BASE_WORKER_WATCH *service_find_worker_watch(OPENNT_BASE_SERVICE *,DWORD generation);
uint64_t service_worker_root(OPENNT_BASE_CONNECTION *);
DWORD service_bind_worker_root(OPENNT_BASE_SERVICE *,HANDLE worker,
    OPENNT_FRONTEND_INSTANCE *root);
BOOL service_root_has_worker(OPENNT_BASE_CONNECTION *root);
DWORD service_queue_native_command(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,DWORD operation,HANDLE capability,const WCHAR image[OPENNT_BASE_WORKER_IMAGE_CHARS],
    DWORD bytes,const BYTE *payload);
DWORD service_authorize_worker_io(OPENNT_BASE_CONNECTION *worker,DWORD pid);
DWORD service_take_native_command(OPENNT_BASE_CONNECTION *root,DWORD pid,
    DWORD generation,DWORD capacity,BYTE *payload,DWORD *bytes,
    HANDLE *caller_process,HANDLE *execution,HANDLE *frontend,DWORD *request,DWORD *caller_generation);
void service_retire_completed_root(OPENNT_BASE_CONNECTION *parent);
/* Service lock held after a worker watch is removed. */
void service_advance_terminal_root_retire(OPENNT_BASE_SERVICE *service,uint64_t root_generation);
DWORD service_bind_existing_console(OPENNT_BASE_CONNECTION *connection);
/* Policy-owner time inputs; production callers pass GetTickCount64 through
 * the public wrappers. No mutable clock or runtime timeout override. */
/* Existing service lock protects facts. Stop joins waits outside that lock
 * after transport has quiesced; observation never contributes to IsEmpty. */
void service_observation_bind(OPENNT_BASE_SERVICE *,DWORD,DWORD,HANDLE);
uint64_t service_observation_direct_id(OPENNT_BASE_SERVICE *,DWORD,DWORD);
void service_observation_copy(OPENNT_BASE_SERVICE *,DWORD,common_task_trace_node *,
    uint32_t *,uint32_t *);
void service_observation_stop(OPENNT_BASE_SERVICE *);
void service_observation_prune(OPENNT_BASE_SERVICE *); /* Service lock held. */
void service_observation_dos_forget(OPENNT_BASE_SERVICE *,DWORD,uint64_t);
void service_observation_dos_retire(OPENNT_BASE_SERVICE *,DWORD);
DWORD service_append_management(OPENNT_BASE_WORKER_INFO **,uint32_t *,uint32_t *,
    const OPENNT_BASE_WORKER_INFO *);
DWORD service_observation_native_tree(OPENNT_BASE_SERVICE *,OPENNT_BASE_WORKER_INFO **,
    uint32_t *,uint32_t *);
BOOL service_observation_native_direct(OPENNT_BASE_SERVICE *,DWORD,DWORD);
uint64_t service_dos_delivery_trace(OPENNT_BASE_CONNECTION *);
DWORD service_observation_dos_bind(OPENNT_BASE_SERVICE *,DWORD,uint64_t,DWORD,PCWSTR);
#endif
