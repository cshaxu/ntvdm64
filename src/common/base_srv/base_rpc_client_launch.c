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
#include "common/base_srv/base_rpc_client_launch.h"
#include "common/protocol/frontend_lifecycle.h"
#include "compat/include/receipt_roles.h"

static uint32_t next_request(void)
{
    static LONG id;
    LONG value=InterlockedIncrement(&id);
    return (uint32_t)(value ? value : InterlockedIncrement(&id));
}
static HANDLE parent_event_handle;
static ULONG parent_receipt;

static void reset_launch(void)
{
    ntvdm_base_bind_transport(NULL);
    parent_event_handle=NULL;
    parent_receipt=0;
}

uint64_t OpenNtBaseClientObservationDirect(void)
{
    /* Read only by the same original guest execution thread as GetNext. */
    return ntvdm_base_observation_direct();
}

void OpenNtBaseClientSetCommandBinding(opennt_base_console_activate activate,
    struct compat_console_activation *activation)
{
    ntvdm_base_set_activation(activate,activation);
}

static BOOL receipt_seen(const ULONG receipts[3],ULONG limit,ULONG receipt)
{
    ULONG index;
    for (index=0;index<limit;++index) if (receipts[index]==receipt) return TRUE;
    return FALSE;
}

/* Roll back each distinct attachment once; terminal transport failure leaves
 * the authenticated connection rundown responsible for service resources. */
static void revoke_streams(const common_rpc_connection *client,const ULONG receipts[3])
{
    ULONG index;
    for(index=0;index<3;++index) {
        DWORD error;
        if(!receipts[index] || receipt_seen(receipts,index,receipts[index]))continue;
        BASE_CALL(error,(*client),Client_RevokeStream,receipts[index]);
    }
}

/* Recognize only the caller's exact standard Console handle, not an
 * unrelated same-type file/pipe; preserve the original stream contract. */
static BOOL current_standard_console(HANDLE value,DWORD standard_id)
{
    HANDLE current=GetStdHandle(standard_id);
    DWORD mode;

    return value!=NULL && value==current &&
        GetConsoleMode(current,&mode);
}

static NTSTATUS rpc_failure(DWORD error)
{
    error=OpenNtBaseClientFailure(error);
    SetLastError(error);
    if(OpenNtBaseClientFailure(0)==ERROR_INVALID_HANDLE)return STATUS_PORT_DISCONNECTED;
    return STATUS_UNSUCCESSFUL;
}

/* BaseCheckVDM remains the classifier/record publisher. Its standard fields
 * cross RPC as typed attachments, preserving stdout/stderr aliasing. */
static DWORD attach_standard_streams(const common_rpc_connection *client,
    const BASE_CHECKVDM_MSG *message,ULONG receipts[3])
{
    HANDLE values[3]={message->StdIn,message->StdOut,
        message->StdErr};
    ULONG roles[3]={BROKER_VDM_STDIN,BROKER_VDM_STDOUT,BROKER_VDM_STDERR};
    DWORD standard_ids[3]={STD_INPUT_HANDLE,STD_OUTPUT_HANDLE,STD_ERROR_HANDLE};
    ULONG index,previous;
    DWORD type;
    DWORD error=ERROR_SUCCESS;
    for (index=0;index<3;++index) {
        /* ConsoleRecord supplies interactive streams. Only redirected files
         * and pipes need individual attachments, even on modern hosts. */
        if (OpenNtBaseIsConsoleHandle(values[index]) ||
            current_standard_console(values[index],standard_ids[index])) {
            values[index]=NULL;
            continue;
        }
        /* COMMAND's native-child startup can carry the original DOS
         * INVALID_HANDLE_VALUE stdin sentinel.  It denotes no inheritable
         * stream, not an OS resource eligible for typed attachment. */
        if (!values[index] || values[index]==INVALID_HANDLE_VALUE) continue;
        SetLastError(ERROR_SUCCESS);
        type=GetFileType(values[index]);
        if (type==FILE_TYPE_UNKNOWN && GetLastError()!=ERROR_SUCCESS) continue;
        for (previous=0;previous<index;++previous) if (values[previous]==values[index]) {
            receipts[index]=receipts[previous]; break;
        }
        if (previous<index) continue;
        if (type==FILE_TYPE_PIPE) {
            BASE_CALL(error,(*client),Client_AttachPipe,roles[index],values[index],&receipts[index]);
        } else {
            BASE_CALL(error,(*client),Client_AttachFile,roles[index],values[index],&receipts[index]);
        }
        if (error || !receipts[index])
            return error ? error : ERROR_INVALID_HANDLE;
    }
    return ERROR_SUCCESS;
}

/* Returned attachments may arrive even when cancellation wins the reply.
 * Transfer consumed handles by clearing their slot; close every other copy. */
