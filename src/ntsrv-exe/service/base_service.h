#ifndef NTSRV_EXE_BASE_SERVICE_H
#define NTSRV_EXE_BASE_SERVICE_H
#include <windows.h>
#include <stdint.h>
#include "common/protocol/frontend_instance_interface.h"
#include "common/protocol/management_interface.h"
#include "common/protocol/frontend_protocol_interface.h"
#include "common/protocol/task_trace_interface.h"
#include "common/protocol/vdm_protocol_interface.h"
#include "common/protocol/native_launch_type_interface.h"
#include "common/codec/native_launch_interface.h"
typedef struct ntsrv_exe_base_service ntsrv_exe_base_service;
typedef struct ntsrv_exe_base_connection ntsrv_exe_base_connection;
DWORD ntsrv_exe_base_service_observe_dos_event(ntsrv_exe_base_connection *,DWORD,DWORD,
    const common_dos_observation *,BOOL);
DWORD ntsrv_exe_base_service_worker_io_transition(ntsrv_exe_base_connection *,DWORD,DWORD,DWORD);
DWORD ntsrv_exe_base_service_worker_io_checkpoint(ntsrv_exe_base_connection *,DWORD,DWORD,DWORD,DWORD,DWORD *);
DWORD ntsrv_exe_base_service_start_native_worker(ntsrv_exe_base_connection *,DWORD,DWORD,DWORD native_type,HANDLE *);
DWORD ntsrv_exe_base_service_submit_native_request(ntsrv_exe_base_connection *,DWORD,DWORD,DWORD,HANDLE,
    VDM_NATIVE *,HANDLE *,HANDLE *,DWORD *);
DWORD ntsrv_exe_base_service_finish_native_request(ntsrv_exe_base_connection *,DWORD,DWORD,DWORD,DWORD *,DWORD *);
typedef void (WINAPI *ntsrv_exe_base_empty_notify)(void *);
#define NTSRV_EXE_BASE_WORKER_IMAGE_CHARS 260u
typedef DTASKMGR_KEY ntsrv_exe_base_management_key;
typedef DTASKMGR_WORKER ntsrv_exe_base_worker_info;
ntsrv_exe_base_service *ntsrv_exe_base_service_start(void);
BOOL ntsrv_exe_base_service_stop(ntsrv_exe_base_service *);
BOOL ntsrv_exe_base_service_configure_empty_notify(ntsrv_exe_base_service *,ntsrv_exe_base_empty_notify,void *);
BOOL ntsrv_exe_base_service_is_empty(ntsrv_exe_base_service *);
HANDLE ntsrv_exe_base_service_frontend_lifetime_changed(ntsrv_exe_base_service *);
DWORD ntsrv_exe_base_service_request_participant_exit(ntsrv_exe_base_connection *,DWORD,DWORD,DWORD);
DWORD ntsrv_exe_base_service_worker_io_release_event(ntsrv_exe_base_connection *,DWORD,DWORD,HANDLE *);
DWORD ntsrv_exe_base_service_reconcile_frontends(ntsrv_exe_base_service *);
DWORD ntsrv_exe_base_service_snapshot_copy(ntsrv_exe_base_service *,uint64_t *epoch,
    ntsrv_exe_base_worker_info **entries,uint32_t *count);
DWORD ntsrv_exe_base_service_task_trace(ntsrv_exe_base_service *,
    const ntsrv_exe_base_management_key *,uint32_t *coverage,
    common_protocol_task_trace_node **entries,uint32_t *count);
DWORD ntsrv_exe_base_service_observe_native_creation(ntsrv_exe_base_service *,HANDLE reporter,
    HANDLE child,DWORD creation_flags);
DWORD ntsrv_exe_base_service_close_management_node(ntsrv_exe_base_service *,
    const ntsrv_exe_base_management_key *);
