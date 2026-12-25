#include "lib-win32/process-observation/console_members_interface.h"
#include "base_rpc_client_internal.h"
#include "scope.h"
#include "common/protocol/version.h"
#include "common/protocol/frontend_lifecycle.h"
#include "common/rpc/interface_query.h"
#include "lib-win32/rpc/local_binding_interface.h"
#include <stdio.h>

/* Startup publishes one connection. Join its borrowers before disconnect. */
static common_rpc_connection client;
static HANDLE server,shutdown_event,console_close,wow_close;
static void (*cleanup)(void);
static PTP_WAIT monitor;
static void (*on_loss)(void *);

common_rpc_connection OpenNtBaseClientControlConnection(HANDLE *broker)
{
    if(broker)*broker=server;
    return client;
}
DWORD OpenNtBaseClientFailure(DWORD error)
{
    return server && WaitForSingleObject(server,0)==WAIT_OBJECT_0 ? ERROR_INVALID_HANDLE : error;
}
static void CALLBACK lost(PTP_CALLBACK_INSTANCE instance,void *context,PTP_WAIT wait,TP_WAIT_RESULT result)
{
    (void)instance;
    (void)wait;
    if(result==WAIT_OBJECT_0)on_loss(context);
}
DWORD OpenNtBaseClientWatchBroker(void (*notify)(void *),void *context)
{
    if(!notify)return ERROR_INVALID_PARAMETER;
    if(!server || monitor)return ERROR_INVALID_STATE;
    monitor=CreateThreadpoolWait(lost,context,NULL);
    if(!monitor)return GetLastError();
    on_loss=notify;
    SetThreadpoolWait(monitor,server,NULL);
    return 0;
}
void OpenNtBaseClientStopBrokerWatch(void)
{
    if(!monitor)return;
    SetThreadpoolWait(monitor,NULL,NULL);
    WaitForThreadpoolWaitCallbacks(monitor,TRUE);
    CloseThreadpoolWait(monitor);
    monitor=NULL;
}
void OpenNtBaseClientOnDisconnect(void (*clean)(void)) { cleanup=clean; }

static void release_connection(void)
{
    if(client.connection)RpcSmDestroyClientContext(&client.connection);
    if(client.binding)RpcBindingFree(&client.binding);
    lib_win32_handle_discard(&client.process);
    lib_win32_handle_discard(&server);
    lib_win32_handle_discard(&shutdown_event);
    lib_win32_handle_discard(&console_close);
    lib_win32_handle_discard(&wow_close);
    ZeroMemory(&client,sizeof(client));
}
void OpenNtBaseClientDisconnectCurrent(void)
{
    DWORD status;
    OpenNtBaseClientStopBrokerWatch();
    if(cleanup)cleanup();
    cleanup=NULL;
    if(client.connection && !OpenNtBaseClientFailure(0))
        COMMON_RPC_ASYNC_WAIT(status,server,INFINITE,Client_Disconnect,
            client.binding,client.process,client.generation,&client.connection);
    release_connection();
}

