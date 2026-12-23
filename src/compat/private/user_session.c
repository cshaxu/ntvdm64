#include "compat/include/wow_user_session_binding.h"

static __declspec(thread) wow_user_runtime_thread session, *current;
static BOOL reject(DWORD error) { SetLastError(error); return FALSE; }
static BOOL CALLBACK setup(PINIT_ONCE once, void *data, void **ctx) {
    wow_user_runtime *runtime = data;
    (void)once; (void)ctx;
    runtime->process_id = GetCurrentProcessId();
    InitializeSRWLock(&runtime->lock);
    return TRUE;
}
wow_user_runtime_thread *WINAPI wow_user_runtime_current(void) { return current; }
BOOL WINAPI wow_user_runtime_initialize(wow_user_runtime *r) {
    return (r && InitOnceExecuteOnce(&r->once,setup,r,NULL) && r->process_id == GetCurrentProcessId())
        || reject(ERROR_INVALID_STATE);
}
BOOL WINAPI wow_user_runtime_set_context(wow_user_runtime_thread *t,struct wow_task_order_thread *task,
                                         struct wow_class_client_context *classes) {
    if (!t || current != t) return reject(ERROR_INVALID_STATE);
    t->classes = classes;
    t->thread = task;
    return TRUE;
}
BOOL WINAPI wow_user_runtime_bind(wow_user_runtime_thread *t,wow_user_runtime *r,
    struct wow_task_order_thread *task,struct wow_class_client_context *classes) {
    if (current || !t || !wow_user_runtime_initialize(r)) return reject(ERROR_INVALID_STATE);
    *t = (wow_user_runtime_thread){.runtime=r};
    current = t;
    return wow_user_runtime_set_context(t,task,classes);
}
BOOL WINAPI wow_user_runtime_unbind(wow_user_runtime_thread *t) {
    if (!t || t != current || t->call || t->exclusive_held) return reject(ERROR_INVALID_STATE);
    ZeroMemory(t,sizeof *t);
    current = NULL;
    return TRUE;
}
static BOOL ownership(wow_user_runtime_thread *t,BOOL take) {
    if (!t || current != t || t->exclusive_held == take) return reject(ERROR_INVALID_STATE);
    wow_user_runtime *r = t->runtime;
    if (take) AcquireSRWLockExclusive(&r->lock);
    r->owner_thread_id = take ? GetCurrentThreadId() : 0;
    t->exclusive_held = take;
    if (!take) ReleaseSRWLockExclusive(&r->lock);
    return TRUE;
}
BOOL WINAPI wow_user_runtime_enter(wow_user_runtime_thread *t) { return ownership(t,TRUE); }
BOOL WINAPI wow_user_runtime_leave(wow_user_runtime_thread *t) { return ownership(t,FALSE); }
BOOL WINAPI wow_user_runtime_reenter_after_callout(wow_user_runtime_thread *t) { return ownership(t,TRUE); }
BOOL WINAPI wow_user_runtime_leave_for_callout(wow_user_runtime_thread *t) { return ownership(t,FALSE); }
static int attach_thread(void *arg) { return wow_user_runtime_bind(&session,arg,NULL,NULL); }
static int detach_thread(void *arg) {
    if (!current) return TRUE;
    wow_user_runtime *r = arg;
    if (current != &session || r != current->runtime || current->call) return reject(ERROR_INVALID_STATE);
    if (!current->thread) return wow_user_runtime_unbind(current);
    if (!r->lifecycle_ops || !r->lifecycle) return reject(ERROR_INVALID_STATE);
    if (!r->lifecycle_ops->unbind) return reject(ERROR_PROC_NOT_FOUND);
    session.terminal_exit = compat_host_thread_is_finishing();
    BOOL result = r->lifecycle_ops->unbind(current);
    session.terminal_exit = FALSE;
    return result;
}
BOOL WINAPI wow_user_session_attach(wow_user_session_binding *b,compat_host_context *host,wow_user_runtime *r) {
    if (!b || b->registered || current || !r || !host || host != compat_host_context_current() ||
        !compat_host_thread_register(host,attach_thread,detach_thread,r)) return reject(ERROR_INVALID_STATE);
    *b = (wow_user_session_binding){host,r,TRUE};
    return TRUE;
}
BOOL WINAPI wow_user_session_detach(wow_user_session_binding *b) {
    if (!b || !b->registered || b->host != compat_host_context_current()) return reject(ERROR_INVALID_STATE);
    if (compat_host_thread_count(b->host) != 1) return reject(ERROR_BUSY);
    wow_user_runtime *r = b->runtime;
    if (!detach_thread(r)) return FALSE;
    if (r->lifecycle) {
        if (!r->lifecycle_ops || !r->lifecycle_ops->dispose) return reject(ERROR_PROC_NOT_FOUND);
        if (!r->lifecycle_ops->dispose(r->lifecycle)) return FALSE;
        r->lifecycle_ops = NULL;
        r->lifecycle = NULL;
    }
    if (!compat_host_thread_unregister(b->host,attach_thread,detach_thread,r)) return reject(ERROR_INVALID_STATE);
    ZeroMemory(b,sizeof *b);
    return TRUE;
}
