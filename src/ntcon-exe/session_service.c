#include "console_channel.h"
#include "common/base_srv/base_rpc_client.h"
#include "common/protocol/frontend_lifecycle.h"
#include "lib-win32/process-observation/console_members.h"

DWORD frontend_retire_console(void *context,DWORD action)
{
    frontend_session_service *s=context;
    BOOL returning=action==OPENNT_FRONTEND_RETIRE_RETURN_CONSOLE;
    DWORD error=returning ? frontend_session_return_console(s->presentation) : frontend_session_park(s->presentation);
    return error ? error : OpenNtBaseClientFrontendNotice(s->base.key,returning ? FE_NOTICE_QUIESCED : FE_NOTICE_READY);
}

DWORD frontend_prepare_requests(void *context)
{
    const common_frontend_key *key=((frontend_session_service *)context)->base.key;
    for(;;) {
        DWORD nonce,pid,count,*members;
        DWORD error=OpenNtBaseClientFrontendJoinCandidate(key,&nonce,&pid);
        if(error)return error==ERROR_NOT_FOUND ? 0 : error;
        BOOL found=FALSE;
        error=common_console_members_read(16,4096,0,&members,&count);
        if(error==ERROR_NOT_ENOUGH_MEMORY || error==ERROR_BUFFER_OVERFLOW)return error;
        if(!error) {
            for(DWORD i=0;i<count;++i)if(members[i]==pid){found=TRUE;break;}
            common_console_members_release(members);
        }
        error=OpenNtBaseClientFrontendJoinDecision(key,nonce,found);
        if(error)return error;
    }
}

DWORD frontend_service_close(frontend_session_service *s)
{
    if(!s)return 0;
    DWORD error=frontend_base_service_stop(&s->base);
    if(s->presentation) {
        /* A failed join leaves borrowers alive. Keep the session until retry. */
        if(error)frontend_session_return_console(s->presentation);
        frontend_session_cancel(s->presentation);
        if(!error)error=frontend_session_destroy(s->presentation);
    }
    if(error)return error;
    if(s->base.broker)CloseHandle(s->base.broker);
    HeapFree(GetProcessHeap(),0,s);
    return 0;
}

DWORD frontend_service_start_process(const common_frontend_key *key,HANDLE notification,
    HANDLE changed,frontend_session_service **out)
{
    if(!out || !notification || !changed || !key || !key->instance || !key->generation)return ERROR_INVALID_PARAMETER;
    *out=NULL;
    frontend_session_service *s=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*s));
    if(!s)return ERROR_NOT_ENOUGH_MEMORY;
    s->base=(frontend_base_service){.key=key,.notification=notification,.changed=changed,
        .ops=&frontend_console_ops,.context=s};
    DWORD error=OpenNtBaseClientBrokerProcess(&s->base.broker);
    if(!error)error=frontend_session_create(&s->presentation);
    if(!error) {
        s->base.input_ready=frontend_session_ready(s->presentation);
        error=frontend_base_service_start(&s->base);
    }
    /* The caller owns final cleanup even if startup failed part way. */
    *out=s;
    return error;
}
HANDLE frontend_service_thread(frontend_session_service *s)
{ return s->base.thread; }
