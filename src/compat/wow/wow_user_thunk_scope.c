#include "../include/wow_user_thunk_scope.h"
#include "wow_user_borrow_scope_interface.h"
#include <stdio.h>
static const compat_wow_thunk_provider *compat_wow_binding;
static __declspec(thread) DWORD compat_wow_level;
BOOL WINAPI compat_wow_thunk_bind(const compat_wow_thunk_provider *api) {
    if (api && api->frame && api->capture && api->restore) {
        PVOID prior = InterlockedCompareExchangePointer((PVOID volatile *)&compat_wow_binding, (PVOID)api, NULL);
        if (!prior || prior == api) return TRUE;
        SetLastError(ERROR_ALREADY_INITIALIZED);
    } else SetLastError(ERROR_INVALID_PARAMETER);
    return FALSE;
}
static HANDLE compat_wow_trace_open(void) {
    static volatile LONG count;
    char path[MAX_PATH];
    if (count >= 2048) return NULL;
    DWORD len = GetEnvironmentVariableA("MVDM_WOW_DISPATCH_TRACE_PATH", path, sizeof path);
    if (!len || len >= sizeof path) return NULL;
    HANDLE h = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_WRITE|FILE_SHARE_READ, NULL, OPEN_ALWAYS, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return NULL;
    if (InterlockedIncrement(&count) <= 2048) return h;
    CloseHandle(h);
    return NULL;
}
static void compat_wow_log_frame(HANDLE h, PCSTR phase, wow_thunk_frame *f) {
    DWORD written;
    char line[160];
    int len = sprintf_s(line, sizeof line, "W32%s call=%lx depth=%lu task=%lx ax=%lx args=%lx ip=%lx\r\n",
                        phase, f->call, compat_wow_level, f->task, f->ax, f->args, f->return_ip);
    if (len > 0) WriteFile(h, line, len, &written, NULL);
}
ULONG WINAPI wow_user_invoke_thunk(compat_wow_thunk_procedure thunk, struct _VDMFRAME *frame) {
    const compat_wow_thunk_provider *owner = compat_wow_binding;
    if (!thunk || !frame || !owner) { SetLastError(ERROR_INVALID_PARAMETER); return 0; }
    DWORD error = GetLastError();
    wow_thunk_mode mode;
    owner->capture(&mode);
    HANDLE h = compat_wow_trace_open();
    PVOID boundary = compat_wow_borrow_mark();
    ++compat_wow_level;
    __try {
        wow_thunk_frame info;
        if (h) { owner->frame(frame, &info); compat_wow_log_frame(h, "Dispatch", &info); }
        SetLastError(error);
        ULONG value = thunk(frame);
        error = GetLastError();
        if (h) compat_wow_log_frame(h, "Return", &info);
        return value;
    } __finally {
        compat_wow_borrow_pop(boundary);
        --compat_wow_level;
        if (h) CloseHandle(h);
        owner->restore(&mode);
        SetLastError(error);
    }
}
