#include "wow_user_thunk_scope.h"
#include "wow_user_borrow_scope.h"
#include <stdio.h>
static const wow_thunk_provider *binding;
static __declspec(thread) DWORD level;
BOOL WINAPI wow_thunk_bind(const wow_thunk_provider *api) {
    if (api && api->frame && api->capture && api->restore) {
        PVOID prior = InterlockedCompareExchangePointer((PVOID volatile *)&binding, (PVOID)api, NULL);
        if (!prior || prior == api) return TRUE;
        SetLastError(ERROR_ALREADY_INITIALIZED);
    } else SetLastError(ERROR_INVALID_PARAMETER);
    return FALSE;
}
static HANDLE trace_open(void) {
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
static void log_frame(HANDLE h, PCSTR phase, wow_thunk_frame *f) {
    DWORD written;
    char line[160];
    int len = sprintf_s(line, sizeof line, "W32%s call=%lx depth=%lu task=%lx ax=%lx args=%lx ip=%lx\r\n",
                        phase, f->call, level, f->task, f->ax, f->args, f->return_ip);
    if (len > 0) WriteFile(h, line, len, &written, NULL);
}
ULONG WINAPI wow_user_invoke_thunk(wow_thunk_procedure thunk, struct _VDMFRAME *frame) {
    const wow_thunk_provider *owner = binding;
    if (!thunk || !frame || !owner) { SetLastError(ERROR_INVALID_PARAMETER); return 0; }
    DWORD error = GetLastError();
    wow_thunk_mode mode;
    owner->capture(&mode);
    HANDLE h = trace_open();
    PVOID boundary = wow_borrow_mark();
    ++level;
    __try {
        wow_thunk_frame info;
        if (h) { owner->frame(frame, &info); log_frame(h, "Dispatch", &info); }
        SetLastError(error);
        ULONG value = thunk(frame);
        error = GetLastError();
        if (h) log_frame(h, "Return", &info);
        return value;
    } __finally {
        wow_borrow_pop(boundary);
        --level;
        if (h) CloseHandle(h);
        owner->restore(&mode);
        SetLastError(error);
    }
}
