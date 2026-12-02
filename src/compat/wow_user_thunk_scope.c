#include <windows.h>
#include <winternl.h>
#include "wow_user_borrow_scope.h"
#include "wow_user_thunk_scope.h"
#include "wow_task_order_bindings.h"
#include "wow_user_native_call.h"

#include <stdio.h>

static const wow_thunk_provider *provider;
BOOL WINAPI wow_thunk_bind(const wow_thunk_provider *value)
{
    const wow_thunk_provider *previous;
    if (!value || !value->exception || !value->capture || !value->restore || !value->frame) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    previous = InterlockedCompareExchangePointer((PVOID volatile *)&provider, (PVOID)value, NULL);
    if (previous && previous != value) { SetLastError(ERROR_ALREADY_INITIALIZED); return FALSE; }
    return TRUE;
}
static const wow_thunk_provider *current_provider(void)
{
    if (!provider) RaiseFailFastException(NULL, NULL, 0);
    return provider;
}
/* Existing named-image service ABI; not a private provider layout. */
ULONG __cdecl WOWSysErrorBox(LPSTR, LPSTR, USHORT, USHORT, USHORT);

/* ADAPTER-WOW-100: the native modal service may synchronously activate a
 * different WOW task even during first-pass exception handling. Existing
 * native-call scopes own readiness/handoff; original error policy stays. */
ULONG __cdecl wow_user_sys_error_box(LPSTR title, LPSTR message,
    USHORT first, USHORT second, USHORT third)
{
    wow_user_native_call call;
    ULONG response;
    DWORD error = GetLastError();
    if (!wow_user_native_call_begin(&call, NULL))
        wow_user_native_call_failed("hard-error-native-entry", GetLastError());
    __try {
        SetLastError(error);
        response = WOWSysErrorBox(title, message, first, second, third);
    } __finally {
        error = GetLastError();
        if (!wow_user_native_call_end(&call))
            wow_user_native_call_failed("hard-error-native-return", GetLastError());
        SetLastError(error);
    }
    return response;
}

INT WINAPI wow_user_dispatch_exception(DWORD code, PEXCEPTION_POINTERS info,
    struct _TD *task, DWORD entry, BOOL established)
{
    return current_provider()->exception(code, info, task, entry, established);
}

/* The invocation owns its admitted output and identity. Native stack unwind
 * already owns nesting; TLS retains only the displayed depth, not a second
 * admission stack. Tracing stays opt-in and bounded to 2048 calls. */
static LONG trace_count;
static __declspec(thread) unsigned trace_depth;
typedef struct wow_thunk_trace {
    HANDLE file;
    unsigned depth;
    DWORD call;
    WORD task;
} wow_thunk_trace;

static void trace_thunk(wow_thunk_trace *trace, struct _VDMFRAME *frame,
    wow_thunk_procedure thunk)
{
    char path[MAX_PATH];
    char line[192];
    int bytes;
    DWORD written;
    DWORD length;
    HMODULE module;
    ULONG_PTR rva;

    wow_thunk_frame view;

    if (!frame) return;
    length = GetEnvironmentVariableA("MVDM_WOW_DISPATCH_TRACE_PATH", path, sizeof(path));
    if (!length || length >= sizeof(path) ||
            InterlockedCompareExchange(&trace_count, 0, 0) >= 2048 ||
            InterlockedIncrement(&trace_count) > 2048)
        return;
    trace->file = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ |
        FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (trace->file == INVALID_HANDLE_VALUE)
        return;
    rva = GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
              GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
              (LPCSTR)trace_thunk, &module) && (ULONG_PTR)thunk >= (ULONG_PTR)module ?
        (ULONG_PTR)thunk - (ULONG_PTR)module : 0;
    current_provider()->frame(frame, &view);
    trace->call = view.call;
    trace->task = view.task;
    bytes = sprintf_s(line, sizeof(line),
        "%lu W32Dispatch call=%04X thunk=%08lX rva=%08lX task=%04X return=%08lX ax=%04X args=%u tid=%lu depth=%u\r\n",
        (unsigned long)GetCurrentProcessId(), view.call,
        (unsigned long)(ULONG_PTR)thunk, (unsigned long)rva, view.task,
        (unsigned long)view.return_ip, view.ax, (unsigned)view.args,
        (unsigned long)GetCurrentThreadId(), trace->depth);
    if (bytes <= 0 || !WriteFile(trace->file, line, (DWORD)bytes, &written, NULL) ||
            written != (DWORD)bytes) {
        CloseHandle(trace->file);
        trace->file = INVALID_HANDLE_VALUE;
    }
}

static void trace_return(const wow_thunk_trace *trace, ULONG result)
{
    char line[112];
    int bytes;
    DWORD written;

    if (trace->file == INVALID_HANDLE_VALUE) return;
    bytes = sprintf_s(line, sizeof(line),
        "%lu W32Return call=%04X result=%08lX task=%04X tid=%lu depth=%u\r\n",
        (unsigned long)GetCurrentProcessId(), trace->call,
        (unsigned long)result, trace->task,
        (unsigned long)GetCurrentThreadId(), trace->depth);
    if (bytes > 0)
        (void)WriteFile(trace->file, line, (DWORD)bytes, &written, NULL);
}

/* ADAPTER-WOW-032: retain private USER aliases only for the original thunk
 * invocation. Do not catch/translate exceptions or alter frame/result state;
 * original W32Dispatch remains the exception-policy owner. */
ULONG WINAPI wow_user_invoke_thunk(wow_thunk_procedure thunk, struct _VDMFRAME *frame)
{
    wow_user_borrow_scope scope;
    ULONG result;
    DWORD trace_error = GetLastError();
    wow_thunk_mode mode;
    wow_thunk_trace trace = {INVALID_HANDLE_VALUE, trace_depth + 1, 0, 0};
    current_provider()->capture(&mode);
    trace_depth = trace.depth;
    __try {
        trace_thunk(&trace, frame, thunk);
        SetLastError(trace_error);
        if (!wow_user_borrow_enter(&scope))
            wow_user_native_call_failed("enter-thunk-borrow", GetLastError());
        __try {
            result = (*thunk)(frame);
        } __finally {
            /* Nested original thunks cannot overwrite outer mode. */
            current_provider()->restore(&mode);
            wow_user_borrow_leave_required(&scope);
        }
        trace_error = GetLastError();
        trace_return(&trace, result);
        SetLastError(trace_error);
    } __finally {
        trace_error = GetLastError();
        trace_depth = trace.depth - 1;
        if (trace.file != INVALID_HANDLE_VALUE) CloseHandle(trace.file);
        SetLastError(trace_error);
    }
    return result;
}
