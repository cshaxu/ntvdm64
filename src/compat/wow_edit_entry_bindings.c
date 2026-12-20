#include <windows.h>
#include "immutable_binding.h"
#include <winternl.h>
#include "wow_edit_entry_bindings.h"
#include "wow_window_access_provider.h"
#include "wow_page_domain.h"
#include "wow_edit_native_bindings.h"
#include "wow_control_brushes.h"
#include "wow_window_words_binding.h"
#include "wow_edit_storage.h"
#include "wow_edit_reconcile.h"
#include "wow_control_fnid_provider.h"
#include <string.h>
#include "wow_user_task_lifecycle.h"
#include "wow_user_borrow_scope.h"
#include "wow_default_message_bindings.h"
#include "wow_default_window_bindings.h"

__declspec(thread) wow_edit_context *wow_edit_current;

BOOL WINAPI wow_control_capture_drawing_context(wow_edit_context *context)
{
    DWORD error = GetLastError();
    wow_edit_context value = {0};
    HDC dc;
    HGDIOBJ previous;
    BOOL measured = FALSE;
    int planes, bits;
    if (!context) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    /* Original clinit.c initializes rcScreen from a DISPLAY IC, not work
     * area or SM_CXSCREEN. Both combo placement and dialog clipping consume
     * this one scoped input; keep its coordinate contract unchanged. */
    dc = CreateICW(L"DISPLAY", NULL, NULL, NULL);
    if (!dc) return FALSE;
    value.screen_rect.right = GetDeviceCaps(dc, DESKTOPHORZRES);
    value.screen_rect.bottom = GetDeviceCaps(dc, DESKTOPVERTRES);
    planes = GetDeviceCaps(dc, PLANES);
    bits = GetDeviceCaps(dc, BITSPIXEL);
    DeleteDC(dc);
    if (value.screen_rect.right <= 0 || value.screen_rect.bottom <= 0 ||
            planes <= 0 || bits <= 0 || (UINT)planes > MAXDWORD / (UINT)bits) {
        SetLastError(ERROR_INVALID_DATA); return FALSE;
    }
    value.screen.BitCount = (UINT)planes * (UINT)bits;
    /* Original init.c measures SYSTEM_FONT on its bits DC through
     * GetCharDimensions. Reuse the audited GDI implementation, including
     * its average-width rounding, not tmAveCharWidth or dialog base units. */
    dc = CreateCompatibleDC(NULL);
    if (!dc) return FALSE;
    previous = SelectObject(dc, GetStockObject(SYSTEM_FONT));
    if (previous && previous != HGDI_ERROR) {
        value.cxSysFontChar = wow_edit_native_GdiGetCharDimensions(dc,
            &value.tmSysFont, &value.cySysFontChar);
        measured = value.cxSysFontChar > 0 && value.cySysFontChar > 0;
        SelectObject(dc, previous);
    }
    DeleteDC(dc);
    if (!measured) { SetLastError(ERROR_INVALID_DATA); return FALSE; }
    *context = value;
    SetLastError(error);
    return TRUE;
}

static const wow_control_entry_provider *control_provider;
BOOL WINAPI wow_control_entry_bind(const wow_control_entry_provider *provider)
{
    return compat_bind_once((PVOID volatile *)&control_provider, provider);
}
const wow_control_entry_provider *WINAPI wow_control_original_provider(void)
{
    if (!control_provider) RaiseFailFastException(NULL, NULL, 0);
    return control_provider;
}
C_ASSERT(sizeof(LPARAM) == sizeof(LONG));

/* USER32 owns the window, undo, selection, layout and drawing. The one
 * guest allocation remains observable even for a single-line control.
 * A nested DestroyWindow detaches the slot before returning to USER. */
typedef struct wow_native_edit {
    HWND window;
    WNDPROC ansi;
    wow_edit_storage store;
    DWORD word_proc;
    BOOL multiline;
    BOOL legacy;
    BOOL importing;
    UINT depth;
    UINT published;
} wow_native_edit;

static __declspec(thread) wow_native_edit *current_edit;

static void retire_edit(wow_native_edit **slot)
{
    wow_native_edit *edit = *slot;
    if (!edit) return;
    *slot = NULL;
    wow_edit_storage_free(&edit->store);
    if (!edit->depth) HeapFree(GetProcessHeap(), 0, edit);
}

