#include <nt.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "compat/include/base_transport.h"
#include "compat/include/base_client.h"

typedef struct compat_console_activation activation;
static const ntvdm_base_transport *transport;
static DWORD (*activate_console)(activation *,BOOL);
static activation *binding;
static HANDLE worker_wait;
static __declspec(thread) ULONGLONG observation;

void ntvdm_base_bind_transport(const ntvdm_base_transport *ops)
{
    transport=ops;
    if(ops)return;
    HANDLE old=InterlockedExchangePointer(&worker_wait,NULL);
    if(old)CloseHandle(old);
    activate_console=NULL;binding=NULL;observation=0;
}
void ntvdm_base_set_activation(DWORD (*callback)(activation *,BOOL),activation *arg)
{binding=arg;activate_console=callback;}
ULONGLONG ntvdm_base_observation_direct(void){return observation;}
LONG ntvdm_base_client(const ntvdm_base_transport **ops)
{
    *ops=transport;
    if(!transport)return STATUS_PORT_DISCONNECTED;
    return transport->status(0);
}
LONG ntvdm_base_next(BASE_GET_NEXT_VDM_COMMAND_MSG *msg)
{
    const ntvdm_base_transport *ops;
    NTSTATUS status=ntvdm_base_client(&ops);
    if(!NT_SUCCESS(status))return status;
    ULONG query=msg->VDMState;
    ULONGLONG serial=0;
    msg->WaitObjectForVDM=NULL;
    status=ops->get(msg,&serial);
    HANDLE incoming=msg->WaitObjectForVDM;
    if(incoming){
        HANDLE prior=InterlockedCompareExchangePointer(&worker_wait,incoming,NULL);
        if(prior && incoming!=prior){msg->WaitObjectForVDM=prior;CloseHandle(incoming);}
        return status;
    }
    ULONG mode=query|msg->VDMState;
    if(!(mode&(ASKING_FOR_WOW_BINARY|ASKING_FOR_ENVIRONMENT|ASKING_FOR_PIF))){
        BOOL poll=(mode&RETURN_ON_NO_COMMAND)!=0;
        if((!status && (msg->CmdLen || poll)) || (poll && status==STATUS_NO_MEMORY))observation=serial;
    }
    if(activate_console && msg->CmdLen && !(query&ASKING_FOR_ENVIRONMENT) && NT_SUCCESS(status)){
        DWORD err=activate_console(binding,TRUE);
        if(err){SetLastError(err);return STATUS_UNSUCCESSFUL;}
    }
    return status;
}
LONG ntvdm_base_exit(BASE_EXIT_VDM_MSG *msg)
{
    const ntvdm_base_transport *ops;
    LONG status=ntvdm_base_client(&ops);
    if(!NT_SUCCESS(status))return status;
    ULONG count=0;
    BOOL noop=(LONG_PTR)msg->ConsoleHandle==-2;
    status=ops->exit_vdm(noop || msg->iWowTask,noop,msg->iWowTask,&count);
    if(NT_SUCCESS(status) && count){
        if(count!=1)return STATUS_INVALID_PARAMETER;
        msg->WaitObjectForVDM=InterlockedExchangePointer(&worker_wait,NULL);
        if(!msg->WaitObjectForVDM)return STATUS_INVALID_PARAMETER;
    }
    return status;
}
BOOL OpenNtBaseIsConsoleHandle(HANDLE handle)
{
    ULONG_PTR value=(ULONG_PTR)handle;
    if(!value || handle==INVALID_HANDLE_VALUE)return FALSE;
    if(value<=MAXWORD && (value&3)==3)return TRUE;
    DWORD mode,err=GetLastError();
    BOOL valid=GetConsoleMode(handle,&mode);
    SetLastError(err);return valid;
}
DWORD OpenNtBaseAdoptStandardHandles(HANDLE *dest,HANDLE *pipes,HANDLE *files)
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
    const ntvdm_base_transport *ops;
    LONG status=ntvdm_base_client(&ops);
    ULONG value=0;
    if(NT_SUCCESS(status))status=ops->exit_code(wait,&value);
    if(NT_SUCCESS(status)){*code=value;return TRUE;}
    if(status!=STATUS_UNSUCCESSFUL || GetLastError()==0)SetLastError(RtlNtStatusToDosError(status));
    return FALSE;
}
