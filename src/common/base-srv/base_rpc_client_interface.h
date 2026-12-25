#pragma once
#include <windows.h>
#include "common/protocol/vdm_protocol_interface.h"
#include "common/protocol/native_launch_type_interface.h"

DWORD common_base_srv_client_connect_current(void);
DWORD common_base_srv_client_connect_current_timeout(DWORD milliseconds);
DWORD common_base_srv_connect_execution(DWORD milliseconds);
void common_base_srv_client_disconnect_current(void);
DWORD common_base_srv_client_failure(DWORD status);
DWORD common_base_srv_client_broker_process(HANDLE *owned);
DWORD common_base_srv_client_worker_shutdown_event(HANDLE *owned);
/* The caller borrows these handles until disconnect. Stop drains the callback. */
DWORD common_base_srv_client_worker_controls(HANDLE *server,HANDLE *shutdown,HANDLE *console,HANDLE *wow);
DWORD common_base_srv_client_watch_broker(void (*lost)(void *),void *state);
void common_base_srv_client_stop_broker_watch(void);
DWORD common_base_srv_client_request_participant_exit(void);
DWORD common_base_srv_client_request_console_exit(void);

DWORD common_base_srv_client_start_frontend(uint64_t window,BOOL borrowed,HANDLE *root,HANDLE *capability,HANDLE *restored);
DWORD common_base_srv_client_wait_frontend_console_restored(void);
DWORD common_base_srv_client_report_current_console_members(void);
DWORD common_base_srv_client_request_frontend(HANDLE capability);
DWORD common_base_srv_client_join_frontend(HANDLE frontend,HANDLE execution,HANDLE *root,DWORD *generation);
DWORD common_base_srv_client_acquire_console_context(HANDLE frontend,HANDLE *capability);
DWORD common_base_srv_client_worker_frontend_capability(HANDLE *capability);
DWORD common_base_srv_client_wait_frontend(HANDLE *pipe,HANDLE *frontend,DWORD *generation,HANDLE *ready);
DWORD common_base_srv_client_worker_io_transition(DWORD action);
DWORD common_base_srv_client_worker_io_checkpoint(DWORD reason,DWORD request,DWORD *decision);

DWORD common_base_srv_client_start_native_worker(DWORD type,HANDLE *worker);
DWORD common_base_srv_client_submit_native_request(DWORD,HANDLE,VDM_NATIVE *,HANDLE *,HANDLE *,DWORD *);
DWORD common_base_srv_client_finish_native_request(DWORD request,DWORD *exit_code,DWORD *completed);
DWORD common_base_srv_client_open_native_backend(HANDLE *release);
DWORD common_base_srv_client_register_native_backend(HANDLE frontend);
DWORD common_base_srv_client_bind_native_target(DWORD request,HANDLE target,HANDLE receipt);
DWORD common_base_srv_client_get_next_native_command(VDM_NATIVE *,HANDLE *,HANDLE *,HANDLE *,DWORD *,DWORD *);
DWORD common_base_srv_client_native_startup_result(DWORD generation,DWORD request,DWORD status,HANDLE target,HANDLE receipt);
DWORD common_base_srv_client_complete_native_request(DWORD request,DWORD exit_code,DWORD io_error,DWORD flags);

struct compat_console_activation;
typedef DWORD (*common_base_srv_console_activate)(struct compat_console_activation *,BOOL);
void common_base_srv_client_set_command_binding(common_base_srv_console_activate,struct compat_console_activation *);
DWORD common_base_srv_client_start_vdm_worker(PCWSTR environment,DWORD characters,DWORD show,HANDLE frontend,HANDLE *worker,HANDLE *parent);
DWORD common_base_srv_client_observe_dos_event(const common_dos_observation *,BOOL,HANDLE);
DWORD common_base_srv_client_wow_startup(HANDLE parent,HANDLE *event,BOOL *started);
DWORD WINAPI common_base_srv_client_wow_started(ULONG task);
DWORD WINAPI common_base_srv_client_bind_wow_task(ULONG task,USHORT htask,uint64_t *identity);
DWORD WINAPI common_base_srv_client_retire_wow_task(uint64_t identity);
DWORD WINAPI common_base_srv_client_find_wow_task(uint64_t identity,USHORT *htask);
DWORD common_base_srv_client_take_wow_task_close(uint64_t *identity);
DWORD WINAPI common_base_srv_client_fail_wow_task_close(uint64_t identity);
