#include "non-mvdm/public/sdk/inc/nt.h"
/* Copyright (c) 1985-95, Microsoft Corporation.
 * XP SP1 windows/core/ntuser/kernel/random.c:241-265.
 * Revision a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
 */
#define WOW_ORIGINAL_CONTROL_BRUSH
#include "wow_control_brush_bindings.h"

HBRUSH xxxGetControlBrush(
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
