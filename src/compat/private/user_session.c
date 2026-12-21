#include "compat/include/wow_user_session_binding.h"

static __declspec(thread) wow_user_runtime_thread local,*binding;
static BOOL fail(DWORD code){SetLastError(code);return FALSE;}
wow_user_runtime_thread *WINAPI wow_user_runtime_current(void){return binding;}
static BOOL CALLBACK initialize(PINIT_ONCE once,void *data,void **out)
{
    (void)once;(void)out;
    wow_user_runtime *r=data;
    InitializeSRWLock(&r->lock);r->process_id=GetCurrentProcessId();
    return TRUE;
}
BOOL WINAPI wow_user_runtime_initialize(wow_user_runtime *runtime)
{
    if(!runtime || !InitOnceExecuteOnce(&runtime->once,initialize,runtime,NULL))return fail(ERROR_INVALID_STATE);
    if(runtime->process_id!=GetCurrentProcessId())return fail(ERROR_INVALID_STATE);
    return TRUE;
}
BOOL WINAPI wow_user_runtime_bind(wow_user_runtime_thread *slot,wow_user_runtime *runtime,
    struct wow_task_order_thread *task,struct wow_class_client_context *classes)
{
    if(!slot || binding || !wow_user_runtime_initialize(runtime))return fail(ERROR_INVALID_STATE);
    *slot=(wow_user_runtime_thread){runtime,task,classes,FALSE};
    binding=slot;
    return TRUE;
}
BOOL WINAPI wow_user_runtime_unbind(wow_user_runtime_thread *slot)
{
    if(!binding || binding!=slot || slot->exclusive_held || slot->call)return fail(ERROR_INVALID_STATE);
    binding=NULL;
    *slot=(wow_user_runtime_thread){0};
    return TRUE;
}
static int enter(void *runtime){return wow_user_runtime_bind(&local,runtime,NULL,NULL);}
static int leave_user(void *p)
{
    wow_user_runtime *r=p;
    if(!binding)return TRUE;
    if(binding!=&local || local.runtime!=r || local.call)return fail(ERROR_INVALID_STATE);
    if(!local.thread)return wow_user_runtime_unbind(binding);
    if(!r->lifecycle || !r->lifecycle_ops)return fail(ERROR_INVALID_STATE);
    if(!r->lifecycle_ops->unbind)return fail(ERROR_PROC_NOT_FOUND);
    local.terminal_exit=compat_host_thread_is_finishing();
    BOOL ok=r->lifecycle_ops->unbind(&local);
    local.terminal_exit=FALSE;
    return ok;
}
BOOL WINAPI wow_user_session_attach(wow_user_session_binding *s,compat_host_context *h,wow_user_runtime *r)
{
    if(!s || !h || s->registered || h!=compat_host_context_current() || binding || !r)
        return fail(ERROR_INVALID_STATE);
    if(!compat_host_thread_register(h,enter,leave_user,r)){
        return fail(ERROR_INVALID_STATE);
    }
    *s=(wow_user_session_binding){h,r,TRUE};
    return TRUE;
}
BOOL WINAPI wow_user_session_detach(wow_user_session_binding *s)
{
    if(!s || !s->registered || compat_host_context_current()!=s->host)return fail(ERROR_INVALID_STATE);
    if(compat_host_thread_count(s->host)!=1)return fail(ERROR_BUSY);
    wow_user_runtime *r=s->runtime;
    if(!leave_user(r))return FALSE;
    if(r->lifecycle){
        if(!r->lifecycle_ops || !r->lifecycle_ops->dispose)return fail(ERROR_PROC_NOT_FOUND);
        if(!r->lifecycle_ops->dispose(r->lifecycle))return FALSE;
        r->lifecycle=NULL;r->lifecycle_ops=NULL;
    }
    if(!compat_host_thread_unregister(s->host,enter,leave_user,r))return fail(ERROR_INVALID_STATE);
    *s=(wow_user_session_binding){0};
    return TRUE;
}

BOOL WINAPI wow_user_runtime_enter(wow_user_runtime_thread *t)
{
    if(!t || t!=binding || t->exclusive_held)return fail(ERROR_INVALID_STATE);
    AcquireSRWLockExclusive(&t->runtime->lock);
    t->runtime->owner_thread_id=GetCurrentThreadId();t->exclusive_held=TRUE;
    return TRUE;
}
BOOL WINAPI wow_user_runtime_leave(wow_user_runtime_thread *t)
{
    if(!t || t!=binding || !t->exclusive_held)return fail(ERROR_INVALID_STATE);
    t->exclusive_held=FALSE;t->runtime->owner_thread_id=0;
    ReleaseSRWLockExclusive(&t->runtime->lock);
    return TRUE;
}
BOOL WINAPI wow_user_runtime_leave_for_callout(wow_user_runtime_thread *t)
{return wow_user_runtime_leave(t);}
BOOL WINAPI wow_user_runtime_reenter_after_callout(wow_user_runtime_thread *t)
{return wow_user_runtime_enter(t);}
BOOL WINAPI wow_user_runtime_set_context(wow_user_runtime_thread *t,struct wow_task_order_thread *task,struct wow_class_client_context *classes)
{
    if(!t || t!=binding)return fail(ERROR_INVALID_STATE);
    t->thread=task;t->classes=classes;return TRUE;
}
