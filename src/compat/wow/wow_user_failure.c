#include "wow_user_failure_interface.h"
#include <stdio.h>
void WINAPI compat_wow_user_retirement_trace(PCSTR phase, DWORD id, DWORD code) {
    DWORD saved = GetLastError(), done;
    char name[MAX_PATH], record[160];
    DWORD n = GetEnvironmentVariableA("MVDM_WOW_WINDOW_TRACE_PATH", name, sizeof name);
    if (n && n < sizeof name) {
        HANDLE out = CreateFileA(name, FILE_APPEND_DATA, FILE_SHARE_WRITE|FILE_SHARE_READ,
                                 NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (out != INVALID_HANDLE_VALUE) {
            int len = sprintf_s(record, sizeof record, "%lu TaskRetirement tid=%lu task=%08lX stage=%s status=%lu\r\n",
                                GetCurrentProcessId(), GetCurrentThreadId(), id, phase, code);
            if (len > 0) WriteFile(out, record, len, &done, NULL);
            CloseHandle(out);
        }
    }
    SetLastError(saved);
}
/* A native operation that consumed a message cannot be retried safely. */
__declspec(noreturn) void WINAPI compat_wow_user_native_call_failed(PCSTR phase, DWORD code) {
    EXCEPTION_RECORD failure = {0xc0000420u, EXCEPTION_NONCONTINUABLE, NULL, NULL, 1, {code}};
    compat_wow_user_retirement_trace(phase, 0, code);
    RaiseFailFastException(&failure, NULL, 0);
    __assume(0);
}
