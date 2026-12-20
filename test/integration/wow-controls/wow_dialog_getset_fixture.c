#include "dialog-getset/precomp.h"
#include "wow_control_extent_bindings.h"
#include "wow_user_borrow_scope.h"
#include <stdio.h>

/* Links the three original get/set bodies and the actual access adapter.
 * CPD resolution, process authority and native style writes are explicit
 * doubles, not evidence of product service closure or guest acceptance. */
static struct { WND wnd; LONG extra[3]; } window;
/* Original mapper reads a host SERVERINFO, never a guest address token. */
ULONG_PTR gHighestUserAddress = ~(ULONG_PTR)0;
static PWND selected = &window.wnd;
static HWND fixture_hwnd;
static INT_PTR CALLBACK app_a(HWND w,UINT m,WPARAM a,LPARAM b)
{ (void)w; (void)a; (void)b; return m == WM_APP ? 25 : FALSE; }
static INT_PTR CALLBACK app_w(HWND w,UINT m,WPARAM a,LPARAM b)
{ (void)w; (void)a; (void)b; return m == WM_APP ? 52 : FALSE; }
static BOOL same_process;
static BOOL caller_ok = TRUE;
static CALLPROCDATA cpd;
static DWORD token, conversion, original_proc;
static unsigned failures, conversions;
#define FIXTURE_WINDOW fixture_hwnd
#define CHECK(c) do { if (!(c)) { ++failures; printf("FAIL line=%d\n", __LINE__); } } while (0)
void fixture_check(BOOL condition, int line)
{ if (!condition) { ++failures; printf("FAIL original line=%d\n", line); } }
BOOL fixture_caller_ok(PWND value)
{ CHECK(value == selected); return caller_ok; }
PCALLPROCDATA fixture_validate_cpd(HANDLE handle, BYTE type)
{
    CHECK(type == TYPE_CALLPROC);
    return (ULONG_PTR)handle == 0xffff3456 ? &cpd : NULL;
}
BOOL fixture_same_process(PWND value)
{ CHECK(value == selected); return same_process; }
PWND WINAPI wow_window_client_validate_hwnd(HWND handle)
{
    if (handle == FIXTURE_WINDOW) return selected;
    SetLastError(ERROR_INVALID_WINDOW_HANDLE);
    return NULL;
}
/* Only the invalid-HWND path reaches the adapter's failure-owner query in
 * this fixture. Valid access goes through all three original owners. */
wow_window_words_binding *WINAPI wow_window_words_acquire(HWND handle)
{ CHECK(handle == NULL); SetLastError(ERROR_INVALID_WINDOW_HANDLE); return NULL; }
PWND WINAPI wow_window_words_client_state_value(wow_window_words_binding *binding)
{ (void)binding; CHECK(FALSE); return NULL; }
BOOL WINAPI wow_window_words_owns_client_state(wow_window_words_binding *binding, PWND view)
{ (void)binding; (void)view; CHECK(FALSE); return FALSE; }
void WINAPI wow_window_words_release(wow_window_words_binding *binding)
{ (void)binding; CHECK(FALSE); }
wow_window_words_binding *WINAPI wow_user_borrow_client_state(HWND handle, PWND view)
{ CHECK(handle == FIXTURE_WINDOW && view == selected);
  return (wow_window_words_binding *)(ULONG_PTR)1; }
