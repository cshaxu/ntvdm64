#include "compat/include/wow_window_capture.h"
#include <dde.h>

static ULONG position_roots(const WINDOWPOS *position, HWND *roots)
{
    ULONG count = 0;
    if (!position) return 0;
    roots[count++] = position->hwnd;
    /* putwindowpos16 copies this typed field even with SWP_NOZORDER. */
    if (position->hwndInsertAfter != HWND_TOP &&
            position->hwndInsertAfter != HWND_BOTTOM &&
            position->hwndInsertAfter != HWND_TOPMOST &&
            position->hwndInsertAfter != HWND_NOTOPMOST)
        roots[count++] = position->hwndInsertAfter;
    return count;
}

/* wmdisp32.c/wstruc.c own the actual thunk, copyback and guest allocation.
 * This seam describes only their native window operands for shared-view
 * publication. In particular owner-draw hwndItem can be an HMENU, and
 * WM_PARENTNOTIFY mouse coordinates are not an HWND. No type guessing from
 * numeric validity and no recursion through arbitrary pointer payloads. */
ULONG WINAPI wow_user_message_window_roots(UINT message, WPARAM wp,
    LPARAM lp, HWND roots[4])
{
    ULONG count = 0;
    /* Original winuserp.h private message numbers, absent from modern SDK
     * message defines. DROPSTRUCT itself remains the SDK's exact ABI type. */
    enum { original_winhelp = 0x0038, original_dropobject = 0x022a,
        original_querydropobject = 0x022b, original_dragloop = 0x022d,
        original_dragselect = 0x022e, original_dragmove = 0x022f };
    switch (message) {
    case original_dropobject: case original_querydropobject:
    case original_dragloop: case original_dragselect: case original_dragmove:
        if (lp) {
            roots[count++] = ((const DROPSTRUCT *)lp)->hwndSource;
            roots[count++] = ((const DROPSTRUCT *)lp)->hwndSink;
        }
        break;
    case WM_CREATE: case WM_NCCREATE:
        if (lp) roots[count++] = ((const CREATESTRUCTA *)lp)->hwndParent;
        break;
    case WM_ACTIVATE: case WM_VKEYTOITEM: case WM_CHARTOITEM:
    case WM_COMMAND: case WM_HSCROLL: case WM_VSCROLL:
    case WM_CTLCOLORMSGBOX: case WM_CTLCOLOREDIT: case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN: case WM_CTLCOLORDLG: case WM_CTLCOLORSCROLLBAR:
    case WM_CTLCOLORSTATIC:
        roots[count++] = (HWND)lp;
        break;
    case WM_SETFOCUS: case WM_KILLFOCUS: case WM_SETCURSOR: case WM_INITDIALOG:
    case WM_MOUSEACTIVATE: case WM_MDIDESTROY: case WM_MDIRESTORE:
    case WM_MDINEXT: case WM_MDIMAXIMIZE: case WM_SIZECLIPBOARD:
    case WM_PAINTCLIPBOARD: case WM_HSCROLLCLIPBOARD: case WM_VSCROLLCLIPBOARD:
    case WM_PALETTEISCHANGING: case WM_PALETTECHANGED:
    case WM_COPYDATA: case original_winhelp:
    case WM_DDE_INITIATE: case WM_DDE_TERMINATE: case WM_DDE_ADVISE:
    case WM_DDE_UNADVISE: case WM_DDE_ACK: case WM_DDE_DATA:
    case WM_DDE_REQUEST: case WM_DDE_POKE: case WM_DDE_EXECUTE:
        roots[count++] = (HWND)wp;
        break;
    case WM_NEXTDLGCTL:
        if (lp) roots[count++] = (HWND)wp;
        break;
    case WM_ENTERIDLE:
        if (wp == MSGF_DIALOGBOX || wp == MSGF_MENU) roots[count++] = (HWND)lp;
        break;
    case WM_PARENTNOTIFY:
        if (LOWORD(wp) == WM_CREATE || LOWORD(wp) == WM_DESTROY)
            roots[count++] = (HWND)lp;
        break;
    case WM_MDIACTIVATE: case WM_CHANGECBCHAIN:
        roots[count++] = (HWND)wp;
        roots[count++] = (HWND)lp;
        break;
    case WM_DRAWITEM:
        if (lp && ((const DRAWITEMSTRUCT *)lp)->CtlType != ODT_MENU)
            roots[count++] = ((const DRAWITEMSTRUCT *)lp)->hwndItem;
        break;
    case WM_DELETEITEM:
        if (lp && ((const DELETEITEMSTRUCT *)lp)->CtlType != ODT_MENU)
            roots[count++] = ((const DELETEITEMSTRUCT *)lp)->hwndItem;
        break;
    case WM_COMPAREITEM:
        if (lp && ((const COMPAREITEMSTRUCT *)lp)->CtlType != ODT_MENU)
            roots[count++] = ((const COMPAREITEMSTRUCT *)lp)->hwndItem;
        break;
    case WM_WINDOWPOSCHANGING: case WM_WINDOWPOSCHANGED:
        count = position_roots((const WINDOWPOS *)lp, roots);
        break;
    case WM_NCCALCSIZE:
        if (wp && lp)
            count = position_roots(((const NCCALCSIZE_PARAMS *)lp)->lppos, roots);
        break;
    case WM_GETDLGCODE:
        return wow_user_queue_window_roots((const MSG *)lp, roots);
    }
    return count;
}

ULONG WINAPI wow_user_queue_window_roots(const MSG *message, HWND roots[4])
{
    ULONG count = 0;
    if (!message) return 0;
    roots[count++] = message->hwnd;
    /* wstruc.c putmsg16 does not follow arbitrary posted pointer payloads. */
    if (message->message == WM_COMMAND) roots[count++] = (HWND)message->lParam;
    else if (message->message >= WM_DDE_FIRST && message->message <= WM_DDE_LAST)
        roots[count++] = (HWND)message->wParam;
    return count;
}

ULONG WINAPI wow_user_message_return_roots(UINT message, WPARAM wp, LPARAM lp,
    LRESULT result, HWND roots[4])
{
    /* wmsg16.c unthunkwmmsg16: these results/copyback fields, not an
     * arbitrary nonzero LRESULT, are converted to guest window identities.
     * Read the native output synchronously before restoring execution. */
    switch (message) {
    case WM_DRAWITEM: case WM_DELETEITEM: case WM_COMPAREITEM:
        return wow_user_message_window_roots(message, wp, lp, roots);
    case WM_MDICREATE: case WM_MDIGETACTIVE:
        roots[0] = (HWND)result;
        return 1;
    case WM_NEXTMENU:
        if (lp) { roots[0] = ((const MDINEXTMENU *)lp)->hwndNext; return 1; }
        break;
    case WM_WINDOWPOSCHANGING: case WM_WINDOWPOSCHANGED:
        return position_roots((const WINDOWPOS *)lp, roots);
    case WM_NCCALCSIZE:
        if (wp && lp)
            return position_roots(((const NCCALCSIZE_PARAMS *)lp)->lppos, roots);
        break;
    }
    return 0;
}
