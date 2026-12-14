#define WOW_ORIGINAL_EDIT_CLIENT
#define WOW_ORIGINAL_DIALOG_CLIENT
#define WOW_ORIGINAL_DIALOG_MANAGER
#include "control-client/precomp.h"
#include <stdio.h>
/* Native fixture-owned identity only; production focus/message services
 * below remain explicit doubles. */
#undef CreateWindowExW
#undef DestroyWindow

/* Actual original dlgmgr2 keyboard/default-button and dlgmgr focus bodies;
 * graph and native calls are explicit doubles, not a second dialog engine. */
BOOL WINAPI wow_original_IsDialogMessageW(HWND, LPMSG);
BOOL WINAPI wow_original_IsDialogMessageA(HWND, LPMSG);
LONG WINAPI DefDlgProcWorker(PWND, UINT, WPARAM, LPARAM, DWORD);
BOOL xxxRestoreDlgFocus(PWND);
static HWND native_target;
static DIALOG dialog_storage;
#define dialog dialog_storage.wnd
static DLG dialog_data;
static WND source;
static BUTNWND target;
static BUTN button;
static CLS button_class;
static wow_dialog_context dialog_context;
static wow_task_client_info client_info;
const wow_task_client_info *WINAPI wow_edit_client_info(void) { return &client_info; }
static unsigned failures, focused, clicked, styles;
static UINT ui_state, ui_changes;
static UINT target_code;
enum fault_point { NONE, SOURCE_QUERY, TARGET_QUERY, FOCUS, DEFAULT_ID, CHECK_STATE, STYLE, SELECTION };
static enum fault_point fault;
static BOOL kill_dialog;
static BOOL raise_filter, handle_filter;
#define FILTER_FAULT ((DWORD)0xe0447121)
__declspec(thread) wow_edit_context *wow_edit_current;
#define CHECK(x) do { if (!(x)) { ++failures; printf("FAIL line=%d fault=%u root=%u\n", __LINE__, fault, kill_dialog); } } while (0)
DWORD GetAppCompatFlags2(WORD version)
{ CHECK(version == VER40); return client_info.dwCompatFlags2; }
LRESULT WINAPI wow_native_DefWindowProcW(HWND w, UINT m, WPARAM wp, LPARAM lp)
{ CHECK(w == source.head.h && m == WM_QUERYUISTATE && !wp && !lp); return ui_state; }
LONG WINAPI wow_window_client_send_message(PWND w, UINT m, WPARAM wp, LPARAM lp, BOOL ansi)
{
    CHECK(w == &dialog && m == WM_CHANGEUISTATE && LOWORD(wp) == UIS_CLEAR && !lp && !ansi);
    ui_state &= ~HIWORD(wp); ++ui_changes; return 0;
}
static BOOL dead(PWND w) { return TestWF(w, WFDESTROYED) || (w->fnid & FNID_STATUS_BITS); }
/* These focus cases have no application dialog procedure/result. Native
 * storage is tested separately; unexpected dispatch is a failure here. */
LONG WINAPI wow_dialog_host_get(HWND w, int index, BOOL ansi)
{ CHECK(w == dialog.head.h && (index == DWL_MSGRESULT || index == DWL_DLGPROC)); (void)ansi; return 0; }
BOOL WINAPI wow_dialog_host_initialize(HWND w)
{ (void)w; CHECK(FALSE); return FALSE; }
LRESULT WINAPI wow_dialog_host_call(DLGPROC pfn, HWND w, UINT m, WPARAM a, LPARAM b, BOOL ansi)
{ (void)pfn; (void)w; (void)m; (void)a; (void)b; (void)ansi; CHECK(FALSE); return 0; }
LRESULT WINAPI wow_dialog_host_notify(HWND w, UINT m, WPARAM a, LPARAM b, BOOL ansi)
{ (void)w; (void)m; (void)a; (void)b; (void)ansi; CHECK(FALSE); return 0; }
static void callback(enum fault_point point)
{
    PWND w;
    if (fault != point) return;
    w = kill_dialog ? &dialog : point == SOURCE_QUERY ? &source : &target.wnd;
    SetWF(w, WFDESTROYED); w->fnid |= FNID_CLEANEDUP_BIT;
    SetLastError(ERROR_ACCESS_DENIED);
    CHECK(wow_window_client_revalidate_window(w->head.h) == NULL);
    CHECK(GetLastError() == ERROR_ACCESS_DENIED);
    if (kill_dialog || w == &target.wnd) dialog.spwndChild = NULL;
    if ((kill_dialog || w == &target.wnd) && IsWindow(native_target))
        CHECK(DestroyWindow(native_target));
    if (kill_dialog) {
        ClrWF(w, WFDIALOGWINDOW);
        dialog_storage.pdlg = NULL;
    }
}
PWND WINAPI wow_window_client_validate_window(HWND w)
{
    if (w == dialog.head.h) return &dialog;
    if (w == source.head.h) return dead(&source) || dead(&dialog) ? NULL : &source;
    if (w == target.wnd.head.h) return IsWindow(native_target) ? &target.wnd : NULL;
    return NULL;
}
/* Identity-only continuation: no graph refresh, and never revive a retired
 * retained view. This fixture owns one HWND lifetime, not HWND reuse. */
