#include "compat/wow/wow_user_session_binding_interface.h"

static __declspec(thread) compat_wow_user_runtime_thread compat_wow_session, *compat_wow_current;
static BOOL compat_wow_reject(DWORD error) { SetLastError(error); return FALSE; }
static BOOL CALLBACK compat_wow_setup(PINIT_ONCE once, void *data, void **ctx) {
    compat_wow_user_runtime *runtime = data;
    (void)once; (void)ctx;
    runtime->process_id = GetCurrentProcessId();
    InitializeSRWLock(&runtime->lock);
    return TRUE;
}
compat_wow_user_runtime_thread *WINAPI wow_user_runtime_current(void) { return compat_wow_current; }
BOOL WINAPI compat_wow_user_runtime_initialize(compat_wow_user_runtime *r) {
    return (r && InitOnceExecuteOnce(&r->once,compat_wow_setup,r,NULL) && r->process_id == GetCurrentProcessId())
        || compat_wow_reject(ERROR_INVALID_STATE);
}
BOOL WINAPI wow_user_runtime_set_context(compat_wow_user_runtime_thread *t,struct compat_wow_task_order_thread *task,
                                         struct compat_wow_class_client_context *classes) {
    if (!t || compat_wow_current != t) return compat_wow_reject(ERROR_INVALID_STATE);
    t->classes = classes;
    t->thread = task;
    return TRUE;
}
BOOL WINAPI compat_wow_user_runtime_bind(compat_wow_user_runtime_thread *t,compat_wow_user_runtime *r,
    struct compat_wow_task_order_thread *task,struct compat_wow_class_client_context *classes) {
    if (compat_wow_current || !t || !compat_wow_user_runtime_initialize(r)) return compat_wow_reject(ERROR_INVALID_STATE);
    *t = (compat_wow_user_runtime_thread){.runtime=r};
    compat_wow_current = t;
    return wow_user_runtime_set_context(t,task,classes);
}
BOOL WINAPI wow_user_runtime_unbind(compat_wow_user_runtime_thread *t) {
    if (!t || t != compat_wow_current || t->call || t->exclusive_held) return compat_wow_reject(ERROR_INVALID_STATE);
    ZeroMemory(t,sizeof *t);
    compat_wow_current = NULL;
    return TRUE;
}
static BOOL compat_wow_ownership(compat_wow_user_runtime_thread *t,BOOL take) {
    if (!t || compat_wow_current != t || t->exclusive_held == take) return compat_wow_reject(ERROR_INVALID_STATE);
    compat_wow_user_runtime *r = t->runtime;
    if (take) AcquireSRWLockExclusive(&r->lock);
    r->owner_thread_id = take ? GetCurrentThreadId() : 0;
    t->exclusive_held = take;
    if (!take) ReleaseSRWLockExclusive(&r->lock);
    return TRUE;
}
BOOL WINAPI wow_user_runtime_enter(compat_wow_user_runtime_thread *t) { return compat_wow_ownership(t,TRUE); }
BOOL WINAPI wow_user_runtime_leave(compat_wow_user_runtime_thread *t) { return compat_wow_ownership(t,FALSE); }
BOOL WINAPI wow_user_runtime_reenter_after_callout(compat_wow_user_runtime_thread *t) { return compat_wow_ownership(t,TRUE); }
BOOL WINAPI wow_user_runtime_leave_for_callout(compat_wow_user_runtime_thread *t) { return compat_wow_ownership(t,FALSE); }
static int compat_wow_attach_thread(void *arg) { return compat_wow_user_runtime_bind(&compat_wow_session,arg,NULL,NULL); }
static int compat_wow_detach_thread(void *arg) {
    if (!compat_wow_current) return TRUE;
    compat_wow_user_runtime *r = arg;
    if (compat_wow_current != &compat_wow_session || r != compat_wow_current->runtime || compat_wow_current->call) return compat_wow_reject(ERROR_INVALID_STATE);
    if (!compat_wow_current->thread) return wow_user_runtime_unbind(compat_wow_current);
    if (!r->lifecycle_ops || !r->lifecycle) return compat_wow_reject(ERROR_INVALID_STATE);
    if (!r->lifecycle_ops->unbind) return compat_wow_reject(ERROR_PROC_NOT_FOUND);
    compat_wow_session.terminal_exit = compat_worker_host_thread_is_finishing();
    BOOL result = r->lifecycle_ops->unbind(compat_wow_current);
    compat_wow_session.terminal_exit = FALSE;
    return result;
}
BOOL WINAPI compat_wow_user_session_attach(compat_wow_user_session_binding *b,compat_host_context *host,compat_wow_user_runtime *r) {
    if (!b || b->registered || compat_wow_current || !r || !host || host != compat_host_context_current() ||
        !compat_worker_host_thread_register(host,compat_wow_attach_thread,compat_wow_detach_thread,r)) return compat_wow_reject(ERROR_INVALID_STATE);
    *b = (compat_wow_user_session_binding){host,r,TRUE};
    return TRUE;
}
BOOL WINAPI compat_wow_user_session_detach(compat_wow_user_session_binding *b) {
    if (!b || !b->registered || b->host != compat_host_context_current()) return compat_wow_reject(ERROR_INVALID_STATE);
    if (compat_worker_host_thread_count(b->host) != 1) return compat_wow_reject(ERROR_BUSY);
    compat_wow_user_runtime *r = b->runtime;
    if (!compat_wow_detach_thread(r)) return FALSE;
    if (r->lifecycle) {
        if (!r->lifecycle_ops || !r->lifecycle_ops->dispose) return compat_wow_reject(ERROR_PROC_NOT_FOUND);
        if (!r->lifecycle_ops->dispose(r->lifecycle)) return FALSE;
        r->lifecycle_ops = NULL;
        r->lifecycle = NULL;
    }
    if (!compat_worker_host_thread_unregister(b->host,compat_wow_attach_thread,compat_wow_detach_thread,r)) return compat_wow_reject(ERROR_INVALID_STATE);
    ZeroMemory(b,sizeof *b);
    return TRUE;
}
