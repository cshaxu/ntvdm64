#include "common/base_srv/frontend_client.h"
#include "session_service.h"
#include "lib-win32/process-observation/console_members.h"
#include "console_channel.h"
#include "common/protocol/frontend_lifecycle.h"
#include "common/base_srv/base_rpc_client.h"
/* One service-selected disposition path for healthy and faulted I/O. */
DWORD frontend_retire_console(void *context,DWORD action)
{
    frontend_session_service *scope=context;
    DWORD error;
    if(action==OPENNT_FRONTEND_RETIRE_RETURN_CONSOLE) {
        error=frontend_session_return_console(scope->presentation);
        if(!error)error=OpenNtBaseClientFrontendNotice(scope->base.key,FE_NOTICE_QUIESCED);
        return error;
    }
    error=frontend_session_park(scope->presentation);
    if(error)return error;
    if(!ResetEvent(scope->base.retire))return GetLastError();
    return OpenNtBaseClientFrontendNotice(scope->base.key,FE_NOTICE_READY);
}

DWORD frontend_prepare_requests(void *context)
{
    DWORD error,nonce=0,candidate=0,join;
    frontend_session_service *scope=context;
    /* NTSRV asks for this one-off, physical same-Console check while
     * admitting a new launcher.  It authorizes a relationship that
     * NTSRV owns; it is not a local liveness probe or retirement
     * policy. */
    while((join=OpenNtBaseClientFrontendJoinCandidate(scope->base.key,&nonce,&candidate))==ERROR_SUCCESS) {
        DWORD count=0,*members=NULL,index,snapshot_error;
        BOOL same=FALSE;
        snapshot_error=common_console_members_read(16,4096,0,&members,&count);
        if(snapshot_error==ERROR_NOT_ENOUGH_MEMORY || snapshot_error==ERROR_BUFFER_OVERFLOW)
            return snapshot_error;
        if(!snapshot_error)
            for(index=0;index<count;++index)if(members[index]==candidate){same=TRUE;break;}
        common_console_members_release(members);
        error=OpenNtBaseClientFrontendJoinDecision(scope->base.key,nonce,same);
        if(error)return error;
    }
    return join==ERROR_NOT_FOUND ? ERROR_SUCCESS : join;
}
DWORD frontend_service_close(frontend_session_service *scope)
{
    DWORD error,step;
    if(!scope)return ERROR_SUCCESS;
    error=frontend_base_service_stop(&scope->base);
    if(error) {
        /* Failed join retains borrowers. Return/cancel presentation without
         * freeing it or manufacturing a restored acknowledgement. */
        (void)frontend_session_return_console(scope->presentation);
        frontend_session_cancel(scope->presentation);
        return error;
    }
    frontend_session_cancel(scope->presentation);
    step=frontend_session_destroy(scope->presentation);
    if(step)return step;
    if(scope->base.broker)CloseHandle(scope->base.broker);
    HeapFree(GetProcessHeap(),0,scope);
    return ERROR_SUCCESS;
}
DWORD frontend_service_start_process(const common_frontend_key *key,HANDLE notification,
    HANDLE changed,HANDLE retire,frontend_session_service **output)
{
    frontend_session_service *scope;
    DWORD error;
    if(!key || !key->instance || !key->generation || !output || !notification || !changed || !retire)
        return ERROR_INVALID_PARAMETER;
    *output=NULL;
    scope=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*scope));
    if(!scope)return ERROR_NOT_ENOUGH_MEMORY;
    scope->base.key=key;
    scope->base.notification=notification;
    scope->base.changed=changed;
    scope->base.retire=retire;
    scope->base.ops=&frontend_console_ops;
    scope->base.context=scope;
    error=OpenNtBaseClientBrokerProcess(&scope->base.broker);
    if(!error)error=frontend_session_create(&scope->presentation);
    if(!error) {
        scope->base.input_ready=frontend_session_ready(scope->presentation);
        error=frontend_base_service_start(&scope->base);
    }
    if(error){(void)frontend_service_close(scope);return error;}
    *output=scope;
    return ERROR_SUCCESS;
}
HANDLE frontend_service_thread(frontend_session_service *scope){return scope->base.thread;}
