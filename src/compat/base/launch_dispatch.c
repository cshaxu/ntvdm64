#include "../xp-abi/nt.h"
#include "../xp-abi/basemsg.h"
#include "../xp-abi/basevdm.h"
#include "../xp-abi/vdmapi.h"
#include "compat/base/base_transport_interface.h"
#include "compat/base/base_client_interface.h"

typedef struct compat_console_activation compat_base_activation;
static const compat_base_transport *compat_base_transport_state;
static DWORD (*compat_base_activate_console)(compat_base_activation *,BOOL);
static compat_base_activation *compat_base_binding;
static HANDLE compat_base_worker_wait;
static __declspec(thread) ULONGLONG compat_base_observation;

void compat_base_bind_transport(const compat_base_transport *ops)
{
    compat_base_transport_state=ops;
    if(ops)return;
    HANDLE old=InterlockedExchangePointer(&compat_base_worker_wait,NULL);
    if(old)CloseHandle(old);
    compat_base_activate_console=NULL;compat_base_binding=NULL;compat_base_observation=0;
}
void compat_base_set_activation(DWORD (*callback)(compat_base_activation *,BOOL),compat_base_activation *arg)
{compat_base_binding=arg;compat_base_activate_console=callback;}
ULONGLONG compat_worker_base_observation_direct(void){return compat_base_observation;}
LONG compat_base_client(const compat_base_transport **ops)
{
    *ops=compat_base_transport_state;
    if(!compat_base_transport_state)return STATUS_PORT_DISCONNECTED;
    return compat_base_transport_state->status(0);
}
LONG compat_base_next(BASE_GET_NEXT_VDM_COMMAND_MSG *msg)
{
    const compat_base_transport *ops;
    NTSTATUS status=compat_base_client(&ops);
    if(!NT_SUCCESS(status))return status;
    ULONG query=msg->VDMState;
    ULONGLONG serial=0;
    msg->WaitObjectForVDM=NULL;
    status=ops->get(msg,&serial);
    HANDLE incoming=msg->WaitObjectForVDM;
    if(incoming){
        HANDLE prior=InterlockedCompareExchangePointer(&compat_base_worker_wait,incoming,NULL);
        if(prior && incoming!=prior){msg->WaitObjectForVDM=prior;CloseHandle(incoming);}
        return status;
    }
    ULONG mode=query|msg->VDMState;
    if(!(mode&(ASKING_FOR_WOW_BINARY|ASKING_FOR_ENVIRONMENT|ASKING_FOR_PIF))){
        BOOL poll=(mode&RETURN_ON_NO_COMMAND)!=0;
        if((!status && (msg->CmdLen || poll)) || (poll && status==STATUS_NO_MEMORY))compat_base_observation=serial;
    }
    if(compat_base_activate_console && msg->CmdLen && !(query&ASKING_FOR_ENVIRONMENT) && NT_SUCCESS(status)){
        DWORD err=compat_base_activate_console(compat_base_binding,TRUE);
        if(err){SetLastError(err);return STATUS_UNSUCCESSFUL;}
    }
    return status;
}
LONG compat_base_exit(BASE_EXIT_VDM_MSG *msg)
{
    const compat_base_transport *ops;
    LONG status=compat_base_client(&ops);
    if(!NT_SUCCESS(status))return status;
    ULONG count=0;
    BOOL noop=(LONG_PTR)msg->ConsoleHandle==-2;
    status=ops->exit_vdm(noop || msg->iWowTask,noop,msg->iWowTask,&count);
    if(NT_SUCCESS(status) && count){
        if(count!=1)return STATUS_INVALID_PARAMETER;
        msg->WaitObjectForVDM=InterlockedExchangePointer(&compat_base_worker_wait,NULL);
        if(!msg->WaitObjectForVDM)return STATUS_INVALID_PARAMETER;
    }
    return status;
}
BOOL compat_base_is_console_handle(HANDLE handle)
{
    ULONG_PTR value=(ULONG_PTR)handle;
    if(!value || handle==INVALID_HANDLE_VALUE)return FALSE;
    if(value<=MAXWORD && (value&3)==3)return TRUE;
    DWORD mode,err=GetLastError();
    BOOL valid=GetConsoleMode(handle,&mode);
    SetLastError(err);return valid;
}
DWORD compat_base_adopt_standard_handles(HANDLE *dest,HANDLE *pipes,HANDLE *files)
{
    HANDLE values[3];
    for(int i=0;i<3;i++){
        HANDLE h=values[i]=files[i]?files[i]:pipes[i];
        if(h==INVALID_HANDLE_VALUE || (pipes[i] && files[i]))return ERROR_INVALID_DATA;
        if(h && !SetHandleInformation(h,HANDLE_FLAG_INHERIT,HANDLE_FLAG_INHERIT))return GetLastError();
    }
    memcpy(dest,values,sizeof values);
    ZeroMemory(files,sizeof values);ZeroMemory(pipes,sizeof values);
    return 0;
}
BOOL BaseCheckForVDM(HANDLE wait,DWORD *code)
{
    if(!wait || !code){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    const compat_base_transport *ops;
    LONG status=compat_base_client(&ops);
    ULONG value=0;
    if(NT_SUCCESS(status))status=ops->exit_code(wait,&value);
    if(NT_SUCCESS(status)){*code=value;return TRUE;}
    if(status!=STATUS_UNSUCCESSFUL || GetLastError()==0)SetLastError(RtlNtStatusToDosError(status));
    return FALSE;
}