static int CALLBACK word_break(LPSTR text, int index, int count, int action)
{
    wow_native_edit *edit = current_edit;
    int result;
    char *copy;
    if (!edit || !edit->store.text || count < 0 || count >= MAXWORD) return 0;
    /* W32EditNextWord expects a string. USER32 supplies a counted span. */
    copy = HeapAlloc(GetProcessHeap(), 0, count + 1);
    if (!copy) return 0;
    memcpy(copy, text, count);
    copy[count] = 0;
    __try {
        result = wow_edit_next_word(&edit->store, copy, index, count, action, edit->word_proc);
    } __finally {
        HeapFree(GetProcessHeap(), 0, copy);
    }
    return result;
}

static char *native_bytes(wow_native_edit *edit, UINT *length)
{
    UINT size = (UINT)CallWindowProcA(edit->ansi, edit->window, WM_GETTEXTLENGTH, 0, 0) + 1;
    char *text = HeapAlloc(GetProcessHeap(), 0, size);
    if (text) *length = (UINT)CallWindowProcA(edit->ansi, edit->window, WM_GETTEXT, size, (LPARAM)text);
    return text;
}

static BOOL import_text(wow_native_edit *, BOOL);

static BOOL publish(wow_native_edit *edit)
{
    UINT length;
    char *bytes = native_bytes(edit, &length);
    BOOL ok;
    ok = bytes && wow_edit_storage_write(&edit->store, bytes, length);
    if (bytes) HeapFree(GetProcessHeap(), 0, bytes);
    ++edit->published;
    if (!ok && edit->store.text) {
        /* A native allocation may succeed after the Win16 heap is full.
         * Restore the last committed block before invoking the parent. */
        import_text(edit, TRUE);
        if (edit->store.text)
            SendMessageW(GetParent(edit->window), WM_COMMAND,
                MAKEWPARAM(GetDlgCtrlID(edit->window), EN_ERRSPACE), (LPARAM)edit->window);
    }
    return ok;
}

/* A parent reading the movable block in EN_UPDATE must see the new
 * characters. Internal undo reconstruction is invisible to that parent. */
BOOL wow_edit_notify(WPARAM wp, LPARAM lp)
{
    wow_native_edit *edit = current_edit;
    if (!edit || edit->window != (HWND)lp || !edit->store.text) return FALSE;
    switch (HIWORD(wp)) {
    case EN_CHANGE: case EN_UPDATE:
        return edit->importing || !publish(edit);
    case EN_HSCROLL: case EN_VSCROLL:
        return edit->importing;
    }
    return FALSE;
}

static BOOL import_text(wow_native_edit *edit, BOOL adopted)
{
    UINT length;
    char *guest = wow_edit_storage_read(&edit->store);
    char *text;
    BOOL ok = FALSE;
    if (!guest) return FALSE;
    edit->importing = TRUE;
    __try {
        if (adopted) {
            ok = (BOOL)CallWindowProcA(edit->ansi, edit->window, WM_SETTEXT, 0, (LPARAM)guest);
        } else if ((text = native_bytes(edit, &length)) != NULL) {
            ok = length == edit->store.length && !memcmp(text, guest, length);
            HeapFree(GetProcessHeap(), 0, text);
            if (!ok) ok = wow_edit_reconcile(edit->window, edit->ansi,
                guest, edit->store.length, edit->multiline);
        }
    } __finally {
        edit->importing = FALSE;
        HeapFree(GetProcessHeap(), 0, guest);
    }
    return ok && edit->store.text;
}

