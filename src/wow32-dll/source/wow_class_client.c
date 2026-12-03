#include "non-mvdm/public/sdk/inc/nt.h"
/* Copyright (c) 1985-1995, Microsoft Corporation.
 * Derived from XP SP1 windows/core/ntuser/client/client.c:2698-2716,
 * revision a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
 * T483 S6 P24 owner-approved extraction: RegisterClassWOWA.
 * Original function bodies and existing host bindings are preserved.
 */
#define WOW_ORIGINAL_CLASS_CLIENT
#include "wow32-dll/include/wow_original_class_client_bindings.h"
LPWSTR ClassNameToVersion(LPCWSTR, LPWSTR, LPWSTR *, BOOL);
#include "non-mvdm/windows/core/ntuser/client/ntcftxt.h"


/***************************************************************************\
* RegisterClassWOW(API)
*
* History:
* 28-Jul-1992 ChandanC Created.
\***************************************************************************/
ATOM
WINAPI
RegisterClassWOWA(
    WNDCLASSA *lpWndClass,
    LPDWORD pdwWOWstuff)
{
    WNDCLASSEXA wc;

    /*
     * On 64-bit plaforms we'll have 32 bits of padding between style and
     * lpfnWndProc in WNDCLASS, so start the copy from the first 64-bit
     * aligned field and hand copy the rest.
     */
    RtlCopyMemory(&(wc.lpfnWndProc), &(lpWndClass->lpfnWndProc), sizeof(WNDCLASSA) - FIELD_OFFSET(WNDCLASSA, lpfnWndProc));
    wc.style = lpWndClass->style;
    wc.hIconSm = NULL;
    wc.cbSize = sizeof(WNDCLASSEXA);

    return RegisterClassExWOWA(&wc, pdwWOWstuff, 0, 0);
}

/* Scoped class-name adapter: original capture owns conversion and allocation. */
BOOL WINAPI wow_original_class_capture(LPCSTR source, PUNICODE_STRING output)
{
    IN_STRING captured = {0};
    if (!RtlCaptureAnsiString(&captured, source, TRUE)) return FALSE;
    *output = *captured.pstr;
    return TRUE;
}