PWND WINAPI wow_window_client_revalidate_window(HWND w)
{
    DWORD saved = GetLastError();
    PWND value = wow_window_client_validate_window(w);
    if (value && (dead(value) || value->head.h != w)) value = NULL;
    SetLastError(saved); /* Ordinary invalid-handle continuation is NoRip. */
    return value;
}
PWND WINAPI wow_window_client_validate_window_no_rip(HWND w)
{ return wow_window_client_validate_window(w); }
PWND WINAPI wow_window_client_validate_hwnd(HWND w)
{ return wow_window_client_validate_window(w); }
__declspec(noreturn) VOID WINAPI wow_user_native_call_failed(const char *where, DWORD error)
{ printf("fatal %s %lu\n", where, error); ExitProcess(99); }
/* Keyboard cases must not enter the unrelated reposition/monitor branch. */
MONITORINFO *WINAPI wow_dialog_monitor(HMONITOR monitor)
{ (void)monitor; CHECK(FALSE); return NULL; }
MONITORINFO *WINAPI wow_dialog_primary_monitor(void)
{ CHECK(FALSE); return NULL; }
VOID WINAPI wow_native_NotifyWinEvent(DWORD event, HWND w, LONG object, LONG child_id)
{ CHECK(event == EVENT_OBJECT_DEFACTIONCHANGE && w == dialog.head.h && object == OBJID_CLIENT && child_id == 0); }
void WINAPI FreeLookasideEntry(PLOOKASIDE pool, PVOID value)
{ (void)pool; (void)value; CHECK(FALSE); }
BOOL _IsChild(PWND parent, PWND child)
{ return parent == &dialog && (child == &source || child == &target.wnd); }
PWND _GetChildControl(PWND parent, PWND child)
{ CHECK(parent == &dialog); return dead(parent) || (child && dead(child)) ? NULL : child; }
PWND _NextControl(PWND parent, PWND child, UINT flags)
{
    (void)flags; CHECK(parent == &dialog);
    if (dead(parent) || (dead(&source) && dead(&target.wnd))) return parent;
    if ((!child || child == &target.wnd) && !dead(&source)) return &source;
    return !dead(&target.wnd) ? &target.wnd : &source;
}
PWND _GetNextDlgTabItem(PWND parent, PWND child, BOOL previous)
{ (void)previous; CHECK(parent == &dialog && (!child || child == &source)); return child && dead(child) ? NULL : dead(parent) ? parent : &target.wnd; }
PWND _GetNextDlgGroupItem(PWND parent, PWND child, BOOL previous)
{ return _GetNextDlgTabItem(parent, child, previous); }
PWND xxxGotoNextMnem(PWND parent, PWND child, WCHAR character)
{ (void)character; CHECK(parent == &dialog && (dead(parent) || dead(child))); return NULL; }
BOOL WINAPI wow_native_CallMsgFilterW(LPMSG message, int code)
{
    CHECK(code == MSGF_DIALOGBOX);
    if (raise_filter) {
        CHECK(message->wParam == 0x00420041);
        RaiseException(FILTER_FAULT, 0, 0, NULL);
    }
    return handle_filter;
}
HWND WINAPI wow_native_GetFocus(void) { return source.head.h; }
LRESULT WINAPI wow_native_DispatchMessageW(const MSG *message)
{ CHECK(!wow_window_client_validate_window(message->hwnd)); return 0; }
LONG WINAPI wow_default_window_proc(PWND w, UINT m, WPARAM wp, LPARAM lp, DWORD ansi)
{ (void)w; (void)m; (void)wp; (void)lp; (void)ansi; CHECK(FALSE); return 0; }
HWND WINAPI wow_native_SetFocus(HWND window)
{
    if (dead(&dialog) || !IsWindow(native_target)) return NULL;
    CHECK(window == target.wnd.head.h && !dead(&target.wnd));
    ++focused; callback(FOCUS);
    return source.head.h;
}
LRESULT WINAPI wow_native_SendMessageW(HWND window, UINT message, WPARAM wp, LPARAM lp)
{
    PWND node = wow_window_client_validate_window(window);
    (void)lp;
    if (!node || dead(node) || dead(&dialog)) return 0;
    if (message == WM_GETDLGCODE) {
        callback(node == &source ? SOURCE_QUERY : TARGET_QUERY);
        return node == &target.wnd ? target_code : 0;
    }
    if (message == DM_GETDEFID) {
        CHECK(node == &dialog); callback(DEFAULT_ID); return MAKELONG(IDOK, DC_HASDEFID);
    }
    if (message == BM_GETCHECK) { callback(CHECK_STATE); return 0; }
    if (message == EM_SETSEL) { callback(SELECTION); return 0; }
    if (message == BM_CLICK) { ++clicked; return 0; }
    if (message == BM_SETSTYLE) {
        ++styles; target_code = wp == BS_DEFPUSHBUTTON ? DLGC_DEFPUSHBUTTON : DLGC_UNDEFPUSHBUTTON;
        callback(STYLE); return 0;
    }
    CHECK(FALSE); return 0;
}
static void setup(UINT code)
{
    if (IsWindow(native_target)) CHECK(DestroyWindow(native_target));
    native_target = CreateWindowExW(0, L"STATIC", L"focus lifetime identity",
        0, 0, 0, 1, 1, HWND_MESSAGE, NULL, GetModuleHandleW(NULL), NULL);
    if (!native_target) ExitProcess(2);
    ZeroMemory(&dialog_storage, sizeof(dialog_storage)); ZeroMemory(&source, sizeof(source));
    ZeroMemory(&dialog_data, sizeof(dialog_data));
    ZeroMemory(&dialog_context, sizeof(dialog_context));
    ZeroMemory(&client_info, sizeof(client_info));
    ui_state = ui_changes = 0;
    wow_dialog_current = &dialog_context;
    dialog_context.server.atomSysClass[ICLS_BUTTON] = 0xc001;
    button_class.atomClassName = 0xc001;
    dialog_storage.pdlg = &dialog_data;
    dialog.fnid = FNID_DIALOG;
    dialog.cbwndExtra = DLGWINDOWEXTRA;
    SetWF(&dialog, WFDIALOGWINDOW);
    ZeroMemory(&target, sizeof(target)); ZeroMemory(&button, sizeof(button));
    dialog.head.h = (HWND)(ULONG_PTR)1; source.head.h = (HWND)(ULONG_PTR)2;
    target.wnd.head.h = native_target; target.wnd.fnid = FNID_BUTTON;
    target.wnd.pcls = &button_class;
    target.pbutn = &button; button.spwnd = &target.wnd;
    target.wnd.spmenu = (PMENU)(ULONG_PTR)IDOK;
    dialog.spwndChild = &target.wnd;
    target.wnd.style = BS_AUTORADIOBUTTON;
    target_code = code; focused = clicked = styles = 0; fault = NONE; kill_dialog = raise_filter = handle_filter = FALSE;
}
static BOOL key(UINT message, WPARAM keycode)
{
    MSG input = {0}; input.hwnd = source.head.h;
    input.message = message; input.wParam = keycode;
    return wow_original_IsDialogMessageW(dialog.head.h, &input);
}
static PVOID WINAPI fixture_button_data(struct tagWND *window)
{
    return ((PBUTNWND)window)->pbutn;
}

