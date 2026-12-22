#include "frontend_client.h"
#include "base_rpc_client_internal.h"

/* The caller owns all three attachments together, including on reuse. */
DWORD OpenNtBaseClientStartFrontend(uint64_t window,BOOL borrowed,
    HANDLE *root,HANDLE *capability,HANDLE *restored)
{
    if (!root || !capability || !restored) return ERROR_INVALID_PARAMETER;
    *root=*capability=*restored=NULL;
    DWORD status;
    BASE_CALL(status,Client_StartFrontend,(LONGLONG)window,!!borrowed,root,capability,restored);
    if (status) {
        common_rpc_discard(root);
        common_rpc_discard(capability);
        common_rpc_discard(restored);
    }
    return status;
}
DWORD OpenNtBaseClientWaitFrontendConsoleRestored(void)
{
    BASE_RETURN(Client_WaitFrontendConsoleRestored);
}
DWORD OpenNtBaseClientFrontendStartupResult(HANDLE capability,DWORD status)
{
    BASE_RETURN(Client_FrontendStartupResult,capability,status);
}

DWORD OpenNtBaseClientRegisterFrontendRoot(HANDLE capability,common_frontend_key *key,HANDLE *changed)
{
    DWORD status;
    if (!key || !changed) return ERROR_INVALID_PARAMETER;
    *changed=NULL;
    BASE_WAIT(status,Client_RegisterFrontendRoot,capability,key,changed);
    if (!status && !*changed) status=ERROR_INVALID_HANDLE;
    if (status) {
        common_rpc_discard(changed);
        ZeroMemory(key,sizeof(*key));
    }
    return status;
}
DWORD OpenNtBaseClientRegisterEmbeddedFrontend(const common_frontend_location *where,
    common_frontend_key *key,HANDLE *notification,HANDLE *retire,HANDLE *changed)
{
    DWORD status;
    if (!where || !key || !notification || !retire || !changed) return ERROR_INVALID_PARAMETER;
    *notification=*retire=*changed=NULL;
    BASE_WAIT(status,Client_RegisterEmbeddedFrontend,(LONGLONG)where->vm,
        (LONGLONG)where->incarnation,key,notification,retire,changed);
    if (!status && (!*notification || !*retire || !*changed)) status=ERROR_INVALID_HANDLE;
    if (status) {
        common_rpc_discard(notification);
        common_rpc_discard(retire);
        common_rpc_discard(changed);
        ZeroMemory(key,sizeof(*key));
    }
    return status;
}

static BOOL valid(const common_frontend_key *key)
{
    return key && key->instance && key->generation;
}
#define FRONTEND(status,watch,key,stub,...) \
    BASE_INVOKE(status,watch,valid(key),stub,*key,__VA_ARGS__)

DWORD OpenNtBaseClientFrontendNotice(const common_frontend_key *key,enum frontend_notice action)
{
    DWORD status;
    if (action<FE_NOTICE_DETACHED || action>FE_NOTICE_UNREGISTER) return ERROR_INVALID_PARAMETER;
    if (action>=FE_NOTICE_CLOSE && !valid(key)) return ERROR_INVALID_PARAMETER;
    /* Quiescence reports a latched service failure even during teardown. */
    if (action==FE_NOTICE_QUIESCED && (status=OpenNtBaseClientFailure(0))!=0) return status;
    BOOL watch=action!=FE_NOTICE_DETACHED && action!=FE_NOTICE_RESTORED;
    FRONTEND(status,watch,key,Client_FrontendNotice,action);
    return status;
}
DWORD OpenNtBaseClientRetireWorkerlessFrontend(const common_frontend_key *key,DWORD *retired)
{
    if (!retired) return OpenNtBaseClientFailure(ERROR_INVALID_PARAMETER);
    DWORD status,result=0;
    FRONTEND(status,FALSE,key,Client_RetireWorkerlessFrontend,&result);
    if (!status) *retired=result;
    return status;
}
DWORD OpenNtBaseClientRegisterFrontendLease(const common_frontend_key *key,uint64_t window,
    DWORD creator,BOOL borrowed,HANDLE retire,HANDLE restored)
{
    DWORD status;
    FRONTEND(status,TRUE,key,Client_RegisterFrontendLease,(LONGLONG)window,creator,!!borrowed,retire,restored);
    return status;
}
DWORD OpenNtBaseClientFrontendJoinCandidate(const common_frontend_key *key,DWORD *nonce,DWORD *pid)
{
    if (!nonce || !pid) return ERROR_INVALID_PARAMETER;
    DWORD status;
    FRONTEND(status,TRUE,key,Client_FrontendJoinCandidate,nonce,pid);
    if (status) *nonce=*pid=0;
    return status;
}
DWORD OpenNtBaseClientFrontendJoinDecision(const common_frontend_key *key,DWORD nonce,BOOL same)
{
    DWORD status;
    FRONTEND(status,TRUE,key,Client_FrontendJoinDecision,nonce,!!same);
    return status;
}
DWORD OpenNtBaseClientFrontendRequest(const common_frontend_key *key,DWORD *request,HANDLE *worker)
{
    if (!request || !worker) return ERROR_INVALID_PARAMETER;
    DWORD status;
    *worker=NULL;
    FRONTEND(status,TRUE,key,Client_FrontendRequest,request,worker);
    if (status) {
        *request=0;
        common_rpc_discard(worker);
    }
    return status;
}
DWORD OpenNtBaseClientAttachFrontendRequest(const common_frontend_key *key,DWORD request,HANDLE pipe,HANDLE ready)
{
    DWORD status;
    FRONTEND(status,TRUE,key,Client_AttachFrontendRequest,request,pipe,ready);
    return status;
}
