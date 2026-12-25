#pragma once
#include <windows.h>
#include "compat/wow/wow_gdi_alias_interface.h"
#include <assert.h>
#define ASSERT assert
#define try __try
#define except __except
#define finally __finally
typedef struct _VDMFRAME *PVDMFRAME;
#undef NtCurrentTeb
#define NtCurrentTeb opennt_support_current_teb
#include "compat/runtime/opennt_support_thread_interface.h"
static __inline BOOL IsTerminalServer(void) {
    OSVERSIONINFOEXW info={sizeof info};
    DWORDLONG mask=VerSetConditionMask(0,VER_SUITENAME,VER_AND);
    info.wSuiteMask=VER_SUITE_TERMINAL;
    if(!VerifyVersionInfoW(&info,VER_SUITENAME,mask))return FALSE;
    info.wSuiteMask|=VER_SUITE_SINGLEUSERTS;
    return !VerifyVersionInfoW(&info,VER_SUITENAME,mask);
}
VOID WINAPI W32ExitWowProcess(DWORD);
WINBASEAPI VOID WINAPI RegisterWowBaseHandlers(BOOL(WINAPI*)(HANDLE));
#include "../wow/wow_kernel_s12_interface.h"
