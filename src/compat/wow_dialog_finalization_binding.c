#include <windows.h>
#include "immutable_binding.h"
#include <winternl.h>
#include "wow_dialog_state_bindings.h"
#include "wow_dialog_finalization_provider.h"
#include "wow_window_access_provider.h"
#include "wow_edit_lookaside_provider.h"
#include "wow_user_task_lifecycle.h"
#include "wow_user_borrow_scope.h"
#include "wow_user_private_access.h"
#include "wow_dialog_context_bindings.h"
#include "wow_dialog_procedure_bindings.h"

/* ADAPTER-WOW-063: original createw.c's canonical final-destruction edge.
 * DefDlgProcWorker retains the resource policy; never duplicate its EDIT DS,
 * font, lookaside or SetDialogPointer cleanup in this host boundary.
 * Selected only with the complete original dialog group. */
static const wow_dialog_finalization_provider *dialog_provider;
BOOL WINAPI wow_dialog_finalization_bind(const wow_dialog_finalization_provider *provider)
{
    return compat_bind_once((PVOID volatile *)&dialog_provider, provider);
}
const wow_dialog_finalization_provider *WINAPI wow_dialog_finalization_current(void)
{
    if (!dialog_provider) RaiseFailFastException(NULL, NULL, 0);
    return dialog_provider;
}

enum dialog_operation { dialog_message, dialog_finalize, dialog_end,
    dialog_map };

static LRESULT dialog_entry(HWND window, UINT message, WPARAM wp, LPARAM lp,
    BOOL ansi, enum dialog_operation operation)
{
    DWORD error = GetLastError();
    wow_user_runtime_thread *runtime = wow_user_runtime_current();
    wow_window_words_binding *words;
    wow_cleanup_window *owner;
    wow_task_callback_scope task;
    wow_user_borrow_scope borrow;
    struct tagWND *state;
    BOOL cleanup;
    BOOL finalize = operation == dialog_finalize;
    LRESULT result = 0;
    wow_dialog_context context = {0}, *previous = wow_dialog_current;
    BOOL needs_context = operation == dialog_map ||
        (operation == dialog_message && message != WM_NCDESTROY && message != 0x0070);

    if (!runtime || !runtime->thread || !runtime->thread->ptdb ||
            !runtime->thread->pClientInfo) {
        SetLastError(ERROR_INVALID_STATE);
        return FALSE;
    }
    /* A finalizer must not initialize a pool for a dialog whose allocation
     * failed. An existing PDLG already implies successful pool setup. */
    if (!finalize && !wow_edit_lookaside_ready()) return FALSE;
    words = wow_window_words_acquire(window);
    if (!words) return FALSE;
    /* ADAPTER-WOW-076: HWND32 deliberately supplies a signed16 carrier.
     * Native property lookup has already validated its current binding;
     * graph/callback publication requires that binding's full identity.
     * Keep strict full-handle rejection in the graph owner unchanged. */
    state = wow_window_words_client_state_value(words);
    if (state) window = wow_window_access_current()->window_handle(state);
    owner = wow_window_words_cleanup_value(words);
    cleanup = (runtime->thread->TIF_flags & WOW_TASK_TIF_INCLEANUP) != 0;
    if (!owner || (cleanup && (owner->thread != runtime->thread || !finalize))) {
        wow_window_words_release(words);
        SetLastError(ERROR_INVALID_STATE);
        return FALSE;
    }
    if (!(cleanup ? wow_task_resource_cleanup_enter(&task) :
            wow_task_callback_enter(&task))) {
        error = GetLastError();
        wow_window_words_release(words);
        SetLastError(error);
        return FALSE;
    }
    if (!wow_user_borrow_enter(&borrow)) {
        error = GetLastError();
        wow_window_words_release(words);
        (void)wow_task_callback_leave(&task);
        SetLastError(error);
        return FALSE;
    }
    __try {
        if (needs_context) {
            if (!wow_dialog_capture_context(&context, FALSE)) __leave;
            wow_dialog_current = &context;
        }
        if (!finalize && !wow_window_client_ensure_state(window)) __leave;
        if (!finalize && !wow_window_client_prepare_graph(window)) __leave;
        if (operation == dialog_message && !wow_user_borrow_set_callback(window)) __leave;
        state = wow_window_client_validate_hwnd(window);
        if (!state) __leave;
        if (operation == dialog_map) {
            SetLastError(error);
            result = wow_dialog_finalization_current()->map(window, (LPRECT)wp);
            __leave;
        }
        if (operation == dialog_end) {
            SetLastError(error);
            result = wow_dialog_finalization_current()->end(window, (INT_PTR)wp);
            __leave;
        }
        if (!finalize) {
            /* Original ValidateDialogPwnd owns promotion/allocation and fake
             * dialog notification. The same state serves get/set and final
             * cleanup. Native/guest calls inside the worker retain their
             * existing scoped boundaries; this is not a native-call wrapper. */
            SetLastError(error);
            result = wow_dialog_finalization_current()->worker(state, message, wp, lp, ansi);
            __leave;
        }
        result = wow_dialog_finalization_current()->finalize(state, wow_dialog_finalization_current()->worker);
        SetLastError(result ? error : ERROR_INVALID_STATE);
    } __finally {
        DWORD final_error = GetLastError();
        /* Actual WM_NCDESTROY only, while HWND is valid. The later private
         * original finalizer must never re-enter native USER after retirement. */
        if (operation == dialog_message && message == WM_NCDESTROY)
            wow_dialog_host_retire(window);
        wow_dialog_current = previous;
        wow_dialog_release_context(&context);
        wow_window_words_release(words);
        wow_user_borrow_leave_required(&borrow);
        (void)wow_task_callback_leave(&task);
        SetLastError(final_error);
    }
    return result;
}

