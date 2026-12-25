#pragma once
#include "../xp-abi/nt.h"
typedef guest_teb_view compat_runtime_support_teb,*compat_runtime_support_teb_ptr;
compat_runtime_support_teb_ptr NTAPI compat_runtime_current_teb(void);
#ifdef _M_IX86
typedef struct {
    PRTL_USER_PROCESS_PARAMETERS ProcessParameters;
    HANDLE ProcessHeap;
    PRTL_CRITICAL_SECTION FastPebLock;
    HMODULE ImageBaseAddress;
    ULONG SessionId;
} compat_runtime_support_peb,*compat_runtime_support_peb_ptr;
#undef NtCurrentPeb
compat_runtime_support_peb_ptr NTAPI NtCurrentPeb(void);
#endif
