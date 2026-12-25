#include "wow_task_entry_interface.h"

BOOL WINAPI compat_wow_user_native_call_begin(compat_wow_user_native_call *scope) {
    compat_wow_user_runtime_thread *owner = wow_user_runtime_current();
    if (!owner || owner->terminal_exit) { SetLastError(ERROR_INVALID_STATE); return FALSE; }
    scope->thread = owner;
    scope->previous = owner->call;
    scope->held = owner->exclusive_held;
    if (scope->held && !wow_user_runtime_leave_for_callout(owner)) return FALSE;
    owner->call = scope;
    return TRUE;
}
BOOL WINAPI compat_wow_restore_task_version(void);
BOOL WINAPI compat_wow_user_enter_task(compat_wow_user_runtime_thread *thread) {
    if (!wow_user_runtime_enter(thread)) return FALSE;
    BOOL restored = compat_wow_restore_task_version();
    if (!restored) {
        DWORD cause = GetLastError();
        if (!wow_user_runtime_leave(thread)) compat_wow_user_native_call_failed("rollback",GetLastError());
        SetLastError(cause);
    }
    return restored;
}
BOOL WINAPI compat_wow_user_native_call_end(compat_wow_user_native_call *scope) {
    compat_wow_user_runtime_thread *owner = wow_user_runtime_current();
    if (owner && owner == scope->thread && !owner->exclusive_held && owner->call == scope) {
        owner->call = scope->previous;
        return !scope->held || compat_wow_user_enter_task(owner);
    }
    SetLastError(ERROR_INVALID_STATE);
    return FALSE;
}
