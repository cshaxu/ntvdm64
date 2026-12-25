#include "lib-win32/process-observation/console_members_interface.h"
#include "base_rpc_client_internal.h"
#include "scope_interface.h"
#include "common/protocol/version_interface.h"
#include "common/protocol/frontend_lifecycle_interface.h"
#include "common/rpc/interface_query_interface.h"
#include "lib-win32/rpc/local_binding_interface.h"
#include <stdio.h>

/* Startup publishes one connection. Join its borrowers before disconnect. */
static common_rpc_connection common_base_srv_client;
static HANDLE common_base_srv_server,common_base_srv_shutdown_event,common_base_srv_console_close,common_base_srv_wow_close;
static void (*common_base_srv_cleanup)(void);
static PTP_WAIT common_base_srv_monitor;
static void (*common_base_srv_on_loss)(void *);

common_rpc_connection common_base_srv_client_control_connection(HANDLE *broker)
{
    if(broker)*broker=common_base_srv_server;
    return common_base_srv_client;
}
DWORD common_base_srv_client_failure(DWORD error)
{
    return common_base_srv_server && WaitForSingleObject(common_base_srv_server,0)==WAIT_OBJECT_0 ? ERROR_INVALID_HANDLE : error;
}
static void CALLBACK common_base_srv_lost(PTP_CALLBACK_INSTANCE instance,void *context,PTP_WAIT wait,TP_WAIT_RESULT result)
{
    (void)instance;
    (void)wait;
    if(result==WAIT_OBJECT_0)common_base_srv_on_loss(context);
}
DWORD common_base_srv_client_watch_broker(void (*notify)(void *),void *context)
{
    if(!notify)return ERROR_INVALID_PARAMETER;
    if(!common_base_srv_server || common_base_srv_monitor)return ERROR_INVALID_STATE;
    common_base_srv_monitor=CreateThreadpoolWait(common_base_srv_lost,context,NULL);
    if(!common_base_srv_monitor)return GetLastError();
    common_base_srv_on_loss=notify;
    SetThreadpoolWait(common_base_srv_monitor,common_base_srv_server,NULL);
    return 0;
}
void common_base_srv_client_stop_broker_watch(void)
{
    if(!common_base_srv_monitor)return;
    SetThreadpoolWait(common_base_srv_monitor,NULL,NULL);
    WaitForThreadpoolWaitCallbacks(common_base_srv_monitor,TRUE);
    CloseThreadpoolWait(common_base_srv_monitor);
    common_base_srv_monitor=NULL;
}
void common_base_srv_client_on_disconnect(void (*clean)(void)) { common_base_srv_cleanup=clean; }

static void common_base_srv_release_connection(void)
{
    if(common_base_srv_client.connection)RpcSmDestroyClientContext(&common_base_srv_client.connection);
    if(common_base_srv_client.binding)RpcBindingFree(&common_base_srv_client.binding);
    lib_win32_handle_discard(&common_base_srv_client.process);
    lib_win32_handle_discard(&common_base_srv_server);
    lib_win32_handle_discard(&common_base_srv_shutdown_event);
    lib_win32_handle_discard(&common_base_srv_console_close);
    lib_win32_handle_discard(&common_base_srv_wow_close);
    ZeroMemory(&common_base_srv_client,sizeof(common_base_srv_client));
}
void common_base_srv_client_disconnect_current(void)
{
    DWORD status;
    common_base_srv_client_stop_broker_watch();
    if(common_base_srv_cleanup)common_base_srv_cleanup();
    common_base_srv_cleanup=NULL;
    if(common_base_srv_client.connection && !common_base_srv_client_failure(0))
        COMMON_RPC_ASYNC_WAIT(status,common_base_srv_server,INFINITE,Client_Disconnect,
            common_base_srv_client.binding,common_base_srv_client.process,common_base_srv_client.generation,&common_base_srv_client.connection);
    common_base_srv_release_connection();
}

