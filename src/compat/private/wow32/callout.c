#include "wow_task_entry.h"

BOOL WINAPI wow_user_native_call_begin(wow_user_native_call *scope) {
    wow_user_runtime_thread *owner = wow_user_runtime_current();
    if (!owner || owner->terminal_exit) { SetLastError(ERROR_INVALID_STATE); return FALSE; }
    scope->thread = owner;
    scope->previous = owner->call;
    scope->held = owner->exclusive_held;
    if (scope->held && !wow_user_runtime_leave_for_callout(owner)) return FALSE;
    owner->call = scope;
    return TRUE;
}
BOOL WINAPI restore_task_version(void);
BOOL WINAPI wow_user_enter_task(wow_user_runtime_thread *thread) {
    if (!wow_user_runtime_enter(thread)) return FALSE;
    BOOL restored = restore_task_version();
    if (!restored) {
        DWORD cause = GetLastError();
        if (!wow_user_runtime_leave(thread)) wow_user_native_call_failed("rollback",GetLastError());
        SetLastError(cause);
    }
    return restored;
}
BOOL WINAPI wow_user_native_call_end(wow_user_native_call *scope) {
    wow_user_runtime_thread *owner = wow_user_runtime_current();
    if (owner && owner == scope->thread && !owner->exclusive_held && owner->call == scope) {
        owner->call = scope->previous;
        return !scope->held || wow_user_enter_task(owner);
    }
    SetLastError(ERROR_INVALID_STATE);
    return FALSE;
}
