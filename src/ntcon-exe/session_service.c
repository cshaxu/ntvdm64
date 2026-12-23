#include "console_channel.h"
#include "common/base_srv/base_rpc_client.h"
#include "common/protocol/frontend_lifecycle.h"
#include "lib-win32/process-observation/console_members.h"

DWORD frontend_prepare_requests(void *context){
    const common_frontend_key *key=((frontend_session_service *)context)->base.key;
    DWORD nonce,caller,*list,n,status=OpenNtBaseClientFrontendJoinCandidate(key,&nonce,&caller);
    if(status)return status==ERROR_NOT_FOUND ? ERROR_SUCCESS : status;
    status=common_console_members_read(16,4096,0,&list,&n);
    if(status)return status;
    while(n && list[n-1]!=caller)--n;
    common_console_members_release(list);
    return OpenNtBaseClientFrontendJoinDecision(key,nonce,n!=0);
}
DWORD frontend_retire_console(void *context,DWORD action){
    frontend_session_service *owner=context;
    BOOL park=action==OPENNT_FRONTEND_RETIRE_PARK;
    DWORD status=park ? frontend_session_park(owner->presentation) : frontend_session_return_console(owner->presentation);
    if(status)return status;
    return OpenNtBaseClientFrontendNotice(owner->base.key,park ? FE_NOTICE_READY : FE_NOTICE_QUIESCED);
}
DWORD frontend_service_close(frontend_session_service *owner){
    DWORD status=frontend_base_service_stop(&owner->base);
    if(status)return status;
    if(owner->base.broker)CloseHandle(owner->base.broker);
    return owner->presentation ? frontend_session_destroy(owner->presentation) : 0;
}
/* The caller owns storage through close, including partial initialization. */
DWORD frontend_service_start_process(const common_frontend_key *key,HANDLE token,HANDLE changed,frontend_session_service *owner){
    if(!owner || !key || !key->generation || !key->instance || !token || !changed)return ERROR_INVALID_PARAMETER;
    frontend_base_service *pump=&owner->base;
    pump->key=key;pump->notification=token;pump->changed=changed;
    pump->context=owner;pump->ops=&frontend_console_ops;
    DWORD status=OpenNtBaseClientBrokerProcess(&pump->broker);
    if(!status)status=frontend_session_create(&owner->presentation);
    if(status)return status;
    pump->input_ready=frontend_session_ready(owner->presentation);
    return frontend_base_service_start(pump);
}