LRESULT WINAPI wow_native_SendMessageA(HWND handle, UINT message, WPARAM wp, LPARAM lp)
{ (void)handle; (void)message; (void)wp; (void)lp; CHECK(FALSE); return 0; }
LRESULT WINAPI wow_native_SendMessageW(HWND handle, UINT message, WPARAM wp, LPARAM lp)
{ (void)handle; (void)message; (void)wp; (void)lp; CHECK(FALSE); return 0; }
DWORD WINAPI wow_edit_native_NtUserGetCPD(HWND value, DWORD flags, DWORD procedure)
{
    CHECK(value == FIXTURE_WINDOW);
    ++conversions; conversion = flags; original_proc = procedure;
    return token;
}
DWORD fixture_control_size(WORD fnid)
{
    DWORD extent = 0;
    CHECK(wow_control_registered_extent(fnid, &extent));
    return extent;
}
static void verify_registered_extents(void)
{
    static const WORD kinds[] = { FNID_BUTTON, FNID_COMBOBOX,
        FNID_COMBOLISTBOX, FNID_DIALOG, FNID_EDIT, FNID_LISTBOX,
        FNID_MDICLIENT, FNID_STATIC };
    static const DWORD extras[] = { 4, 4, 4, DLGWINDOWEXTRA,
        CBEDITEXTRA, 4, 8, 4 };
    DWORD extent;
    unsigned i;
    for (i = 0; i < sizeof(kinds) / sizeof(kinds[0]); ++i) {
        SetLastError(0x7341);
        CHECK(wow_control_registered_extent(kinds[i], &extent));
        CHECK(GetLastError() == 0x7341);
        CHECK(extent == sizeof(WND) + extras[i]);
        CHECK(wow_control_registered_extent(kinds[i] | FNID_STATUS_BITS, &extent));
        CHECK(extent == sizeof(WND) + extras[i]);
    }
    extent = 0x7341;
    CHECK(!wow_control_registered_extent(0, &extent));
    CHECK(extent == 0x7341 && GetLastError() == ERROR_INVALID_PARAMETER);
    CHECK(!wow_control_registered_extent(FNID_SCROLLBAR, &extent));
    CHECK(extent == 0x7341);
    CHECK(!wow_control_registered_extent(FNID_EDIT, NULL));
    CHECK(GetLastError() == ERROR_INVALID_PARAMETER);
}
/* Procedure-table ownership is outside this local-view fixture. Unexpected
 * dispatch fails instead of substituting a GetWindowData algorithm. */
