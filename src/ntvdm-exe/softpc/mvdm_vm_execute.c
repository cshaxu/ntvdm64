#include "mvdm_vm_execute.h"

static DWORD ntvdm_exe_cancelled(HANDLE event)
{
    switch(WaitForSingleObject(event,0)){
    case WAIT_TIMEOUT:return 0;
    case WAIT_FAILED:return GetLastError();
    default:return ERROR_OPERATION_ABORTED;
    }
}
DWORD ntvdm_exe_mvdm_vm_command_execute(compat_vm_continuation *task,compat_command_launch *request,
    ntvdm_exe_vm_host *endpoint,const common_protocol_frontend_location *id,DWORD *code)
{
    *code=0;
    HANDLE cancel=compat_vm_continuation_invalidated(task),source=NULL,context=NULL;
    PROCESS_INFORMATION pi={0};
    DWORD rc=ntvdm_exe_cancelled(cancel);
    if(!rc)rc=ntvdm_exe_vm_host_launch_context(endpoint,id,&source,&context);
    if(rc)return rc;
    rc=ntvdm_exe_cancelled(cancel);
    if(!rc)rc=ntvdm_exe_command_launch_start(request,source,context,0,&pi);
    CloseHandle(source);
    CloseHandle(context);
    if(rc)return rc;
    CloseHandle(pi.hThread);
    HANDLE signals[]={pi.hProcess,cancel}; /* Completion wins ties, even for exit 259. */
    switch(WaitForMultipleObjects(2,signals,FALSE,INFINITE)){
    case WAIT_OBJECT_0:if(!GetExitCodeProcess(pi.hProcess,code))rc=GetLastError();break;
    case WAIT_FAILED:rc=GetLastError();break;
    default:rc=ERROR_OPERATION_ABORTED;
    }
    CloseHandle(pi.hProcess);
    return rc;
}
