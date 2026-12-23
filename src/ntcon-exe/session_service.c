#include "console_channel.h"
#include "common/base_srv/base_rpc_client.h"
#include "common/protocol/frontend_lifecycle.h"
#include "lib-win32/process-observation/console_members.h"
#include <stdlib.h>

DWORD frontend_prepare_requests(void *context) {
    frontend_session_service *s=context;
    DWORD nonce,pid,*members,count;
    DWORD error=OpenNtBaseClientFrontendJoinCandidate(s->base.key,&nonce,&pid);
    if(error)return error==ERROR_NOT_FOUND ? 0 : error;
    error=common_console_members_read(16,4096,0,&members,&count);
    if(error)return error;
    DWORD i=0;
    while(i<count && members[i]!=pid)++i;
    common_console_members_release(members);
    return OpenNtBaseClientFrontendJoinDecision(s->base.key,nonce,i<count);
}

DWORD frontend_retire_console(void *context,DWORD action) {
    frontend_session_service *s=context;
    BOOL park=action==OPENNT_FRONTEND_RETIRE_PARK;
    DWORD error=park ? frontend_session_park(s->presentation) : frontend_session_return_console(s->presentation);
    return error ? error : OpenNtBaseClientFrontendNotice(s->base.key,park ? FE_NOTICE_READY : FE_NOTICE_QUIESCED);
}

HANDLE frontend_service_thread(frontend_session_service *s){return s->base.thread;}

DWORD frontend_service_close(frontend_session_service *s) {
    if(!s)return 0;
    DWORD error=frontend_base_service_stop(&s->base);
    if(error)return error;
    if(s->presentation)error=frontend_session_destroy(s->presentation);
    if(s->base.broker)CloseHandle(s->base.broker);
    free(s);
    return error;
}

DWORD frontend_service_start_process(const common_frontend_key *key,HANDLE work,HANDLE changed,
    frontend_session_service **out) {
    if(!key || !key->instance || !key->generation || !work || !changed || !out)return ERROR_INVALID_PARAMETER;
    *out=NULL;
    frontend_session_service *s=calloc(1,sizeof(*s));
    if(!s)return ERROR_NOT_ENOUGH_MEMORY;
    s->base=(frontend_base_service){.key=key,.notification=work,.changed=changed,.ops=&frontend_console_ops,.context=s};
    DWORD error=OpenNtBaseClientBrokerProcess(&s->base.broker);
    if(!error)error=frontend_session_create(&s->presentation);
    if(!error){
        s->base.input_ready=frontend_session_ready(s->presentation);
        error=frontend_base_service_start(&s->base);
    }
    if(error)frontend_service_close(s);
    else *out=s;
    return error;
}
