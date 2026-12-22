#include "session.h"
#include <stddef.h>
#include <string.h>

void session_initialize(session *s,uint32_t identity)
{
    if(!s || !identity)return;
    memset(s,0,sizeof(*s));
    s->magic=SESSION_MAGIC;
    s->abi_version=SESSION_ABI_VERSION;
    s->struct_bytes=sizeof(*s);
    s->identity=identity;
    s->host_context.guest_memory=&s->guest_memory_lease;
}

int session_valid(const session *s)
{
    return s && s->magic==SESSION_MAGIC && s->abi_version==SESSION_ABI_VERSION &&
        s->struct_bytes==sizeof(*s) && s->identity &&
        s->machine_backend<=SESSION_MACHINE_BACKEND_SOFTPC &&
        s->host_context.state<=SESSION_STATE_COMPLETED &&
        compat_host_context_valid(&s->host_context) &&
        s->host_context.threads.hook_count<=COMPAT_HOST_THREAD_HOOK_LIMIT &&
        compat_host_thread_count(&s->host_context)<=INT32_MAX &&
        guest_memory_lease_context_valid(&s->guest_memory_lease);
}
static int ready(const session *s)
{
    return session_valid(s) && s->host_context.state==SESSION_STATE_READY;
}
int session_set_mvdm_system_root(session *s,const char *path)
{
    if(!ready(s) || !path || !*path)return 0;
    size_t bytes=strlen(path)+1;
    if(bytes>sizeof(s->host_context.mvdm_system_root))return 0;
    memcpy(s->host_context.mvdm_system_root,path,bytes);
    return 1;
}
const char *session_mvdm_system_root(const session *s)
{
    return session_valid(s) && *s->host_context.mvdm_system_root ? s->host_context.mvdm_system_root : NULL;
}
int session_select_machine_backend(session *s,uint32_t backend)
{
    if(!ready(s) || s->machine_backend || backend!=SESSION_MACHINE_BACKEND_SOFTPC)return 0;
    s->machine_backend=backend;
    return 1;
}
int session_activate(session *s)
{
    if(!ready(s))return 0;
    if(!++s->host_context.epoch)++s->host_context.epoch;
    s->host_context.state=SESSION_STATE_ACTIVE;
    return 1;
}
int session_guest_memory_begin(session *s)
{
    return session_valid(s) && s->host_context.state==SESSION_STATE_ACTIVE &&
        guest_memory_lease_begin(&s->guest_memory_lease);
}
void session_guest_memory_end(session *s)
{
    if(s)guest_memory_lease_end(&s->guest_memory_lease);
}

int session_thread_bind_owned_source(session *s,uint32_t owner,const char *source)
{
    return session_valid(s) && compat_host_thread_bind(&s->host_context,owner,source);
}
int session_thread_bind_owned(session *s,uint32_t owner)
{
    return session_thread_bind_owned_source(s,owner,NULL);
}
int session_thread_bind(session *s)
{
    return session_thread_bind_owned_source(s,SESSION_THREAD_BINDING_UNSPECIFIED,NULL);
}
int session_thread_unbind(session *s)
{
    return s && compat_host_thread_unbind(&s->host_context);
}
int session_thread_finish(session *s)
{
    return s && compat_host_thread_finish(&s->host_context);
}
session *__cdecl session_thread_current(void)
{
    compat_host_context *c=compat_host_context_current();
    return c ? (session *)((char *)c - offsetof(session,host_context)) : NULL;
}
int session_arm_termination_escape(session *s)
{
    return session_valid(s) && session_thread_current()==s &&
        compat_host_escape_arm(&s->host_context,&s->termination_escape,&s->completion_code);
}
void session_disarm_termination_escape(session *s)
{
    if(session_valid(s))compat_host_escape_disarm(&s->host_context);
}

int session_dispose_with_reason(session *s,uint32_t *reason,void (*close_console)(session *))
{
    uint32_t blocked=SESSION_DISPOSE_REASON_NONE;
    if(!session_valid(s))blocked=SESSION_DISPOSE_REASON_INVALID;
    else if(compat_host_thread_count(&s->host_context))blocked=SESSION_DISPOSE_REASON_BINDING_COUNT;
    else if(s->host_context.escape_stack)blocked=SESSION_DISPOSE_REASON_TERMINATION_ARMED;
    else if(s->console_client && !close_console)blocked=SESSION_DISPOSE_REASON_INVALID;
    if(reason)*reason=blocked;
    if(blocked)return 0;
    /* Guest cleanup uses the endpoint. Its last frame precedes text teardown. */
    if(s->console_client) {
        compat_host_context_release_resources(&s->host_context);
        close_console(s);
    }
    compat_host_context_dispose(&s->host_context);
    session_guest_memory_end(s);
    memset(s,0,sizeof(*s));
    return 1;
}