BOOL WINAPI wow_dialog_finalize_bound(HWND window)
{
    return (BOOL)dialog_entry(window, 0x0070, 0, 0, FALSE, dialog_finalize);
}

BOOL WINAPI wow_user_map_dialog_rect(HWND w, LPRECT rect)
{
    DWORD error = GetLastError();
    wow_window_words_binding *words = wow_window_words_acquire(w);
    struct tagWND *state = wow_window_words_client_state_value(words);
    BOOL recovered = words && wow_window_words_owns_client_state(words, state);
    LRESULT result = 0;
    wow_user_native_call call;
    __try {
        SetLastError(error);
        if (recovered) {
            result = dialog_entry(w, 0, (WPARAM)rect, 0, TRUE, dialog_map);
            __leave;
        }
        if (!wow_user_native_call_begin(&call, w)) __leave;
        __try {
            SetLastError(error);
            result = MapDialogRect(w, rect);
        } __finally {
            error = GetLastError();
            if (!wow_user_native_call_end(&call))
                wow_user_native_call_failed("dialog-api-return", GetLastError());
            SetLastError(error);
        }
    } __finally {
        error = GetLastError();
        wow_window_words_release(words);
        SetLastError(error);
    }
    return result;
}

LRESULT CALLBACK wow_dialog_window_procA(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    return dialog_entry(window, message, wp, lp, TRUE, dialog_message);
}

LRESULT CALLBACK wow_dialog_window_procW(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    return dialog_entry(window, message, wp, lp, FALSE, dialog_message);
}

BOOL WINAPI wow_dialog_default_message(HWND window, UINT message, WPARAM wp,
    LPARAM lp, LONG *result)
{
    DWORD error = GetLastError();
    wow_window_words_binding *words;
    struct tagWND *state;
    BOOL handled;
    if (!result) return FALSE;
    words = wow_window_words_acquire(window);
    if (!words) { SetLastError(error); return FALSE; }
    state = wow_window_words_client_state_value(words);
    handled = state && wow_dialog_finalization_current()->owns(state);
    __try {
        SetLastError(error);
        if (handled) *result = wow_dialog_window_procA(window, message, wp, lp);
    } __finally {
        error = GetLastError();
        wow_window_words_release(words);
        SetLastError(error);
    }
    return handled;
}

BOOL WINAPI wow_user_end_dialog(HWND window, INT_PTR result)
{
    DWORD error = GetLastError();
    wow_window_words_binding *words = wow_window_words_acquire(window);
    struct tagWND *state = wow_window_words_client_state_value(words);
    BOOL recovered = state && wow_dialog_finalization_current()->owns(state);
    BOOL ended = FALSE;
    __try {
        SetLastError(error);
        if (recovered)
            ended = (BOOL)dialog_entry(window, 0, (WPARAM)result, 0,
                FALSE, dialog_end);
        else
            ended = wow_native_EndDialog(window, result);
    } __finally {
        error = GetLastError();
        wow_window_words_release(words);
        SetLastError(error);
    }
    return ended;
}
