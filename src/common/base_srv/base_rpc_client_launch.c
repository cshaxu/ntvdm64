#include <nt.h>
#include <ntlpcapi.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include <stdlib.h>
#include "base_rpc_client_internal.h"
#include "base_command.h"
#include "common/protocol/version.h"
#include "compat/base/base_transport_interface.h"

/* The launcher's single parent wait is owned by the caller. Only its
 * receipt and the worker's local task selectors belong to this binding. */
static HANDLE parent_wait;
static DWORD parent_receipt;
typedef struct task_link {
    struct task_link *next;
    ULONG task;
    USHORT htask;
    uint64_t identity;
} task_link;
static SRWLOCK task_lock=SRWLOCK_INIT;
static task_link *tasks;

static void forget(ULONG task,USHORT htask,uint64_t identity)
{
    task_link **slot=&tasks;
    while(*slot){
        task_link *item=*slot;
        if(task==MAXDWORD || item->task==task || item->htask==htask || item->identity==identity){
            *slot=item->next;
            free(item);
        }else slot=&item->next;
    }
}
void OpenNtBaseClientForgetWowTask(ULONG task)
{
    AcquireSRWLockExclusive(&task_lock);
    forget(task,0,0);
    ReleaseSRWLockExclusive(&task_lock);
}
DWORD WINAPI OpenNtBaseClientBindWowTask(ULONG task,USHORT htask,uint64_t *id)
{
    DWORD error;
    if(!htask || !id)return ERROR_INVALID_PARAMETER;
    *id=0;
    task_link *item=malloc(sizeof(*item));
    if(!item)return ERROR_NOT_ENOUGH_MEMORY;
    BASE_CALL(error,Client_BindWowTask,task,htask,(__int64 *)id);
    if(!error && !*id)error=ERROR_INVALID_DATA;
    if(error){
        *id=0;
        free(item);
    }else{
        AcquireSRWLockExclusive(&task_lock);
        forget(task,htask,*id);
        *item=(task_link){tasks,task,htask,*id};
        tasks=item;
        ReleaseSRWLockExclusive(&task_lock);
    }
    return error;
}
DWORD WINAPI OpenNtBaseClientFindWowTask(uint64_t id,USHORT *htask)
{
    if(!id || !htask)return ERROR_INVALID_PARAMETER;
    *htask=0;
    AcquireSRWLockShared(&task_lock);
    for(task_link *p=tasks;p;p=p->next)if(p->identity==id){*htask=p->htask;break;}
    ReleaseSRWLockShared(&task_lock);
    return *htask ? 0 : ERROR_NOT_FOUND;
}
DWORD WINAPI OpenNtBaseClientRetireWowTask(uint64_t id)
{
    if(!id)return ERROR_INVALID_PARAMETER;
    AcquireSRWLockExclusive(&task_lock);
    forget(0,0,id);
    ReleaseSRWLockExclusive(&task_lock);
    BASE_RETURN(Client_RetireWowTask,id);
}
DWORD OpenNtBaseClientTakeWowTaskClose(uint64_t *id)
{
    DWORD error;
    if(!id)return ERROR_INVALID_PARAMETER;
    BASE_CALL(error,Client_TakeWowTaskClose,(__int64 *)id);
    if(error)*id=0;
    return error;
}
DWORD WINAPI OpenNtBaseClientFailWowTaskClose(uint64_t id)
{ BASE_RETURN(Client_FailWowTaskClose,id); }
DWORD WINAPI OpenNtBaseClientWowStarted(ULONG task)
{ BASE_RETURN(Client_WowStarted,task); }

