#include "include/wow_native_dialog.h"
#include "include/wow_user_failure.h"

/* Current inspected x86 USER dialog calls enter a17-slot win32u service.
 * The old NtUserCreateWindowEx declaration has14 slots and is not its ABI.
 * The extra slots below are kept distinct; only the observed resolved-class,
 * no-extra-context form is used. They are NOT original WOW words.
 * Exact caller/stub evidence and group acceptance are in the S3 ledger.
 * This adapter is listed in the staged provider support graph; the original
 * dialog body/precomp group is not yet selected or verified end to end. */
typedef HWND (WINAPI *native_create_window_fn)(DWORD, const wow_native_text_descriptor *,
    const wow_native_text_descriptor *, const wow_native_text_descriptor *, DWORD, int, int, int, int, HWND, HMENU,
    HANDLE, LPVOID, ULONG_PTR, DWORD, ULONG_PTR, ULONG_PTR);
static INIT_ONCE native_once = INIT_ONCE_STATIC_INIT;
static native_create_window_fn native_create_window;
typedef VOID (WINAPI *native_zap_active_focus_fn)(VOID);
static native_zap_active_focus_fn native_zap_active_focus;
typedef VOID (WINAPI *native_set_thread_state_fn)(DWORD, DWORD);
static native_set_thread_state_fn native_set_thread_state;
typedef BOOL (WINAPI *native_set_system_menu_fn)(HWND);
static native_set_system_menu_fn native_set_system_menu;
typedef ULONG_PTR (WINAPI *native_query_window_fn)(HWND, DWORD);
typedef ULONG_PTR (WINAPI *native_get_thread_state_fn)(DWORD);
static native_query_window_fn native_query_window;
static native_get_thread_state_fn native_get_thread_state;
C_ASSERT(sizeof(void *) == 4);

static BOOL CALLBACK resolve_native(PINIT_ONCE once, PVOID parameter,
    PVOID *context)
{
    HMODULE module = GetModuleHandleW(L"win32u.dll");
    native_create_window_fn create;
    native_zap_active_focus_fn zap;
    native_set_thread_state_fn set_thread_state;
    native_set_system_menu_fn set_system_menu;
    native_query_window_fn query_window;
    native_get_thread_state_fn get_thread_state;
    (void)once; (void)parameter; (void)context;
    if (!module) { SetLastError(ERROR_MOD_NOT_FOUND); return FALSE; }
    create = (native_create_window_fn)GetProcAddress(module,
        "NtUserCreateWindowEx");
    zap = (native_zap_active_focus_fn)GetProcAddress(module,
        "NtUserZapActiveAndFocus");
    set_thread_state = (native_set_thread_state_fn)GetProcAddress(module,
        "NtUserSetThreadState");
    set_system_menu = (native_set_system_menu_fn)GetProcAddress(module,
        "NtUserSetDialogSystemMenu");
    query_window = (native_query_window_fn)GetProcAddress(module, "NtUserQueryWindow");
    get_thread_state = (native_get_thread_state_fn)GetProcAddress(module, "NtUserGetThreadState");
    /* Publish every independently available typed service. Loaded system
     * exports are immutable; absence is not a reason to retry resolution. */
    if (!create) OutputDebugStringA("WOW native service unavailable: NtUserCreateWindowEx\n");
    if (!zap) OutputDebugStringA("WOW native service unavailable: NtUserZapActiveAndFocus\n");
    if (!set_thread_state) OutputDebugStringA("WOW native service unavailable: NtUserSetThreadState\n");
    if (!set_system_menu) OutputDebugStringA("WOW native service unavailable: NtUserSetDialogSystemMenu\n");
    if (!query_window) OutputDebugStringA("WOW native service unavailable: NtUserQueryWindow\n");
    if (!get_thread_state) OutputDebugStringA("WOW native service unavailable: NtUserGetThreadState\n");
    native_create_window = create;
    native_zap_active_focus = zap;
    native_set_thread_state = set_thread_state;
    native_set_system_menu = set_system_menu;
    native_query_window = query_window;
    native_get_thread_state = get_thread_state;
    return TRUE;
}

