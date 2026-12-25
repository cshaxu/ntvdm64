#include "session.h"
#include <string.h>

void ntvdm_exe_session_initialize(ntvdm_exe_session *s,uint32_t id)
{
    if(s && id){
        memset(s,0,sizeof *s);
        s->identity=id;
        s->host_context.guest_memory=&s->guest_memory_lease;
    }
}
int ntvdm_exe_session_valid(const ntvdm_exe_session *s)
{
    if(!s || !s->identity || s->machine_backend>NTVDM_EXE_SESSION_MACHINE_BACKEND_SOFTPC)return 0;
    const compat_host_context *h=&s->host_context;
    return h->guest_memory==&s->guest_memory_lease && h->state<=COMPAT_WORKER_HOST_CONTEXT_COMPLETED &&
        h->threads.hook_count<=COMPAT_WORKER_HOST_THREAD_HOOK_LIMIT && compat_worker_host_thread_count(h)<=INT32_MAX &&
        compat_worker_host_context_valid(h) && compat_guest_memory_lease_context_valid(h->guest_memory);
}
static int ntvdm_exe_configurable(const ntvdm_exe_session *s){return ntvdm_exe_session_valid(s) && s->host_context.state==NTVDM_EXE_SESSION_STATE_READY;}
int ntvdm_exe_session_set_mvdm_system_root(ntvdm_exe_session *s,const char *root)
{
    if(!root || !root[0] || !ntvdm_exe_configurable(s))return 0;
    size_t n=strlen(root);
    if(n>=sizeof s->host_context.mvdm_system_root)return 0;
    memcpy(s->host_context.mvdm_system_root,root,n+1);
    return 1;
}
const char *ntvdm_exe_session_mvdm_system_root(const ntvdm_exe_session *s)
{
    if(!ntvdm_exe_session_valid(s) || !s->host_context.mvdm_system_root[0])return NULL;
    return s->host_context.mvdm_system_root;
}
int ntvdm_exe_session_select_machine_backend(ntvdm_exe_session *s,uint32_t kind)
{
    if(kind!=NTVDM_EXE_SESSION_MACHINE_BACKEND_SOFTPC || !ntvdm_exe_configurable(s) || s->machine_backend)return 0;
    return (s->machine_backend=kind)!=0;
}
int ntvdm_exe_session_activate(ntvdm_exe_session *s)
{
    if(!ntvdm_exe_configurable(s))return 0;
    compat_host_context *h=&s->host_context;
    h->epoch=h->epoch==UINT32_MAX ? 1 : h->epoch+1;
    h->state=NTVDM_EXE_SESSION_STATE_ACTIVE;
    return 1;
}
int ntvdm_exe_session_guest_memory_begin(ntvdm_exe_session *s)
{
    return ntvdm_exe_session_valid(s) && s->host_context.state==NTVDM_EXE_SESSION_STATE_ACTIVE && compat_guest_memory_lease_begin(s->host_context.guest_memory);
}
void ntvdm_exe_session_guest_memory_end(ntvdm_exe_session *s){if(s)compat_guest_memory_lease_end(&s->guest_memory_lease);}
ntvdm_exe_session *__cdecl session_thread_current(void){return (ntvdm_exe_session *)compat_host_context_current();}
int session_thread_bind_owned_source(ntvdm_exe_session *s,uint32_t role,const char *name)
{
    return ntvdm_exe_session_valid(s) && compat_worker_host_thread_bind(&s->host_context,role,name);
}
int ntvdm_exe_session_thread_bind_owned(ntvdm_exe_session *s,uint32_t role){return session_thread_bind_owned_source(s,role,NULL);}
int ntvdm_exe_session_thread_bind(ntvdm_exe_session *s){return ntvdm_exe_session_thread_bind_owned(s,COMPAT_WORKER_HOST_THREAD_UNSPECIFIED);}
int session_thread_finish(ntvdm_exe_session *s){return s && compat_worker_host_thread_finish(&s->host_context);}
int session_thread_unbind(ntvdm_exe_session *s){return s && compat_worker_host_thread_unbind(&s->host_context);}
int ntvdm_exe_session_arm_termination_escape(ntvdm_exe_session *s)
{
    if(!ntvdm_exe_session_valid(s) || s!=session_thread_current())return 0;
    return compat_worker_host_escape_arm(&s->host_context,&s->termination_escape,&s->completion_code);
}
void ntvdm_exe_session_disarm_termination_escape(ntvdm_exe_session *s){if(ntvdm_exe_session_valid(s))compat_worker_host_escape_disarm(&s->host_context);}
int ntvdm_exe_session_dispose_with_reason(ntvdm_exe_session *s,uint32_t *reason,void (*close)(ntvdm_exe_session *))
{
    uint32_t error=!ntvdm_exe_session_valid(s) ? NTVDM_EXE_SESSION_DISPOSE_REASON_INVALID :
        compat_worker_host_thread_count(&s->host_context) ? NTVDM_EXE_SESSION_DISPOSE_REASON_BINDING_COUNT :
        s->host_context.escape_stack ? NTVDM_EXE_SESSION_DISPOSE_REASON_TERMINATION_ARMED :
        s->console_client && !close ? NTVDM_EXE_SESSION_DISPOSE_REASON_INVALID : NTVDM_EXE_SESSION_DISPOSE_REASON_NONE;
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
