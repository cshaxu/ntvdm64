/* Frontend-role facade. Connection lifetime stays in the process core;
 * instance selection is explicit and presentation stays with the adapter. */
#include "frontend_client.h"
#include "base_rpc_client_internal.h"

DWORD OpenNtBaseClientStartFrontend(uint64_t window,BOOL borrowed,
    HANDLE *root,HANDLE *capability,HANDLE *restored)
{
    DWORD error;
    if(!root || !capability || !restored)return ERROR_INVALID_PARAMETER;
    *root=*capability=*restored=NULL;
    BASE_CALL(error,Client_StartFrontend,(LONGLONG)window,borrowed!=FALSE,root,capability,restored);
    if(error) {
        common_rpc_discard(root);
        common_rpc_discard(capability);
        common_rpc_discard(restored);
    }
    return error;
}

DWORD OpenNtBaseClientWaitFrontendConsoleRestored(void)
{
    DWORD error;
    BASE_CALL(error,Client_WaitFrontendConsoleRestored);
    return error;
}

#define FRONTEND_ID(view,k) COMMON_RPC_PEER(view),(LONGLONG)(k)->instance,(k)->generation

static BOOL valid_key(const common_frontend_key *key)
{
    return key && key->instance && key->generation;
}

/* Role notifications may outlive the last worker. Only requests tied to
 * the server wait set borrow its process handle for cancellation. */
DWORD OpenNtBaseClientFrontendNotice(const common_frontend_key *key,enum frontend_notice action)
{
    HANDLE server=NULL;
    BOOL watch=action!=FE_NOTICE_DETACHED && action!=FE_NOTICE_RESTORED;
    common_rpc_connection client=OpenNtBaseClientControlConnection(watch ? &server : NULL);
    BOOL connected=common_rpc_connected(&client);
    if(action<FE_NOTICE_DETACHED || action>FE_NOTICE_UNREGISTER)return ERROR_INVALID_PARAMETER;
    if((action==FE_NOTICE_CLOSE || action==FE_NOTICE_UNREGISTER) && !valid_key(key))
        return ERROR_INVALID_PARAMETER;
    if(action>=FE_NOTICE_READY && !connected)return ERROR_INVALID_STATE;
    DWORD error=OpenNtBaseClientFailure(0);
    if(error)return error;
    if(!connected)return ERROR_INVALID_STATE;
    if(!valid_key(key))return ERROR_INVALID_PARAMETER;
    COMMON_RPC_ASYNC_WAIT(error,server,INFINITE,Client_FrontendNotice,FRONTEND_ID(&client,key),action);
    return OpenNtBaseClientFailure(error);
}

DWORD OpenNtBaseClientFrontendStartupResult(HANDLE capability,DWORD status)
{
    DWORD error;
    BASE_CALL(error,Client_FrontendStartupResult,capability,status);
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

DWORD OpenNtBaseClientRegisterFrontendRoot(HANDLE capability,common_frontend_key *key,HANDLE *changed)
{
    LONGLONG instance=0;ULONG frontend_generation=0;
    if(!key || !changed)return ERROR_INVALID_PARAMETER;
    ZeroMemory(key,sizeof(*key));*changed=NULL;
    DWORD error;
    SERVER_REQUEST(error,TRUE,Client_RegisterFrontendRoot,capability,&instance,&frontend_generation,changed);
    if(error)common_rpc_discard(changed);
    else if(!*changed)return ERROR_INVALID_HANDLE;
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
    common_frontend_key *key,HANDLE *notification,HANDLE *retire,HANDLE *changed)
{
    DWORD error;
    LONGLONG instance=0;ULONG generation=0;
    if(!location || !key || !notification || !retire || !changed)return ERROR_INVALID_PARAMETER;
    ZeroMemory(key,sizeof(*key));*notification=*retire=*changed=NULL;
    SERVER_REQUEST(error,TRUE,Client_RegisterEmbeddedFrontend,(LONGLONG)location->vm,
        (LONGLONG)location->incarnation,&instance,&generation,notification,retire,changed);
    if(!error && (!*notification || !*retire || !*changed))error=ERROR_INVALID_HANDLE;
    if(!error){key->instance=(uint64_t)instance;key->generation=generation;}
    else {
        common_rpc_discard(notification);
        common_rpc_discard(retire);
        common_rpc_discard(changed);
    }
    return error;
}
