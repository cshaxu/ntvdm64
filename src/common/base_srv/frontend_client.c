#include "frontend_client.h"
#include "base_rpc_client_internal.h"

static BOOL identified(const common_frontend_key *key)
{ return key && key->instance && key->generation; }

DWORD OpenNtBaseClientStartFrontend(uint64_t window,BOOL borrowed,HANDLE *root,HANDLE *capability,HANDLE *restored)
{
    DWORD error;
    if(!root || !capability || !restored)return ERROR_INVALID_PARAMETER;
    *root=*capability=*restored=NULL;
    BASE_WAIT(error,Client_StartFrontend,window,!!borrowed,root,capability,restored);
    if(!error && (!*root || !*capability || !*restored))error=ERROR_INVALID_DATA;
    return base_release(error,root,capability,restored);
}

DWORD OpenNtBaseClientWaitFrontendConsoleRestored(void)
{
    DWORD error;
    BASE_WAIT(error,Client_WaitFrontendConsoleRestored);
    return error;
}
DWORD OpenNtBaseClientFrontendStartupResult(HANDLE capability,DWORD status)
{ BASE_RETURN(Client_FrontendStartupResult,capability,status); }

DWORD OpenNtBaseClientRetireWorkerlessFrontend(const common_frontend_key *key,DWORD *retired)
{
    DWORD error,action=0;
    if(!retired || !identified(key))return ERROR_INVALID_PARAMETER;
    BASE_CALL(error,Client_RetireWorkerlessFrontend,*key,&action);
    if(!error)*retired=action;
    return error;
}

static DWORD registration(DWORD error,common_frontend_key *key,HANDLE *changed,HANDLE *notification,HANDLE *retire)
{
    if(!error && (!identified(key) || !*changed || (notification && (!*notification || !*retire))))
        error=ERROR_INVALID_DATA;
    if(error)ZeroMemory(key,sizeof(*key));
    return base_release(error,changed,notification,retire);
}
DWORD OpenNtBaseClientRegisterFrontendRoot(HANDLE token,common_frontend_key *key,HANDLE *changed)
{
    DWORD error;
    if(!key || !changed)return ERROR_INVALID_PARAMETER;
    *changed=NULL;
    BASE_CALL(error,Client_RegisterFrontendRoot,token,key,changed);
    return registration(error,key,changed,NULL,NULL);
}
DWORD OpenNtBaseClientRegisterEmbeddedFrontend(const common_frontend_location *where,common_frontend_key *key,
    HANDLE *notification,HANDLE *retire,HANDLE *changed)
{
    DWORD error;
    if(!where || !key || !notification || !retire || !changed)return ERROR_INVALID_PARAMETER;
    *notification=*retire=*changed=NULL;
    BASE_CALL(error,Client_RegisterEmbeddedFrontend,where->vm,where->incarnation,key,notification,retire,changed);
    return registration(error,key,changed,notification,retire);
}

DWORD OpenNtBaseClientRegisterFrontendLease(const common_frontend_key *key,uint64_t window,DWORD creator,
    BOOL borrowed,HANDLE retire,HANDLE restored)
{
    if(!identified(key))return ERROR_INVALID_PARAMETER;
    BASE_RETURN(Client_RegisterFrontendLease,*key,window,creator,!!borrowed,retire,restored);
}
DWORD OpenNtBaseClientFrontendJoinCandidate(const common_frontend_key *key,DWORD *nonce,DWORD *pid)
{
    DWORD error;
    if(!nonce || !pid)return ERROR_INVALID_PARAMETER;
    BASE_INVOKE(error,FALSE,identified(key),Client_FrontendJoinCandidate,*key,nonce,pid);
    if(error)*nonce=*pid=0;
    return error;
}
DWORD OpenNtBaseClientFrontendJoinDecision(const common_frontend_key *key,DWORD nonce,BOOL same)
{
    if(!identified(key))return ERROR_INVALID_PARAMETER;
    BASE_RETURN(Client_FrontendJoinDecision,*key,nonce,!!same);
}
DWORD OpenNtBaseClientFrontendRequest(const common_frontend_key *key,DWORD *request,HANDLE *worker)
{
    DWORD error;
    if(!request || !worker)return ERROR_INVALID_PARAMETER;
    *worker=NULL;
    BASE_INVOKE(error,TRUE,identified(key),Client_FrontendRequest,*key,request,worker);
    if(!error && !!*request!=!!*worker)error=ERROR_INVALID_DATA;
    if(error)*request=0;
    return base_release(error,worker,NULL,NULL);
}
DWORD OpenNtBaseClientAttachFrontendRequest(const common_frontend_key *key,DWORD request,HANDLE channel,HANDLE ready)
{
    if(!identified(key))return ERROR_INVALID_PARAMETER;
    BASE_RETURN(Client_AttachFrontendRequest,*key,request,channel,ready);
}
DWORD OpenNtBaseClientFrontendNotice(const common_frontend_key *key,enum frontend_notice action)
{
    DWORD error;
    if(action<FE_NOTICE_DETACHED || action>FE_NOTICE_UNREGISTER ||
        (action>=FE_NOTICE_CLOSE && !identified(key)))return ERROR_INVALID_PARAMETER;
    BASE_INVOKE(error,action==FE_NOTICE_READY,identified(key),Client_FrontendNotice,*key,action);
    return error;
}
