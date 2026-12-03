#ifndef WOW_WINDOW_NAME_VIEW_H
#define WOW_WINDOW_NAME_VIEW_H
#include <string.h>
/* Composition-only operation over the caller's already declared original WND.
 * The binding owner supplies publication/name locks; no native calls or copies. */
static BOOL WINAPI wow_window_name_equal(struct tagWND *state,
    const WCHAR *name, ULONG length)
{
    return !state->strName.bAnsi && state->strName.Length == length &&
        (!length || (state->strName.Buffer &&
            !memcmp(state->strName.Buffer, name, length)));
}
#endif
