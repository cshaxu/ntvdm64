#include "non-mvdm/public/sdk/inc/nt.h"
/* Copyright (c) 1985-95, Microsoft Corporation.
 * XP SP1 windows/core/ntuser/kernel/random.c:241-265.
 * Revision a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
 */
#include "wow_user_client_view_layout.h"
#include "wow_user_borrow_scope.h"
/* The outer service owns an exception-safe borrow scope. Original ThreadLock
 * retains the exact selected recipient in that scope, not an NT4 server lock.
 * Release is deferred to the service's finally, including native exceptions.
 * No original code uses tlpwndSend after this sole ThreadUnlock. */
#define TL wow_user_borrow_scope
#define CheckLock(window) ((void)0)
#define ThreadLock(window, lock) ((void)(lock), wow_control_brush_retain((window)->head.h, (window)))
#define ThreadUnlock(lock) ((void)(lock))
#define xxxGetControlColor(recipient, control, dc, message) \
    wow_edit_NtUserGetControlColor((recipient)->head.h, (control)->head.h, (dc), (message))
#include "wow_user_failure.h"
#include "wow_edit_call_bindings.h"
#include "wow_window_client_state_bindings.h"

static VOID WINAPI wow_control_brush_retain(HWND window, struct tagWND *state)
{
    if (!state || !wow_user_borrow_client_state(window, state))
        wow_user_native_call_failed("control-brush-retain", ERROR_INVALID_STATE);
}

static HBRUSH xxxGetControlBrush(
    PWND pwnd,
    HDC hdc,
    UINT message)
{
    HBRUSH hbr;
    PWND pwndSend;
    TL tlpwndSend;

    CheckLock(pwnd);

    if ((pwndSend = (TestwndPopup(pwnd) ? pwnd->spwndOwner : pwnd->spwndParent))
         == NULL)
        pwndSend = pwnd;

    ThreadLock(pwndSend, &tlpwndSend);

    /*
     * Last parameter changes the message into a ctlcolor id.
     */
    hbr = xxxGetControlColor(pwndSend, pwnd, hdc, message);
    ThreadUnlock(&tlpwndSend);

    return hbr;
}

HBRUSH WINAPI wow_control_brush(HWND window, HDC dc, UINT message)
{
    DWORD error = GetLastError();
    HBRUSH result = NULL;
    struct tagWND *state;
    wow_user_borrow_scope scope;
    if (!wow_user_borrow_enter(&scope)) return NULL;
    __try {
        state = wow_window_client_validate_hwnd(window);
        /* XP NtUserGetControlBrush validates these before its retained body. */
        if (state && dc && message >= WM_CTLCOLORMSGBOX &&
                message <= WM_CTLCOLORSTATIC) {
            wow_control_brush_retain(window, state);
            SetLastError(error);
            result = xxxGetControlBrush(state, dc, message);
        }
    } __finally {
        wow_user_borrow_leave_required(&scope);
    }
    return result;
}
