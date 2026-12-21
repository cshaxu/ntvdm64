#pragma once
#include "nt.h"
typedef guest_teb_view OPENNT_SUPPORT_TEB,*POPENNT_SUPPORT_TEB;
POPENNT_SUPPORT_TEB NTAPI opennt_support_current_teb(void);
#ifdef _M_IX86
typedef struct {
    PRTL_USER_PROCESS_PARAMETERS ProcessParameters;
    HANDLE ProcessHeap;
    PRTL_CRITICAL_SECTION FastPebLock;
    HMODULE ImageBaseAddress;
    ULONG SessionId;
} OPENNT_SUPPORT_PEB,*POPENNT_SUPPORT_PEB;
#undef NtCurrentPeb
POPENNT_SUPPORT_PEB NTAPI NtCurrentPeb(void);
#endif