DWORD ntsrv_exe_base_service_connect(ntsrv_exe_base_service *,HANDLE,ntsrv_exe_base_connection **,DWORD *);
DWORD ntsrv_exe_base_service_connection_controls(ntsrv_exe_base_connection *,DWORD,DWORD,HANDLE *,HANDLE *,HANDLE *);
DWORD ntsrv_exe_base_service_bind_wow_task(ntsrv_exe_base_connection *,DWORD,DWORD,ULONG,USHORT,uint64_t *);
DWORD ntsrv_exe_base_service_retire_wow_task(ntsrv_exe_base_connection *,DWORD,DWORD,uint64_t);
DWORD ntsrv_exe_base_service_take_wow_task_close(ntsrv_exe_base_connection *,DWORD,DWORD,uint64_t *);
DWORD ntsrv_exe_base_service_fail_wow_task_close(ntsrv_exe_base_connection *,DWORD,DWORD,uint64_t);
DWORD ntsrv_exe_base_service_report_console_members(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,DWORD count,const DWORD *members);
DWORD ntsrv_exe_base_service_create_native_reservation(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,DWORD native_type,uint64_t *reservation);
DWORD ntsrv_exe_base_service_select_native_worker(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,HANDLE *worker);
DWORD ntsrv_exe_base_service_disconnect(ntsrv_exe_base_connection *);
BOOL ntsrv_exe_base_service_peer(ntsrv_exe_base_connection *,DWORD pid,DWORD generation);
DWORD ntsrv_exe_base_service_retain_peer(ntsrv_exe_base_connection *,DWORD pid,DWORD generation,HANDLE *);
DWORD ntsrv_exe_base_service_start_frontend(ntsrv_exe_base_connection *,DWORD,DWORD,
    uint64_t,BOOL,HANDLE *,HANDLE *,HANDLE *);
DWORD ntsrv_exe_base_service_wait_frontend_console_restored(ntsrv_exe_base_connection *,DWORD,DWORD);
DWORD ntsrv_exe_base_service_frontend_console_restored(ntsrv_exe_base_connection *,DWORD,DWORD);
DWORD ntsrv_exe_base_service_frontend_close_quiesced(ntsrv_exe_base_connection *,DWORD,DWORD);
DWORD ntsrv_exe_base_service_frontend_startup_result(ntsrv_exe_base_connection *,DWORD,DWORD,HANDLE,DWORD);
DWORD ntsrv_exe_base_service_register_frontend_root(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,HANDLE capability,common_frontend_key *,HANDLE *);
DWORD ntsrv_exe_base_service_acquire_frontend_root(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,uint64_t console_window,DWORD *create_root,HANDLE *root,
    HANDLE *capability,HANDLE *restored);
DWORD ntsrv_exe_base_service_cancel_frontend_root_reservation(ntsrv_exe_base_connection *,DWORD pid,DWORD generation);
DWORD ntsrv_exe_base_service_register_frontend_lease(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,uint64_t console_window,DWORD creator_pid,BOOL borrowed,
    HANDLE restored);
DWORD ntsrv_exe_base_service_frontend_join_candidate(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,DWORD *nonce,DWORD *candidate_pid);
DWORD ntsrv_exe_base_service_frontend_join_decision(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,DWORD nonce,BOOL same_console);
DWORD ntsrv_exe_base_service_frontend_lease_ready(ntsrv_exe_base_connection *,DWORD pid,DWORD generation);
DWORD ntsrv_exe_base_service_join_frontend(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,HANDLE capability,HANDLE execution,HANDLE *root,DWORD *root_generation);
DWORD ntsrv_exe_base_service_register_native_backend(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,HANDLE frontend);
DWORD ntsrv_exe_base_service_complete_native_request(ntsrv_exe_base_connection *,DWORD pid,DWORD generation,
    DWORD request,DWORD exit_code,DWORD io_error,DWORD io_flags);
DWORD ntsrv_exe_base_service_bind_native_target(ntsrv_exe_base_connection *,DWORD pid,DWORD generation,
    DWORD request,HANDLE target,HANDLE receipt);
DWORD ntsrv_exe_base_service_acquire_console_context(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,HANDLE frontend,HANDLE *capability);
DWORD ntsrv_exe_base_service_worker_frontend_capability(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,HANDLE *capability);
DWORD ntsrv_exe_base_service_get_next_native_command(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,VDM_NATIVE *start,HANDLE *caller_process,HANDLE *execution,HANDLE *frontend,DWORD *request,DWORD *caller_generation);
DWORD ntsrv_exe_base_service_native_startup_result(ntsrv_exe_base_connection *,DWORD pid,DWORD generation,
    DWORD caller_generation,DWORD request,DWORD status,HANDLE target,HANDLE receipt);
DWORD ntsrv_exe_base_service_request_frontend(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,HANDLE capability);
DWORD ntsrv_exe_base_service_frontend_usage(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,DWORD *pending,DWORD *tasks);
DWORD ntsrv_exe_base_service_retire_workerless_frontend(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,DWORD *retired);
DWORD ntsrv_exe_base_service_retain_command_worker(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,HANDLE *worker);
DWORD ntsrv_exe_base_service_retain_native_command_worker(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,HANDLE *worker);
DWORD ntsrv_exe_base_service_attach_frontend(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,HANDLE pipe,HANDLE ready);
DWORD ntsrv_exe_base_service_take_frontend(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,HANDLE *pipe,HANDLE *frontend,DWORD *frontend_generation,HANDLE *ready);
DWORD ntsrv_exe_base_service_wait_frontend(ntsrv_exe_base_connection *,DWORD pid,
    DWORD generation,HANDLE *pipe,HANDLE *frontend,DWORD *frontend_generation,HANDLE *ready);