int __cdecl main(void)
{
    if (!wow_button_bind(fixture_button_data, FreeLookasideEntry)) return 3;
    unsigned root, kind;
    BOOL caught = FALSE;
    MSG ansi = {0};
    const UINT codes[] = {0, DLGC_BUTTON | DLGC_UNDEFPUSHBUTTON, DLGC_RADIOBUTTON};
    for (root = 0; root < 2; ++root) {
        setup(0); fault = SOURCE_QUERY; kill_dialog = root;
        CHECK(key(WM_KEYDOWN, VK_TAB) && !focused && !styles);
        setup(0); fault = SOURCE_QUERY; kill_dialog = root;
        CHECK(key(WM_CHAR, 't') && !focused && !styles);
        setup(0); fault = FOCUS; kill_dialog = root;
        CHECK(key(WM_KEYDOWN, VK_TAB) && focused == 1 && !styles);
        for (kind = 0; kind < ARRAYSIZE(codes); ++kind) {
            setup(codes[kind]); fault = FOCUS; kill_dialog = root;
            CHECK(key(WM_KEYDOWN, VK_RIGHT) && focused == 1 && !styles && !clicked);
            setup(codes[kind]); fault = TARGET_QUERY; kill_dialog = root;
            CHECK(key(WM_KEYDOWN, VK_RIGHT) && !focused && !styles && !clicked);
        }
        setup(DLGC_RADIOBUTTON); fault = CHECK_STATE; kill_dialog = root;
        CHECK(key(WM_KEYDOWN, VK_RIGHT) && focused == 1 && !clicked);
        setup(0); fault = DEFAULT_ID; kill_dialog = root;
        CHECK(key(WM_KEYDOWN, VK_TAB) && focused == 1 && !styles && !clicked);
    }
    setup(DLGC_HASSETSEL); fault = TARGET_QUERY;
    DlgSetFocus(target.wnd.head.h);
    CHECK(!focused);
    setup(DLGC_HASSETSEL); fault = SELECTION;
    DlgSetFocus(target.wnd.head.h);
    CHECK(!focused);
    setup(DLGC_HASSETSEL);
    DlgSetFocus(target.wnd.head.h);
    CHECK(focused == 1);
    setup(DLGC_RADIOBUTTON);
    CHECK(key(WM_KEYDOWN, VK_RIGHT) && focused == 1 && clicked == 1);
    setup(DLGC_BUTTON | DLGC_UNDEFPUSHBUTTON);
    CHECK(key(WM_KEYDOWN, VK_RIGHT) && focused == 1 && styles == 1 && !button.buttonState);
    setup(0); raise_filter = TRUE;
    ansi.hwnd = source.head.h; ansi.message = WM_CHAR; ansi.wParam = 0x4241;
    __try { (void)wow_original_IsDialogMessageA(dialog.head.h, &ansi); }
    __except (GetExceptionCode() == FILTER_FAULT ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { caught = TRUE; }
    CHECK(caught && ansi.wParam == 0x00420041);
    /* Original ANSI contract restores on normal return; exceptions propagate
     * with the in-flight conversion. Entry-scope cleanup has its own fixture. */
    setup(0); handle_filter = TRUE; ansi.wParam = 0x4241;
    CHECK(wow_original_IsDialogMessageA(dialog.head.h, &ansi));
    CHECK(ansi.wParam == 0x4241);
    /* XP rejects synchronous pointer messages for native callers, while WOW
     * marks them before the existing filter. Exercise the original table. */
    setup(0); handle_filter = TRUE;
    ansi.hwnd = source.head.h; ansi.message = WM_SETTEXT; ansi.wParam = 0;
    SetLastError(0);
    CHECK(!wow_original_IsDialogMessageW(dialog.head.h, &ansi));
    CHECK(GetLastError() == ERROR_MESSAGE_SYNC_ONLY && ansi.message == WM_SETTEXT);
    client_info.dwTIFlags = TIF_16BIT;
    CHECK(wow_original_IsDialogMessageW(dialog.head.h, &ansi));
    CHECK(ansi.message == (WM_SETTEXT | 0x00010000));
    client_info.dwTIFlags = 0;
    ansi.message = WM_DEVICECHANGE; ansi.wParam = 0x8000;
    CHECK(!wow_original_IsDialogMessageW(dialog.head.h, &ansi));
    CHECK(GetLastError() == ERROR_MESSAGE_SYNC_ONLY);
    ansi.wParam = 0;
    CHECK(wow_original_IsDialogMessageW(dialog.head.h, &ansi));
    CHECK(ansi.message == WM_DEVICECHANGE);
    setup(0);
    dialog_context.server.PUSIFlags = PUSIF_UIEFFECTS;
    ui_state = UISF_HIDEFOCUS;
    CHECK(key(WM_KEYDOWN, VK_TAB));
    CHECK(ui_changes == 1 && ui_state == 0);
    /* Actual default-dialog callers must stop too: the helper returning
     * safely does not keep its caller's PDLG alive. These are explicit
     * terminal-state doubles, not evidence of real HWND reuse. */
    setup(DLGC_BUTTON | DLGC_UNDEFPUSHBUTTON);
    CHECK(DefDlgProcWorker(&dialog, DM_SETDEFID, IDOK, 0, FALSE) == TRUE);
    CHECK(dialog_data.result == IDOK && styles == 1);
    setup(DLGC_BUTTON | DLGC_UNDEFPUSHBUTTON);
    fault = TARGET_QUERY; kill_dialog = TRUE;
    CHECK(DefDlgProcWorker(&dialog, DM_SETDEFID, IDOK, 0, FALSE) == TRUE);
    CHECK(!dialog_storage.pdlg && !dialog_data.result && !styles);
    setup(DLGC_BUTTON | DLGC_UNDEFPUSHBUTTON);
    fault = STYLE; kill_dialog = TRUE;
    CHECK(DefDlgProcWorker(&dialog, DM_SETDEFID, IDOK, 0, FALSE) == TRUE);
    CHECK(!dialog_storage.pdlg && !dialog_data.result && styles == 1);
    for (root = 0; root < 2; ++root) {
        setup(DLGC_BUTTON | DLGC_UNDEFPUSHBUTTON);
        fault = FOCUS; kill_dialog = root;
        CHECK(DefDlgProcWorker(&dialog, WM_NEXTDLGCTL,
            (WPARAM)target.wnd.head.h, TRUE, FALSE) == TRUE);
        CHECK(focused == 1 && !styles);
    }
    setup(DLGC_BUTTON | DLGC_UNDEFPUSHBUTTON);
    dialog_data.hwndFocusSave = target.wnd.head.h;
    CHECK(xxxRestoreDlgFocus(&dialog));
    CHECK(focused == 1 && !dialog_data.hwndFocusSave);
    setup(DLGC_BUTTON | DLGC_UNDEFPUSHBUTTON);
    dialog_data.hwndFocusSave = target.wnd.head.h;
    fault = TARGET_QUERY;
    CHECK(!xxxRestoreDlgFocus(&dialog));
    CHECK(!focused && !dialog_data.hwndFocusSave && dialog_storage.pdlg);
    setup(DLGC_BUTTON | DLGC_UNDEFPUSHBUTTON);
    dialog_data.hwndFocusSave = target.wnd.head.h;
    fault = TARGET_QUERY; kill_dialog = TRUE;
    CHECK(!xxxRestoreDlgFocus(&dialog));
    CHECK(!focused && !dialog_storage.pdlg);
    setup(DLGC_BUTTON | DLGC_UNDEFPUSHBUTTON);
    dialog_data.hwndFocusSave = target.wnd.head.h;
    fault = FOCUS; kill_dialog = TRUE;
    CHECK(xxxRestoreDlgFocus(&dialog));
    CHECK(focused == 1 && !dialog_storage.pdlg);
    setup(DLGC_BUTTON | DLGC_UNDEFPUSHBUTTON);
    dialog_data.hwndFocusSave = target.wnd.head.h;
    fault = TARGET_QUERY; kill_dialog = TRUE;
    (void)DefDlgProcWorker(&dialog, WM_SETFOCUS, 0, 0, FALSE);
    CHECK(!focused && !dialog_storage.pdlg);
    if (IsWindow(native_target)) CHECK(DestroyWindow(native_target));
    printf("original-keyboard-lifetime failures=%u\n", failures);
    return failures ? 1 : 0;
}