BOOL WINAPI wow_dialog_native_ready(wow_dialog_native_service service)
{
    BOOL available;
    DWORD error = GetLastError();
    if (service < WOW_DIALOG_CREATE_WINDOW || service > WOW_DIALOG_GET_THREAD_STATE) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    if (!InitOnceExecuteOnce(&native_once, resolve_native, NULL, NULL))
        return FALSE;
    switch (service) {
    case WOW_DIALOG_CREATE_WINDOW: available = native_create_window != NULL; break;
    case WOW_DIALOG_ZAP_ACTIVE_FOCUS: available = native_zap_active_focus != NULL; break;
    case WOW_DIALOG_SET_THREAD_STATE: available = native_set_thread_state != NULL; break;
    case WOW_DIALOG_SET_SYSTEM_MENU: available = native_set_system_menu != NULL; break;
    case WOW_DIALOG_QUERY_WINDOW: available = native_query_window != NULL; break;
    default: available = native_get_thread_state != NULL; break;
    }
    if (!available) { SetLastError(ERROR_PROC_NOT_FOUND); return FALSE; }
    SetLastError(error);
    return TRUE;
}

BOOL WINAPI wow_dialog_native_zap_active_and_focus(void)
{
    if (!wow_dialog_native_ready(WOW_DIALOG_ZAP_ACTIVE_FOCUS)) return FALSE;
    /* ADAPTER-WOW-062: original EndDialog's no-notification queue reset.
     * Current USER calls this named zero-argument export at the same edge.
     * Do not substitute the activating/notifying SetActiveWindow/SetFocus
     * pair or reuse an NT4 NtUserCallNoParam operation number. */
    native_zap_active_focus();
    return TRUE; /* Resolution succeeded; the original operation is VOID. */
}

BOOL WINAPI wow_dialog_current_foreground(void)
{
    if (!wow_dialog_native_ready(WOW_DIALOG_GET_THREAD_STATE))
        wow_user_native_call_failed("NtUserGetThreadState", GetLastError());
    /* Verified x86 USER DialogBox2 at10089890, not NT4 enum12. */
    return (BOOL)native_get_thread_state(10);
}

POINT WINAPI wow_dialog_cursor_position(void)
{
    DWORD error = GetLastError();
    POINT point;
    /* DS_CENTERMOUSE reads at the placement decision, after earlier
     * creation callbacks. Do not cache the cursor at outer entry. */
    if (!GetCursorPos(&point))
        wow_user_native_call_failed("dialog-cursor-position", GetLastError());
    SetLastError(error);
    return point;
}

BOOL WINAPI wow_dialog_window_foreground(HWND window)
{
    if (!wow_dialog_native_ready(WOW_DIALOG_QUERY_WINDOW))
        wow_user_native_call_failed("NtUserQueryWindow", GetLastError());
    /* Same modal-return conditional at1008989C, not NT4 enum6. */
    return (BOOL)native_query_window(window, 7);
}

BOOL WINAPI wow_dialog_native_set_thread_state(DWORD flags, DWORD mask)
{
    if (!wow_dialog_native_ready(WOW_DIALOG_SET_THREAD_STATE)) return FALSE;
    native_set_thread_state(flags, mask);
    return TRUE; /* Dependency availability, not a fabricated native result. */
}

BOOL WINAPI wow_dialog_native_set_system_menu(HWND window)
{
    if (!wow_dialog_native_ready(WOW_DIALOG_SET_SYSTEM_MENU)) return FALSE;
    return native_set_system_menu(window);
}

HWND WINAPI wow_native_create_dialog_window(DWORD ex_style, ATOM class_atom,
    const wow_native_text_descriptor *title, DWORD style, int x, int y, int width, int height,
    HWND parent, HMENU menu, HANDLE module, LPVOID parameter, DWORD version)
{
    const wow_native_text_descriptor *atom;
    if (!wow_dialog_native_ready(WOW_DIALOG_CREATE_WINDOW)) return NULL;
    atom = (const wow_native_text_descriptor *)(ULONG_PTR)class_atom;
    /* No text conversion: bAnsi describes the counted title, independently
     * of ex_style's original WS_EX_ANSICREATOR. A resolved class atom needs
     * no string redirection or captured activation context. Original
     * createw.c stores LOWORD(version) in WND; full WOW facts stay upstream.
     * Native slots14/16/17 are zero as in the inspected dialog call form.
     * Resolve no internal function address and introduce no syscall number. */
    return native_create_window(ex_style, atom, atom, title,
        style, x, y, width, height, parent, menu, module, parameter,
        0, (DWORD)LOWORD(version), 0, 0);
}
