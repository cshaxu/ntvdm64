/* Copyright (c) 1985-1995, Microsoft Corporation.
 * Derived from XP SP1 windows/core/ntuser/client/client.c:2905-2968 and
 * clmsg.c:126-169, revision a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
 * T483 S6 P24 owner-approved extraction: DispatchClientMessage.
 * Modern USER dispatches the native entry before this finite WOW bridge.
 * Its timer selection, activation context and USER hooks are not repeated.
 */
#define WOW_ORIGINAL_CLIENT_DISPATCH
#include "wow_window_dispatch_bindings.h"


/* The caller retains the window and WW for this synchronous call. This is
 * the final WOW/native choice from UserCallWinProcCheckWow, not XP's private
 * kernel-to-USER callback entry. Preserve the parameters supplied by USER;
 * native USER has already applied the route-specific timer semantics. */
LRESULT DispatchClientMessage(
    PWND pwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam,
    ULONG_PTR pfn)
{
    if (WOW_WINDOW_IS_GUEST_PROC(pfn)) {
        return (*pfnWowWndProcEx)(HW(pwnd), message, wParam, lParam, PtrToUlong(pfn), pwnd->words);
    } else {
        return ((WNDPROC)pfn)(HW(pwnd), message, wParam, lParam);
    }
}
