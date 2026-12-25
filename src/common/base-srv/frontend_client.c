#include "frontend_client_interface.h"
#include "base_rpc_client_internal.h"

static BOOL common_base_srv_identified(const common_frontend_key *key)
{ return key && key->instance && key->generation; }

DWORD common_base_srv_client_start_frontend(uint64_t window,BOOL borrowed,HANDLE *root,HANDLE *capability,HANDLE *restored)
{
    DWORD error;
    if(!root || !capability || !restored)return ERROR_INVALID_PARAMETER;
    *root=*capability=*restored=NULL;
    COMMON_BASE_SRV_WAIT(error,Client_StartFrontend,window,!!borrowed,root,capability,restored);
    if(!error && (!*root || !*capability || !*restored))error=ERROR_INVALID_DATA;
    return common_base_srv_release(error,root,capability,restored);
}

DWORD common_base_srv_client_wait_frontend_console_restored(void)
{
    DWORD error;
    COMMON_BASE_SRV_WAIT(error,Client_WaitFrontendConsoleRestored);
    return error;
}
DWORD common_base_srv_client_frontend_startup_result(HANDLE capability,DWORD status)
{ COMMON_BASE_SRV_RETURN(Client_FrontendStartupResult,capability,status); }

DWORD common_base_srv_client_retire_workerless_frontend(const common_frontend_key *key,DWORD *retired)
{
    DWORD error,action=0;
    if(!retired || !common_base_srv_identified(key))return ERROR_INVALID_PARAMETER;
    COMMON_BASE_SRV_CALL(error,Client_RetireWorkerlessFrontend,*key,&action);
    if(!error)*retired=action;
    return error;
}

static DWORD common_base_srv_registration(DWORD error,common_frontend_key *key,HANDLE *changed,HANDLE *notification)
{
    if(!error && (!common_base_srv_identified(key) || !*changed || (notification && !*notification)))
        error=ERROR_INVALID_DATA;
    if(error)ZeroMemory(key,sizeof(*key));
    return common_base_srv_release(error,changed,notification,NULL);
}
DWORD common_base_srv_client_register_frontend_root(HANDLE token,common_frontend_key *key,HANDLE *changed)
{
    DWORD error;
    if(!key || !changed)return ERROR_INVALID_PARAMETER;
    *changed=NULL;
    COMMON_BASE_SRV_CALL(error,Client_RegisterFrontendRoot,token,key,changed);
    return common_base_srv_registration(error,key,changed,NULL);
}
DWORD common_base_srv_client_register_embedded_frontend(const common_protocol_frontend_location *where,common_frontend_key *key,
    HANDLE *notification,HANDLE *changed)
{
    DWORD error;
    if(!where || !key || !notification || !changed)return ERROR_INVALID_PARAMETER;
    *notification=*changed=NULL;
    COMMON_BASE_SRV_CALL(error,Client_RegisterEmbeddedFrontend,where->vm,where->incarnation,key,notification,changed);
    return common_base_srv_registration(error,key,changed,notification);
}

DWORD common_base_srv_client_register_frontend_lease(const common_frontend_key *key,uint64_t window,DWORD creator,
    BOOL borrowed,HANDLE restored)
{
    if(!common_base_srv_identified(key))return ERROR_INVALID_PARAMETER;
    COMMON_BASE_SRV_RETURN(Client_RegisterFrontendLease,*key,window,creator,!!borrowed,restored);
}
DWORD common_base_srv_client_frontend_join_candidate(const common_frontend_key *key,DWORD *nonce,DWORD *pid)
{
    DWORD error;
    if(!nonce || !pid)return ERROR_INVALID_PARAMETER;
    COMMON_BASE_SRV_INVOKE(error,FALSE,common_base_srv_identified(key),Client_FrontendJoinCandidate,*key,nonce,pid);
    if(error)*nonce=*pid=0;
    return error;
}
DWORD common_base_srv_client_frontend_join_decision(const common_frontend_key *key,DWORD nonce,BOOL same)
{
    if(!common_base_srv_identified(key))return ERROR_INVALID_PARAMETER;
    COMMON_BASE_SRV_RETURN(Client_FrontendJoinDecision,*key,nonce,!!same);
}
DWORD common_base_srv_client_frontend_request(const common_frontend_key *key,DWORD *request,HANDLE *worker)
{
    DWORD error;
    if(!request || !worker)return ERROR_INVALID_PARAMETER;
    *worker=NULL;
    COMMON_BASE_SRV_INVOKE(error,TRUE,common_base_srv_identified(key),Client_FrontendRequest,*key,request,worker);
    if(!error && !!*request!=!!*worker)error=ERROR_INVALID_DATA;
    if(error)*request=0;
    return common_base_srv_release(error,worker,NULL,NULL);
}
DWORD common_base_srv_client_attach_frontend_request(const common_frontend_key *key,DWORD request,HANDLE channel,HANDLE ready)
{
    if(!common_base_srv_identified(key))return ERROR_INVALID_PARAMETER;
    COMMON_BASE_SRV_RETURN(Client_AttachFrontendRequest,*key,request,channel,ready);
}
DWORD common_base_srv_client_frontend_notice(const common_frontend_key *key,enum common_protocol_frontend_notice action)
{
    DWORD error;
    if(action<COMMON_PROTOCOL_FE_NOTICE_DETACHED || action>COMMON_PROTOCOL_FE_NOTICE_UNREGISTER ||
        (action>=COMMON_PROTOCOL_FE_NOTICE_CLOSE && !common_base_srv_identified(key)))return ERROR_INVALID_PARAMETER;
    COMMON_BASE_SRV_INVOKE(error,action==COMMON_PROTOCOL_FE_NOTICE_READY,common_base_srv_identified(key),Client_FrontendNotice,*key,action);
    return error;
}
