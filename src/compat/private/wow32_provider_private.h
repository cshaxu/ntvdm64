#pragma once
#include <windows.h>
#include "compat/include/wow_gdi_alias.h"
#include <assert.h>
#define ASSERT assert
#define try __try
#define except __except
#define finally __finally
typedef struct _VDMFRAME *PVDMFRAME;
#undef NtCurrentTeb
#define NtCurrentTeb opennt_support_current_teb
#include "compat/include/opennt_support_thread.h"
static __inline BOOL IsTerminalServer(void)
{
    OSVERSIONINFOEXW v={sizeof(v)};
    v.wSuiteMask=VER_SUITE_TERMINAL|VER_SUITE_SINGLEUSERTS;
    DWORDLONG all=VerSetConditionMask(0,VER_SUITENAME,VER_AND);
    if(VerifyVersionInfoW(&v,VER_SUITENAME,all))return FALSE;
    v.wSuiteMask=VER_SUITE_TERMINAL;
    return VerifyVersionInfoW(&v,VER_SUITENAME,all);
}
VOID WINAPI W32ExitWowProcess(DWORD);
WINBASEAPI VOID WINAPI RegisterWowBaseHandlers(BOOL(WINAPI*)(HANDLE));
#include "wow_kernel_s12.h"
