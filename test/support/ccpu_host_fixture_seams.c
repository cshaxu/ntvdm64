/*
 * Focused CPU/host fixtures deliberately link their own test main instead of
 * the product entry.  These are asserted-unreached forms of the original
 * BaseClient process APIs: a fixture traversal into one terminates with a
 * defined failure instead of selecting a second worker or inventing service
 * policy.  `nt_mem` also queries the original process environment during SAS
 * setup, where absent configuration is the source-default behavior.
 */
#include <windows.h>
#include <vdmapi.h>
#include "common/base-srv/base_rpc_client_interface.h"
#include "compat/vm/mvdm_vm_bridge_interface.h"
#include "compat/vm/mvdm_vm_ingress_interface.h"

/* CPU-only fixtures cannot reach a broker or frontend. Keep new adapter
 * imports fail-closed, just like ExitVDM below; do not connect real products. */
static DWORD unexpected_broker(void)
{
    ExitProcess(ERROR_CALL_NOT_IMPLEMENTED);
    return ERROR_CALL_NOT_IMPLEMENTED;
}
/* BOP decoding/dispatch now uses the production bridge. CPU-only cases can
 * verify side-effect-free protocol responses; broker/frontend leaves below
 * still reject any unexpected product orchestration. */
DWORD common_base_srv_client_connect_current(void) { return unexpected_broker(); }
DWORD common_base_srv_connect_execution(DWORD milliseconds) { (void)milliseconds; return unexpected_broker(); }
DWORD common_base_srv_client_watch_broker(void (*lost)(void *),void *context)
{ (void)lost;(void)context;return unexpected_broker(); }
void common_base_srv_client_stop_broker_watch(void) { }
void common_base_srv_client_disconnect_current(void) { (void)unexpected_broker(); }
DWORD common_base_srv_client_worker_io_transition(DWORD action)
{ (void)action; return unexpected_broker(); }
DWORD common_base_srv_client_worker_frontend_capability(HANDLE *value)
{ (void)value; return unexpected_broker(); }
DWORD common_base_srv_client_acquire_console_context(HANDLE frontend, HANDLE *value)
{ (void)frontend; (void)value; return unexpected_broker(); }
DWORD common_base_srv_client_worker_shutdown_event(HANDLE *value)
{ (void)value; return unexpected_broker(); }
DWORD common_base_srv_client_worker_io_checkpoint(DWORD reason, DWORD request,
    DWORD *decision)
{ (void)reason; (void)request; (void)decision; return unexpected_broker(); }
DWORD common_base_srv_client_wait_frontend(HANDLE *pipe, HANDLE *frontend,
    DWORD *generation, HANDLE *ready)
{ (void)pipe; (void)frontend; (void)generation; (void)ready; return unexpected_broker(); }
void common_base_srv_client_set_command_binding(common_base_srv_console_activate ready,
    struct compat_console_activation *context)
{ (void)ready; (void)context; (void)unexpected_broker(); }

VOID APIENTRY ExitVDM(BOOL is_wow, ULONG wow_task)
{
    (void)is_wow;
    (void)wow_task;
    ExitProcess(ERROR_CALL_NOT_IMPLEMENTED);
}

BOOL APIENTRY GetNextVDMCommand(PVDMINFO info)
{
    (void)info;
    SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
    return FALSE;
}

BOOL APIENTRY SetVDMCurrentDirectories(ULONG bytes, LPSTR directories)
{
    (void)bytes;
    (void)directories;
    SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
    return FALSE;
}

char * __cdecl mvdm_host_getenv(const char *name)
{
    (void)name;
    return NULL;
}