DWORD ntsrv_exe_base_service_first(ntsrv_exe_base_connection *,DWORD pid,DWORD generation,DWORD *);
DWORD ntsrv_exe_base_service_register_wow_exec(ntsrv_exe_base_connection *,DWORD pid,DWORD generation,DWORD window);
DWORD ntsrv_exe_base_service_wow_started(ntsrv_exe_base_connection *,DWORD pid,DWORD generation,ULONG task);
DWORD ntsrv_exe_base_service_wow_startup(ntsrv_exe_base_connection *,DWORD pid,DWORD generation,
    DWORD parent_receipt,HANDLE *event,BOOL *started);
DWORD ntsrv_exe_base_service_create_reservation(ntsrv_exe_base_connection *,DWORD pid,DWORD generation,
    ULONG task,uint64_t *reservation);
DWORD ntsrv_exe_base_service_prepare_worker(ntsrv_exe_base_connection *,DWORD pid,DWORD generation,
    uint64_t reservation,HANDLE worker);
DWORD ntsrv_exe_base_service_release_reservation(ntsrv_exe_base_connection *,DWORD pid,DWORD generation,
    uint64_t reservation);
BOOL ntsrv_exe_base_service_worker_reservation(ntsrv_exe_base_connection *,uint64_t *reservation,
    ULONG *task,HANDLE *console);
DWORD ntsrv_exe_base_service_check(ntsrv_exe_base_connection *,DWORD pid,DWORD generation,
    VDM_CHECK *input,HANDLE *streams,VDM_CHECK_RESULT *output,HANDLE *parent_event,uint32_t *parent_receipt);
DWORD ntsrv_exe_base_service_update(ntsrv_exe_base_connection *,DWORD pid,DWORD generation,
    DWORD binary,DWORD task,WORD undo_state,HANDLE *parent_event,uint32_t *parent_receipt);
DWORD ntsrv_exe_base_service_exit_code(ntsrv_exe_base_connection *,DWORD pid,DWORD generation,
    uint32_t parent_receipt,DWORD *exit_code);
DWORD ntsrv_exe_base_service_reenter(ntsrv_exe_base_connection *,DWORD pid,DWORD generation,
    uint32_t increment);
DWORD ntsrv_exe_base_service_get(ntsrv_exe_base_connection *,DWORD pid,DWORD generation,
    VDM_GET *input,VDM_GET_RESULT *output,HANDLE *wait_event,
    HANDLE standard[3],ULONG *standard_count);
DWORD ntsrv_exe_base_service_exit(ntsrv_exe_base_connection *,DWORD pid,DWORD generation,
    BOOL is_wow,ULONG wow_task,BOOL *close_worker_wait);
DWORD ntsrv_exe_base_service_start_vdm_worker(ntsrv_exe_base_connection *,DWORD,DWORD,
    DWORD,const WCHAR *,DWORD,HANDLE,HANDLE *,HANDLE *,DWORD *);
DWORD ntsrv_exe_base_service_register_embedded_frontend(ntsrv_exe_base_connection *,DWORD,DWORD,
    const common_protocol_frontend_location *,common_frontend_key *,HANDLE *,HANDLE *);
DWORD ntsrv_exe_base_service_validate_native_frontend(ntsrv_exe_base_connection *,DWORD,DWORD,const common_frontend_key *);
DWORD ntsrv_exe_base_service_frontend_io_disconnected_instance(ntsrv_exe_base_connection *connection,DWORD pid,
    DWORD generation,const common_frontend_key *key);
DWORD ntsrv_exe_base_service_frontend_request_instance(ntsrv_exe_base_connection *connection,DWORD pid,
    DWORD generation,const common_frontend_key *key,DWORD *request,HANDLE *worker);
DWORD ntsrv_exe_base_service_attach_frontend_request_instance(ntsrv_exe_base_connection *connection,DWORD pid,
    DWORD generation,const common_frontend_key *key,DWORD request,HANDLE pipe,HANDLE ready);
DWORD ntsrv_exe_base_service_close_frontend_instance(ntsrv_exe_base_connection *,DWORD,DWORD,const common_frontend_key *);
DWORD ntsrv_exe_base_service_retire_frontend_instance(ntsrv_exe_base_connection *,DWORD,DWORD,const common_frontend_key *,DWORD *);
DWORD ntsrv_exe_base_service_unregister_frontend_instance(ntsrv_exe_base_connection *,DWORD,DWORD,const common_frontend_key *);
#endif
