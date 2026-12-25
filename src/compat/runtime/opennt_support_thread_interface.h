#pragma once
#include "../xp-abi/nt.h"
typedef guest_teb_view compat_runtime_support_teb,*compat_runtime_popennt_support_teb;
compat_runtime_popennt_support_teb NTAPI opennt_support_current_teb(void);
#ifdef _M_IX86
typedef struct {
    PRTL_USER_PROCESS_PARAMETERS ProcessParameters;
    HANDLE ProcessHeap;
    PRTL_CRITICAL_SECTION FastPebLock;
    HMODULE ImageBaseAddress;
    ULONG SessionId;
} compat_runtime_support_peb,*compat_runtime_popennt_support_peb;
#undef NtCurrentPeb
compat_runtime_popennt_support_peb NTAPI NtCurrentPeb(void);
#endif