DWORD common_base_srv_client_connect_current_timeout(DWORD milliseconds)
{
    common_base_srv_broker_rpc_scope scope;
    RPC_IF_ID service;
    DWORD protocol=0,status;
    unsigned char local[APP_VERSION_BYTES]=APP_VERSION,remote[APP_VERSION_BYTES]={0};
    ULONGLONG deadline=milliseconds==INFINITE ? 0 : GetTickCount64()+milliseconds;
    if(common_base_srv_client.connection)return ERROR_ALREADY_EXISTS;
    if(!milliseconds)return ERROR_TIMEOUT;
    if(!common_base_srv_broker_rpc_capture_scope(&scope))return GetLastError();
    status=lib_win32_rpc_bind_local(scope.endpoint,&common_base_srv_client.binding);
    if(status)return status;
    common_base_srv_client.process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_DUP_HANDLE|SYNCHRONIZE,
        FALSE,GetCurrentProcessId());
    if(!common_base_srv_client.process)status=GetLastError();
    else if(!lib_win32_rpc_remaining_ms(deadline))status=ERROR_TIMEOUT;
    else COMMON_RPC_ASYNC_WAIT(status,NULL,lib_win32_rpc_remaining_ms(deadline),Client_Connect,
        common_base_srv_client.binding,common_base_srv_client.process,APP_PROTOCOL_VERSION,local,&protocol,remote,
        &common_base_srv_client.connection,&common_base_srv_client.generation,&common_base_srv_server,&common_base_srv_shutdown_event,&common_base_srv_console_close,&common_base_srv_wow_close);
    if(status==RPC_S_UNKNOWN_IF) {
        status=RpcIfInqId(Client_vdm_service_v83_0_c_ifspec,&service);
        if(!status)status=common_rpc_classify_interface(common_base_srv_client.binding,&service,deadline);
    }
    if(!status && (protocol!=APP_PROTOCOL_VERSION || memcmp(local,remote,sizeof(local))))
        status=ERROR_REVISION_MISMATCH;
    if(status==ERROR_REVISION_MISMATCH)
        fprintf(stderr,"NTSRV version mismatch (expected %s protocol %u)\n",APP_VERSION,APP_PROTOCOL_VERSION);
    if(!status && (!common_base_srv_client.connection || !common_base_srv_client.generation || !common_base_srv_server))status=ERROR_INVALID_DATA;
    if(status)common_base_srv_release_connection();
    return status;
}
DWORD common_base_srv_client_connect_current(void) { return common_base_srv_client_connect_current_timeout(INFINITE); }

static DWORD common_base_srv_retain(HANDLE source,HANDLE *owned)
{
    if(!owned)return ERROR_INVALID_PARAMETER;
    *owned=NULL;
    if(!source)return ERROR_INVALID_STATE;
    HANDLE self=GetCurrentProcess();
    return DuplicateHandle(self,source,self,owned,0,FALSE,DUPLICATE_SAME_ACCESS) ? 0 : GetLastError();
}
DWORD common_base_srv_client_broker_process(HANDLE *owned) { return common_base_srv_retain(common_base_srv_server,owned); }
DWORD common_base_srv_client_worker_shutdown_event(HANDLE *owned) { return !common_base_srv_shutdown_event && owned ? ERROR_ACCESS_DENIED : common_base_srv_retain(common_base_srv_shutdown_event,owned); }
DWORD common_base_srv_client_worker_controls(HANDLE *broker,HANDLE *shutdown,HANDLE *console,HANDLE *wow)
{
    if(!broker || !shutdown || !console || !wow)return ERROR_INVALID_PARAMETER;
    *broker=common_base_srv_server;
    *shutdown=common_base_srv_shutdown_event;
    *console=common_base_srv_console_close;
    *wow=common_base_srv_wow_close;
    return common_base_srv_server && common_base_srv_shutdown_event ? common_base_srv_client_failure(0) : ERROR_INVALID_STATE;
}

DWORD common_base_srv_client_request_participant_exit(void)
{ COMMON_BASE_SRV_RETURN(Client_RequestParticipantExit,COMMON_PROTOCOL_EXIT_PARTICIPANT); }
DWORD common_base_srv_client_request_console_exit(void)
{ COMMON_BASE_SRV_RETURN(Client_RequestParticipantExit,COMMON_PROTOCOL_EXIT_CONSOLE); }
DWORD common_base_srv_client_request_frontend(HANDLE capability)
{ COMMON_BASE_SRV_RETURN(Client_RequestFrontend,capability); }
DWORD common_base_srv_client_bind_native_target(DWORD request,HANDLE target,HANDLE receipt)
{ COMMON_BASE_SRV_RETURN(Client_BindNativeTarget,request,target,receipt); }
DWORD common_base_srv_client_start_native_worker(DWORD type,HANDLE *worker)
{
    DWORD error;
    if(!worker)return ERROR_INVALID_PARAMETER;
    *worker=NULL;
    COMMON_BASE_SRV_INVOKE(error,TRUE,common_protocol_native_launch_type_is_valid(type),Client_StartNativeWorker,type,worker);
    if(!error && !*worker)return ERROR_INVALID_DATA;
    return common_base_srv_release(error,worker,NULL,NULL);
}
DWORD common_base_srv_client_report_current_console_members(void)
{
    DWORD *members,count;
    DWORD status=lib_win32_process_observation_console_members_read(16,4096,0,&members,&count);
    if(status)return status;
    COMMON_BASE_SRV_CALL(status,Client_ReportConsoleMembers,count,members);
    lib_win32_process_observation_console_members_release(members);
    return status;
}
