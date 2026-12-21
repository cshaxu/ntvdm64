/* Frontend-role facade. Connection lifetime stays in the process core;
 * instance selection is explicit and presentation stays with the adapter. */
#include "frontend_client.h"
#include "base_rpc_client_internal.h"

DWORD OpenNtBaseClientStartFrontend(uint64_t window,BOOL borrowed,
    HANDLE *root,HANDLE *capability,HANDLE *restored)
{
    common_rpc_connection peer=OpenNtBaseClientControlConnection(NULL);
    DWORD error;
    if(!root || !capability || !restored)return ERROR_INVALID_PARAMETER;
    *root=*capability=*restored=NULL;
    BASE_CALL(error,peer,Client_StartFrontend,(LONGLONG)window,borrowed!=FALSE,root,capability,restored);
    if(error) {
        common_rpc_discard(root);
        common_rpc_discard(capability);
        common_rpc_discard(restored);
    }
    return error;
}

DWORD OpenNtBaseClientWaitFrontendConsoleRestored(void)
{
    common_rpc_connection peer=OpenNtBaseClientControlConnection(NULL);
    DWORD error;
    BASE_CALL(error,peer,Client_WaitFrontendConsoleRestored);
    return error;
}

#define FRONTEND_ID(view,k) COMMON_RPC_PEER(view),(LONGLONG)(k)->instance,(k)->generation

static BOOL valid_key(const common_frontend_key *key)
{
    return key && key->instance && key->generation;
}

/* Role notifications may outlive the last worker. Only requests tied to
 * the server wait set borrow its process handle for cancellation. */
typedef error_status_t (*key_notification)(PRPC_ASYNC_STATE,handle_t,VDM_CONNECTION,
    HANDLE,ULONG,LONGLONG,ULONG);
static DWORD notify(const common_frontend_key *key,key_notification invoke,BOOL watch)
{
    HANDLE server=NULL;
    common_rpc_connection client=OpenNtBaseClientControlConnection(watch ? &server : NULL);
    DWORD error=OpenNtBaseClientFailure(0);
    if(error)return error;
    if(!common_rpc_connected(&client))return ERROR_INVALID_STATE;
    if(!valid_key(key))return ERROR_INVALID_PARAMETER;
    COMMON_RPC_ASYNC_WAIT(error,server,INFINITE,invoke,FRONTEND_ID(&client,key));
    return OpenNtBaseClientFailure(error);
}

DWORD OpenNtBaseClientFrontendIoDisconnected(const common_frontend_key *key)
{ return notify(key,Client_FrontendIoDisconnected,FALSE); }

DWORD OpenNtBaseClientFrontendConsoleRestored(const common_frontend_key *key)
{ return notify(key,Client_FrontendConsoleRestored,FALSE); }

DWORD OpenNtBaseClientFrontendCloseQuiesced(const common_frontend_key *key)
{ return notify(key,Client_FrontendCloseQuiesced,TRUE); }

DWORD OpenNtBaseClientFrontendStartupResult(HANDLE capability,DWORD status)
{
    common_rpc_connection client=OpenNtBaseClientControlConnection(NULL);
    DWORD error;
    BASE_CALL(error,client,Client_FrontendStartupResult,capability,status);
    return error;
}

DWORD OpenNtBaseClientRetireWorkerlessFrontend(const common_frontend_key *key,DWORD *retired)
{
    common_rpc_connection client=OpenNtBaseClientControlConnection(NULL);
    DWORD local=0,error=OpenNtBaseClientFailure(0);
    if(error)return error;
    if(!retired)return ERROR_INVALID_PARAMETER;
    if(!common_rpc_connected(&client))return ERROR_INVALID_STATE;
    if(!valid_key(key))return ERROR_INVALID_PARAMETER;
    COMMON_RPC_ASYNC(error,Client_RetireWorkerlessFrontend,FRONTEND_ID(&client,key),&local);
    if(!error)*retired=local;
    return OpenNtBaseClientFailure(error);
}

DWORD OpenNtBaseClientFrontendStateChanged(const common_frontend_key *key,HANDLE *state_changed)
{
    common_rpc_connection client=OpenNtBaseClientControlConnection(NULL);
    DWORD error;
    if(!state_changed)return ERROR_INVALID_PARAMETER;
    *state_changed=NULL;
    error=OpenNtBaseClientFailure(0);if(error)return error;
    if(!common_rpc_connected(&client))return ERROR_INVALID_STATE;
    if(!valid_key(key))return ERROR_INVALID_PARAMETER;
    COMMON_RPC_ASYNC(error,Client_FrontendStateChanged,FRONTEND_ID(&client,key),state_changed);
    error=OpenNtBaseClientFailure(error);
    if(error)common_rpc_discard(state_changed);
    return !error && !*state_changed ? ERROR_INVALID_HANDLE : error;
}

/* Server-bound requests check connection, failure, then key in that order.
 * The typed stub owns the operation-specific arguments only. */
