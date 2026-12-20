#include <windows.h>
#include <stdio.h>
#include "wow_dialog_procedure_bindings.h"
#include "compat/include/wow_native_environment.h"
#include "wow_user_task_lifecycle.h"
#include "wow_window_words_binding.h"
#include "wow_dialog_slots.h"

static unsigned failures, callbacks, terminal_callbacks, resource_destroys;
static BOOL suppress_terminal;
#define CHECK(c) do { if (!(c)) { ++failures; printf("FAIL line=%d error=%lu\n", __LINE__, GetLastError()); } } while (0)
BOOL WINAPI wow_window_words_consume_resource_destroy(HWND w,
    wow_window_resource_destroy expected,BOOL invoke)
{
    CHECK(IsWindow(w) && !expected && invoke);
    ++resource_destroys;
    return TRUE;
}
__declspec(noreturn) void WINAPI wow_user_native_call_failed(const char *reason, DWORD error)
{ printf("FATAL %s %lu\n", reason, error); ExitProcess(2); }
static INT_PTR CALLBACK dialog_a(HWND w, UINT m, WPARAM a, LPARAM b)
{
    ++callbacks;
    if (m == WM_NCDESTROY) ++terminal_callbacks;
    if (m == WM_GETTEXT) { lstrcpynA((LPSTR)b, "alpha", (int)a); return 5; }
    if (m == WM_APP) { SetWindowLongPtrW(w, DWLP_MSGRESULT, 0x3141); return TRUE; }
    if (m == WM_APP + 1) { if (suppress_terminal) SetWindowLongPtrW(w, GWLP_WNDPROC, (LONG_PTR)wow_dialog_host_terminal_proc);
        CHECK(DestroyWindow(w)); return TRUE; }
    return FALSE;
}
static INT_PTR CALLBACK dialog_w(HWND w, UINT m, WPARAM a, LPARAM b)
{
    ++callbacks;
    if (m == WM_NCDESTROY) ++terminal_callbacks;
    if (m == WM_GETTEXT) { lstrcpynW((LPWSTR)b, L"omega", (int)a); return 5; }
    if (m == WM_APP) { SetWindowLongPtrW(w, DWLP_MSGRESULT, 0x3141); return TRUE; }
    if (m == WM_APP + 1) { if (suppress_terminal) SetWindowLongPtrW(w, GWLP_WNDPROC, (LONG_PTR)wow_dialog_host_terminal_proc);
        CHECK(DestroyWindow(w)); return TRUE; }
    return FALSE;
}
int __cdecl main(void)
{
    DWORD resource[8] = {0};
    DLGTEMPLATE *dialog = (DLGTEMPLATE *)resource;
    unsigned i;
    SetLastError(6447);
    CHECK(wow_edit_native_ensure_gui_thread());
    CHECK(IsGUIThread(FALSE) && GetLastError() == 6447);
    CHECK(wow_edit_native_ensure_gui_thread() && GetLastError() == 6447);
    CHECK(wow_edit_native_highest_user_address() != NULL && GetLastError() == 6447);
    dialog->style = WS_POPUP;
    dialog->cx = 80; dialog->cy = 40;
    for (i = 0; i != 64; ++i) {
        HWND w = CreateDialogIndirectParamW(GetModuleHandleW(NULL), dialog, NULL, NULL, 0);
        LONG_PTR saved, prior, replaced;
        unsigned before;
        WCHAR wide[16];
        CHAR narrow[16];
        BOOL ansi = (i & 1) != 0;
        CHECK(w != NULL);
        if (!w) break;
        SetLastError(0);
        before = callbacks;
        prior = wow_dialog_host_get(w, DWLP_DLGPROC, ansi);
        SetLastError(0);
        replaced = wow_dialog_host_set(w, DWLP_DLGPROC,
            (LONG)(LONG_PTR)(ansi ? dialog_a : dialog_w), ansi);
        if (i < 2) printf("ansi=%d prior=%p replaced=%p\n", ansi, (void *)prior, (void *)replaced);
        CHECK(GetLastError() == 0);
        CHECK(prior == 0);
        /* A native A/W transition can return a token even for an empty old
         * slot. Verify restoration, not token bits or getter/setter equality. */
        if (ansi) SetWindowLongPtrA(w, DWLP_DLGPROC, replaced);
        else SetWindowLongPtrW(w, DWLP_DLGPROC, replaced);
        CHECK(GetWindowLongPtrW(w, DWLP_DLGPROC) == 0);
        if (ansi) SetWindowLongPtrA(w, DWLP_DLGPROC, (LONG_PTR)dialog_a);
        else SetWindowLongPtrW(w, DWLP_DLGPROC, (LONG_PTR)dialog_w);
        CHECK(callbacks == before);
        saved = ansi ? GetWindowLongPtrW(w, DWLP_DLGPROC) : GetWindowLongPtrA(w, DWLP_DLGPROC);
        CHECK(saved != 0);
        /* Replace then restore a token through the API that issued it. */
        if (ansi) {
            SetWindowLongPtrW(w, DWLP_DLGPROC, (LONG_PTR)dialog_w);
            SetWindowLongPtrW(w, DWLP_DLGPROC, saved);
            CHECK(CallWindowProcW((WNDPROC)GetWindowLongPtrW(w, DWLP_DLGPROC),
                w, WM_GETTEXT, 16, (LPARAM)wide) == 5);
            CHECK(lstrcmpW(wide, L"alpha") == 0);
        } else {
            SetWindowLongPtrA(w, DWLP_DLGPROC, (LONG_PTR)dialog_a);
            SetWindowLongPtrA(w, DWLP_DLGPROC, saved);
            CHECK(CallWindowProcA((WNDPROC)GetWindowLongPtrA(w, DWLP_DLGPROC),
                w, WM_GETTEXT, 16, (LPARAM)narrow) == 5);
            CHECK(lstrcmpA(narrow, "omega") == 0);
        }
        CHECK(callbacks == before + 1);
        /* A caller holds one procedure snapshot. Replacing the slot must not
         * redirect the captured procedure, including an A/W conversion token. */
        if (ansi) {
            SetWindowLongPtrW(w, DWLP_DLGPROC, (LONG_PTR)dialog_w);
            wide[0] = 0;
            CHECK(CallWindowProcW((WNDPROC)saved, w, WM_GETTEXT, 16, (LPARAM)wide) == 5);
            CHECK(lstrcmpW(wide, L"alpha") == 0);
            SetWindowLongPtrW(w, DWLP_DLGPROC, saved);
        } else {
            SetWindowLongPtrA(w, DWLP_DLGPROC, (LONG_PTR)dialog_a);
            narrow[0] = 0;
            CHECK(CallWindowProcA((WNDPROC)saved, w, WM_GETTEXT, 16, (LPARAM)narrow) == 5);
            CHECK(lstrcmpA(narrow, "omega") == 0);
            SetWindowLongPtrA(w, DWLP_DLGPROC, saved);
        }
        CHECK(callbacks == before + 2);
        before = callbacks;
        CHECK(SendMessageW(w, WM_NOTIFYFORMAT, 0, NF_QUERY) == (ansi ? NFR_ANSI : NFR_UNICODE));
        CHECK(callbacks == before + 1);
        before = callbacks;
        CHECK(SendMessageW(w, WM_APP, 0, 0) == 0x3141);
        CHECK(callbacks == before + 1);
        before = terminal_callbacks;
        suppress_terminal = (i & 2) != 0;
        if (i & 4) SendMessageW(w, WM_APP + 1, 0, 0);
        else {
            if (suppress_terminal)
                CHECK(SetWindowLongPtrW(w, GWLP_WNDPROC, (LONG_PTR)wow_dialog_host_terminal_proc));
            CHECK(DestroyWindow(w));
        }
        CHECK(!IsWindow(w));
        CHECK(terminal_callbacks == before + (suppress_terminal ? 0 : 1));
    }
    CHECK(resource_destroys == 32);
    printf("WOW_DIALOG_NATIVE_OWNER errors=%u iterations=%u callbacks=%u terminal=%u\n",
        failures, i, callbacks, terminal_callbacks);
    return failures ? 1 : 0;
}
