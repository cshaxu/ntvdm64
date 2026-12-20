/****************************** Module Header ******************************\
* Module Name: getset.c
*
* Copyright (c) 1985 - 1999, Microsoft Corporation
*
* This module contains window manager information routines
*
* History:
* 22-Oct-1990 MikeHar   Ported functions from Win 3.0 sources.
* 13-Feb-1991 MikeKe    Added Revalidation code (None)
* 08-Feb-1991 IanJa     Unicode/ANSI aware and neutral
\***************************************************************************/

#include "precomp.h"
#pragma hdrstop

/***************************************************************************\
* xxxSetWindowLong (API)
*
* Set a window long.  Positive index values set application window longs
* while negative index values set system window longs.  The negative
* indices are published in WINDOWS.H.
*
* History:
* 26-Nov-1990 DarrinM   Wrote.
\***************************************************************************/

ULONG_PTR xxxSetWindowLongPtr(
    PWND  pwnd,
    int   index,
    ULONG_PTR dwData,
    BOOL  bAnsi)
{
    ULONG_PTR dwOld;
    DWORD dwCPDType = 0;

    /*
     * Hide the window proc from other processes
     */

    /*
     *
     * Don't allow setting of words belonging to a system thread if the caller
     * is not a system thread. Same goes for winlogon.
     */
    if (!FCallerOk(pwnd)) {
        RIPERR0(ERROR_INVALID_INDEX, RIP_VERBOSE, "");
        return 0;
    }

    /*
     * If it's a dialog window, only a few indices are permitted.
     */
    if (GETFNID(pwnd) != 0) {
        if (TestWF(pwnd, WFDIALOGWINDOW)) {
            switch (index) {
            case DWLP_USER:
            case DWLP_MSGRESULT:
                 return wow_dialog_host_set(HW(pwnd), index, dwData, bAnsi);

            default:
                if (index >= 0 && index < DLGWINDOWEXTRA) {
                    RIPERR0(ERROR_PRIVATE_DIALOG_INDEX, RIP_VERBOSE, "");
                    return 0;
                }
            }
        } else {
            if (index >= 0 &&
                    (index < (int)(CBFNID(pwnd->fnid)-sizeof(WND)))) {
                switch (GETFNID(pwnd)) {
                case FNID_BUTTON:
                case FNID_COMBOBOX:
                case FNID_COMBOLISTBOX:
                case FNID_DIALOG:
                case FNID_LISTBOX:
                case FNID_STATIC:
                case FNID_EDIT:
                    /*
                     * Allow the 0 index for controls to be set if it's
                     * still NULL or the window is being destroyed. This
                     * is where controls store their private data.
                     */
                    if (index == 0) {
                        dwOld = *((PULONG_PTR)(pwnd + 1));
                        if (dwOld == 0 || TestWF(pwnd, WFDESTROYED))
                            goto SetData;
                    }
                    break;

                case FNID_MDICLIENT:
                    /*
                     * Allow the 0 index (which is reserved) to be set/get.
                     * Quattro Pro 1.0 uses this index!
                     *
                     * Allow the 4 index to be set if it's still NULL or
                     * the window is being destroyed. This is where we
                     * store our private data.
                     */
#ifndef _WIN64
                    if (index == 0) {
                        goto SetData;
                    }
#endif
                    if (index == GWLP_MDIDATA) {
                        dwOld = *((PULONG_PTR)(pwnd + 1));
                        if (dwOld == 0 || TestWF(pwnd, WFDESTROYED))
                            goto SetData;
                    }
                    break;
                }

                RIPERR3(ERROR_INVALID_INDEX,
                        RIP_WARNING,
                        "SetWindowLongPtr: Trying to set private server data pwnd=(%#p) index=(%ld) FNID=(%lX)",
                        pwnd, index, (DWORD)pwnd->fnid);
                return 0;
            }
        }
    }

        if ((UINT)index + sizeof(ULONG_PTR) > (UINT)pwnd->cbwndExtra) {
            RIPERR3(ERROR_INVALID_INDEX,
                    RIP_WARNING,
                    "SetWindowLongPtr: Index %d too big for cbWndExtra %d on pwnd %#p",
                    index, pwnd->cbwndExtra, pwnd);
            return 0;
        } else {
            ULONG_PTR UNALIGNED *pudw;

SetData:
            pudw = (ULONG_PTR UNALIGNED *)((BYTE *)(pwnd + 1) + index);
            dwOld = *pudw;
            *pudw = dwData;
            return dwOld;
        }
}

#include "compat/include/wow_page_domain.h"

HWND WINAPI wow_original_window_handle(PWND window)
{
    return window->head.h;
}

