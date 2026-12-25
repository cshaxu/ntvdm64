#include "compat/vm/mvdm_vm_application_interface.h"
#include "compat/include/mvdm_softpc_worker_exit.h"
#include "compat/include/mvdm_softpc_event_thread.h"
#include "compat/vm/mvdm_vm_command_entry_interface.h"
#include "compat/wow/wow_startup_report_interface.h"

compat_vm_rundown *compat_worker_exit_rundown;
compat_worker_terminal_events compat_worker_input_terminal_events;
static const compat_worker_hooks *compat_worker_control;
void compat_worker_bind_control(const compat_worker_hooks *ops){compat_worker_control=ops;}
DWORD mvdm_softpc_request_console_exit(void){return compat_worker_control?compat_worker_control->request_close():ERROR_INVALID_STATE;}
DWORD WINAPI NtvdmAuthorizeExit(DWORD code){return compat_worker_control?compat_worker_control->authorize(code):code;}
DWORD WINAPI NtvdmReportWowStartup(ULONG id,USHORT task,BOOL attach){
    return compat_worker_control?compat_worker_control->wow_startup(id,task,attach):ERROR_INVALID_STATE;
}
DWORD compat_worker_wait_terminal(DWORD ms){
    compat_worker_terminal_events term=compat_worker_input_terminal_events;
    HANDLE stop[]={term.server,term.worker_close,term.console_close};
    return WaitForMultipleObjects(term.console_close?3:2,stop,FALSE,ms);
}
BOOL ntvdm_worker_lifecycle_input_terminal(void){
    if(!compat_worker_input_terminal_events.server)return FALSE;
    DWORD saved=GetLastError(),state=compat_worker_wait_terminal(0);
    SetLastError(saved);
    return state<WAIT_OBJECT_0+3;
}
void ntvdm_worker_lifecycle_authorize_exit(void)
{
    NtvdmAuthorizeExit(0);
    if(!compat_worker_control || !compat_worker_exit_rundown)return;
    if(compat_vm_rundown_close(compat_worker_exit_rundown))RaiseFailFastException(NULL,NULL,0);
    compat_vm_ingress_reset();
}