#define SERVER_REQUEST(status,valid,stub,...) do { \
    HANDLE server; \
    common_rpc_connection peer=OpenNtBaseClientControlConnection(&server); \
    (status)=common_rpc_connected(&peer) ? OpenNtBaseClientFailure(0) : ERROR_INVALID_STATE; \
    if(!(status) && !(valid)) (status)=ERROR_INVALID_PARAMETER; \
    if(!(status)) { \
        COMMON_RPC_ASYNC_WAIT(status,server,INFINITE,stub,COMMON_RPC_PEER(&peer),__VA_ARGS__); \
        (status)=OpenNtBaseClientFailure(status); \
    } \
} while(0)

#define FRONTEND_REQUEST(status,key,stub,...) \
    SERVER_REQUEST(status,valid_key(key),stub,(LONGLONG)(key)->instance,(key)->generation,__VA_ARGS__)

DWORD OpenNtBaseClientRegisterFrontendRoot(HANDLE capability,common_frontend_key *key)
{
    LONGLONG instance=0;ULONG frontend_generation=0;
    if(!key)return ERROR_INVALID_PARAMETER;
    ZeroMemory(key,sizeof(*key));
    DWORD error;
    SERVER_REQUEST(error,TRUE,Client_RegisterFrontendRoot,capability,&instance,&frontend_generation);
    if(!error){key->instance=(uint64_t)instance;key->generation=frontend_generation;}
    return error;
}

DWORD OpenNtBaseClientRegisterFrontendLease(const common_frontend_key *key,uint64_t console_window,DWORD creator_pid,
    BOOL borrowed,HANDLE retire,HANDLE restored)
{
    DWORD error;
    FRONTEND_REQUEST(error,key,Client_RegisterFrontendLease,
        (LONGLONG)console_window,creator_pid,borrowed!=FALSE,retire,restored);
    return error;
}

DWORD OpenNtBaseClientFrontendJoinCandidate(const common_frontend_key *key,DWORD *nonce,DWORD *candidate_pid)
{
    DWORD error;
    if(!nonce || !candidate_pid)return ERROR_INVALID_PARAMETER;
    FRONTEND_REQUEST(error,key,Client_FrontendJoinCandidate,nonce,candidate_pid);
    if(error)*nonce=*candidate_pid=0;
    return error;
}

DWORD OpenNtBaseClientFrontendJoinDecision(const common_frontend_key *key,DWORD nonce,BOOL same_console)
{
    DWORD error;
    FRONTEND_REQUEST(error,key,Client_FrontendJoinDecision,nonce,same_console!=FALSE);
    return error;
}

DWORD OpenNtBaseClientFrontendRequest(const common_frontend_key *key,DWORD *request,HANDLE *worker)
{
    DWORD error;
    if(!request || !worker)return ERROR_INVALID_PARAMETER;
    *worker=NULL;
    FRONTEND_REQUEST(error,key,Client_FrontendRequest,request,worker);
    if(error) {
        common_rpc_discard(worker);
        *request=0;
    }
    return error;
}

DWORD OpenNtBaseClientAttachFrontendRequest(const common_frontend_key *key,DWORD request,HANDLE pipe,HANDLE ready)
{
    DWORD error;
    FRONTEND_REQUEST(error,key,Client_AttachFrontendRequest,request,pipe,ready);
    return error;
}

DWORD OpenNtBaseClientRegisterEmbeddedFrontend(const common_frontend_location *location,
    common_frontend_key *key,HANDLE *notification,HANDLE *retire)
{
    DWORD error;
    LONGLONG instance=0;ULONG generation=0;
    if(!location || !key || !notification || !retire)return ERROR_INVALID_PARAMETER;
    ZeroMemory(key,sizeof(*key));*notification=*retire=NULL;
    SERVER_REQUEST(error,TRUE,Client_RegisterEmbeddedFrontend,(LONGLONG)location->vm,
        (LONGLONG)location->incarnation,&instance,&generation,notification,retire);
    if(!error){key->instance=(uint64_t)instance;key->generation=generation;}
    else {
        common_rpc_discard(notification);
        common_rpc_discard(retire);
    }
    return error;
}

static DWORD instance_notice(const common_frontend_key *key,key_notification invoke,BOOL retire)
{
    DWORD error;
    /* Retirement rejects invalid keys even after disconnect. */
    if(retire && !valid_key(key))return ERROR_INVALID_PARAMETER;
    SERVER_REQUEST(error,retire || valid_key(key),invoke,(LONGLONG)key->instance,key->generation);
    return error;
}

DWORD OpenNtBaseClientCloseFrontendInstance(const common_frontend_key *key)
{ return instance_notice(key,Client_CloseFrontendInstance,TRUE); }

DWORD OpenNtBaseClientUnregisterFrontendInstance(const common_frontend_key *key)
{ return instance_notice(key,Client_UnregisterFrontendInstance,TRUE); }

DWORD OpenNtBaseClientFrontendLeaseReady(const common_frontend_key *key)
{ return instance_notice(key,Client_FrontendLeaseReady,FALSE); }
