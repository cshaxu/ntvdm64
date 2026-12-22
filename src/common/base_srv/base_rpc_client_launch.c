/* Launch/execution extension of the NTSRV-owned RPC client.
 * NTCON does not link this translation unit. Connection and shutdown remain
 * core-owned; these calls borrow the same authenticated connection. */
#include <windows.h>
#include <rpc.h>
#include "service.h"
#include <nt.h>
#include <ntlpcapi.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "compat/include/base_client.h"
#include "compat/include/base_transport.h"
#include "base_command.h"
#include "common/base_srv/base_rpc_client.h"
#include "common/base_srv/base_rpc_client_internal.h"
#include "common/protocol/frontend_lifecycle.h"

static HANDLE parent_event_handle;
static ULONG parent_receipt;

static void reset_launch(void)
{
    ntvdm_base_bind_transport(NULL);
    parent_event_handle=NULL;
    parent_receipt=0;
}

void OpenNtBaseClientSetCommandBinding(opennt_base_console_activate activate,
    struct compat_console_activation *activation)
{
    ntvdm_base_set_activation(activate,activation);
}

static NTSTATUS transport_status(DWORD error)
{
    DWORD disconnect=OpenNtBaseClientFailure(0);
    if (!disconnect && !error) return STATUS_SUCCESS;
    SetLastError(disconnect ? disconnect : error);
    return disconnect==ERROR_INVALID_HANDLE ? STATUS_PORT_DISCONNECTED : STATUS_UNSUCCESSFUL;
}

static NTSTATUS check_command(PBASE_CHECKVDM_MSG command)
{
    VDM_CHECK input;
    VDM_CHECK_RESULT reply={0};
    HANDLE parent=NULL;
    ULONG parent_receipt_value=0;
    DWORD error;
    OpenNtBaseEncodeCheckCommand(command,&input);
    /* Slots 1..3 are files, 4..6 pipes. Reuse a slot for aliased streams. */
    HANDLE values[]={command->StdIn,command->StdOut,command->StdErr};
    HANDLE files[3],pipes[3];
    ULONG nf=0,np=0;
    for(unsigned i=0;i<3;i++) {
        HANDLE h=values[i];
        unsigned j;
        if(!h || h==INVALID_HANDLE_VALUE || OpenNtBaseIsConsoleHandle(h))continue;
        for(j=0;j<i && values[j]!=h;j++) {}
        if(j<i) { input.streams[i]=input.streams[j];continue; }
        SetLastError(ERROR_SUCCESS);
        DWORD type=GetFileType(h);
        if(type==FILE_TYPE_UNKNOWN && GetLastError())continue;
        if(type==FILE_TYPE_PIPE) { pipes[np++]=h;input.streams[i]=3+np; }
        else { files[nf++]=h;input.streams[i]=nf; }
    }
    BASE_CALL(error,Client_Check,&input,nf,files,np,pipes,&parent,
        &parent_receipt_value,&reply);
    if (error) goto done;
    error=ERROR_INVALID_DATA;
    if ((parent || parent_receipt_value) && (!parent || !parent_receipt_value ||
        !NT_SUCCESS(reply.status) || reply.state!=VDM_PRESENT_AND_READY)) goto done;
    if (!OpenNtBaseApplyCheckReply(&reply,command)) goto done;
    if (parent) {
        command->WaitObjectForParent=parent_event_handle=parent;
        parent_receipt=parent_receipt_value;
        parent=NULL;
    }
    error=ERROR_SUCCESS;
done:
    common_rpc_discard(&parent);
    return error ? transport_status(error) : reply.status;
}

static NTSTATUS get_command(PBASE_GET_NEXT_VDM_COMMAND_MSG result, ULONGLONG *direct)
{
    BASE_API_MSG decoded={0};
    PBASE_GET_NEXT_VDM_COMMAND_MSG command=&decoded.u.GetNextVDMCommand;
    VDM_GET input;
    VDM_GET_RESULT reply={0};
    HANDLE wait=NULL,pipes[3]={0},files[3]={0},streams[3];
    DWORD error;
    *command=*result;
    if (!OpenNtBaseEncodeGetCommand(&decoded,&input))
        return transport_status(ERROR_INVALID_DATA);
    BASE_CALL(error,Client_Get,&input,&wait,pipes,files,&reply);
    if (!error && !OpenNtBaseApplyGetCommand(&reply,&decoded,direct))error=ERROR_INVALID_DATA;
    if (!error)error=OpenNtBaseAdoptStandardHandles(streams,pipes,files);
    if (error) {
        common_rpc_discard(&wait);
        for(unsigned i=0;i<3;i++) {
            common_rpc_discard(&pipes[i]);
            common_rpc_discard(&files[i]);
        }
    } else {
        command->StdIn=streams[0];
        command->StdOut=streams[1];
        command->StdErr=streams[2];
        command->WaitObjectForVDM=wait;
        *result=*command;
    }
    OpenNtBaseReleaseGetCommand(&reply);
    return error ? transport_status(error) : (NTSTATUS)decoded.ReturnValue;
}

