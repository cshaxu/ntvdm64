#include <nt.h>
#include <ntlpcapi.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include <stdlib.h>
#include "base_rpc_client_internal.h"
#include "base_command_interface.h"
#include "common/protocol/version_interface.h"
#include "compat/base/base_transport_interface.h"

/* The launcher's single parent wait is owned by the caller. Only its
 * receipt and the worker's local task selectors belong to this binding. */
static HANDLE common_base_srv_parent_wait;
static DWORD common_base_srv_parent_receipt;
typedef struct common_base_srv_task_link {
    struct common_base_srv_task_link *next;
    ULONG task;
    USHORT htask;
    uint64_t identity;
} common_base_srv_task_link;
static SRWLOCK common_base_srv_task_lock=SRWLOCK_INIT;
static common_base_srv_task_link *common_base_srv_tasks;

static void common_base_srv_forget(ULONG task,USHORT htask,uint64_t identity)
{
    common_base_srv_task_link **slot=&common_base_srv_tasks;
    while(*slot){
        common_base_srv_task_link *item=*slot;
        if(task==MAXDWORD || item->task==task || item->htask==htask || item->identity==identity){
            *slot=item->next;
            free(item);
        }else slot=&item->next;
    }
}
void common_base_srv_client_forget_wow_task(ULONG task)
{
    AcquireSRWLockExclusive(&common_base_srv_task_lock);
    common_base_srv_forget(task,0,0);
    ReleaseSRWLockExclusive(&common_base_srv_task_lock);
}
DWORD WINAPI common_base_srv_client_bind_wow_task(ULONG task,USHORT htask,uint64_t *id)
{
    DWORD error;
    if(!htask || !id)return ERROR_INVALID_PARAMETER;
    *id=0;
    common_base_srv_task_link *item=malloc(sizeof(*item));
    if(!item)return ERROR_NOT_ENOUGH_MEMORY;
    COMMON_BASE_SRV_CALL(error,Client_BindWowTask,task,htask,(__int64 *)id);
    if(!error && !*id)error=ERROR_INVALID_DATA;
    if(error){
        *id=0;
        free(item);
    }else{
        AcquireSRWLockExclusive(&common_base_srv_task_lock);
        common_base_srv_forget(task,htask,*id);
        *item=(common_base_srv_task_link){common_base_srv_tasks,task,htask,*id};
        common_base_srv_tasks=item;
        ReleaseSRWLockExclusive(&common_base_srv_task_lock);
    }
    return error;
}
DWORD WINAPI common_base_srv_client_find_wow_task(uint64_t id,USHORT *htask)
{
    if(!id || !htask)return ERROR_INVALID_PARAMETER;
    *htask=0;
    AcquireSRWLockShared(&common_base_srv_task_lock);
    for(common_base_srv_task_link *p=common_base_srv_tasks;p;p=p->next)if(p->identity==id){*htask=p->htask;break;}
    ReleaseSRWLockShared(&common_base_srv_task_lock);
    return *htask ? 0 : ERROR_NOT_FOUND;
}
DWORD WINAPI common_base_srv_client_retire_wow_task(uint64_t id)
{
    if(!id)return ERROR_INVALID_PARAMETER;
    AcquireSRWLockExclusive(&common_base_srv_task_lock);
    common_base_srv_forget(0,0,id);
    ReleaseSRWLockExclusive(&common_base_srv_task_lock);
    COMMON_BASE_SRV_RETURN(Client_RetireWowTask,id);
}
DWORD common_base_srv_client_take_wow_task_close(uint64_t *id)
{
    DWORD error;
    if(!id)return ERROR_INVALID_PARAMETER;
    COMMON_BASE_SRV_CALL(error,Client_TakeWowTaskClose,(__int64 *)id);
    if(error)*id=0;
    return error;
}
DWORD WINAPI common_base_srv_client_fail_wow_task_close(uint64_t id)
{ COMMON_BASE_SRV_RETURN(Client_FailWowTaskClose,id); }
DWORD WINAPI common_base_srv_client_wow_started(ULONG task)
{ COMMON_BASE_SRV_RETURN(Client_WowStarted,task); }

