/*
 * Finite modern bindings for the selected original USER chartran.c slice.
 * Allocation remains compatible with the reached WOW32 LocalFree ownership.
 */

#include "include/wow_char_conversion_abi.h"
#include <stdlib.h>

/* XP kernel/kbdlyout.c:869-881,978-985 and inc/ntcb.h:5288-5296:
 * use the layout file's language, not the input language in LOWORD(HKL).
 * Native USER supplies the active KLID; GDI supplies its charset information.
 * Do not cache across layout changes or read private CLIENTINFO storage. */
USHORT WINAPI OpenNtUserThreadCodePage(VOID)
{
    DWORD error = GetLastError();
    DWORD page = CP_ACP;
    WCHAR layout[KL_NAMELENGTH];
    CHARSETINFO charset;
    if (GetKeyboardLayoutNameW(layout) &&
        TranslateCharsetInfo((DWORD *)(ULONG_PTR)wcstoul(layout + 4, NULL, 16),
            &charset, TCI_SRCLOCALE) && charset.ciACP <= 0xffffu)
        page = charset.ciACP;
    SetLastError(error);
    return (USHORT)page;
}

PVOID WINAPI OpenNtUserRtlAllocMem(SIZE_T bytes)
{
    return LocalAlloc(LMEM_FIXED, bytes);
}

VOID WINAPI OpenNtUserRtlFreeMem(PVOID value)
{
    if (value != NULL) (void)LocalFree((HLOCAL)value);
}

/* XP SP1 windows/core/ntuser/client/clinit.c:1166-1223, original six
 * DispatchLocal* defaults; same symbols, signatures and Win32 Local* ownership. */
/* Fixed source a2f6d7c93aa4f11efc51147566d5961c59a8ef89. */
HLOCAL WINAPI DispatchLocalAlloc(
    UINT   uFlags,
    UINT   uBytes,
    HANDLE hInstance)
{
    UNREFERENCED_PARAMETER(hInstance);

    return LocalAlloc(uFlags, uBytes);
}

HLOCAL WINAPI DispatchLocalReAlloc(
    HLOCAL hMem,
    UINT   uBytes,
    UINT   uFlags,
    HANDLE hInstance,
    PVOID* ppv)
{
    UNREFERENCED_PARAMETER(hInstance);
    UNREFERENCED_PARAMETER(ppv);

    return LocalReAlloc(hMem, uBytes, uFlags);
}

LPVOID WINAPI DispatchLocalLock(
    HLOCAL hMem,
    HANDLE hInstance)
{
    UNREFERENCED_PARAMETER(hInstance);

    return LocalLock(hMem);
}

BOOL WINAPI DispatchLocalUnlock(
    HLOCAL hMem,
    HANDLE hInstance)
{
    UNREFERENCED_PARAMETER(hInstance);

    return LocalUnlock(hMem);
}

UINT WINAPI DispatchLocalSize(
    HLOCAL hMem,
    HANDLE hInstance)
{
    UNREFERENCED_PARAMETER(hInstance);

    return (UINT)LocalSize(hMem);
}

HLOCAL WINAPI DispatchLocalFree(
    HLOCAL hMem,
    HANDLE hInstance)
{
    UNREFERENCED_PARAMETER(hInstance);

    return LocalFree(hMem);
}
