#include "non-mvdm/public/sdk/inc/nt.h"
#include "wow_control_extent_bindings.h"
#include <stddef.h>
#include "wow_edit_state_bindings.h"
#define WOW_ORIGINAL_DIALOG_GETSET_LAYOUT
#define WOW_ORIGINAL_CONTROL_EXTENT_LAYOUT
#include "compat/include/opennt_usercli_multipass.h"
#include "compat/include/opennt_user_multipass.h"
#undef WOW_ORIGINAL_CONTROL_EXTENT_LAYOUT
#undef WOW_ORIGINAL_DIALOG_GETSET_LAYOUT

C_ASSERT(sizeof(void *) == 4);
C_ASSERT(sizeof(CBOX) == 76);
C_ASSERT(offsetof(COMBOWND, pcbox) == sizeof(WND));
C_ASSERT(offsetof(LBWND, pLBIV) == sizeof(WND));

BOOL WINAPI wow_control_registered_extent(WORD fnid, DWORD *extent)
{
    /* ADAPTER-WOW-063: RW_RegisterControls' canonical registration values.
     * Full registration would replace native USER classes and is not a
     * composable dependency. Preserve the exact layout expressions instead;
     * original validation/getset continue to own policy over these sizes. */
    static const struct { WORD fnid; DWORD extra; } classes[] = {
        { FNID_BUTTON, sizeof(BUTNWND) - sizeof(WND) },
        { FNID_COMBOBOX, sizeof(COMBOWND) - sizeof(WND) },
        { FNID_COMBOLISTBOX, sizeof(LBWND) - sizeof(WND) },
        { FNID_DIALOG, DLGWINDOWEXTRA },
        { FNID_EDIT, CBEDITEXTRA },
        { FNID_LISTBOX, sizeof(LBWND) - sizeof(WND) },
        { FNID_MDICLIENT, sizeof(MDIWND) - sizeof(WND) },
        { FNID_STATIC, sizeof(STATWND) - sizeof(WND) }
    };
    unsigned i;
    if (!extent) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    fnid &= ~FNID_STATUS_BITS;
    for (i = 0; i < sizeof(classes) / sizeof(classes[0]); ++i) {
        if (classes[i].fnid == fnid) {
            *extent = sizeof(WND) + classes[i].extra;
            return TRUE;
        }
    }
    SetLastError(ERROR_INVALID_PARAMETER);
    return FALSE;
}

/* Project-owned borrowed COMBOBOXINFO view, formerly appended to mirrored
 * windows/core/ntuser/client/comboini.c after original line 641.
 * Not an upstream function; keep its existing symbol and call-local ABI. */

#include "wow_user_borrow_scope.h"
BOOL WINAPI wow_original_combo_info(HWND window, PWND state,
    PCOMBOBOXINFO info, BOOL *original)
{
    PCBOX combo;
    COMBOBOXINFO value={sizeof(value)};
    enum { combo_unavailable=0x1,combo_pressed=0x8,combo_invisible=0x8000 };
    *original=GETFNID(state)==FNID_COMBOBOX;
    if(!*original)return FALSE;
    if((state->fnid&(FNID_CLEANEDUP_BIT|FNID_DELETED_BIT)) ||
            !wow_user_borrow_client_state(window,state) ||
            !(combo=((PCOMBOWND)state)->pcbox) || combo->spwnd!=state ||
            !combo->spwndEdit || !combo->spwndList){
        SetLastError(ERROR_INVALID_STATE);return FALSE;
    }
    if(!wow_user_borrow_client_state(combo->spwndEdit->head.h,combo->spwndEdit) ||
            !wow_user_borrow_client_state(combo->spwndList->head.h,combo->spwndList)){
        SetLastError(ERROR_INVALID_STATE);return FALSE;
    }
    value.rcItem=combo->editrc;value.rcButton=combo->buttonrc;
    value.hwndCombo=window;
    value.hwndItem=combo->spwndEdit->head.h;
    value.hwndList=combo->spwndList->head.h;
    if(combo->fButtonPressed)value.stateButton|=combo_pressed;
    if(!(combo->CBoxStyle&SDROPPABLE))value.stateButton|=combo_invisible;
    if(!IsWindowEnabled(window))value.stateButton|=combo_unavailable;
    *info=value;return TRUE;
}