static LONG common_base_srv_status_of(DWORD error)
{
    error=common_base_srv_client_failure(error);
    if(!error)return STATUS_SUCCESS;
    SetLastError(error);
    return error==ERROR_INVALID_HANDLE ? STATUS_PORT_DISCONNECTED : STATUS_UNSUCCESSFUL;
}
static DWORD common_base_srv_accept_parent(DWORD error,DWORD receipt,HANDLE *parent,HANDLE *worker)
{
    if(!error && (!!receipt!=!!*parent || (worker && !*worker)))error=ERROR_INVALID_HANDLE;
    if(!error){
        common_base_srv_parent_wait=*parent;
        common_base_srv_parent_receipt=receipt;
    }
    return common_base_srv_release(error,parent,worker,NULL);
}
DWORD common_base_srv_client_start_vdm_worker(PCWSTR env,DWORD count,DWORD show,HANDLE frontend,HANDLE *worker,HANDLE *parent)
{
    DWORD error,receipt=0;
    if(!env || count<2 || count>65536 || !worker || !parent)return ERROR_INVALID_PARAMETER;
    *worker=*parent=NULL;
    COMMON_BASE_SRV_WAIT(error,Client_StartVdmWorker,count,(PWSTR)env,show,frontend,worker,parent,&receipt);
    return common_base_srv_accept_parent(error,receipt,parent,worker);
}
DWORD common_base_srv_client_wow_startup(HANDLE parent,HANDLE *event,BOOL *started)
{
    DWORD error,value=0;
    if(!event || !started)return ERROR_INVALID_PARAMETER;
    *event=NULL;
    *started=FALSE;
    if(!parent || parent!=common_base_srv_parent_wait)return ERROR_INVALID_HANDLE;
    COMMON_BASE_SRV_CALL(error,Client_WowStartup,common_base_srv_parent_receipt,event,&value);
    if(!error && (!*event || value>1))error=ERROR_INVALID_DATA;
    if(!error)*started=value;
    return common_base_srv_release(error,event,NULL,NULL);
}
static LONG common_base_srv_exit_code(HANDLE parent,ULONG *code)
{
    DWORD error;
    if(!parent || parent!=common_base_srv_parent_wait)return STATUS_INVALID_HANDLE;
    COMMON_BASE_SRV_CALL(error,Client_ExitCode,common_base_srv_parent_receipt,code);
    if(!error){
        common_base_srv_parent_wait=NULL;
        common_base_srv_parent_receipt=0;
    }
    return common_base_srv_status_of(error);
}
static LONG common_base_srv_check(BASE_CHECKVDM_MSG *q)
{
    VDM_CHECK in;
    VDM_CHECK_RESULT result={0};
    HANDLE streams[]={q->StdIn,q->StdOut,q->StdErr},files[3],pipes[3],parent=NULL;
    DWORD nf=0,np=0,error,receipt=0;
    common_base_srv_encode_check_command(q,&in);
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
    COMMON_BASE_SRV_CALL(error,Client_Check,&in,nf,files,np,pipes,&parent,&receipt,&result);
    if(!error && !common_base_srv_apply_check_reply(&result,q))error=ERROR_INVALID_DATA;
    if(!error && NT_SUCCESS(result.status) && result.state==VDM_PRESENT_AND_READY)error=common_base_srv_accept_parent(0,receipt,&parent,NULL);
    else if(parent || receipt)error=common_base_srv_release(error ? error : ERROR_INVALID_DATA,&parent,NULL,NULL);
    if(error)return common_base_srv_status_of(error);
    q->WaitObjectForParent=parent;
    return result.status;
}
static LONG common_base_srv_get(BASE_GET_NEXT_VDM_COMMAND_MSG *q,ULONGLONG *direct)
{
    BASE_API_MSG msg={0};
    msg.u.GetNextVDMCommand=*q;
    VDM_GET in;
    VDM_GET_RESULT out={0};
    HANDLE pipes[3]={0},files[3]={0},wait=NULL,streams[3];
    DWORD error;
    if(!common_base_srv_encode_get_command(&msg,&in))return STATUS_INVALID_PARAMETER;
    COMMON_BASE_SRV_CALL(error,Client_Get,&in,&wait,pipes,files,&out);
    if(!error && !common_base_srv_apply_get_command(&out,&msg,direct))error=ERROR_INVALID_DATA;
    if(!error)error=compat_base_adopt_standard_handles(streams,pipes,files);
    common_base_srv_release_get_command(&out);
    if(error){
        for(unsigned i=0;i<3;i++)common_base_srv_release(error,&pipes[i],&files[i],NULL);
        lib_win32_handle_discard(&wait);
        return common_base_srv_status_of(error);
    }
    *q=msg.u.GetNextVDMCommand;
    q->WaitObjectForVDM=wait;
    q->StdIn=streams[0];
    q->StdOut=streams[1];
    q->StdErr=streams[2];
    return msg.ReturnValue;
}
static LONG common_base_srv_exit_vdm(BOOL wow,BOOL notify,ULONG task,ULONG *release)
{
    DWORD error;
    if(wow)common_base_srv_client_forget_wow_task(task);
    if(notify)common_base_srv_client_wow_started(task);
    COMMON_BASE_SRV_CALL(error,Client_Exit,!!wow,task,release);
    return common_base_srv_status_of(error);
}
#define COMMON_BASE_SRV_SCALAR(name,method,type) static LONG name(type value) { \
    DWORD error; COMMON_BASE_SRV_CALL(error,method,value); return common_base_srv_status_of(error); }
