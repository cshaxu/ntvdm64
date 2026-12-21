#include "compat/include/mvdm_vm_command_entry.h"
#include "compat/include/mvdm_softpc_event_thread.h"
#include "compat/include/mvdm_softpc_worker_exit.h"
#include "compat/include/mvdm_vm_continuation_store.h"
#include "compat/include/wow_startup_report.h"

mvdm_softpc_terminal_events mvdm_softpc_input_terminal_events;
mvdm_vm_rundown *mvdm_softpc_exit_rundown;
static const mvdm_worker_hooks *hooks;

void mvdm_softpc_bind_control(const mvdm_worker_hooks *provider)
{
    hooks=provider;
}
DWORD mvdm_softpc_request_console_exit(void)
{
    return hooks ? hooks->request_close() : ERROR_INVALID_STATE;
}
DWORD WINAPI NtvdmReportWowStartup(ULONG request,USHORT task,BOOL bind)
{
    return hooks ? hooks->wow_startup(request,task,bind) : ERROR_INVALID_STATE;
}

DWORD mvdm_softpc_wait_terminal(DWORD wait)
{
    mvdm_softpc_terminal_events *e=&mvdm_softpc_input_terminal_events;
    HANDLE handles[]={e->server,e->worker_close,e->console_close};
    return WaitForMultipleObjects(e->console_close?3:2,handles,FALSE,wait);
}
BOOL ntvdm_worker_lifecycle_input_terminal(void)
{
    DWORD last=GetLastError();
    BOOL done=mvdm_softpc_input_terminal_events.server && mvdm_softpc_wait_terminal(0)<=WAIT_OBJECT_0+2;
    SetLastError(last);
    return done;
}
DWORD WINAPI NtvdmAuthorizeExit(DWORD status)
{
    return hooks ? hooks->authorize(status) : status;
}
void ntvdm_worker_lifecycle_authorize_exit(void)
{
    NtvdmAuthorizeExit(0);
    if(!hooks)return;
    if(mvdm_softpc_exit_rundown){
        if(mvdm_vm_rundown_close(mvdm_softpc_exit_rundown,TRUE))RaiseFailFastException(NULL,NULL,0);
        mvdm_vm_ingress_reset();
    }
    if(hooks->close_frontends())RaiseFailFastException(NULL,NULL,0);
}