static NTSTATUS exit_command(BOOL is_wow, BOOL notify_started, ULONG task, ULONG *release_wait)
{
    DWORD error;
    ULONG close_worker_wait=0;
    if (notify_started) (void)OpenNtBaseClientWowStarted(task);
    if (is_wow) OpenNtBaseClientForgetWowTask(task);
    BASE_CALL(error,Client_Exit,is_wow ? 1u : 0u,task,&close_worker_wait);
    if (error) return transport_status(error);
    *release_wait=close_worker_wait;
    return STATUS_SUCCESS;
}

static NTSTATUS exit_code_command(HANDLE parent, ULONG *code)
{
    DWORD error;
    ULONG exit_code=0;
    if (parent!=parent_event_handle || !parent_receipt) return transport_status(ERROR_INVALID_PARAMETER);
    BASE_CALL(error,Client_ExitCode,parent_receipt,&exit_code);
    if (error) return transport_status(error);
    *code=exit_code;
    parent_event_handle=NULL;
    parent_receipt=0;
    return STATUS_SUCCESS;
}

static NTSTATUS reenter_command(ULONG change)
{
    DWORD error;

    BASE_CALL(error,Client_Reenter,change);
    return error ? transport_status(error) : STATUS_SUCCESS;
}

DWORD OpenNtBaseClientStartVdmWorker(PCWSTR environment,DWORD characters,DWORD show,
    HANDLE frontend,HANDLE *worker,HANDLE *parent)
{
    DWORD error;
    ULONG receipt=0;
    if(!worker || !parent)return ERROR_INVALID_PARAMETER;
    *worker=*parent=NULL;
    BASE_CALL(error,Client_StartVdmWorker,characters,(WCHAR *)environment,show,
        frontend,worker,parent,&receipt);
    if(!error && (!*worker || (!!*parent != !!receipt)))error=ERROR_INVALID_DATA;
    if(error) {
        common_rpc_discard(worker);
        common_rpc_discard(parent);
    } else {
        parent_event_handle=*parent;parent_receipt=receipt;
    }
    return error;
}

DWORD WINAPI OpenNtBaseClientWowStarted(ULONG task)
{
    DWORD error;
    BASE_CALL(error,Client_WowStarted,task);
    return error;
}

DWORD OpenNtBaseClientWowStartup(HANDLE parent,HANDLE *event,BOOL *started)
{
    DWORD error=ERROR_INVALID_STATE;
    ULONG value=0;
    if (!event || !started) return ERROR_INVALID_PARAMETER;
    *event=NULL; *started=FALSE;
    if (!OpenNtBaseClientControlConnection(NULL).connection) return error;
    if (!parent || parent!=parent_event_handle || !parent_receipt)
        return ERROR_INVALID_HANDLE;
    BASE_CALL(error,Client_WowStartup,parent_receipt,event,&value);
    if (!error && (!*event || value>1)) error=ERROR_INVALID_DATA;
    if (error) common_rpc_discard(event);
    else *started=value!=0;
    return error;
}

static NTSTATUS register_wow(ULONG window)
{
    DWORD error;
    BASE_CALL(error,Client_RegisterWowExec,window);
    return error ? transport_status(error) : STATUS_SUCCESS;
}

static NTSTATUS first_vdm(ULONG *value)
{
    DWORD error;
    BASE_CALL(error,Client_First,value);
    return error ? transport_status(error) : STATUS_SUCCESS;
}

DWORD NtvdmBaseConnectExecution(DWORD milliseconds)
{
    static const ntvdm_base_transport transport = {
        transport_status, check_command, get_command, exit_command,
        exit_code_command, reenter_command, register_wow, first_vdm
    };
    DWORD error=OpenNtBaseClientConnectCurrentTimeout(milliseconds);
    if (!error) {
        OpenNtBaseClientOnDisconnect(reset_launch);
        ntvdm_base_bind_transport(&transport);
    }
    return error;
}