static void release_handle_array(HANDLE *values,ULONG count)
{
    ULONG index;
    if(!values)return;
    for(index=0;index<count;++index)if(values[index])CloseHandle(values[index]);
    MIDL_user_free(values);
}

static NTSTATUS check_command(PBASE_CHECKVDM_MSG command)
{
    common_rpc_connection client=OpenNtBaseClientControlConnection(NULL);
    BASE_API_MSG forwarded={0};
    unsigned char reply[40];
    void *wire=NULL;
    uint32_t request=next_request(),wireBytes=0;
    HANDLE *parent_events=NULL;
    ULONG parent_event_count=0,parent_receipt_value=0,replyBytes=0;
    DWORD error;
    BOOL applied=FALSE;
    ULONG streams[3]={0,0,0};
    forwarded.u.CheckVDM=*command;
    if ((error=attach_standard_streams(&client,command,streams))!=ERROR_SUCCESS) goto done;
    forwarded.u.CheckVDM.StdIn=(HANDLE)(ULONG_PTR)streams[0];
    forwarded.u.CheckVDM.StdOut=(HANDLE)(ULONG_PTR)streams[1];
    forwarded.u.CheckVDM.StdErr=(HANDLE)(ULONG_PTR)streams[2];
    if (!OpenNtBaseEncodeCheckCommand(&forwarded,request,client.generation,NULL,0,&wireBytes) ||
        !(wire=HeapAlloc(GetProcessHeap(),0,wireBytes)) ||
        !OpenNtBaseEncodeCheckCommand(&forwarded,request,client.generation,wire,wireBytes,&wireBytes))
        goto done;
    BASE_CALL(error,client,Client_Check,wireBytes,wire,&parent_event_count,&parent_events,
        &parent_receipt_value,&replyBytes,reply);
    if (error || replyBytes!=sizeof(reply) || parent_event_count>1 ||
        !OpenNtBaseApplyCheckReply(reply,replyBytes,client.generation,request,&forwarded))
        goto done;
    if (parent_event_count || parent_receipt_value) {
        if (parent_event_count!=1 || !parent_events || !parent_events[0] ||
            !parent_receipt_value || !NT_SUCCESS((NTSTATUS)forwarded.ReturnValue) ||
            forwarded.u.CheckVDM.VDMState!=VDM_PRESENT_AND_READY) goto done;
        command->WaitObjectForParent=parent_event_handle=parent_events[0];
        parent_receipt=parent_receipt_value;
        parent_events[0]=NULL;
    }
    if (NT_SUCCESS((NTSTATUS)forwarded.ReturnValue)) {
        command->iTask=forwarded.u.CheckVDM.iTask;
        command->VDMState=forwarded.u.CheckVDM.VDMState;
    }
    applied=TRUE;
done:
    release_handle_array(parent_events,parent_event_count);
    if (wire) HeapFree(GetProcessHeap(),0,wire);
    if (error || !applied) {
        error=OpenNtBaseClientFailure(error ? error : ERROR_INVALID_DATA);
        revoke_streams(&client,streams);
        return rpc_failure(error);
    }
    return (NTSTATUS)forwarded.ReturnValue;
}

static NTSTATUS get_command(PBASE_GET_NEXT_VDM_COMMAND_MSG result, HANDLE *wait, ULONGLONG *direct)
{
    common_rpc_connection client=OpenNtBaseClientControlConnection(NULL);
    BASE_API_MSG decoded={0};
    PBASE_GET_NEXT_VDM_COMMAND_MSG command=&decoded.u.GetNextVDMCommand;
    uint32_t request=next_request(),wire_bytes=0;
    unsigned char *reply=NULL;
    unsigned char wire[OPENNT_GET_REQUEST_BYTES];
    HANDLE *wait_events=NULL;
    HANDLE *pipe_handles=NULL;
    HANDLE *file_handles=NULL;
    ULONG wait_event_count=0;
    ULONG pipe_mask=0,pipe_count=0,file_mask=0,file_count=0;
    ULONG reply_bytes=0;
    DWORD error;
    *command=*result;
    if (!OpenNtBaseEncodeGetCommand(&decoded,request,client.generation,wire,sizeof(wire),&wire_bytes))
        return rpc_failure(ERROR_INVALID_DATA);
    BASE_CALL(error,client,Client_Get,wire_bytes,wire,&wait_event_count,&wait_events,
        &pipe_mask,&pipe_count,&pipe_handles,&file_mask,&file_count,&file_handles,
        &reply_bytes,&reply);
    if (!error) {
        if (wait_event_count>1 || (wait_event_count && !wait_events) ||
            pipe_count>3 || (pipe_count && !pipe_handles) ||
            file_count>3 || (file_count && !file_handles) ||
            !OpenNtBaseApplyGetCommand(reply,reply_bytes,client.generation,request,&decoded,direct)) {
            error=ERROR_INVALID_DATA;
        } else {
            HANDLE streams[3]={command->StdIn,command->StdOut,command->StdErr};
            error=OpenNtBaseAdoptStandardHandles(streams,pipe_mask,pipe_count,
                pipe_handles,file_mask,file_count,file_handles);
            if (!error) {
                command->StdIn=streams[0];
                command->StdOut=streams[1];
                command->StdErr=streams[2];
                *wait=command->WaitObjectForVDM=wait_event_count ? wait_events[0] : NULL;
                if (wait_event_count) wait_events[0]=NULL;
                *result=*command;
            }
        }
    }
    release_handle_array(wait_events,wait_event_count);
    release_handle_array(pipe_handles,pipe_count);
    release_handle_array(file_handles,file_count);
    if (reply) MIDL_user_free(reply);
    return error ? rpc_failure(error) : (NTSTATUS)decoded.ReturnValue;
}