static LONG status_of(DWORD error)
{
    error=OpenNtBaseClientFailure(error);
    if(!error)return STATUS_SUCCESS;
    SetLastError(error);
    return error==ERROR_INVALID_HANDLE ? STATUS_PORT_DISCONNECTED : STATUS_UNSUCCESSFUL;
}
static DWORD accept_parent(DWORD error,DWORD receipt,HANDLE *parent,HANDLE *worker)
{
    if(!error && (!!receipt!=!!*parent || (worker && !*worker)))error=ERROR_INVALID_HANDLE;
    if(!error){
        parent_wait=*parent;
        parent_receipt=receipt;
    }
    return base_release(error,parent,worker,NULL);
}
DWORD OpenNtBaseClientStartVdmWorker(PCWSTR env,DWORD count,DWORD show,HANDLE frontend,HANDLE *worker,HANDLE *parent)
{
    DWORD error,receipt=0;
    if(!env || count<2 || count>65536 || !worker || !parent)return ERROR_INVALID_PARAMETER;
    *worker=*parent=NULL;
    BASE_WAIT(error,Client_StartVdmWorker,count,(PWSTR)env,show,frontend,worker,parent,&receipt);
    return accept_parent(error,receipt,parent,worker);
}
DWORD OpenNtBaseClientWowStartup(HANDLE parent,HANDLE *event,BOOL *started)
{
    DWORD error,value=0;
    if(!event || !started)return ERROR_INVALID_PARAMETER;
    *event=NULL;
    *started=FALSE;
    if(!parent || parent!=parent_wait)return ERROR_INVALID_HANDLE;
    BASE_CALL(error,Client_WowStartup,parent_receipt,event,&value);
    if(!error && (!*event || value>1))error=ERROR_INVALID_DATA;
    if(!error)*started=value;
    return base_release(error,event,NULL,NULL);
}
static LONG exit_code(HANDLE parent,ULONG *code)
{
    DWORD error;
    if(!parent || parent!=parent_wait)return STATUS_INVALID_HANDLE;
    BASE_CALL(error,Client_ExitCode,parent_receipt,code);
    if(!error){
        parent_wait=NULL;
        parent_receipt=0;
    }
    return status_of(error);
}
static LONG check(BASE_CHECKVDM_MSG *q)
{
    VDM_CHECK in;
    VDM_CHECK_RESULT result={0};
    HANDLE streams[]={q->StdIn,q->StdOut,q->StdErr},files[3],pipes[3],parent=NULL;
    DWORD nf=0,np=0,error,receipt=0;
    OpenNtBaseEncodeCheckCommand(q,&in);
    for(unsigned i=0;i<3;i++){
        HANDLE h=streams[i];
        if(!h || h==INVALID_HANDLE_VALUE || compat_base_is_console_handle(h))continue;
        unsigned j=0;
        while(streams[j]!=h)j++;
        if(j<i){in.streams[i]=in.streams[j];continue;}
        SetLastError(0);
        DWORD kind=GetFileType(h);
        if(kind==FILE_TYPE_UNKNOWN && GetLastError())continue;
        if(kind==FILE_TYPE_PIPE){
            pipes[np++]=h;
            in.streams[i]=3+np;
        }else{
            files[nf++]=h;
            in.streams[i]=nf;
        }
    }
    BASE_CALL(error,Client_Check,&in,nf,files,np,pipes,&parent,&receipt,&result);
    if(!error && !OpenNtBaseApplyCheckReply(&result,q))error=ERROR_INVALID_DATA;
    if(!error && NT_SUCCESS(result.status) && result.state==VDM_PRESENT_AND_READY)error=accept_parent(0,receipt,&parent,NULL);
    else if(parent || receipt)error=base_release(error ? error : ERROR_INVALID_DATA,&parent,NULL,NULL);
    if(error)return status_of(error);
    q->WaitObjectForParent=parent;
    return result.status;
}
static LONG get(BASE_GET_NEXT_VDM_COMMAND_MSG *q,ULONGLONG *direct)
{
    BASE_API_MSG msg={0};
    msg.u.GetNextVDMCommand=*q;
    VDM_GET in;
    VDM_GET_RESULT out={0};
    HANDLE pipes[3]={0},files[3]={0},wait=NULL,streams[3];
    DWORD error;
    if(!OpenNtBaseEncodeGetCommand(&msg,&in))return STATUS_INVALID_PARAMETER;
    BASE_CALL(error,Client_Get,&in,&wait,pipes,files,&out);
    if(!error && !OpenNtBaseApplyGetCommand(&out,&msg,direct))error=ERROR_INVALID_DATA;
    if(!error)error=compat_base_adopt_standard_handles(streams,pipes,files);
    OpenNtBaseReleaseGetCommand(&out);
    if(error){
        for(unsigned i=0;i<3;i++)base_release(error,&pipes[i],&files[i],NULL);
        lib_win32_handle_discard(&wait);
        return status_of(error);
    }
    *q=msg.u.GetNextVDMCommand;
    q->WaitObjectForVDM=wait;
    q->StdIn=streams[0];
    q->StdOut=streams[1];
    q->StdErr=streams[2];
    return msg.ReturnValue;
}
static LONG exit_vdm(BOOL wow,BOOL notify,ULONG task,ULONG *release)
{
    DWORD error;
    if(wow)OpenNtBaseClientForgetWowTask(task);
    if(notify)OpenNtBaseClientWowStarted(task);
    BASE_CALL(error,Client_Exit,!!wow,task,release);
    return status_of(error);
}
#define SCALAR(name,method,type) static LONG name(type value) { \
    DWORD error; BASE_CALL(error,method,value); return status_of(error); }
SCALAR(first,Client_First,ULONG *)
SCALAR(reenter,Client_Reenter,ULONG)
SCALAR(register_wow,Client_RegisterWowExec,ULONG)

static void disconnect_execution(void)
{
    compat_base_bind_transport(NULL);
    parent_wait=NULL;
    parent_receipt=0;
    OpenNtBaseClientForgetWowTask(MAXDWORD);
}
DWORD NtvdmBaseConnectExecution(DWORD milliseconds)
{
    static const compat_base_transport ops={status_of,check,get,exit_vdm,exit_code,reenter,register_wow,first};
    DWORD error=OpenNtBaseClientConnectCurrentTimeout(milliseconds);
    if(!error){
        OpenNtBaseClientOnDisconnect(disconnect_execution);
        compat_base_bind_transport(&ops);
    }
    return error;
}
void OpenNtBaseClientSetCommandBinding(opennt_base_console_activate fn,struct compat_console_activation *context)
{ compat_base_set_activation(fn,context); }

DWORD OpenNtBaseClientObserveDosEvent(const common_dos_observation *fact,BOOL gap,HANDLE stop)
{
    if(stop && WaitForSingleObject(stop,0)==WAIT_OBJECT_0)return ERROR_OPERATION_ABORTED;
    BYTE version[APP_VERSION_BYTES]=APP_VERSION;
    common_rpc_connection peer=OpenNtBaseClientControlConnection(NULL);
    DWORD error;
    if(!common_rpc_connected(&peer))return ERROR_INVALID_STATE;
    COMMON_RPC_ASYNC_WAIT(error,stop,INFINITE,Client_ObserveDosEventAsync,
        COMMON_RPC_PEER(&peer),APP_PROTOCOL_VERSION,version,fact,!!gap);
    return error;
}
