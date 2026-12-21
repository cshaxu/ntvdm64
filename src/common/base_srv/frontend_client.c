/* Frontend-role facade. Connection lifetime stays in the process core;
 * instance selection is explicit and presentation stays with the adapter. */
#include "frontend_client.h"
#include "base_rpc_client.h"
#include "base_rpc_client_internal.h"
#include "common/rpc/call.h"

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
    DWORD error=OpenNtBaseClientFailure(0);
    if(error)return error;
    if(!common_rpc_connected(&client))return ERROR_INVALID_STATE;
    COMMON_RPC_ASYNC(error,Client_FrontendStartupResult,COMMON_RPC_PEER(&client),capability,status);
    return OpenNtBaseClientFailure(error);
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

DWORD OpenNtBaseClientRegisterFrontendRoot(HANDLE capability,common_frontend_key *key)
{
    HANDLE server=NULL;
    common_rpc_connection client=OpenNtBaseClientControlConnection(&server);
    LONGLONG instance=0;ULONG frontend_generation=0;
    if(!key)return ERROR_INVALID_PARAMETER;
    ZeroMemory(key,sizeof(*key));
    DWORD error;
    if(!common_rpc_connected(&client))return ERROR_INVALID_STATE;
    error=OpenNtBaseClientFailure(0);if(error)return error;
    COMMON_RPC_ASYNC_WAIT(error,server,INFINITE,Client_RegisterFrontendRoot,
        COMMON_RPC_PEER(&client),capability,&instance,&frontend_generation);
    error=OpenNtBaseClientFailure(error);
    if(!error){key->instance=(uint64_t)instance;key->generation=frontend_generation;}
    return error;
}

/* These requests share failure precedence. Close and unregister validate
 * the key first, and quiescence reports a latched failure first. */
static DWORD begin_frontend_request(common_rpc_connection *client,HANDLE *server,
    const common_frontend_key *key)
{
    DWORD error;
    *client=OpenNtBaseClientControlConnection(server);
    if(!common_rpc_connected(client))return ERROR_INVALID_STATE;
    error=OpenNtBaseClientFailure(0);if(error)return error;
    if(!valid_key(key))return ERROR_INVALID_PARAMETER;
    return ERROR_SUCCESS;
}

DWORD OpenNtBaseClientRegisterFrontendLease(const common_frontend_key *key,uint64_t console_window,DWORD creator_pid,
    BOOL borrowed,HANDLE retire,HANDLE restored)
{
    HANDLE server;
    common_rpc_connection client;
    DWORD error=begin_frontend_request(&client,&server,key);if(error)return error;
    COMMON_RPC_ASYNC_WAIT(error,server,INFINITE,Client_RegisterFrontendLease,
        FRONTEND_ID(&client,key),(LONGLONG)console_window,creator_pid,borrowed!=FALSE,retire,restored);
    return OpenNtBaseClientFailure(error);
}

DWORD OpenNtBaseClientFrontendJoinCandidate(const common_frontend_key *key,DWORD *nonce,DWORD *candidate_pid)
{
    HANDLE server;
    common_rpc_connection client;
    DWORD error;
    if(!nonce || !candidate_pid)return ERROR_INVALID_PARAMETER;
    *nonce=*candidate_pid=0;
    error=begin_frontend_request(&client,&server,key);if(error)return error;
    COMMON_RPC_ASYNC_WAIT(error,server,INFINITE,Client_FrontendJoinCandidate,
        FRONTEND_ID(&client,key),nonce,candidate_pid);
    error=OpenNtBaseClientFailure(error);
    if(error)*nonce=*candidate_pid=0;
    return error;
}

DWORD OpenNtBaseClientFrontendJoinDecision(const common_frontend_key *key,DWORD nonce,BOOL same_console)
{
    HANDLE server;
    common_rpc_connection client;
    DWORD error=begin_frontend_request(&client,&server,key);if(error)return error;
    COMMON_RPC_ASYNC_WAIT(error,server,INFINITE,Client_FrontendJoinDecision,
        FRONTEND_ID(&client,key),nonce,same_console!=FALSE);
    return OpenNtBaseClientFailure(error);
}

