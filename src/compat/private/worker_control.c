#include "compat/include/mvdm_vm_application.h"
#include "compat/include/mvdm_softpc_worker_exit.h"
#include "compat/include/mvdm_softpc_event_thread.h"
#include "compat/include/mvdm_vm_command_entry.h"
#include "compat/include/wow_startup_report.h"

mvdm_vm_rundown *mvdm_softpc_exit_rundown;
mvdm_softpc_terminal_events mvdm_softpc_input_terminal_events;
static const mvdm_worker_hooks *control;
void mvdm_softpc_bind_control(const mvdm_worker_hooks *ops){control=ops;}
DWORD mvdm_softpc_request_console_exit(void){return control?control->request_close():ERROR_INVALID_STATE;}
DWORD WINAPI NtvdmAuthorizeExit(DWORD code){return control?control->authorize(code):code;}
DWORD WINAPI NtvdmReportWowStartup(ULONG id,USHORT task,BOOL attach){
    return control?control->wow_startup(id,task,attach):ERROR_INVALID_STATE;
}
DWORD mvdm_softpc_wait_terminal(DWORD ms){
    mvdm_softpc_terminal_events term=mvdm_softpc_input_terminal_events;
    HANDLE stop[]={term.server,term.worker_close,term.console_close};
    return WaitForMultipleObjects(term.console_close?3:2,stop,FALSE,ms);
}
BOOL ntvdm_worker_lifecycle_input_terminal(void){
    if(!mvdm_softpc_input_terminal_events.server)return FALSE;
    DWORD saved=GetLastError(),state=mvdm_softpc_wait_terminal(0);
    SetLastError(saved);
    return state<WAIT_OBJECT_0+3;
}
void ntvdm_worker_lifecycle_authorize_exit(void)
{
    NtvdmAuthorizeExit(0);
    if(!control || !mvdm_softpc_exit_rundown)return;
    if(mvdm_vm_rundown_close(mvdm_softpc_exit_rundown))RaiseFailFastException(NULL,NULL,0);
    mvdm_vm_ingress_reset();
}