DWORD OpenNtBaseClientConnectCurrentTimeout(DWORD milliseconds)
{
    broker_rpc_scope scope;
    RPC_IF_ID service;
    DWORD protocol=0,status;
    unsigned char local[APP_VERSION_BYTES]=APP_VERSION,remote[APP_VERSION_BYTES]={0};
    ULONGLONG deadline=milliseconds==INFINITE ? 0 : GetTickCount64()+milliseconds;
    if(client.connection)return ERROR_ALREADY_EXISTS;
    if(!milliseconds)return ERROR_TIMEOUT;
    if(!broker_rpc_capture_scope(&scope))return GetLastError();
    status=lib_win32_rpc_bind_local(scope.endpoint,&client.binding);
    if(status)return status;
    client.process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_DUP_HANDLE|SYNCHRONIZE,
        FALSE,GetCurrentProcessId());
    if(!client.process)status=GetLastError();
    else if(!lib_win32_rpc_remaining_ms(deadline))status=ERROR_TIMEOUT;
    else COMMON_RPC_ASYNC_WAIT(status,NULL,lib_win32_rpc_remaining_ms(deadline),Client_Connect,
        client.binding,client.process,APP_PROTOCOL_VERSION,local,&protocol,remote,
        &client.connection,&client.generation,&server,&shutdown_event,&console_close,&wow_close);
    if(status==RPC_S_UNKNOWN_IF) {
        status=RpcIfInqId(Client_vdm_service_v83_0_c_ifspec,&service);
        if(!status)status=common_rpc_classify_interface(client.binding,&service,deadline);
    }
    if(!status && (protocol!=APP_PROTOCOL_VERSION || memcmp(local,remote,sizeof(local))))
        status=ERROR_REVISION_MISMATCH;
    if(status==ERROR_REVISION_MISMATCH)
        fprintf(stderr,"NTSRV version mismatch (expected %s protocol %u)\n",APP_VERSION,APP_PROTOCOL_VERSION);
    if(!status && (!client.connection || !client.generation || !server))status=ERROR_INVALID_DATA;
    if(status)release_connection();
    return status;
}
DWORD OpenNtBaseClientConnectCurrent(void) { return OpenNtBaseClientConnectCurrentTimeout(INFINITE); }

static DWORD retain(HANDLE source,HANDLE *owned)
{
    if(!owned)return ERROR_INVALID_PARAMETER;
    *owned=NULL;
    if(!source)return ERROR_INVALID_STATE;
    HANDLE self=GetCurrentProcess();
    return DuplicateHandle(self,source,self,owned,0,FALSE,DUPLICATE_SAME_ACCESS) ? 0 : GetLastError();
}
DWORD OpenNtBaseClientBrokerProcess(HANDLE *owned) { return retain(server,owned); }
DWORD OpenNtBaseClientWorkerShutdownEvent(HANDLE *owned) { return !shutdown_event && owned ? ERROR_ACCESS_DENIED : retain(shutdown_event,owned); }
DWORD OpenNtBaseClientWorkerControls(HANDLE *broker,HANDLE *shutdown,HANDLE *console,HANDLE *wow)
{
    if(!broker || !shutdown || !console || !wow)return ERROR_INVALID_PARAMETER;
    *broker=server;
    *shutdown=shutdown_event;
    *console=console_close;
    *wow=wow_close;
    return server && shutdown_event ? OpenNtBaseClientFailure(0) : ERROR_INVALID_STATE;
}

DWORD OpenNtBaseClientRequestParticipantExit(void)
{ BASE_RETURN(Client_RequestParticipantExit,OPENNT_EXIT_PARTICIPANT); }
DWORD OpenNtBaseClientRequestConsoleExit(void)
{ BASE_RETURN(Client_RequestParticipantExit,OPENNT_EXIT_CONSOLE); }
DWORD OpenNtBaseClientRequestFrontend(HANDLE capability)
{ BASE_RETURN(Client_RequestFrontend,capability); }
DWORD OpenNtBaseClientBindNativeTarget(DWORD request,HANDLE target,HANDLE receipt)
{ BASE_RETURN(Client_BindNativeTarget,request,target,receipt); }
DWORD OpenNtBaseClientStartNativeWorker(DWORD type,HANDLE *worker)
{
    DWORD error;
    if(!worker)return ERROR_INVALID_PARAMETER;
    *worker=NULL;
    BASE_INVOKE(error,TRUE,OpenNtBaseNativeLaunchTypeIsValid(type),Client_StartNativeWorker,type,worker);
    if(!error && !*worker)return ERROR_INVALID_DATA;
    return base_release(error,worker,NULL,NULL);
}
DWORD OpenNtBaseClientReportCurrentConsoleMembers(void)
{
    DWORD *members,count;
    DWORD status=lib_win32_process_observation_console_members_read(16,4096,0,&members,&count);
    if(status)return status;
    BASE_CALL(status,Client_ReportConsoleMembers,count,members);
    lib_win32_process_observation_console_members_release(members);
    return status;
}
