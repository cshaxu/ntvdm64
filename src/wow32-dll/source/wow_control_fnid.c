#include "non-mvdm/public/sdk/inc/nt.h"
/* Copyright (c) 1985-95, Microsoft Corporation.
 * Derived from XP SP1 windows/core/ntuser/kernel/ntstubs.c,
 * NtUserSetWindowFNID, lines 7619-7651, revision
 * a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
 * Owner-approved T483 S6 P19 extraction; uses the existing local HWND binding.
 */
#include "wow_edit_state_bindings.h"

BOOL WINAPI wow_edit_set_window_fnid(HWND hwnd, WORD fnid)
{
    PWND pwnd = wow_window_client_validate_hwnd(hwnd);
    if (!pwnd) return FALSE;

    /* The existing enrolled-HWND binding enforces process ownership. */
    if (fnid != FNID_CLEANEDUP_BIT) {
        if ((fnid < FNID_CONTROLSTART) || (fnid > FNID_CONTROLEND) || (GETFNID(pwnd) != 0))
            return FALSE;
    }

    /* Remember the control kind even when CallWindowProc bypasses its class. */
    pwnd->fnid |= fnid;
    if (fnid == FNID_DIALOG) SetWF(pwnd, WFDIALOGWINDOW);
    return TRUE;
}