COMMON_BASE_SRV_SCALAR(common_base_srv_first,Client_First,ULONG *)
COMMON_BASE_SRV_SCALAR(common_base_srv_reenter,Client_Reenter,ULONG)
COMMON_BASE_SRV_SCALAR(common_base_srv_register_wow,Client_RegisterWowExec,ULONG)

static void common_base_srv_disconnect_execution(void)
{
    compat_base_bind_transport(NULL);
    common_base_srv_parent_wait=NULL;
    common_base_srv_parent_receipt=0;
    common_base_srv_client_forget_wow_task(MAXDWORD);
}
DWORD common_base_srv_connect_execution(DWORD milliseconds)
{
    static const compat_base_transport ops={common_base_srv_status_of,common_base_srv_check,common_base_srv_get,common_base_srv_exit_vdm,common_base_srv_exit_code,common_base_srv_reenter,common_base_srv_register_wow,common_base_srv_first};
    DWORD error=common_base_srv_client_connect_current_timeout(milliseconds);
    if(!error){
        common_base_srv_client_on_disconnect(common_base_srv_disconnect_execution);
        compat_base_bind_transport(&ops);
    }
    return error;
}
void common_base_srv_client_set_command_binding(common_base_srv_console_activate fn,struct compat_console_activation *context)
{ compat_base_set_activation(fn,context); }

DWORD common_base_srv_client_observe_dos_event(const common_dos_observation *fact,BOOL gap,HANDLE stop)
{
    if(stop && WaitForSingleObject(stop,0)==WAIT_OBJECT_0)return ERROR_OPERATION_ABORTED;
    BYTE version[APP_VERSION_BYTES]=APP_VERSION;
    common_rpc_connection peer=common_base_srv_client_control_connection(NULL);
    DWORD error;
    if(!common_rpc_connected(&peer))return ERROR_INVALID_STATE;
    COMMON_RPC_ASYNC_WAIT(error,stop,INFINITE,Client_ObserveDosEventAsync,
        COMMON_RPC_PEER(&peer),APP_PROTOCOL_VERSION,version,fact,!!gap);
    return error;
}
