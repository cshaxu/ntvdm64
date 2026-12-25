#include "session.h"
#include <string.h>

void session_initialize(session *s,uint32_t id)
{
    if(s && id){
        memset(s,0,sizeof *s);
        s->identity=id;
        s->host_context.guest_memory=&s->guest_memory_lease;
    }
}
int session_valid(const session *s)
{
    if(!s || !s->identity || s->machine_backend>SESSION_MACHINE_BACKEND_SOFTPC)return 0;
    const compat_host_context *h=&s->host_context;
    return h->guest_memory==&s->guest_memory_lease && h->state<=COMPAT_WORKER_HOST_CONTEXT_COMPLETED &&
        h->threads.hook_count<=COMPAT_WORKER_HOST_THREAD_HOOK_LIMIT && compat_worker_host_thread_count(h)<=INT32_MAX &&
        compat_worker_host_context_valid(h) && compat_guest_memory_lease_context_valid(h->guest_memory);
}
static int configurable(const session *s){return session_valid(s) && s->host_context.state==SESSION_STATE_READY;}
int session_set_mvdm_system_root(session *s,const char *root)
{
    if(!root || !root[0] || !configurable(s))return 0;
    size_t n=strlen(root);
    if(n>=sizeof s->host_context.mvdm_system_root)return 0;
    memcpy(s->host_context.mvdm_system_root,root,n+1);
    return 1;
}
const char *session_mvdm_system_root(const session *s)
{
    if(!session_valid(s) || !s->host_context.mvdm_system_root[0])return NULL;
    return s->host_context.mvdm_system_root;
}
int session_select_machine_backend(session *s,uint32_t kind)
{
    if(kind!=SESSION_MACHINE_BACKEND_SOFTPC || !configurable(s) || s->machine_backend)return 0;
    return (s->machine_backend=kind)!=0;
}
int session_activate(session *s)
{
    if(!configurable(s))return 0;
    compat_host_context *h=&s->host_context;
    h->epoch=h->epoch==UINT32_MAX ? 1 : h->epoch+1;
    h->state=SESSION_STATE_ACTIVE;
    return 1;
}
int session_guest_memory_begin(session *s)
{
    return session_valid(s) && s->host_context.state==SESSION_STATE_ACTIVE && compat_guest_memory_lease_begin(s->host_context.guest_memory);
}
void session_guest_memory_end(session *s){if(s)compat_guest_memory_lease_end(&s->guest_memory_lease);}
session *__cdecl session_thread_current(void){return (session *)compat_host_context_current();}
int session_thread_bind_owned_source(session *s,uint32_t role,const char *name)
{
    return session_valid(s) && compat_worker_host_thread_bind(&s->host_context,role,name);
}
int session_thread_bind_owned(session *s,uint32_t role){return session_thread_bind_owned_source(s,role,NULL);}
int session_thread_bind(session *s){return session_thread_bind_owned(s,COMPAT_WORKER_HOST_THREAD_UNSPECIFIED);}
int session_thread_finish(session *s){return s && compat_worker_host_thread_finish(&s->host_context);}
int session_thread_unbind(session *s){return s && compat_worker_host_thread_unbind(&s->host_context);}
int session_arm_termination_escape(session *s)
{
    if(!session_valid(s) || s!=session_thread_current())return 0;
    return compat_worker_host_escape_arm(&s->host_context,&s->termination_escape,&s->completion_code);
}
void session_disarm_termination_escape(session *s){if(session_valid(s))compat_worker_host_escape_disarm(&s->host_context);}
int session_dispose_with_reason(session *s,uint32_t *reason,void (*close)(session *))
{
    uint32_t error=!session_valid(s) ? SESSION_DISPOSE_REASON_INVALID :
        compat_worker_host_thread_count(&s->host_context) ? SESSION_DISPOSE_REASON_BINDING_COUNT :
        s->host_context.escape_stack ? SESSION_DISPOSE_REASON_TERMINATION_ARMED :
        s->console_client && !close ? SESSION_DISPOSE_REASON_INVALID : SESSION_DISPOSE_REASON_NONE;
    if(reason)*reason=error;
    if(error)return 0;
    if(s->console_client){
        compat_worker_host_context_release_resources(&s->host_context);
        close(s);
    }
    compat_worker_host_context_dispose(&s->host_context);
    compat_guest_memory_lease_end(&s->guest_memory_lease);
    memset(s,0,sizeof *s);
    return 1;
}