static NTSTATUS exit_command(BOOL is_wow, BOOL notify_started, ULONG task, ULONG *release_wait)
{
    common_rpc_connection client=OpenNtBaseClientControlConnection(NULL);
    DWORD error;
    ULONG close_worker_wait=0;
    if (notify_started) (void)OpenNtBaseClientWowStarted(task);
    if (is_wow) OpenNtBaseClientForgetWowTask(task);
    BASE_CALL(error,client,Client_Exit,is_wow ? 1u : 0u,task,&close_worker_wait);
    if (error) return rpc_failure(error);
    *release_wait=close_worker_wait;
    return STATUS_SUCCESS;
}

static NTSTATUS exit_code_command(HANDLE parent, ULONG *code)
{
    common_rpc_connection client=OpenNtBaseClientControlConnection(NULL);
    DWORD error;
    ULONG exit_code=0;
    if (parent!=parent_event_handle || !parent_receipt) return rpc_failure(ERROR_INVALID_PARAMETER);
    BASE_CALL(error,client,Client_ExitCode,parent_receipt,&exit_code);
    if (error) return rpc_failure(error);
    *code=exit_code;
    parent_event_handle=NULL;
    parent_receipt=0;
    return STATUS_SUCCESS;
}

static NTSTATUS reenter_command(ULONG change)
{
    common_rpc_connection client=OpenNtBaseClientControlConnection(NULL);
    DWORD error;

    BASE_CALL(error,client,Client_Reenter,change);
    return error ? rpc_failure(error) : STATUS_SUCCESS;
}

DWORD OpenNtBaseClientStartVdmWorker(PCWSTR environment,DWORD characters,DWORD show,
    HANDLE frontend,HANDLE *worker,HANDLE *parent)
{
    common_rpc_connection client=OpenNtBaseClientControlConnection(NULL);
    DWORD error=ERROR_INVALID_STATE;ULONG receipt=0;
    if(!worker || !parent)return ERROR_INVALID_PARAMETER;
    *worker=*parent=NULL;
    if(!common_rpc_connected(&client))return error;
    BASE_CALL(error,client,Client_StartVdmWorker,characters,(WCHAR *)environment,show,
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
    common_rpc_connection client=OpenNtBaseClientControlConnection(NULL);
    DWORD error=ERROR_INVALID_STATE;
    if (!client.connection) return error;
    BASE_CALL(error,client,Client_WowStarted,task);
    return error;
}

DWORD OpenNtBaseClientWowStartup(HANDLE parent,HANDLE *event,BOOL *started)
{
    common_rpc_connection client=OpenNtBaseClientControlConnection(NULL);
    DWORD error=ERROR_INVALID_STATE;
    ULONG value=0;
    if (!event || !started) return ERROR_INVALID_PARAMETER;
    *event=NULL; *started=FALSE;
    if (!client.connection) return error;
    if (!parent || parent!=parent_event_handle || !parent_receipt)
        return ERROR_INVALID_HANDLE;
    BASE_CALL(error,client,Client_WowStartup,parent_receipt,event,&value);
    if (!error && (!*event || value>1)) error=ERROR_INVALID_DATA;
    if (error) common_rpc_discard(event);
    else *started=value!=0;
    return OpenNtBaseClientFailure(error);
}

static NTSTATUS register_wow(ULONG window)
{
    common_rpc_connection client=OpenNtBaseClientControlConnection(NULL);
    DWORD error;
    BASE_CALL(error,client,Client_RegisterWowExec,window);
    return error ? rpc_failure(error) : STATUS_SUCCESS;
}

static NTSTATUS first_vdm(ULONG *value)
{
    common_rpc_connection client=OpenNtBaseClientControlConnection(NULL);
    DWORD error;
    BASE_CALL(error,client,Client_First,value);
    return error ? rpc_failure(error) : STATUS_SUCCESS;
}

static NTSTATUS transport_status(DWORD error)
{
    error=OpenNtBaseClientFailure(error);
    return error ? rpc_failure(error) : STATUS_SUCCESS;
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
