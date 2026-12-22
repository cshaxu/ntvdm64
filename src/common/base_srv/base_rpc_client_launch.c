#include "base_rpc_client_internal.h"
#include <nt.h>
#include <ntlpcapi.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "compat/include/base_client.h"
#include "compat/include/base_transport.h"
#include "base_command.h"

/* Check on a resident worker and StartVdmWorker on a cold one both
 * produce the same parent receipt. Only ExitCode consumes it. */
static HANDLE parent_event;
static ULONG parent_ticket;

static void unbind(void)
{
    ntvdm_base_bind_transport(NULL);
    parent_event=NULL;
    parent_ticket=0;
}
static NTSTATUS transport_status(DWORD error)
{
    DWORD lost=OpenNtBaseClientFailure(0);
    if (!lost && !error) return STATUS_SUCCESS;
    SetLastError(lost ? lost : error);
    return lost==ERROR_INVALID_HANDLE ? STATUS_PORT_DISCONNECTED : STATUS_UNSUCCESSFUL;
}
static DWORD accept_parent(HANDLE event,ULONG ticket)
{
    if (!!event!=!!ticket) return ERROR_INVALID_DATA;
    parent_event=event;
    parent_ticket=ticket;
    return ERROR_SUCCESS;
}

static NTSTATUS check(PBASE_CHECKVDM_MSG cmd)
{
    VDM_CHECK in;
    VDM_CHECK_RESULT out={0};
    HANDLE handles[]={cmd->StdIn,cmd->StdOut,cmd->StdErr};
    HANDLE files[3],pipes[3],event=NULL;
    DWORD error,nfiles=0,npipes=0,ticket=0;
    OpenNtBaseEncodeCheckCommand(cmd,&in);
    /* Each distinct handle crosses once. 1..3 are files, 4..6 pipes. */
    for (unsigned i=0;i<3;i++) {
        HANDLE h=handles[i];
        if (!h || h==INVALID_HANDLE_VALUE || OpenNtBaseIsConsoleHandle(h)) continue;
        unsigned j=0;
        while (j<i && handles[j]!=h) ++j;
        if (j<i) {
            in.streams[i]=in.streams[j];
            continue;
        }
        SetLastError(0);
        DWORD type=GetFileType(h);
        if (type==FILE_TYPE_UNKNOWN && GetLastError()) continue;
        if (type==FILE_TYPE_PIPE) {
            pipes[npipes++]=h;
            in.streams[i]=3+npipes;
        } else {
            files[nfiles++]=h;
            in.streams[i]=nfiles;
        }
    }
    BASE_CALL(error,Client_Check,&in,nfiles,files,npipes,pipes,&event,&ticket,&out);
    if (!error && (event || ticket)) {
        error=NT_SUCCESS(out.status) && out.state==VDM_PRESENT_AND_READY ?
            accept_parent(event,ticket) : ERROR_INVALID_DATA;
    }
    if (!error && !OpenNtBaseApplyCheckReply(&out,cmd)) error=ERROR_INVALID_DATA;
    if (!error) {
        if (event) cmd->WaitObjectForParent=event;
        return out.status;
    }
    common_rpc_discard(&event);
    return transport_status(error);
}

static NTSTATUS receive(PBASE_GET_NEXT_VDM_COMMAND_MSG cmd,ULONGLONG *direct)
{
    BASE_API_MSG msg={0};
    VDM_GET in;
    VDM_GET_RESULT out={0};
    HANDLE wait=NULL,files[3]={0},pipes[3]={0},streams[3];
    DWORD error;
    msg.u.GetNextVDMCommand=*cmd;
    if (!OpenNtBaseEncodeGetCommand(&msg,&in)) return transport_status(ERROR_INVALID_DATA);
    BASE_CALL(error,Client_Get,&in,&wait,pipes,files,&out);
    if (!error && !OpenNtBaseApplyGetCommand(&out,&msg,direct)) error=ERROR_INVALID_DATA;
    OpenNtBaseReleaseGetCommand(&out);
    if (!error) error=OpenNtBaseAdoptStandardHandles(streams,pipes,files);
    if (error) {
        common_rpc_discard(&wait);
        for (unsigned i=0;i<3;i++) {
            common_rpc_discard(&files[i]);
            common_rpc_discard(&pipes[i]);
        }
        return transport_status(error);
    }
    *cmd=msg.u.GetNextVDMCommand;
    cmd->StdIn=streams[0];
    cmd->StdOut=streams[1];
    cmd->StdErr=streams[2];
    cmd->WaitObjectForVDM=wait;
    return msg.ReturnValue;
}

