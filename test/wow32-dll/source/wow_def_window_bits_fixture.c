#include "wow_private_user_compat.h"
#include "wow_default_message_bindings.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* Unrelated entry in the shared boundary object must never be reached. */
HMENU WINAPI CreateMenuFromResource(LPBYTE bits)
{
    (void)bits;
    abort();
}


/* Host-boundary test only. It does not claim a guest window was created. */
int main(void)
{
    BYTE storage[103];
    BYTE *bits = storage + 1;
    WORD max_message;
    unsigned index;
    const WORD required[] = { WM_CLOSE, WM_GETTEXT, WM_SETTEXT, WM_PAINT,
        WM_NCCREATE, WM_NCCALCSIZE, WM_NCHITTEST, WM_SYSCOMMAND,
        WM_WINDOWPOSCHANGED, WM_CTLCOLORSTATIC, WM_MOUSEWHEEL, WM_PRINT,
        0x003b, 0x022a, 0x022b, 0x0313, WM_APPCOMMAND, WM_XBUTTONUP,
        WM_NCXBUTTONUP, WM_UNICHAR, WM_QUERYUISTATE, WM_UAHINIT };
    const WORD absent[] = { WM_NULL, WM_CREATE, WM_DESTROY, WM_USER };

    static const wow_default_message_provider provider = { { gawDefWindowMsgs, gawDefWindowSpecMsgs } };
    if (!wow_default_messages_bind(&provider)) return 9;
    memset(storage, 0xa5, sizeof(storage));
    if (wow_private_user_get_def_window_proc_bits(NULL, 101) != 0) return 1;
    if (wow_private_user_get_def_window_proc_bits(bits, WM_UAHINIT / 8) != 0) return 2;
    for (index = 0; index < sizeof(storage); ++index)
        if (storage[index] != 0xa5) return 3;
    memset(bits, 0, 101);
    max_message = wow_private_user_get_def_window_proc_bits(bits, 101);
    if (max_message != WM_UAHINIT) return 4;
    /* Check the complete USER16 bitmap including unset bits and padding. */
    for (index = 0; index < 101 * 8; ++index) {
        const WORD *p;
        for (p = gawDefWindowMsgs; *p && *p != index; ++p) {}
        if (!*p)
            for (p = gawDefWindowSpecMsgs; *p && *p != index; ++p) {}
        if (!!*p != !!(bits[index / 8] & (1u << (index % 8)))) return 12;
    }
    for (index = 0; index < ARRAYSIZE(required); ++index)
        if (!(bits[required[index] >> 3] & (1u << (required[index] & 7))))
            return 5;
    for (index = 0; index < ARRAYSIZE(absent); ++index)
        if (absent[index] <= max_message &&
            (bits[absent[index] >> 3] & (1u << (absent[index] & 7)))) return 6;
    if (storage[0] != 0xa5 || storage[102] != 0xa5) return 7;
    /* The original merge assumes zeroed input; the boundary establishes
     * that precondition and preserves the caller's trailing bytes. */
    memset(storage, 0xa5, sizeof(storage));
    if (wow_private_user_get_def_window_proc_bits(bits, 101) != WM_UAHINIT)
        return 8;
    if (storage[0] != 0xa5 || storage[102] != 0xa5) return 9;
    for (index = WM_UAHINIT / 8u + 1u; index < 101; ++index)
        if (bits[index] != 0xa5) return 10;
    for (index = 0; index < ARRAYSIZE(absent); ++index)
        if (absent[index] <= max_message &&
            (bits[absent[index] >> 3] & (1u << (absent[index] & 7)))) return 11;
    puts("WOW_DEF_WINDOW_BITS_BOUNDARY_OK");
    return 0;
}
