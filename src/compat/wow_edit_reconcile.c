#include "wow_edit_reconcile.h"
#include <string.h>

/* Call the original ANSI class directly, bypassing the guest subclass. */
#define edit(msg, w, l) CallWindowProcA(native_a, window, msg, (WPARAM)(w), (LPARAM)(l))

/* WM_SETTEXT clears USER's single undo record. Recover its deleted span,
 * overlay the guest's unchanged-length write outside that span, then replay
 * just the insertion. USER retains ownership of subsequent undo and redo. */
static BOOL replay(HWND window, WNDPROC native_a, LPCSTR guest, UINT bytes)
{
    DWORD start, end;
    UINT capacity, previous, inserted;
    char *base, *replacement;
    BOOL ok = FALSE;

    if (!edit(EM_UNDO, 0, 0) || !IsWindow(window)) return FALSE;
    capacity = (UINT)edit(WM_GETTEXTLENGTH, 0, 0) + 1;
    base = HeapAlloc(GetProcessHeap(), 0, (SIZE_T)capacity + bytes + 1);
    if (!base) {
        edit(EM_UNDO, 0, 0);
        return FALSE;
    }
    previous = (UINT)edit(WM_GETTEXT, capacity, base);
    edit(EM_GETSEL, &start, &end);
    /* Single-line EDIT can leave 0..0 after undoing a pure insertion.
     * Redo selects the inserted range and identifies its actual offset. */
    if (start == end) {
        if (!edit(EM_UNDO, 0, 0) || !IsWindow(window)) goto done;
        edit(EM_GETSEL, &start, &end);
        if (previous > bytes || end - start != bytes - previous) goto done;
        end = start;
    }
    if (start > end || end > previous || previous - (end - start) > bytes) {
        if (start != end) edit(EM_UNDO, 0, 0);
        goto done;
    }
    inserted = bytes - (previous - (end - start));
    memcpy(base, guest, start);
    memcpy(base + end, guest + start + inserted, previous - end + 1);
    replacement = base + capacity;
    memcpy(replacement, guest + start, inserted);
    replacement[inserted] = 0;
    if (!edit(WM_SETTEXT, 0, base) || !IsWindow(window)) goto done;
    edit(EM_SETSEL, start, end);
    if (!IsWindow(window)) goto done;
    edit(EM_REPLACESEL, TRUE, replacement);
    ok = IsWindow(window) && edit(EM_CANUNDO, 0, 0);
done:
    HeapFree(GetProcessHeap(), 0, base);
    return ok;
}

BOOL WINAPI wow_edit_reconcile(HWND window, WNDPROC native_a, LPCSTR guest,
                                UINT bytes, BOOL multiline)
{
    DWORD start, end;
    LRESULT modified = edit(EM_GETMODIFY, 0, 0);
    LRESULT first = multiline ? edit(EM_GETFIRSTVISIBLELINE, 0, 0) : 0;
    BOOL ok;

    edit(EM_GETSEL, &start, &end);
    ok = edit(EM_CANUNDO, 0, 0) ? replay(window, native_a, guest, bytes)
                               : (BOOL)edit(WM_SETTEXT, 0, guest);
    if (!IsWindow(window)) return FALSE;
    edit(EM_SETSEL, start, end);
    edit(EM_SETMODIFY, modified, 0);
    if (multiline) {
        LRESULT delta = first - edit(EM_GETFIRSTVISIBLELINE, 0, 0);
        if (delta) edit(EM_LINESCROLL, 0, delta);
    }
    return ok;
}
