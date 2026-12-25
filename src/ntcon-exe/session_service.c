#include "console_channel.h"
#include "common/base-srv/base_rpc_client_interface.h"
#include "common/protocol/frontend_lifecycle_interface.h"
#include "lib-win32/process-observation/console_members_interface.h"

DWORD ntcon_exe_frontend_prepare_requests(const common_frontend_key *key){
    DWORD nonce,caller,*list,n,status=common_base_srv_client_frontend_join_candidate(key,&nonce,&caller);
    if(status)return status==ERROR_NOT_FOUND ? ERROR_SUCCESS : status;
    status=lib_win32_process_observation_console_members_read(16,4096,0,&list,&n);
    if(status)return status;
    while(n && list[n-1]!=caller)--n;
    lib_win32_process_observation_console_members_release(list);
    return common_base_srv_client_frontend_join_decision(key,nonce,n!=0);
}
DWORD ntcon_exe_frontend_retire_console(void *context,const common_frontend_key *key,DWORD action){
    BOOL park=action==COMMON_PROTOCOL_FRONTEND_RETIRE_PARK;
    DWORD status=ntcon_exe_frontend_session_retire(context,park);
    if(status)return status;
    return common_base_srv_client_frontend_notice(key,park ? COMMON_PROTOCOL_FE_NOTICE_READY : COMMON_PROTOCOL_FE_NOTICE_QUIESCED);
}
DWORD ntcon_exe_frontend_service_close(frontend_base_service *owner){
    DWORD status=frontend_base_service_stop(owner);
    if(status)return status;
    if(owner->broker)CloseHandle(owner->broker);
    return owner->context ? ntcon_exe_frontend_session_destroy(owner->context) : 0;
}
/* The caller owns storage through close, including partial initialization. */
DWORD ntcon_exe_frontend_service_start_process(const common_frontend_key *key,HANDLE token,HANDLE changed,frontend_base_service *owner){
    if(!owner || !key || !key->generation || !key->instance || !token || !changed)return ERROR_INVALID_PARAMETER;
    ntcon_exe_frontend_session *session=NULL;
    owner->key=key;owner->notification=token;owner->changed=changed;
    owner->ops=&ntcon_exe_frontend_console_ops;
    DWORD status=common_base_srv_client_broker_process(&owner->broker);
    if(!status)status=ntcon_exe_frontend_session_create(&session);
    if(status)return status;
    owner->context=session;owner->input_ready=ntcon_exe_frontend_session_ready(session);
    return frontend_base_service_start(owner);
}