VOID WINAPI wow_original_restore_window_words(struct _WW *words,
    const mvdm_softpc_wow_window_words_view *view)
{
    words->state = view->state;
    words->state2 = view->state2;
    words->style = view->style;
    words->ExStyle = view->exstyle;
    words->hModule = (HANDLE)(ULONG_PTR)view->module;
    words->hMod16 = view->module16;
    words->fnid = view->fnid;
}


/* Original USER layout operations. The caller owns storage and all locks;
 * these operations neither publish objects nor call application/guest code. */
#include "compat/include/wow_window_access_provider.h"

const wow_window_layout *WINAPI wow_original_window_layout(void)
{
    static const wow_window_layout layout = {
        sizeof(WND), sizeof(WW),
        CW_FLAGS_ANSI, WS_EX_ANSICREATOR, WNDPROC_HANDLE, FNID_DIALOG
    };
    return &layout;
}

VOID WINAPI wow_original_capture_window_words(const struct _WW *words,
    mvdm_softpc_wow_window_words_view *view)
{
    view->state = words->state;
    view->state2 = words->state2;
    view->style = words->style;
    view->exstyle = words->ExStyle;
    view->module = (ULONG)(ULONG_PTR)words->hModule;
    view->module16 = words->hMod16;
    view->fnid = words->fnid;
}

VOID WINAPI wow_original_bind_window_class(struct tagWND *state, struct tagCLS *identity)
{
    state->pcls = identity;
}

VOID WINAPI wow_original_refresh_window_state(struct tagWND *state,
    struct _WW *words, const WINDOWINFO *info, DWORD control_id, DWORD module)
{
    BOOL child = (info->dwStyle & (WS_CHILD | WS_POPUP)) == WS_CHILD;
    words->style = info->dwStyle;
    words->ExStyle = info->dwExStyle;
    words->hModule = (HANDLE)(ULONG_PTR)module;
    if (state) {
        words->state = state->state;
        words->state2 = state->state2;
        state->hMod16 = words->hMod16;
        words->fnid = state->fnid;
        if (child || TestwndChild(state)) state->spmenu = (PMENU)(ULONG_PTR)control_id;
        state->rcWindow = info->rcWindow; state->rcClient = info->rcClient;
        state->style = info->dwStyle; state->ExStyle = info->dwExStyle;
        state->hModule = words->hModule;
    }
}

WORD WINAPI wow_original_window_fnid(struct tagWND *state)
{
    return GETFNID(state);
}

WORD WINAPI wow_original_mark_window_destroyed(struct tagWND *state)
{
    SetWF(state, WFDESTROYED);
    if (TestWF(state, WFDIALOGWINDOW)) {
        ClrWF(state, WFDIALOGWINDOW);
        state->fnid |= FNID_CLEANEDUP_BIT;
    }
    return GETFNID(state);
}

BOOL WINAPI wow_original_creation_class_name(const struct _LARGE_STRING *source,
    UNICODE_STRING *name)
{
    if (!HIWORD((ULONG_PTR)source)) {
        name->Buffer = (PWSTR)source;
        name->Length = name->MaximumLength = 0;
        return TRUE;
    }
    if (source->bAnsi || (source->Length & 1) || source->Length > 0xffffu ||
            source->Length > source->MaximumLength || !source->Buffer) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    name->Buffer = source->Buffer;
    name->Length = name->MaximumLength = (USHORT)source->Length;
    return TRUE;
}

VOID WINAPI wow_original_initialize_window_state(struct tagWND *state,
    const wow_window_state_initialization *input)
{
    state->head.h = input->window;
    state->head.pSelf = (PBYTE)state;
    state->cbwndExtra = input->class_extra_bytes;
    state->rcWindow = input->info.rcWindow;
    state->rcClient = input->info.rcClient;
    C_ASSERT(STATEOFFSET + sizeof(WW) == FIELD_OFFSET(WND, spwndNext));
    CopyMemory((PBYTE)state + STATEOFFSET, input->words, sizeof(WW));
    state->spmenu = (PMENU)(ULONG_PTR)(DWORD)input->control_id;
    /* ADAPTER-WOW-063: shared creation-state projection from original createw.c
     * (ANSI transfer and lines 354--371 compatibility branches). The full
     * server creator cannot be composed; its caller provides these exact
     * source inputs. Native creation/style policy is not implemented here. */
    if (input->ansi_creator) SetWF(state, WFANSICREATOR);
    if (input->compatibility_flags & GACF_RANDOM3XUI) SetWF(state, WFOLDUI);
    if (Is310Compat(input->module_version)) {
        SetWF(state, WFWIN31COMPAT);
        if (Is400Compat(input->module_version)) {
            SetWF(state, WFWIN40COMPAT);
            if (Is500Compat(input->module_version))
                SetWF(state, WFWIN50COMPAT);
        }
    } else if (input->compatibility_flags & GACF_ALWAYSSENDNCPAINT)
        SetWF(state, WFALWAYSSENDNCPAINT);
}
