#include "wow_hard_error_dialog.h"

/* Compact only the display order. The guest receives the original 1-based slot. */
BOOL ntvdm_exe_mvdm_wow_hard_error_decode_buttons(const WORD *slots, ntvdm_exe_mvdm_wow_hard_error_buttons *out)
{
    if (!slots || !out) return FALSE;
    ZeroMemory(out, sizeof(*out));
    for (UINT i = 0; i < 3; ++i) {
        UINT label = slots[i] & 0x7fff;
        if (!label || label > 8) continue;
        if (!out->count || (slots[i] & 0x8000)) out->default_slot = i + 1;
        if (label == 2) out->cancel_slot = i + 1;
        out->descriptors[out->count] = slots[i];
        out->source_slots[out->count++] = i + 1;
    }
    return out->count != 0;
}
