#include <windows.h>
#include "wow_dialog_creation_binding.h"
#include "wow_user_native_call.h"
#include "wow_user_object_bindings.h"
#include "wow_user_failure.h"

static BOOL dialog_message(HWND window, LPMSG message, BOOL ansi)
{
    wow_user_native_call call;
    MSG native;
    HWND target;
    BOOL result = FALSE;
    DWORD error = GetLastError();
    if (!message) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    window = wow_user_window_native_handle(window);
    native = *message;
    target = native.hwnd = wow_user_window_native_handle(message->hwnd);
    if (!window || (message->hwnd && !native.hwnd) ||
            !wow_user_native_call_begin(&call, window)) return FALSE;
    __try {
        SetLastError(error);
        result = ansi ? IsDialogMessageA(window, &native) : IsDialogMessageW(window, &native);
    } __finally {
        error = GetLastError();
        if (!wow_user_native_call_end(&call))
            wow_user_native_call_failed("dialog-keyboard-return", GetLastError());
        SetLastError(error);
    }
    if (native.hwnd == target) native.hwnd = message->hwnd;
    *message = native;
    return result;
}

BOOL WINAPI wow_dialog_messageA(HWND window, LPMSG message)
{
    return dialog_message(window, message, TRUE);
}

BOOL WINAPI wow_dialog_messageW(HWND window, LPMSG message)
{
    return dialog_message(window, message, FALSE);
}
