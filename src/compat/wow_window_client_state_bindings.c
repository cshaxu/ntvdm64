#include <windows.h>
#include <winternl.h>
#include "wow_window_client_state_bindings.h"
#include "wow_window_access_provider.h"
#include "wow_user_borrow_scope.h"
#include "compat/include/wow_user_runtime.h"
#include "wow_user_object_bindings.h"
#include "wow_task_order_bindings.h"

/* One host WND/class-extra allocation per existing HWND binding. Original
 * controls/dialogs own their interpretation and private-state lifecycle. */
C_ASSERT(sizeof(void *) == 4);

BOOL WINAPI wow_window_client_ensure_state(HWND window)
{
    DWORD error = GetLastError();
    wow_window_words_binding *binding = wow_user_borrow_enrolled_window(window);
    wow_window_creation_facts facts;
    if (!binding) return FALSE;
    if (wow_window_words_client_state_value(binding)) {
        /* Canonical native EDIT/dialog entries do not pass through the WOW
         * procedure branch that refreshes WW before the guest callback.
         * Reuse that same update owner before each ordinary original entry;
         * existence alone does not make the creation-time WND view current.
         * Final destruction deliberately does not use ensure_state. */
        if (!wow_window_words_refresh(window, binding)) return FALSE;
        SetLastError(error); return TRUE;
    }
    if (!wow_window_words_creation_facts(binding, &facts)) return FALSE;
    return wow_window_client_create_state(window, facts.module_version,
        facts.compatibility_flags, facts.class_extra_bytes);
}

BOOL WINAPI wow_window_client_create_state(HWND window,
    DWORD module_version, DWORD compatibility_flags, int class_extra_bytes)
{
    DWORD error = GetLastError();
    wow_window_words_binding *binding;
    struct tagWND * state;
    wow_window_state_initialization input;
    const wow_window_access_provider *provider = wow_window_access_current();
    WINDOWINFO info;
    BOOL ansi_creator;
    DWORD control_id = 0;
    SIZE_T allocation_bytes;
    if (class_extra_bytes < 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    binding = wow_user_borrow_enrolled_window(window);
    if (!binding) return FALSE;
    if (wow_window_words_client_state_value(binding)) {
        SetLastError(ERROR_ALREADY_EXISTS);
        return FALSE;
    }
    if (!wow_window_words_creation_ansi(binding, &ansi_creator)) return FALSE;
    /* Reuse the ID accepted by the same refresh as styles/geometry; querying
     * it again could mix samples. Non-child IDs are zero, never PMENU values. */
    if (!wow_window_words_refresh_info(window, binding, &info, &control_id))
        return FALSE;
    /* Original createw.c allocates WND plus the selected class's extra
     * extent, not merely the canonical control structure. A superclass may
     * reserve more than the PED word. Keep that declared extent in this
     * same retained allocation; no separate extra-byte/dialog allocation.
     * The minimum extra word preserves safe pre-validation control access
     * without changing cbwndExtra checked by original control code. */
    allocation_bytes = provider->layout()->state_bytes + (SIZE_T)class_extra_bytes;
    if (allocation_bytes < provider->layout()->state_bytes + sizeof(PVOID))
        allocation_bytes = provider->layout()->state_bytes + sizeof(PVOID);
    state = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, allocation_bytes);
    if (!state) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return FALSE;
    }
    input.window = window;
    input.info = info;
    input.class_extra_bytes = class_extra_bytes;
    input.module_version = module_version;
    input.compatibility_flags = compatibility_flags;
    input.control_id = control_id;
    input.ansi_creator = ansi_creator;
    input.words = wow_window_words_value(binding);
    provider->initialize_state(state, &input);
    if (!wow_window_words_attach_client_state(binding, state)) {
        error = GetLastError();
        HeapFree(GetProcessHeap(), 0, state);
        SetLastError(error);
        return FALSE;
    }
    SetLastError(error);
    return TRUE;
}

struct tagWND * WINAPI wow_window_client_validate_hwnd(HWND window)
{
    DWORD error = GetLastError();
    wow_window_words_binding *binding = wow_user_borrow_enrolled_window(window);
    struct tagWND * state;
    if (!binding) return NULL;
    state = wow_window_words_client_state_value(binding);
    if (!state) {
        SetLastError(ERROR_INVALID_STATE);
        return NULL;
    }
    SetLastError(error);
    return state;
}

struct tagWND *WINAPI wow_window_client_validate_window(HWND window)
{
    DWORD saved = GetLastError(), error;
    wow_user_runtime_thread *runtime = wow_user_runtime_current();
    struct tagWND * state = NULL;
    BOOL held;
    if (!runtime) { SetLastError(ERROR_INVALID_STATE); return NULL; }
    held = runtime->exclusive_held;
    if (!held && !wow_user_runtime_enter(runtime)) return NULL;
    __try {
        /* client/wow.c callback-first identity, then rtl/wow.c handle
         * validation, over the existing retained projection rather than
         * NT4's unavailable shared USER table/desktop address mapping. */
        state = wow_user_borrow_window_state(window);
    } __finally {
        error = state ? saved : GetLastError();
        if (!held && !wow_user_runtime_leave(runtime))
            wow_user_native_call_failed("release-window-validation", GetLastError());
        SetLastError(error);
    }
    return state;
}

BOOL WINAPI wow_window_client_owns_state(struct tagWND * state)
{
    DWORD error = GetLastError();
    wow_window_words_binding *binding = state ?
        wow_user_borrow_client_state(
            wow_window_access_current()->window_handle(state), state) : NULL;
    BOOL owned = wow_window_words_owns_client_state(binding, state);
    /* ADAPTER-WOW-063: attach_client_state accepts only an enrolled local
     * binding. An exact scoped alias therefore retains that provenance even
     * after retirement; re-querying the HWND would confuse validity with
     * ownership, or select a replacement's property. The explicit capability
     * check keeps resource-only WND projection distinct. The lookup rejects
     * copied WNDs and uses normal process validation for new acquisitions.
     * This does not revive an HWND: ValidateHwnd remains a separate check.
     * Original callers own their denial error.
     * This is not a general replacement for NT4 FCallerOk's system/logon
     * privilege checks; those objects cannot enter this local owner. */
    SetLastError(error);
    return owned;
}