ULONG_PTR MapServerToClientPfn(KERNEL_ULONG_PTR value, BOOL ansi)
{ (void)value; (void)ansi; CHECK(FALSE); return 0; }
ULONG_PTR MapClientNeuterToClientPfn(PCLS cls, KERNEL_ULONG_PTR value, BOOL ansi)
{ (void)cls; (void)value; (void)ansi; CHECK(FALSE); return 0; }
static DWORD get(int index, BOOL ansi)
{ return _GetWindowLong(&window.wnd, index, ansi); }
static void verify_original_edit_publication(void)
{
    struct {
        WND wnd;
        BYTE extra[CBEDITEXTRA + sizeof(DWORD)];
    } storage = {0};
    WND *edit = &storage.wnd;
    DWORD *slot = (DWORD *)storage.extra;
    DWORD application_word;
    edit->fnid = FNID_EDIT;
    edit->cbwndExtra = CBEDITEXTRA + sizeof(DWORD);
    selected = edit;
    CHECK(!wow_window_client_set_window_long(FIXTURE_WINDOW, 0, 0x12345678, FALSE));
    CHECK(*slot == 0x12345678);
    SetLastError(0);
    CHECK(!wow_window_client_set_window_long(FIXTURE_WINDOW, 0, 0x23456789, TRUE));
    CHECK(GetLastError() == ERROR_INVALID_INDEX && *slot == 0x12345678);
    CHECK(!wow_window_client_set_window_long(FIXTURE_WINDOW, 1, 0, FALSE));
    CHECK(GetLastError() == ERROR_INVALID_INDEX && *slot == 0x12345678);
    /* Canonical EDIT private bytes are six, even though the first slot occupies four.
     * A superclass may append public application data beyond that boundary. */
    SetLastError(0);
    CHECK(!wow_window_client_set_window_long(FIXTURE_WINDOW, 4, 0xabcdef12, TRUE));
    CHECK(GetLastError() == ERROR_INVALID_INDEX);
    SetLastError(0);
    CHECK(!wow_window_client_set_window_long(FIXTURE_WINDOW, 5, 0xabcdef12, TRUE));
    CHECK(GetLastError() == ERROR_INVALID_INDEX);
    SetLastError(0x2468);
    CHECK(!wow_window_client_set_window_long(FIXTURE_WINDOW, CBEDITEXTRA, 0x12345678, TRUE));
    CHECK(GetLastError() == 0x2468);
    CopyMemory(&application_word, (BYTE *)(edit + 1) +
        CBEDITEXTRA, sizeof(application_word));
    CHECK(application_word == 0x12345678);
    CHECK(_GetWindowLong(edit, CBEDITEXTRA, TRUE) == 0x12345678);
    CHECK(!_GetWindowLong(edit, 4, TRUE));
    CHECK(GetLastError() == ERROR_INVALID_INDEX);
    CHECK(!_GetWindowLong(edit, 5, TRUE));
    CHECK(GetLastError() == ERROR_INVALID_INDEX);
    caller_ok = FALSE;
    SetWF(edit, WFDESTROYED);
    CHECK(!wow_window_client_set_window_long(FIXTURE_WINDOW, 0, 0, FALSE));
    CHECK(*slot == 0x12345678);
    caller_ok = TRUE;
    CHECK(wow_window_client_set_window_long(FIXTURE_WINDOW, 0, 0, FALSE) == 0x12345678);
    CHECK(*slot == 0);
    /* Original EDIT index zero exposes the first private word only to its own
     * process; a foreign caller receives the slot address, not its content. */
    application_word = 0x87654321;
    ClrWF(edit, WFDESTROYED);
    CHECK(!wow_window_client_set_window_long(FIXTURE_WINDOW, 0,
        (LONG)(ULONG_PTR)&application_word, FALSE));
    same_process = TRUE;
    CHECK(_GetWindowLong(edit, 0, FALSE) == application_word);
    same_process = FALSE;
    CHECK(_GetWindowLong(edit, 0, FALSE) == (DWORD)(ULONG_PTR)(edit + 1));
    same_process = TRUE;
    SetWF(edit, WFDESTROYED);
    CHECK(wow_window_client_set_window_long(FIXTURE_WINDOW, 0, 0, FALSE) ==
        (LONG)(ULONG_PTR)&application_word);
    CHECK(!*slot);
    selected = &window.wnd;
}
#include "../../support/wow_window_access_unreached.h"
int main(void)
{
    if (!wow_window_access_bind(&access_provider)) return 3;
    DWORD resource[8] = {0};
    DLGTEMPLATE *dlg = (DLGTEMPLATE *)resource;
    LONG encoded;
    LONG result;
    dlg->style = WS_POPUP; dlg->cx = 80; dlg->cy = 40;
    fixture_hwnd = CreateDialogIndirectParamA(GetModuleHandleA(NULL), dlg, NULL, app_a, 0);
    if (!fixture_hwnd) return 4;
    window.wnd.fnid = FNID_DIALOG;
    window.wnd.head.h = FIXTURE_WINDOW;
    window.wnd.cbwndExtra = DLGWINDOWEXTRA;
    SetWF(&window.wnd, WFDIALOGWINDOW);
    window.extra[2] = 0x5566;
    SetWindowLongA(FIXTURE_WINDOW, DWL_MSGRESULT, -17);
    SetWindowLongA(FIXTURE_WINDOW, DWL_USER, 0x2468);
    same_process = TRUE;
    CHECK(get(DWL_MSGRESULT, TRUE) == (DWORD)-17);
    CHECK(get(DWL_USER, FALSE) == 0x2468);
    CHECK(get(DWL_DLGPROC, TRUE) == (DWORD)app_a && !conversions);
    encoded = get(DWL_DLGPROC, FALSE);
    CHECK(encoded && CallWindowProcW((WNDPROC)encoded, FIXTURE_WINDOW, WM_APP, 0, 0) == 25);
    same_process = FALSE;
    CHECK(!get(DWL_DLGPROC, TRUE) && GetLastError() == ERROR_ACCESS_DENIED);
    CHECK(get(DWL_MSGRESULT, TRUE) == (DWORD)-17);
    same_process = TRUE;
    SetWindowLongA(FIXTURE_WINDOW, DWL_DLGPROC, 0);
    CHECK(!get(DWL_DLGPROC, TRUE));
    SetLastError(0);
    CHECK(!get(DWL_DLGPROC + 1, TRUE));
    CHECK(GetLastError() == ERROR_PRIVATE_DIALOG_INDEX);
    SetLastError(0);
    CHECK(!get(DLGWINDOWEXTRA, TRUE) && GetLastError() == ERROR_INVALID_INDEX);
    window.wnd.style = 0x12345678;
    CHECK(get(GWL_STYLE, TRUE) == 0x12345678);
    window.wnd.dwUserData = 0x24681357;
    CHECK(get(GWLP_USERDATA, FALSE) == 0x24681357);
    window.wnd.ExStyle = ~0u;
    CHECK(get(GWL_EXSTYLE, TRUE) == WS_EX_ALLVALID);
    CHECK(get(GWLP_WOWWORDS, TRUE) == (ULONG_PTR)&window.wnd.state);
    /* Link the real ownership selector too. A handled zero/error must never
     * be reinterpreted as permission to read the native dialog instead. */
    result = 99;
    CHECK(wow_window_client_try_get_long(FIXTURE_WINDOW, DWL_MSGRESULT, TRUE, &result));
    CHECK(result == -17);
    SetLastError(0);
    CHECK(wow_window_client_try_get_long(FIXTURE_WINDOW, DWL_DLGPROC + 1, TRUE, &result));
    CHECK(!result && GetLastError() == ERROR_PRIVATE_DIALOG_INDEX);
    SetWindowLongA(FIXTURE_WINDOW, DWL_MSGRESULT, 0);
    CHECK(wow_window_client_try_get_long(FIXTURE_WINDOW, DWL_MSGRESULT, TRUE, &result));
    CHECK(!result);
    SetWindowLongA(FIXTURE_WINDOW, DWL_MSGRESULT, -17);
    result = 99;
    SetLastError(0x1234);
    CHECK(!wow_window_client_try_get_long(NULL, DWL_USER, TRUE, &result));
    CHECK(result == 99 && GetLastError() == 0x1234);
    CHECK(!wow_window_client_try_get_long(FIXTURE_WINDOW, GWL_STYLE, TRUE, &result));
    CHECK(result == 99 && GetLastError() == 0x1234);
    ClrWF(&window.wnd, WFDIALOGWINDOW);
    window.wnd.fnid = 0; /* Ordinary recovered class-extra storage. */
    CHECK(wow_window_client_try_get_long(FIXTURE_WINDOW, DWL_USER, TRUE, &result));
    CHECK(result == 0x5566 && GetLastError() == 0x1234);
    window.wnd.fnid = FNID_DIALOG;
    SetWF(&window.wnd, WFDIALOGWINDOW);
    CHECK(get(DWL_MSGRESULT, TRUE) == (DWORD)-17 && get(DWL_USER, TRUE) == 0x2468);
    CHECK(wow_window_client_try_set_long(FIXTURE_WINDOW, DWL_MSGRESULT, 81, TRUE, &result));
    CHECK(result == -17 && GetWindowLongW(FIXTURE_WINDOW, DWL_MSGRESULT) == 81);
    CHECK(get(DWL_MSGRESULT, TRUE) == 81);
    CHECK(wow_window_client_try_set_long(FIXTURE_WINDOW, DWL_USER, 0x1357, TRUE, &result));
    CHECK(result == 0x2468 && get(DWL_USER, TRUE) == 0x1357);
    caller_ok = FALSE;
    CHECK(wow_window_client_try_set_long(FIXTURE_WINDOW, DWL_USER, 7, TRUE, &result));
    CHECK(!result && GetLastError() == ERROR_INVALID_INDEX && get(DWL_USER, TRUE) == 0x1357);
    caller_ok = TRUE;
    CHECK(wow_window_client_try_set_long(FIXTURE_WINDOW, DWL_DLGPROC, (LONG)app_a, TRUE, &result));
    CHECK(get(DWL_DLGPROC, TRUE) == (DWORD)app_a);
    CHECK(wow_window_client_try_set_long(FIXTURE_WINDOW, DWL_DLGPROC, (LONG)app_w, FALSE, &result));
    CHECK(result && CallWindowProcW((WNDPROC)result, FIXTURE_WINDOW, WM_APP, 0, 0) == 25);
    CHECK(get(DWL_DLGPROC, FALSE) == (DWORD)app_w);
    CHECK(wow_window_client_try_set_long(FIXTURE_WINDOW, DWL_DLGPROC, encoded, FALSE, &result));
    CHECK(result == (LONG)app_w && get(DWL_DLGPROC, TRUE) == (DWORD)app_a);
    same_process = FALSE;
    CHECK(wow_window_client_try_set_long(FIXTURE_WINDOW, DWL_DLGPROC, 0, TRUE, &result));
    CHECK(!result && GetLastError() == ERROR_ACCESS_DENIED);
    same_process = TRUE;
    CHECK(get(DWL_DLGPROC, TRUE) == (DWORD)app_a);
    CHECK(wow_window_client_try_set_long(FIXTURE_WINDOW, DWL_DLGPROC + 1, 0, TRUE, &result));
    CHECK(!result && GetLastError() == ERROR_PRIVATE_DIALOG_INDEX);
    result = 99;
    SetLastError(0x1234);
    CHECK(!wow_window_client_try_set_long(NULL, DWL_USER, 7, TRUE, &result));
    CHECK(result == 99 && GetLastError() == 0x1234);
    verify_registered_extents();
    verify_original_edit_publication();
    CHECK(DestroyWindow(fixture_hwnd));
    printf("dialog_getset_failures=%u conversions=%u\n",
        failures, conversions);
    return failures != 0;
}
