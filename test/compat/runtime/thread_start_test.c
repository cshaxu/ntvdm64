#include "compat/runtime/thread_context_interface.h"
#undef NtCurrentTeb
#include "compat/runtime/thread_lifecycle_interface.h"
#include "compat/include/thread_start_compat.h"
#include <stdio.h>
#include <stdlib.h>

static DWORD __cdecl compat_runtime_test_unexpected_entry(LPVOID parameter)
{
    (void)parameter;
    abort();
}

static int compat_runtime_test_invalid_entries_rejected(void)
{
    if (compat_runtime_create_cdecl_thread_named(NULL, 0, NULL, NULL, 0, NULL,
            "invalid-null") != NULL || GetLastError() != ERROR_INVALID_PARAMETER)
        return 0;
    if (compat_runtime_create_void_cdecl_parameter_thread_named(NULL, 0, NULL,
            (LPVOID)1, 0, NULL, "invalid-null-void-entry") != NULL ||
            GetLastError() != ERROR_INVALID_PARAMETER)
        return 0;
    return 1;
}

int main(void)
{
#ifdef _M_IX86
    compat_runtime_support_peb_ptr peb=NtCurrentPeb();
    PPEB native=NtCurrentTeb()->ProcessEnvironmentBlock;
    if(!peb || peb->ProcessParameters!=native->ProcessParameters || peb->ProcessHeap!=GetProcessHeap() ||
       peb->FastPebLock!=native->Reserved4[2] || peb->ImageBaseAddress!=GetModuleHandleW(NULL) ||
       peb->SessionId!=native->SessionId)return 5;
    peb->ImageBaseAddress=NULL;
    if(NtCurrentPeb()!=peb || peb->ImageBaseAddress!=GetModuleHandleW(NULL))return 6;
#endif
    if (!compat_runtime_test_invalid_entries_rejected()) return 1;
    if (compat_runtime_create_cdecl_thread_named(NULL, 0, compat_runtime_test_unexpected_entry, NULL,
            0, NULL, "uninitialized") != NULL ||
            GetLastError() != ERROR_INVALID_STATE)
        return 2;
    if (!compat_runtime_thread_initialize() || !compat_runtime_thread_initialize()) return 3;
    if (!compat_runtime_test_invalid_entries_rejected()) return 4;
    if (compat_runtime_create_winapi_thread_named(NULL, 0, NULL, NULL, 0, NULL,
            "invalid-winapi") != NULL || GetLastError() != ERROR_INVALID_PARAMETER)
        return 5;
    puts("THREAD_START_ARGUMENTS invalid_before_after_init=4 uninitialized_rejected=1 repeated_install=1");
    return 0;
}