static LRESULT dispatch_edit(wow_window_words_binding *words, HWND w, UINT m,
    WPARAM a, LPARAM b, BOOL wide)
{
    wow_native_edit **slot = wow_edit_slot(words);
    wow_native_edit *edit = *slot, *previous = current_edit;
    WNDCLASSA ansi;
    WNDCLASSW unicode;
    LRESULT result = 0;
    UINT published;
    CREATESTRUCTA creation;
    if (wide && !GetClassInfoW(NULL, L"Edit", &unicode)) return 0;
    if (!edit) {
        wow_window_creation_facts facts;
        mvdm_softpc_wow_window_words_view view;
        if (!GetClassInfoA(NULL, "Edit", &ansi)) return 0;
        if (m != WM_NCCREATE)
            return wide ? CallWindowProcW(unicode.lpfnWndProc, w, m, a, b)
                        : CallWindowProcA(ansi.lpfnWndProc, w, m, a, b);
        edit = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*edit));
        if (!edit) return FALSE;
        edit->legacy = wow_window_words_creation_facts(words, &facts) && facts.module_version < 0x0400;
        edit->ansi = ansi.lpfnWndProc;
        edit->window = w;
        edit->multiline = (GetWindowLongW(w, GWL_STYLE) & ES_MULTILINE) != 0;
        /* Native dialogs pass their real HINSTANCE to each child. Enrollment
         * has already selected the Win16 module or shared dialog EDIT DS. */
        wow_window_access_current()->capture_words(wow_window_words_value(words), &view);
        if (!wow_edit_storage_init(&edit->store, (HANDLE)(ULONG_PTR)view.module)) {
            HeapFree(GetProcessHeap(), 0, edit);
            return FALSE;
        }
        edit->store.password = (GetWindowLongW(w, GWL_STYLE) & ES_PASSWORD) != 0;
        *slot = edit;
        if (!wow_window_access_current()->state_fnid(wow_window_words_client_state_value(words)))
            wow_control_set_fnid(w, wow_control_original_provider()->edit_fnid);
    }
    current_edit = edit;
    ++edit->depth;
    __try {
        if (m == WM_KEYDOWN && !edit->multiline && (GetWindowLongW(w, GWL_STYLE) & 0x0200) &&
                (a == VK_UP || a == VK_DOWN || a == VK_F4 || a == VK_PRIOR || a == VK_NEXT)) {
            HWND list = GetDlgItem(GetParent(w), 1000);
            if (list) {
                SendMessageW(list, WM_KEYDOWN, a, 0);
                __leave;
            }
        }
        if (m == EM_SETHANDLE) {
            if (edit->multiline && wow_edit_storage_adopt(&edit->store, (HANDLE)a))
                import_text(edit, TRUE);
            __leave;
        }
        if (m == EM_GETHANDLE) {
            if (edit->multiline) result = (LRESULT)edit->store.text;
            __leave;
        }
        if (m == EM_GETWORDBREAKPROC && edit->word_proc) {
            result = edit->word_proc;
            __leave;
        }
        if (m == EM_SETWORDBREAKPROC) {
            edit->word_proc = WOW_WINDOW_IS_GUEST_PROC(b) ? (DWORD)b : 0;
            if (edit->word_proc) { b = (LPARAM)word_break; wide = FALSE; }
        }
        if (m == EM_REPLACESEL && edit->legacy) a = FALSE;
        if (m == WM_GETTEXT && !wide && edit->depth == 1 && a && b) {
            char *bytes = wow_edit_storage_read(&edit->store);
            if (bytes) {
                result = min(edit->store.length, a - 1);
                memcpy((char *)b, bytes, result);
                ((char *)b)[result] = 0;
                HeapFree(GetProcessHeap(), 0, bytes);
            }
            __leave;
        }
        if (edit->depth == 1) {
            switch (m) {
            case WM_NCCREATE: case WM_CREATE: case WM_NCDESTROY: case WM_DESTROY:
            case WM_SETTEXT: case WM_GETTEXTLENGTH: case WM_GETDLGCODE:
            case WM_NCHITTEST: case WM_SETCURSOR: case WM_GETFONT: case WM_TIMER:
            case EM_GETMODIFY: case EM_GETPASSWORDCHAR: case EM_CANUNDO:
                break;
            default:
                if (!import_text(edit, FALSE)) __leave;
            }
        }
        /* USER32 needs a real module when selecting its internal editing
         * semantics. The packed Win16 instance belongs to Local16 and the
         * retained WOW window, never to the native module loader. */
        if (m == WM_NCCREATE || m == WM_CREATE) {
            creation = *(CREATESTRUCTA *)b;
            creation.hInstance = GetModuleHandleW(NULL);
            b = (LPARAM)&creation;
        }
        published = edit->published;
        result = wide ? CallWindowProcW(unicode.lpfnWndProc, w, m, a, b)
                      : CallWindowProcA(edit->ansi, w, m, a, b);
        if (*slot != edit) __leave;
        if (m == WM_NCDESTROY || (m == WM_NCCREATE && !result)) {
            retire_edit(slot);
        } else if (!edit->importing && edit->depth == 1 && published == edit->published) {
            switch (m) {
            case EM_SETPASSWORDCHAR:
                edit->store.password = a != 0;
                /* fall through */
            case WM_CREATE: case WM_SETTEXT: case WM_CHAR: case WM_KEYDOWN:
            case EM_REPLACESEL: case WM_CLEAR: case WM_CUT: case WM_PASTE:
            case EM_UNDO: case WM_UNDO: case WM_IME_COMPOSITION: case EM_FMTLINES:
                if (!publish(edit) && m == WM_CREATE) result = -1;
                break;
            }
        }
    } __finally {
        current_edit = previous;
        if (!--edit->depth && *slot != edit) HeapFree(GetProcessHeap(), 0, edit);
    }
    return result;
}