DWORD OpenNtBaseClientFrontendLeaseReady(const common_frontend_key *key)
{
    HANDLE server;
    common_rpc_connection client;
    DWORD error=begin_frontend_request(&client,&server,key);if(error)return error;
    COMMON_RPC_ASYNC_WAIT(error,server,INFINITE,Client_FrontendLeaseReady,
        FRONTEND_ID(&client,key));
    return OpenNtBaseClientFailure(error);
}

DWORD OpenNtBaseClientFrontendRequest(const common_frontend_key *key,DWORD *request,HANDLE *worker)
{
    HANDLE server;
    common_rpc_connection client;
    DWORD error;
    if (!request || !worker) return ERROR_INVALID_PARAMETER;
    *request=0;*worker=NULL;
    error=begin_frontend_request(&client,&server,key);if(error)return error;
    COMMON_RPC_ASYNC_WAIT(error,server,INFINITE,Client_FrontendRequest,
        FRONTEND_ID(&client,key),request,worker);
    error=OpenNtBaseClientFailure(error);
    if (error) {
        common_rpc_discard(worker);
        *request=0;
    }
    return error;
}

DWORD OpenNtBaseClientAttachFrontendRequest(const common_frontend_key *key,DWORD request,HANDLE pipe,HANDLE ready,DWORD *generation)
{
    HANDLE server;
    common_rpc_connection client;
    DWORD error;
    if (!generation) return ERROR_INVALID_PARAMETER;
    *generation=0;
    error=begin_frontend_request(&client,&server,key);if(error)return error;
    COMMON_RPC_ASYNC_WAIT(error,server,INFINITE,Client_AttachFrontendRequest,
        FRONTEND_ID(&client,key),request,pipe,ready);
    error=OpenNtBaseClientFailure(error);
    if (!error) *generation=key->generation;
    return error;
}

DWORD OpenNtBaseClientRegisterEmbeddedFrontend(const common_frontend_location *location,
    common_frontend_key *key,HANDLE *notification,HANDLE *retire)
{
    HANDLE server=NULL;
    common_rpc_connection client=OpenNtBaseClientControlConnection(&server);
    DWORD error;
    LONGLONG instance=0;ULONG generation=0;
    if(!location || !key || !notification || !retire)return ERROR_INVALID_PARAMETER;
    ZeroMemory(key,sizeof(*key));*notification=*retire=NULL;
    if(!common_rpc_connected(&client))return ERROR_INVALID_STATE;
    error=OpenNtBaseClientFailure(0);if(error)return error;
    COMMON_RPC_ASYNC_WAIT(error,server,INFINITE,Client_RegisterEmbeddedFrontend,
        COMMON_RPC_PEER(&client),(LONGLONG)location->vm,
            (LONGLONG)location->incarnation,&instance,&generation,notification,retire);
    error=OpenNtBaseClientFailure(error);
    if(!error){key->instance=(uint64_t)instance;key->generation=generation;}
    else {
        common_rpc_discard(notification);
        common_rpc_discard(retire);
    }
    return error;
}

static DWORD retire_instance(const common_frontend_key *key,BOOL unregister)
{
    HANDLE server;
    common_rpc_connection client;
    DWORD error;
    if(!valid_key(key))return ERROR_INVALID_PARAMETER;
    client=OpenNtBaseClientControlConnection(&server);
    if(!common_rpc_connected(&client))return ERROR_INVALID_STATE;
    error=OpenNtBaseClientFailure(0);if(error)return error;
    COMMON_RPC_ASYNC_WAIT(error,server,INFINITE,
        (unregister ? Client_UnregisterFrontendInstance : Client_CloseFrontendInstance),
        FRONTEND_ID(&client,key));
    return OpenNtBaseClientFailure(error);
}

DWORD OpenNtBaseClientCloseFrontendInstance(const common_frontend_key *key)
{ return retire_instance(key,FALSE); }

DWORD OpenNtBaseClientUnregisterFrontendInstance(const common_frontend_key *key)
{ return retire_instance(key,TRUE); }
