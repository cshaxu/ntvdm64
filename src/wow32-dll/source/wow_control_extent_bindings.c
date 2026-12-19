#include "non-mvdm/public/sdk/inc/nt.h"
#include "wow_control_extent_bindings.h"
#include <stddef.h>
#include "wow_edit_state_bindings.h"
#include "wow_user_client_view_layout.h"
C_ASSERT(sizeof(void *) == 4);
/* XP COMBOWND and LBWND append one opaque control pointer to WND. */

BOOL WINAPI wow_control_registered_extent(WORD fnid, DWORD *extent)
{
    /* ADAPTER-WOW-063: RW_RegisterControls' canonical registration values.
     * Full registration would replace native USER classes and is not a
     * composable dependency. Preserve the exact layout expressions instead;
     * original validation/getset continue to own policy over these sizes. */
    static const struct { WORD fnid; DWORD extra; } classes[] = {
        { FNID_BUTTON, sizeof(BUTNWND) - sizeof(WND) },
        { FNID_COMBOBOX, sizeof(void *) },
        { FNID_COMBOLISTBOX, sizeof(void *) },
        { FNID_DIALOG, DLGWINDOWEXTRA },
        { FNID_EDIT, CBEDITEXTRA },
        { FNID_LISTBOX, sizeof(void *) },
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