static LRESULT edit_entry(HWND window, UINT message, WPARAM wp, LPARAM lp,
    BOOL wide, BOOL finalize)
{
    DWORD entry_error = GetLastError();
    wow_user_runtime_thread *runtime = wow_user_runtime_current();
    wow_window_words_binding *words;
    struct tagWND *state;
    wow_cleanup_window *owner;
    wow_task_callback_scope task_scope;
    wow_user_borrow_scope borrow_scope;
    BOOL cleanup;
    LRESULT result = 0;

    /* Original Local*16 callbacks need the calling WOW context even though
     * this WNDPROC is native code. Do not create/rebind a task from the HWND. */
    if (!runtime || !runtime->thread || !runtime->thread->ptdb ||
            !runtime->thread->pClientInfo) {
        SetLastError(ERROR_INVALID_STATE);
        return 0;
    }
    words = wow_window_words_acquire(window);
    if (!words) return 0;
    /* ADAPTER-WOW-076: saved control procedures may be called with HWND32's
     * short carrier. Retain native validation, then publish the binding's
     * full WND identity to the strict graph/callback owners. */
    state = wow_window_words_client_state_value(words);
    if (state) window = wow_window_access_current()->window_handle(state);
    owner = wow_window_words_cleanup_value(words);
    cleanup = (runtime->thread->TIF_flags & WOW_TASK_TIF_INCLEANUP) != 0;
    if (!owner || (cleanup && (owner->thread != runtime->thread ||
            (!finalize && message != WM_NCDESTROY)))) {
        wow_window_words_release(words);
        SetLastError(ERROR_INVALID_STATE);
        return 0;
    }
    if (!(cleanup ? wow_task_resource_cleanup_enter(&task_scope) :
            wow_task_callback_enter(&task_scope))) {
        DWORD error = GetLastError();
        wow_window_words_release(words);
        SetLastError(error);
        return 0;
    }
    if (!wow_user_borrow_enter(&borrow_scope)) {
        DWORD error = GetLastError();
        wow_window_words_release(words);
        (void)wow_task_callback_leave(&task_scope);
        SetLastError(error);
        return 0;
    }
    __try {
        if (finalize) {
            retire_edit(wow_edit_slot(words));
            result = TRUE;
        } else if (wow_window_client_ensure_state(window) && wow_user_borrow_set_callback(window)) {
            SetLastError(entry_error);
            result = dispatch_edit(words, window, message, wp, lp, wide);
        }
    } __finally {
        DWORD error = GetLastError();
        /* Release this entry's reference while its scopes are still live.
         * This is NOT terminal cleanup: the outer destruction owner must
         * complete original EDIT finalization before removing HWND identity.
         * A nested destroy may already have consumed that terminal owner. */
        wow_window_words_release(words);
        wow_user_borrow_leave_required(&borrow_scope);
        (void)wow_task_callback_leave(&task_scope);
        SetLastError(error);
    }
    return result;
}

LRESULT CALLBACK wow_edit_window_procA(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    return edit_entry(window, message, wp, lp, FALSE, FALSE);
}

LRESULT CALLBACK wow_edit_window_procW(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    return edit_entry(window, message, wp, lp, TRUE, FALSE);
}

BOOL WINAPI wow_control_finalize_bound(HWND window)
{
    return (BOOL)edit_entry(window, 0, 0, 0, FALSE, TRUE);
}
