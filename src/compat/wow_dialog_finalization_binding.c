#include <windows.h>
#include <winternl.h>
#include "wow_dialog_state_bindings.h"
#include "wow_dialog_creation_binding.h"
#include "wow_window_access_provider.h"
#include "wow_window_words_binding.h"
#include "wow_control_fnid_provider.h"
#include "wow_user_task_lifecycle.h"
#include "wow_user_private_access.h"
#include "wow_user_borrow_scope.h"

/* The public dialog class owns DWLP_DLGPROC, DWLP_MSGRESULT, focus, font
 * and modal state. Only the WOW class identity and guest DS outlive a call. */
static LRESULT dialog_entry(HWND w, UINT m, WPARAM a, LPARAM b, BOOL ansi)
{
    DWORD error = GetLastError();
    wow_window_words_binding *words = wow_window_words_acquire(w);
    wow_user_native_call call;
    wow_task_callback_scope task;
    wow_user_borrow_scope borrow;
    struct tagWND *state;
    LRESULT result = 0;
    BOOL entered = FALSE, borrowed = FALSE;
    if (!words) return 0;
    __try {
        if (!(entered = wow_task_callback_enter(&task))) __leave;
        if (!(borrowed = wow_user_borrow_enter(&borrow))) __leave;
        if (!wow_window_client_ensure_state(w)) __leave;
        state = wow_window_words_client_state_value(words);
        w = wow_window_access_current()->window_handle(state);
        if (!wow_user_borrow_set_callback(w)) __leave;
        if (m == WM_NCCREATE) {
            if (!wow_window_access_current()->state_fnid(state) &&
                    !wow_control_set_fnid(w, wow_window_access_current()->layout()->dialog_fnid))
                __leave;
        }
        if (!wow_dialog_start_message(w, m)) __leave;
        if (!wow_user_native_call_begin(&call, w)) __leave;
        __try {
            SetLastError(error);
            result = ansi ? DefDlgProcA(w, m, a, b) : DefDlgProcW(w, m, a, b);
            wow_user_native_call_result(&call, m, a, b, result);
        } __finally {
            error = GetLastError();
            if (!wow_user_native_call_end(&call))
                wow_user_native_call_failed("dialog-procedure-return", GetLastError());
            SetLastError(error);
        }
    } __finally {
        error = GetLastError();
        wow_window_words_release(words);
        if (borrowed) wow_user_borrow_leave_required(&borrow);
        if (entered) (void)wow_task_callback_leave(&task);
        SetLastError(error);
    }
    return result;
}

LRESULT CALLBACK wow_dialog_window_procA(HWND w, UINT m, WPARAM a, LPARAM b)
{
    return dialog_entry(w, m, a, b, TRUE);
}

LRESULT CALLBACK wow_dialog_window_procW(HWND w, UINT m, WPARAM a, LPARAM b)
{
    return dialog_entry(w, m, a, b, FALSE);
}

BOOL WINAPI wow_user_map_dialog_rect(HWND w, LPRECT rect)
{
    DWORD error = GetLastError();
    wow_user_native_call call;
    BOOL result = FALSE;
    if (!wow_user_native_call_begin(&call, w)) return FALSE;
    __try {
        SetLastError(error);
        result = MapDialogRect(w, rect);
    } __finally {
        error = GetLastError();
        if (!wow_user_native_call_end(&call))
            wow_user_native_call_failed("dialog-map-return", GetLastError());
        SetLastError(error);
    }
    return result;
}

BOOL WINAPI wow_user_end_dialog(HWND w, INT_PTR result)
{
    return wow_native_EndDialog(w, result);
}