DWORD OpenNtBaseClientStartVdmWorker(PCWSTR env,DWORD count,DWORD show,HANDLE frontend,
    HANDLE *worker,HANDLE *parent)
{
    if (!worker || !parent) return ERROR_INVALID_PARAMETER;
    DWORD error,ticket=0;
    *worker=*parent=NULL;
    BASE_CALL(error,Client_StartVdmWorker,count,(WCHAR *)env,show,frontend,worker,parent,&ticket);
    if (!error) error=*worker ? accept_parent(*parent,ticket) : ERROR_INVALID_DATA;
    if (error) {
        common_rpc_discard(worker);
        common_rpc_discard(parent);
    }
    return error;
}
DWORD WINAPI OpenNtBaseClientWowStarted(ULONG task)
{
    BASE_RETURN(Client_WowStarted,task);
}
DWORD OpenNtBaseClientWowStartup(HANDLE parent,HANDLE *event,BOOL *started)
{
    if (!event || !started) return ERROR_INVALID_PARAMETER;
    *event=NULL;
    *started=FALSE;
    if (!OpenNtBaseClientControlConnection(NULL).connection) return ERROR_INVALID_STATE;
    if (!parent_ticket || parent!=parent_event) return ERROR_INVALID_HANDLE;
    DWORD error,value=0;
    BASE_CALL(error,Client_WowStartup,parent_ticket,event,&value);
    if (!error && (!*event || value>1)) error=ERROR_INVALID_DATA;
    if (error) common_rpc_discard(event);
    else *started=value!=0;
    return error;
}

static NTSTATUS consume(HANDLE parent,ULONG *code)
{
    if (!parent_ticket || parent!=parent_event) return transport_status(ERROR_INVALID_PARAMETER);
    DWORD error,value=0;
    BASE_CALL(error,Client_ExitCode,parent_ticket,&value);
    if (error) return transport_status(error);
    *code=value;
    (void)accept_parent(NULL,0);
    return STATUS_SUCCESS;
}

#define VDM_RETURN(stub,...) do { DWORD e; BASE_CALL(e,stub,__VA_ARGS__); \
    return e ? transport_status(e) : STATUS_SUCCESS; } while (0)

static NTSTATUS retire(BOOL wow,BOOL notify,ULONG task,ULONG *release)
{
    if (notify) (void)OpenNtBaseClientWowStarted(task);
    if (wow) OpenNtBaseClientForgetWowTask(task);
    DWORD error,value=0;
    BASE_CALL(error,Client_Exit,!!wow,task,&value);
    if (error) return transport_status(error);
    *release=value;
    return STATUS_SUCCESS;
}
static NTSTATUS reenter(ULONG change)
{
    VDM_RETURN(Client_Reenter,change);
}
static NTSTATUS register_exec(ULONG hwnd)
{
    VDM_RETURN(Client_RegisterWowExec,hwnd);
}
static NTSTATUS first(ULONG *value)
{
    VDM_RETURN(Client_First,value);
}
void OpenNtBaseClientSetCommandBinding(opennt_base_console_activate activate,struct compat_console_activation *context)
{
    ntvdm_base_set_activation(activate,context);
}
DWORD NtvdmBaseConnectExecution(DWORD milliseconds)
{
    static const ntvdm_base_transport execution={
        transport_status,check,receive,retire,consume,reenter,register_exec,first
    };
    DWORD error=OpenNtBaseClientConnectCurrentTimeout(milliseconds);
    if (!error) {
        OpenNtBaseClientOnDisconnect(unbind);
        ntvdm_base_bind_transport(&execution);
    }
    return error;
}
