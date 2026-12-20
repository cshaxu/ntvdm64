#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "wow_lifecycle_access.h"
#include <commctrl.h>

/* USER is built with /Gz; this mixed CCPU fixture keeps /Gd. */
#ifdef WOW_WINDOW_BORROW_FIXTURE
/* Original header assumes its /Gz compilation environment. This CCPU
 * fixture uses /Gd; spell the existing provider ABI on that declaration. */
#define UserRegisterWowHandlers WINAPI UserRegisterWowHandlers
#include "wow_shared_user_abi.h"
#include "compat/include/wow_standard_class_provider.h"
#include "../../support/wow_class_client_fixture_provider.h"
#include "compat/include/wow_cleanup_bindings.h"
extern const wow_cleanup_provider wow_original_cleanup_provider;
extern HBITMAP WINAPI WOWLoadBitmapA(HINSTANCE, LPCSTR, LPBYTE, DWORD);
extern BOOL WINAPI wow_bitmap_bind_provider(HBITMAP (WINAPI *)(HINSTANCE, LPCSTR, LPBYTE, DWORD));
#include "compat/include/wow_task_cleanup_entry.h"
#include "compat/include/wow_idle_hook_binding.h"
#include "../../support/wow_native_extension_provider.h"
#include "../../support/wow_thunk_provider.h"
#ifndef WOW_INITIAL_PUBLICATION_FIXTURE
extern BOOL WINAPI wow_original_idle_registered(void);
extern BOOL WINAPI wow_original_separate_launch(void);
extern LRESULT CALLBACK WK32ForegroundIdleHook(int, WPARAM, LPARAM);
/* The executable fixture bypasses WOW32 DLL attach. Register its real task
 * callbacks before a modal wait can enter xxxSleepTask's idle branch. */
static const wow_task_state_callbacks fixture_task_state_callbacks = {
    wow_original_idle_registered, wow_original_separate_launch,
    WK32ForegroundIdleHook };
extern BOOL WINAPI wow_original_task_cleanup_uninitialized(DWORD);
extern VOID WINAPI wow_original_task_retire_async(void);
extern VOID WINAPI WowOriginalFreeTask(PVOID);
static const wow_task_cleanup_provider cleanup_provider = {
    wow_original_task_cleanup_uninitialized, wow_original_task_retire_async,
    WowOriginalFreeTask };
#endif
extern INT WINAPI GetStdClassNumber(LPSTR);
extern INT WINAPI GetIClass(PWW, HWND);
extern LPCSTR WINAPI wow_original_class_name(UINT);
extern ATOM WINAPI wow_original_class_atom(UINT);
extern BOOL WINAPI wow_original_class_capture(LPCSTR, PUNICODE_STRING);
#include "wow_task_lifecycle_fixture_provider.h"
#include "compat/include/wow_registration_provider.h"
extern VOID WINAPI FreeDDEData(HANDLE, BOOL, BOOL);
extern LONG WINAPI GetClassWOWWords(HINSTANCE, LPCTSTR);
static const wow_registration_provider registration_provider = { FreeDDEData, GetClassWOWWords, wow_original_registration_exchange, wow_original_registered_callbacks, wow_original_set_registered_callbacks, wow_original_edit_callbacks_ready, wow_original_registration_lifecycle, wow_original_registration_window_callback };
static const wow_standard_class_provider class_provider = {
    GetStdClassNumber, wow_original_class_name, wow_original_class_atom, wow_original_class_capture };
#undef UserRegisterWowHandlers
#endif

#include "ntvdm-exe/session/session.h"
extern void *setup_global_data_ptr(void);
extern void setup_vga_globals(void);
#include "ntvdm-exe/softpc/include/mvdm_softpc_guest_memory.h"
#include "compat/include/physical_mapping_host.h"
#include "compat/include/mvdm_softpc_wow_page_domain.h"
ULONG fixture_page_guest_teb(void);
int fixture_page_is_observed(ULONG);
ULONG fixture_callback_token(void);
ULONG fixture_callback_window(void);
#include "compat/include/wow_user_object_bindings.h"
#include "compat/include/wow_window_dispatch_bindings.h"
#include "compat/include/wow_menu_client_bindings.h"
#include "compat/include/wow_menu_native_bindings.h"
#include "compat/include/wow_user_runtime.h"
#include "compat/include/wow_cleanup_bindings.h"
#include "compat/include/wow_user_task_lifecycle.h"
#include "compat/include/wow_user_private_access.h"
#include "compat/include/wow_gdi_alias.h"
#include "non-mvdm/public/sdk/inc/nt.h"

extern BOOL ntvdm_dpmi_initialize(void);

extern BOOL WINAPI StoreDC(WORD, WORD, WORD);
extern BOOL WINAPI CacheReleasedDC(WORD, WORD, WORD);
extern BOOL WINAPI ReleaseCachedDCs(WORD, WORD, WORD, HWND, UINT);
extern BOOL WINAPI FreeCachedDCs(WORD);
extern INT iReleasedDCs;
extern HANDLE hWOWHeapSmall;
extern BOOL WINAPI CreateSmallHeap(void);
/* Read the original cache representation; no test-side cache is created. */
typedef struct fixture_dc_cache {
    struct fixture_dc_cache *next;
    BYTE state;
    WORD task, window, dc;
    HWND native_window;
} fixture_dc_cache;
extern fixture_dc_cache *lpDCCache;
extern ULONG WINAPI WU32GetWindowDC(void *);
extern ULONG WINAPI WU32GetDCEx(void *);
extern ULONG WINAPI WU32GetDC(void *);

extern BOOL WINAPI WOWCallback16Ex(DWORD, DWORD, DWORD, PVOID, PDWORD);

extern void sas_init(uint32_t size);
extern void sas_term(void);
extern void c_sas_enable_20_bit_wrapping(void);
extern void c_sas_disable_20_bit_wrapping(void);
extern uint32_t c_sas_memory_size(void);
extern uint8_t *c_GetPhyAdd(uint32_t address);
extern void c_cpu_init(void);
extern uint32_t c_getCR0(void);
extern uint32_t c_getCR3(void);
extern void c_setCR3(uint32_t value);
extern void c_setCR0(uint32_t value);
extern uint16_t c_getMSW(void);
extern void c_setMSW(uint16_t value);
extern void c_setCPL(uint32_t value);
extern int32_t c_getCPL(void);
extern int xtrn2phy(uint32_t linear, uint32_t access, uint32_t *physical);
extern uint32_t c_sas_dw_at(uint32_t address);
extern void c_sas_storedw(uint32_t address, uint32_t value);
extern void c_sas_fills(uint32_t address, uint8_t value, uint32_t byte_count);
extern void c_sas_loads(uint32_t source, uint8_t *destination, uint32_t byte_count);
extern void c_sas_stores(uint32_t destination, uint8_t *source, uint32_t byte_count);
extern void phy_w32(uint32_t address, uint32_t value);
extern uint32_t c_getGDT_BASE(void);
extern uint16_t c_getGDT_LIMIT(void);
extern void c_setGDT_BASE_LIMIT(uint32_t base, uint16_t limit);
extern uint32_t c_getLDT_BASE(void);
extern uint16_t c_getLDT_LIMIT(void);
extern void c_setLDT_BASE_LIMIT(uint32_t base, uint16_t limit);
extern LONG VdmAllocateVirtualMemory(ULONG *address, ULONG size, BOOL commit);
extern LONG VdmFreeVirtualMemory(ULONG address);
extern LONG VdmQueryFreeVirtualMemory(ULONG *bytes, ULONG *largest);

/* CCPU's access request bits are not x86 page-table bits. */
#define PG_R 0x00u
#define PG_W 0x01u
#define PG_U 0x02u
#define CR0_PE 0x00000001u
#define CR0_PG 0x80000000u
#define SHARED_CLOCK_LINEAR 0x7ffe0000u

#ifdef WOW_WINDOW_BORROW_FIXTURE
#include "compat/include/wow_dialog_creation_binding.h"
#include "compat/include/wow_window_creation_binding.h"
#include <commctrl.h>
#pragma comment(lib, "comctl32.lib")
#include "compat/include/wow32_provider_private.h"
#include "compat/include/wow_window_words_binding.h"
#include "compat/include/wow_window_procedure_entry.h"
#include "compat/include/wow_task_order_bindings.h"
#include "compat/include/wow_class_client_bindings.h"
#include "compat/include/wow_standard_class_bindings.h"
#include "compat/include/wow_user_borrow_scope.h"
#include "compat/include/wow_window_client_state_bindings.h"
#include "compat/include/wow_edit_entry_bindings.h"
#include "compat/include/wow_dialog_state_bindings.h"
/* Original USER client declarations inherit /Gz in the product. */
#define CreateMenuFromResource WINAPI CreateMenuFromResource
/* The original USER declarations inherit /Gz in production. */
#define FreeDDEData WINAPI FreeDDEData
#include "wow_client_user_env.h"
#undef FreeDDEData
/* Native HWND observations below use the public host API. */
#undef GetWindowPlacement
#undef CreateMenuFromResource
#include "wow_user_client_view_layout.h"
#include "compat/include/wow_default_message_bindings.h"
static const wow_default_message_provider fixture_default_message_provider = {
    { gawDefWindowMsgs, gawDefWindowSpecMsgs }
};
#include "compat/include/wow_menu_parser_bindings.h"
#include "wow_user_client_view_layout.h"
#include "compat/include/wow_control_fnid_provider.h"
#include "compat/include/wow_control_extent_bindings.h"
BOOL WINAPI wow_edit_set_window_fnid(HWND, WORD);
#include "wow_user_client_view_layout.h"
#include "compat/include/wow_user_registered_callbacks.h"
#undef GetDCEx /* Query the native HWND through USER32. */
extern HANDLE WINAPI W32LocalAlloc(UINT, UINT, HANDLE);
extern HANDLE WINAPI W32LocalReAlloc(HANDLE, UINT, UINT, HANDLE, PVOID *);
extern LPSTR WINAPI W32LocalLock(HANDLE, HANDLE);
extern BOOL WINAPI W32LocalUnlock(HANDLE, HANDLE);
extern DWORD WINAPI W32LocalSize(HANDLE, HANDLE);
extern HANDLE WINAPI W32LocalFree(HANDLE, HANDLE);
extern ULONG WINAPI W32GetExpWinVer(HANDLE);
/* XP registers no legacy pfnInitDlgCb (wow32.c W32Init). */
extern WORD WINAPI W32GlobalAlloc16(UINT, DWORD);
extern VOID WINAPI W32GlobalFree16(WORD);
extern VOID WINAPI W32EmptyClipboard(void);
extern int WINAPI W32EditNextWord(LPSTR, int, int, int, DWORD);
extern LONG WINAPI wow_user_get_window_longA(HWND, int);
extern INT WINAPI GetStdClassNumber(LPSTR);
extern INT WINAPI GetIClass(PWW, HWND);
static unsigned borrow_errors;
static ULONG callback_backing, callback_teb;
static unsigned callback_zero_count;
static const char *native_failure_signal;
static const char *callback_failure_kind;
static const char *callback_cache_signal;
static BOOL dialog_cache_failure;
#define BORROW_CHECK(value) do { if (!(value)) { ++borrow_errors; \
    fprintf(stderr, "WINDOW_BORROW_FAIL line=%d error=%lu\n", __LINE__, GetLastError()); } } while (0)

#ifdef WOW_INITIAL_PUBLICATION_FIXTURE
/* The registration bridge must issue its BaseSrv notification only after the
 * first copied desktop view has been committed.  The callout itself runs
 * outside the protected guest page domain, just like the real RPC client;
 * the caller verifies readability again after pfnInitTask returns. */
static unsigned initial_publication_notifications;
DWORD WINAPI wow_fixture_NtvdmReportWowStartup(ULONG request, USHORT task, BOOL bind)
{
    wow_user_runtime_thread *binding = wow_user_runtime_current();
    BORROW_CHECK(request == 0x6a77u && binding && !binding->exclusive_held);
    if (bind) BORROW_CHECK(task != 0 && initial_publication_notifications == 1);
    else {
        BORROW_CHECK(!task);
        ++initial_publication_notifications;
    }
    return ERROR_SUCCESS;
}
#endif

static DWORD WINAPI destroy_in_callback(HWND window, UINT message, UINT wp,
    LONG lp, DWORD procedure, PVOID words)
{
    BORROW_CHECK(procedure == (WOW_WINDOW_PROC_TAG | 0x01234567u) && words != NULL);
    if (message == WM_APP + 70) {
        if (callback_cache_signal && !dialog_cache_failure) {
            HANDLE signal = OpenEventA(EVENT_MODIFY_STATE, FALSE, callback_cache_signal);
            if (!signal) ExitProcess(7);
            SetEvent(signal); CloseHandle(signal);
            /* Break only the domain identity checked by the actual WND
             * finally; do not access guest memory again in this child. */
            c_setCR3(c_getCR3() ^ 0x1000u);
        }
        ++callback_zero_count;
        SetLastError(0x55bbu);
        return 0;
    }
    if (message == WM_APP + 71 || message == WM_APP + 72) {
        wow_window_words_binding *nested = wow_window_words_acquire(window);
        wow_window_words_binding *after_destroy;
        BORROW_CHECK(nested && wow_window_words_value(nested) == words);
        callback_backing = fixture_callback_token();
        BORROW_CHECK(fixture_callback_window() == (ULONG)(ULONG_PTR)window);
        BORROW_CHECK(callback_backing != 0u);
        {
            HMENU menu = GetMenu(window);
            BORROW_CHECK(menu && GetMenuItemCount(menu) == 1 &&
                GetMenuItemID(menu, 0) == 17u);
        }
        BORROW_CHECK(wow_native_DestroyWindow(window));
        /* WM_DESTROY/WM_NCDESTROY recursively dispatch through production
         * bindings. Their restoration must preserve this outer borrow. */
        BORROW_CHECK(!IsWindow(window));
        BORROW_CHECK(fixture_callback_token() == callback_backing);
        after_destroy = wow_window_words_acquire(window);
        BORROW_CHECK(!after_destroy);
        wow_window_words_release(after_destroy);
        BORROW_CHECK(nested && wow_window_words_value(nested) == words);
        wow_window_words_release(nested);
        BORROW_CHECK(((WW *)words)->hMod16 == 0x5678u);
        if (message == WM_APP + 72) RaiseException(0xe0420057u, 0, 0, NULL);
        return 0x55aau;
    }
    return (DWORD)DefWindowProcA(window, message, wp, lp);
}

static INT_PTR CALLBACK dialog_cache_callback(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    ULONG backing = fixture_callback_token();
    (void)wp; (void)lp;
    BORROW_CHECK(fixture_callback_window() == (ULONG)(ULONG_PTR)window);
    BORROW_CHECK(backing != 0);
    if (callback_cache_signal && dialog_cache_failure) {
        HANDLE signal = OpenEventA(EVENT_MODIFY_STATE, FALSE, callback_cache_signal);
        if (!signal) ExitProcess(7);
        SetEvent(signal); CloseHandle(signal);
        c_setCR3(c_getCR3() ^ 0x1000u);
        return FALSE; /* Production dialog finally must reject this return. */
    }
    if (message == WM_APP + 99) {
        BORROW_CHECK(wow_native_DestroyWindow(window));
        BORROW_CHECK(fixture_callback_token() == backing);
    }
    return FALSE;
}

static ULONG verify_mutated_window(HWND window)
{
    BORROW_CHECK(IsWindow(window));
    return GetClassLongA(window, GCW_ATOM);
}

static BOOL mutation_callout_expected;
static BOOL mutation_dc_reentry_expected;
static unsigned mutation_erase_calls, mutation_scroll_calls, mutation_dc_reentry_calls;
static LRESULT CALLBACK mutation_window_proc(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    if (mutation_dc_reentry_expected && message == WM_ENABLE) {
        HDC dc = GetDC(window);
        BORROW_CHECK(dc && WindowFromDC(dc) == window);
        if (dc) BORROW_CHECK(ReleaseDC(window, dc));
        ++mutation_dc_reentry_calls;
    }
    if (mutation_callout_expected &&
            (message == WM_ERASEBKGND || message == SBM_SETSCROLLINFO)) {
        wow_user_runtime_thread *runtime = wow_user_runtime_current();
        BORROW_CHECK(runtime && !runtime->exclusive_held);
        if (message == SBM_SETSCROLLINFO) {
            const SCROLLINFO *info = (const SCROLLINFO *)lp;
            BORROW_CHECK(info && info->cbSize == sizeof(*info) && info->nPos == 17);
            ++mutation_scroll_calls;
            SetLastError(0x7448);
            return 77;
        }
        ++mutation_erase_calls;
    }
    return DefWindowProcA(window, message, wp, lp);
}

static void verify_native_mutation_group(void)
{
    WNDCLASSA wc = {0};
    HWND parent = NULL, child = NULL, peer = NULL, scrollbar = NULL, popup = NULL;
    HWND short_parent, short_child, short_scrollbar;
    ULONG child_class, peer_class;
    DWORD previous_style;
    RECT before, after;
    unsigned errors_before = borrow_errors;
    wc.lpfnWndProc = mutation_window_proc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = "T447NumericClassMutation";
    wc.cbWndExtra = 16;
    BORROW_CHECK(RegisterClassA(&wc));
    parent = CreateWindowA(wc.lpszClassName, "Mutation frame", WS_OVERLAPPEDWINDOW,
        0, 0, 240, 180, NULL, NULL, wc.hInstance, NULL);
    if (parent) {
        child = CreateWindowA(wc.lpszClassName, "Child", WS_CHILD | WS_VISIBLE,
            10, 12, 24, 26, parent, (HMENU)51, wc.hInstance, NULL);
        peer = CreateWindowA(wc.lpszClassName, "Peer", WS_CHILD | WS_VISIBLE,
            50, 12, 24, 26, parent, (HMENU)52, wc.hInstance, NULL);
        scrollbar = CreateWindowA("SCROLLBAR", "", WS_CHILD | WS_VISIBLE,
            10, 90, 120, 18, parent, (HMENU)53, wc.hInstance, NULL);
        popup = CreateWindowA(wc.lpszClassName, "Owned popup", WS_POPUP | WS_VISIBLE,
            260, 0, 80, 80, parent, NULL, wc.hInstance, NULL);
    }
    BORROW_CHECK(parent && child && peer && scrollbar && popup);
    if (parent && child && peer && scrollbar && popup) {
        HWND returned[] = {parent, child, peer, scrollbar, popup};
        BORROW_CHECK(wow_user_window_refresh_payload(NULL, returned, ARRAYSIZE(returned)));
        short_parent = (HWND)(ULONG_PTR)LOWORD(parent);
        short_child = (HWND)(ULONG_PTR)LOWORD(child);
        short_scrollbar = (HWND)(ULONG_PTR)LOWORD(scrollbar);
        (void)wow_native_ShowWindow(parent, SW_SHOWNOACTIVATE);
        child_class = verify_mutated_window(child);
        peer_class = verify_mutated_window(peer);
        /* Original thunk passes a short carrier; recovered dialog and combo
         * clients may already hold the complete native HWND. */
        mutation_dc_reentry_expected = TRUE;
        mutation_dc_reentry_calls = 0;
        (void)wow_native_EnableWindow(short_child, FALSE);
        BORROW_CHECK(!IsWindowEnabled(child));
        (void)wow_native_EnableWindow(child, TRUE);
        BORROW_CHECK(IsWindowEnabled(child));
        mutation_dc_reentry_expected = FALSE;
        BORROW_CHECK(mutation_dc_reentry_calls == 2);
        {
            RECT client_expected, client_actual, window_expected, window_actual;
            char name[80];
            HANDLE value = (HANDLE)(ULONG_PTR)0x1234u;
            HDC dc;
            BORROW_CHECK(wow_native_GetParent(short_child) == parent);
            BORROW_CHECK(GetClientRect(child, &client_expected) &&
                GetClientRect(short_child, &client_actual) &&
                EqualRect(&client_expected, &client_actual));
            BORROW_CHECK(GetWindowRect(child, &window_expected) &&
                GetWindowRect(short_child, &window_actual) &&
                EqualRect(&window_expected, &window_actual));
            BORROW_CHECK(GetClassNameA(short_child, name, sizeof(name)) > 0 &&
                !strcmp(name, wc.lpszClassName));
            BORROW_CHECK(SetPropA(short_child, "S9-prop", value));
            BORROW_CHECK(GetPropA(short_child, "S9-prop") == value);
            BORROW_CHECK(RemovePropA(short_child, "S9-prop") == value);
            BORROW_CHECK(!GetPropA(short_child, "S9-prop"));
            {
                ATOM atom = GlobalAddAtomA("S9-atom-property");
                BORROW_CHECK(atom != 0);
                if (atom) {
                    LPCSTR key = MAKEINTATOM(atom);
                    BORROW_CHECK(SetPropA(short_child, key, value));
                    BORROW_CHECK(GetPropA(short_child, key) == value);
                    BORROW_CHECK(RemovePropA(short_child, key) == value);
                    BORROW_CHECK(GlobalDeleteAtom(atom) == 0);
                }
            }
            SetRect(&window_actual, 11, 22, 33, 44);
            BORROW_CHECK(!GetWindowRect((HWND)(ULONG_PTR)0x12345678u,
                &window_actual));
            BORROW_CHECK(window_actual.left == 11 && window_actual.top == 22 &&
                window_actual.right == 33 && window_actual.bottom == 44);
            BORROW_CHECK(!SetPropA((HWND)(ULONG_PTR)0x12345678u,
                "S9-invalid", value));
            (void)wow_native_FlashWindow(short_child, FALSE);
            dc = GetDC(child);
            BORROW_CHECK(dc != NULL);
            if (dc) {
                BORROW_CHECK(ExcludeUpdateRgn(dc, short_child) != ERROR);
                BORROW_CHECK(ReleaseDC(child, dc));
            }
        }
        previous_style = GetClassLongA(child, GCL_STYLE);
        BORROW_CHECK(wow_user_set_class_longA(child, GCL_STYLE,
            previous_style ^ CS_DBLCLKS) == previous_style);
        BORROW_CHECK(GetClassLongA(child, GCL_STYLE) == (previous_style ^ CS_DBLCLKS));
        BORROW_CHECK(verify_mutated_window(child) == child_class);
        BORROW_CHECK(verify_mutated_window(peer) == peer_class);

        BORROW_CHECK(wow_native_ShowOwnedPopups(short_parent, FALSE));
        BORROW_CHECK(!IsWindowVisible(popup));
        (void)verify_mutated_window(popup);
        BORROW_CHECK(wow_native_ShowOwnedPopups(short_parent, TRUE));
        BORROW_CHECK(IsWindowVisible(popup));
        (void)verify_mutated_window(popup);
        BORROW_CHECK(wow_user_set_class_longA(child, GCL_STYLE, previous_style) ==
            (previous_style ^ CS_DBLCLKS));
        BORROW_CHECK(verify_mutated_window(peer) == peer_class);

        BORROW_CHECK(GetWindowRect(child, &before));
        BORROW_CHECK(wow_native_ScrollWindow(short_parent, 3, 4, NULL, NULL));
        BORROW_CHECK(GetWindowRect(child, &after));
        BORROW_CHECK(after.left == before.left + 3 && after.top == before.top + 4);
        (void)verify_mutated_window(child);
        before = after;
        BORROW_CHECK(wow_native_ScrollWindowEx(short_parent, -2, 5, NULL, NULL, NULL,
            NULL, SW_SCROLLCHILDREN | SW_INVALIDATE) != ERROR);
        BORROW_CHECK(GetWindowRect(child, &after));
        BORROW_CHECK(after.left == before.left - 2 && after.top == before.top + 5);
        (void)verify_mutated_window(child);

        BORROW_CHECK(wow_native_ShowScrollBar(short_parent, SB_BOTH, TRUE));
        BORROW_CHECK((GetWindowLongA(parent, GWL_STYLE) & (WS_HSCROLL | WS_VSCROLL)) ==
            (WS_HSCROLL | WS_VSCROLL));
        (void)verify_mutated_window(parent);
        BORROW_CHECK(wow_native_SetScrollRange(short_parent, SB_HORZ, 0, 100, FALSE));
        (void)wow_native_SetScrollPos(short_parent, SB_HORZ, 7, FALSE);
        BORROW_CHECK(GetScrollPos(parent, SB_HORZ) == 7);
        BORROW_CHECK(wow_native_SetScrollRange(short_parent, SB_HORZ, 0, 0, FALSE));
        BORROW_CHECK(!(GetWindowLongA(parent, GWL_STYLE) & WS_HSCROLL));
        (void)verify_mutated_window(parent);
        BORROW_CHECK(wow_native_ShowScrollBar(short_parent, SB_BOTH, FALSE));
        (void)verify_mutated_window(parent);
        {
            SCROLLINFO info = {sizeof(info), SIF_RANGE | SIF_PAGE | SIF_POS,
                0, 100, 10, 17, 0};
            SCROLLINFO observed = {sizeof(observed), SIF_RANGE | SIF_PAGE | SIF_POS};
            PAINTSTRUCT paint = {0};
            HDC dc;
            POINT caret;
            wow_user_runtime_thread *runtime = wow_user_runtime_current();
            BOOL held = runtime->exclusive_held;
            unsigned erase_before = mutation_erase_calls;
            unsigned scroll_before = mutation_scroll_calls;
            mutation_callout_expected = TRUE;
            BORROW_CHECK(wow_native_SendMessageA(wow_user_window_native_handle(short_child),
                SBM_SETSCROLLINFO, FALSE, (LPARAM)&info) == 77);
            BORROW_CHECK(GetLastError() == 0x7448);
            BORROW_CHECK(mutation_scroll_calls == scroll_before + 1);
            BORROW_CHECK(wow_native_SendMessageA(wow_user_window_native_handle(short_scrollbar),
                SBM_SETSCROLLINFO, FALSE, (LPARAM)&info) == 17);
            BORROW_CHECK(GetScrollInfo(scrollbar, SB_CTL, &observed) &&
                observed.nMin == 0 && observed.nMax == 100 &&
                observed.nPage == 10 && observed.nPos == 17);
            BORROW_CHECK(wow_native_InvalidateRect(short_child, NULL, TRUE));
            dc = wow_native_BeginPaint(short_child, &paint);
            BORROW_CHECK(dc != NULL && mutation_erase_calls > erase_before);
            if (dc) BORROW_CHECK(wow_native_EndPaint(short_child, &paint));
            mutation_callout_expected = FALSE;
            BORROW_CHECK(!GetUpdateRect(child, NULL, FALSE));
            BORROW_CHECK(wow_native_CreateCaret(short_child, NULL, 1, 8));
            BORROW_CHECK(wow_native_SetCaretPos(2, 3));
            BORROW_CHECK(GetCaretPos(&caret) && caret.x == 2 && caret.y == 3);
            BORROW_CHECK(wow_native_ShowCaret(short_child));
            BORROW_CHECK(wow_native_HideCaret(short_child));
            BORROW_CHECK(wow_native_ShowCaret(NULL));
            BORROW_CHECK(wow_native_HideCaret(NULL));
            BORROW_CHECK(wow_native_DestroyCaret());
            {
                HCURSOR cursor = GetCursor();
                BORROW_CHECK(SetCursor(cursor) == cursor && GetCursor() == cursor);
            }
            SetLastError(ERROR_SUCCESS);
            BORROW_CHECK(wow_native_GetWindowTextLengthA(NULL) == 0 &&
                GetLastError() == ERROR_INVALID_WINDOW_HANDLE);
            BORROW_CHECK(runtime->exclusive_held == held);
            (void)verify_mutated_window(child);
            (void)verify_mutated_window(scrollbar);
            fprintf(stderr, "WOW_CONTROL_NATIVE_RETURN_CCPU errors=%u paint=1 scroll=1 caret=1 lock=1\n",
                borrow_errors - errors_before);
        }
        BORROW_CHECK(wow_native_SetScrollRange(short_scrollbar, SB_CTL, 0, 50, FALSE));
        (void)wow_native_SetScrollPos(short_scrollbar, SB_CTL, 8, FALSE);
        BORROW_CHECK(GetScrollPos(scrollbar, SB_CTL) == 8);
        {
            int minimum = -1, maximum = -1;
            RECT update;
            HRGN region = CreateRectRgn(0, 0, 0, 0);
            BORROW_CHECK(wow_native_GetScrollPos(short_scrollbar, SB_CTL) == 8);
            BORROW_CHECK(wow_native_GetScrollRange(short_scrollbar, SB_CTL,
                &minimum, &maximum) && minimum == 0 && maximum == 50);
            BORROW_CHECK(region != NULL);
            BORROW_CHECK(wow_native_InvalidateRect(short_child, NULL, FALSE));
            BORROW_CHECK(wow_native_GetUpdateRect(short_child, &update, FALSE));
            BORROW_CHECK(wow_native_GetUpdateRgn(short_child, region, FALSE) != ERROR);
            BORROW_CHECK(ValidateRgn(short_child, NULL));
            BORROW_CHECK(!GetUpdateRect(child, NULL, FALSE));
            BORROW_CHECK(InvalidateRgn(short_child, NULL, FALSE));
            BORROW_CHECK(wow_native_ValidateRect(short_child, NULL));
            BORROW_CHECK(!GetUpdateRect(child, NULL, FALSE));
            if (region) BORROW_CHECK(DeleteObject(region));
        }
        BORROW_CHECK(wow_native_EnableScrollBar(short_scrollbar, SB_CTL, ESB_DISABLE_BOTH));
        BORROW_CHECK(!IsWindowEnabled(scrollbar));
        (void)verify_mutated_window(scrollbar);
        BORROW_CHECK(wow_native_EnableScrollBar(short_scrollbar, SB_CTL, ESB_ENABLE_BOTH));
        BORROW_CHECK(IsWindowEnabled(scrollbar));
        (void)verify_mutated_window(scrollbar);
        {
            CHAR text[32] = {0};
            DWORD style = GetClassLongA(child, GCL_STYLE);
            BORROW_CHECK(wow_native_SetWindowTextA(short_child, "Narrow text"));
            BORROW_CHECK(wow_native_GetWindowTextA(short_child, text, sizeof(text)) ==
                (int)strlen("Narrow text") && !strcmp(text, "Narrow text"));
            BORROW_CHECK(wow_native_GetWindowTextLengthA(short_child) ==
                (int)strlen("Narrow text"));
            BORROW_CHECK(wow_native_SetClassLongA(short_child, GCL_STYLE,
                style ^ CS_DBLCLKS) == style);
            BORROW_CHECK(GetClassLongA(child, GCL_STYLE) == (style ^ CS_DBLCLKS));
            BORROW_CHECK(wow_native_SetClassLongA(short_child, GCL_STYLE, style) ==
                (style ^ CS_DBLCLKS));
        }
        BORROW_CHECK(wow_native_CloseWindow(short_parent));
        BORROW_CHECK(IsIconic(parent));
        (void)verify_mutated_window(parent);
        (void)wow_native_ArrangeIconicWindows(GetDesktopWindow());
        (void)verify_mutated_window(parent);
        BORROW_CHECK(wow_native_OpenIcon(short_parent));
        BORROW_CHECK(!IsIconic(parent));
        (void)verify_mutated_window(parent);
        BORROW_CHECK(wow_native_OpenIcon(short_parent)); /* Already restored. */
        BORROW_CHECK(!wow_native_SetScrollRange(NULL, SB_HORZ, 0, 10, FALSE));
        BORROW_CHECK(wow_native_ScrollWindowEx(NULL, 1, 1, NULL, NULL, NULL, NULL, 0) == ERROR);
        BORROW_CHECK(verify_mutated_window(child) == child_class);
    }
    if (popup) BORROW_CHECK(wow_native_DestroyWindow(popup));
    if (scrollbar) BORROW_CHECK(wow_native_DestroyWindow(scrollbar));
    if (peer) BORROW_CHECK(wow_native_DestroyWindow(peer));
    if (child) BORROW_CHECK(wow_native_DestroyWindow(child));
    if (parent) BORROW_CHECK(wow_native_DestroyWindow(parent));
    BORROW_CHECK(UnregisterClassA(wc.lpszClassName, wc.hInstance));
    fprintf(stderr, "WOW_GRAPH_MUTATION_GROUP_CCPU errors=%u class=1 scroll=1 bars=1 iconic=1 popups=1 invalid=1\n",
        borrow_errors - errors_before);
}

#include <dde.h>
static void verify_message_window_operands(void)
{
    HWND roots[4], first = (HWND)0x12340112u, second = (HWND)0x56780224u;
    WINDOWPOS position = {0};
    NCCALCSIZE_PARAMS bounds = {0};
    DRAWITEMSTRUCT draw = {0};
    DELETEITEMSTRUCT deleted = {0};
    COMPAREITEMSTRUCT compare = {0};
    MSG nested = {0};
    DROPSTRUCT drop = {0};
    MDINEXTMENU next = {0};
    unsigned before = borrow_errors;
    ULONG count;
    count = wow_user_message_window_roots(WM_SETFOCUS, (WPARAM)first, 0, roots);
    BORROW_CHECK(count == 1 && roots[0] == first);
    count = wow_user_message_window_roots(WM_MDIACTIVATE, (WPARAM)first, (LPARAM)second, roots);
    BORROW_CHECK(count == 2 && roots[0] == first && roots[1] == second);
    BORROW_CHECK(!wow_user_message_window_roots(WM_USER + 3, (WPARAM)first, (LPARAM)second, roots));
    BORROW_CHECK(!wow_user_message_window_roots(WM_PARENTNOTIFY, WM_LBUTTONDOWN, (LPARAM)first, roots));
    BORROW_CHECK(!wow_user_message_window_roots(WM_NEXTDLGCTL, (WPARAM)first, 0, roots));
    BORROW_CHECK(wow_user_message_window_roots(WM_PARENTNOTIFY, WM_CREATE, (LPARAM)first, roots) == 1 && roots[0] == first);
    draw.CtlType = deleted.CtlType = compare.CtlType = ODT_MENU;
    draw.hwndItem = deleted.hwndItem = compare.hwndItem = first;
    BORROW_CHECK(!wow_user_message_window_roots(WM_DRAWITEM, 0, (LPARAM)&draw, roots));
    BORROW_CHECK(!wow_user_message_window_roots(WM_DELETEITEM, 0, (LPARAM)&deleted, roots));
    BORROW_CHECK(!wow_user_message_window_roots(WM_COMPAREITEM, 0, (LPARAM)&compare, roots));
    draw.CtlType = deleted.CtlType = compare.CtlType = ODT_LISTBOX;
    BORROW_CHECK(wow_user_message_window_roots(WM_DRAWITEM, 0, (LPARAM)&draw, roots) == 1 && roots[0] == first);
    BORROW_CHECK(wow_user_message_window_roots(WM_DELETEITEM, 0, (LPARAM)&deleted, roots) == 1 && roots[0] == first);
    BORROW_CHECK(wow_user_message_window_roots(WM_COMPAREITEM, 0, (LPARAM)&compare, roots) == 1 && roots[0] == first);
    position.hwnd = first; position.hwndInsertAfter = HWND_TOPMOST;
    BORROW_CHECK(wow_user_message_window_roots(WM_WINDOWPOSCHANGING, 0, (LPARAM)&position, roots) == 1);
    position.hwndInsertAfter = second;
    BORROW_CHECK(wow_user_message_window_roots(WM_WINDOWPOSCHANGED, 0, (LPARAM)&position, roots) == 2 && roots[1] == second);
    position.flags = SWP_NOZORDER;
    BORROW_CHECK(wow_user_message_window_roots(WM_WINDOWPOSCHANGING, 0, (LPARAM)&position, roots) == 2);
    bounds.lppos = &position;
    BORROW_CHECK(!wow_user_message_window_roots(WM_NCCALCSIZE, 0, (LPARAM)&bounds, roots));
    BORROW_CHECK(wow_user_message_window_roots(WM_NCCALCSIZE, 1, (LPARAM)&bounds, roots) == 2);
    BORROW_CHECK(!wow_user_message_window_roots(WM_GETDLGCODE, 0, 0, roots));
    nested.hwnd = first; nested.message = WM_COMMAND; nested.lParam = (LPARAM)second;
    BORROW_CHECK(wow_user_message_window_roots(WM_GETDLGCODE, 0, (LPARAM)&nested, roots) == 2 && roots[1] == second);
    nested.message = WM_GETDLGCODE; nested.lParam = 1; /* Never recursively dereference. */
    BORROW_CHECK(wow_user_message_window_roots(WM_GETDLGCODE, 0, (LPARAM)&nested, roots) == 1);
    drop.hwndSource = first; drop.hwndSink = second;
    BORROW_CHECK(wow_user_message_window_roots(0x022a, 0, (LPARAM)&drop, roots) == 2 && roots[1] == second);
    BORROW_CHECK(wow_user_message_window_roots(0x0038, (WPARAM)first, 0, roots) == 1 && roots[0] == first);
    BORROW_CHECK(wow_user_queue_window_roots(&nested, roots) == 1); /* No lp=1 dereference. */
    nested.message = WM_DDE_ACK; nested.wParam = (WPARAM)second;
    BORROW_CHECK(wow_user_queue_window_roots(&nested, roots) == 2 && roots[1] == second);
    BORROW_CHECK(wow_user_message_window_roots(WM_GETDLGCODE, 0, (LPARAM)&nested, roots) == 2 &&
        roots[0] == first && roots[1] == second);
    next.hwndNext = second;
    BORROW_CHECK(wow_user_message_return_roots(WM_NEXTMENU, 0, (LPARAM)&next, 0, roots) == 1 && roots[0] == second);
    BORROW_CHECK(wow_user_message_return_roots(WM_MDIGETACTIVE, 0, 0, (LRESULT)first, roots) == 1 && roots[0] == first);
    BORROW_CHECK(!wow_user_message_return_roots(WM_USER, 0, 1, (LRESULT)first, roots));
    fprintf(stderr, "WOW_MESSAGE_OPERANDS_CCPU errors=%u typed=1 numeric=1 menu=1 position=1 nested=1\n", borrow_errors - before);
}

static HWND returned_message_window;
static LRESULT CALLBACK returned_message_proc(HWND window, UINT message, WPARAM wp, LPARAM lp)
{
    if (message == WM_MDIGETACTIVE) return (LRESULT)returned_message_window;
    return DefWindowProcA(window, message, wp, lp);
}

static void verify_returned_windows(void)
{
    HWND first, second, child, old, dead, message_window;
    HWND payload[4];
    WNDCLASSA message_class = {0};
    DWORD_PTR message_result = 0;
    ULONG backing;
    unsigned before = borrow_errors;
    first = CreateWindowA("STATIC", "Return owner", WS_POPUP,
        0, 0, 40, 40, NULL, NULL, GetModuleHandle(NULL), NULL);
    second = CreateWindowA("STATIC", "Return owned", WS_POPUP,
        0, 0, 40, 40, first, NULL, GetModuleHandle(NULL), NULL);
    child = CreateWindowA("STATIC", "Return child", WS_CHILD,
        0, 0, 10, 10, first, (HMENU)189, GetModuleHandle(NULL), NULL);
    BORROW_CHECK(first && second && child);
    if (first && second && child) {
        BORROW_CHECK((HWND)wow_user_get_window_longA(second, GWL_HWNDPARENT) == first);
        BORROW_CHECK((HWND)wow_user_get_window_longA(child, GWL_HWNDPARENT) == first);
        BORROW_CHECK(wow_user_get_window_longA(child, GWL_ID) == 189);
        BORROW_CHECK(wow_native_SetParent(child, second) == first);
        BORROW_CHECK((HWND)wow_user_get_window_longA(child, GWL_HWNDPARENT) == second);
        BORROW_CHECK((HWND)wow_user_set_window_longA(second, GWL_HWNDPARENT, 0) == first);
        BORROW_CHECK(!wow_user_get_window_longA(second, GWL_HWNDPARENT));
        BORROW_CHECK(wow_native_ReleaseCapture());
        BORROW_CHECK(!wow_native_SetCapture(first));
        BORROW_CHECK(GetCapture() == first);
        old = wow_native_SetCapture(second);
        BORROW_CHECK(old == first && GetCapture() == second);
        backing = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)old);
        BORROW_CHECK(backing != 0);
        if (backing) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
        BORROW_CHECK(wow_native_ReleaseCapture() && !GetCapture());
        message_class.lpfnWndProc = returned_message_proc;
        message_class.hInstance = GetModuleHandle(NULL);
        message_class.lpszClassName = "T447ReturnedMessage";
        BORROW_CHECK(RegisterClassA(&message_class));
        message_window = CreateWindowA(message_class.lpszClassName, "", WS_POPUP,
            0, 0, 10, 10, NULL, NULL, message_class.hInstance, NULL);
        BORROW_CHECK(message_window != NULL);
        if (message_window) {
            returned_message_window = second;
            BORROW_CHECK((HWND)wow_native_SendMessageA(message_window, WM_MDIGETACTIVE, 0, 0) == second);
            BORROW_CHECK(wow_native_SendMessageTimeoutA(message_window, WM_MDIGETACTIVE,
                0, 0, SMTO_ABORTIFHUNG, 1000, &message_result) && (HWND)message_result == second);
            BORROW_CHECK(DestroyWindow(message_window));
        }
        BORROW_CHECK(UnregisterClassA(message_class.lpszClassName, message_class.hInstance));
        dead = first;
        BORROW_CHECK(wow_native_DestroyWindow(first)); first = NULL;
        BORROW_CHECK(wow_user_window_refresh_payload(NULL, &dead, 1));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)dead));
        payload[0] = dead; payload[1] = second;
        payload[2] = (HWND)(LONG)(SHORT)LOWORD(child); payload[3] = NULL;
        BORROW_CHECK(wow_user_window_refresh_payload(NULL, payload, 4));
        backing = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)child);
        BORROW_CHECK(backing != 0);
        if (backing) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
        BORROW_CHECK(!wow_user_window_refresh_payload(NULL, NULL, 1));
    }
    if (child) BORROW_CHECK(wow_native_DestroyWindow(child));
    if (second) BORROW_CHECK(wow_native_DestroyWindow(second));
    if (first) BORROW_CHECK(wow_native_DestroyWindow(first));
    fprintf(stderr, "WOW_RETURNED_WINDOWS_CCPU errors=%u parent=1 owner=1 numeric=1 previous=1 capture=1 dead=1\n",
        borrow_errors - before);
}

/* Original dialog creator requires the same initialized task/class/resource
 * context as controls. Keep this assertion in that fixture scope, not in the
 * generic callback fixture which intentionally has only an object table. */
static void verify_dialog_cache(ULONG teb, wow_user_object_table *objects)
{
    DWORD template_words[16] = {0};
    DLGTEMPLATE *dialog = (DLGTEMPLATE *)template_words;
    HWND window;
    ULONG before, after, largest;
    unsigned errors_before = borrow_errors;
    callback_teb = teb;
    dialog->style = WS_POPUP;
    dialog->cx = 100; dialog->cy = 40;
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&before, &largest) >= 0);
    window = wow_user_server_create_dialog(GetModuleHandle(NULL), dialog,
        sizeof(template_words), NULL, dialog_cache_callback, 0,
        SCDLG_CLIENT | SCDLG_ANSI | SCDLG_NOREVALIDATE);
    BORROW_CHECK(window != NULL);
    if (window) {
        SendMessageA(window, WM_APP + 99, 0, 0);
        BORROW_CHECK(!IsWindow(window));
        BORROW_CHECK(objects->entries[LOWORD(window)].bType == TYPE_FREE);
        if (IsWindow(window)) DestroyWindow(window);
    }
    BORROW_CHECK(fixture_callback_window() == 0u &&
        fixture_callback_token() == 0u);
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&after, &largest) >= 0 && after == before);
    fprintf(stderr, "WOW_DIALOG_CACHE_CCPU errors=%u nested_destroy=1 released=1\n",
        borrow_errors - errors_before);
}

static INT_PTR CALLBACK verify_modal_end_dialog(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    (void)wp;
    (void)lp;
    if (message != WM_INITDIALOG) return FALSE;
    BORROW_CHECK(wow_user_window_refresh_payload(NULL, &window, 1));
    BORROW_CHECK(wow_user_window_native_handle(
        (HWND)(ULONG_PTR)LOWORD(window)) == window);
    BORROW_CHECK(wow_native_EndDialog((HWND)(ULONG_PTR)LOWORD(window), 0x4473));
    return TRUE;
}

static unsigned callback_module_queries;
static WORD WINAPI callback_scope_module(DWORD procedure)
{
    BORROW_CHECK(procedure == (WOW_WINDOW_PROC_TAG | 0x01234567u));
    BORROW_CHECK(wow_user_runtime_current() &&
        !wow_user_runtime_current()->exclusive_held);
    ++callback_module_queries;
    return 0x5678u;
}

static int verify_callback_scope(ULONG teb)
{
    static wow_user_object_table objects;
    wow_task_order_process process = {0};
    wow_task_order_thread thread = {0};
    wow_task_order_entry task = {0};
    wow_task_order_state task_state = {0};
    wow_user_runtime runtime = WOW_USER_RUNTIME_INITIALIZER;
    wow_user_task_lifecycle native_owner = {0};
    wow_user_runtime_thread runtime_binding = {0};
    wow_class_client_context module_context = {0};
    wow_window_dispatch_target target = { (WOW_WINDOW_PROC_TAG | 0x01234567u), destroy_in_callback, TRUE };
    WNDPROC entry;
    HHOOK terminal;
    unsigned mode;
    process.objects = &objects;
    thread.ppi = &process;
    process.pwpi = &task_state;
    task_state.CSOwningThread = &thread;
    thread.ptdb = &task;
    task.hTaskWow = 0x4321u;
    runtime.lifecycle = &native_owner;
    module_context.procedure_module = callback_scope_module;
    if (!wow_user_runtime_bind(&runtime_binding, &runtime, &thread, &module_context)) return 0;
    terminal = SetWindowsHookExA(WH_CALLWNDPROCRET,
        wow_window_terminal_observer,NULL,GetCurrentThreadId());
    entry = wow_window_entry_for_guest(&target);
    BORROW_CHECK(terminal && entry);
    if (!terminal || !entry) {
        if (terminal) BORROW_CHECK(UnhookWindowsHookEx(terminal));
        BORROW_CHECK(wow_user_runtime_unbind(&runtime_binding));
        return 0;
    }
    {
        char visible_mode[2];
        if (GetEnvironmentVariableA("MVDM_WOW_VISIBLE_FOCUS_PROBE",
                visible_mode, sizeof(visible_mode)) == 1 && visible_mode[0] == '1') {
            HWND previous_foreground = GetForegroundWindow();
            HWND parent = CreateWindowA("STATIC", "WOW focus probe", WS_OVERLAPPEDWINDOW,
                40, 40, 200, 120, NULL, NULL, GetModuleHandle(NULL), NULL);
            HWND child = parent ? CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE,
                8, 8, 120, 24, parent, NULL, GetModuleHandle(NULL), NULL) : NULL;
            unsigned before = borrow_errors;
            BOOL exercised = FALSE;
            BORROW_CHECK(parent && child);
            if (parent && child) {
                BOOL ready;
                /* These test windows are created directly by the host, bypassing
                   the production creation path that publishes their identities. */
                {
                    HWND created[2] = { parent, child };
                    ready = wow_user_window_refresh_payload(NULL, created, 2);
                }
                BORROW_CHECK(ready);
                BORROW_CHECK(wow_user_window_native_handle(
                    (HWND)(ULONG_PTR)LOWORD(parent)) == parent);
                BORROW_CHECK(wow_user_window_native_handle(
                    (HWND)(ULONG_PTR)LOWORD(child)) == child);
                ShowWindow(parent, SW_SHOW);
                if (ready) {
                    exercised = TRUE;
                    {
                        BOOL foreground = SetForegroundWindow(wow_user_window_native_handle(
                            (HWND)(ULONG_PTR)LOWORD(parent)));
                        fprintf(stderr, "WOW_VISIBLE_FOREGROUND_CCPU result=%d matches=%d\n",
                            foreground, GetForegroundWindow() == parent);
                        /* Foreground eligibility is controlled by the host.
                         * Only a reported success promises the new foreground. */
                        if (foreground) BORROW_CHECK(GetForegroundWindow() == parent);
                    }
                    {
                        HWND mapped = wow_user_window_native_handle(
                            (HWND)(ULONG_PTR)LOWORD(parent));
                        fprintf(stderr, "WOW_VISIBLE_FOCUS_MAP parent=%p mapped=%p live=%d error=%lu\n",
                            parent, mapped, IsWindow(mapped), GetLastError());
                    }
                    fprintf(stderr, "WOW_VISIBLE_FOCUS_STEP active\n");
                    (void)wow_native_SetActiveWindow((HWND)(ULONG_PTR)LOWORD(parent));
                    BORROW_CHECK(GetActiveWindow() == parent);
                    fprintf(stderr, "WOW_VISIBLE_FOCUS_STEP focus\n");
                    (void)wow_native_SetFocus((HWND)(ULONG_PTR)LOWORD(child));
                    BORROW_CHECK(GetFocus() == child);
                    fprintf(stderr, "WOW_VISIBLE_FOCUS_STEP clear\n");
                    (void)wow_native_SetFocus(NULL);
                    BORROW_CHECK(GetFocus() == NULL);
                    (void)wow_native_SetActiveWindow(NULL);
                }
            }
            if (parent) BORROW_CHECK(DestroyWindow(parent));
            if (previous_foreground && IsWindow(previous_foreground))
                (void)SetForegroundWindow(previous_foreground);
            BORROW_CHECK(UnhookWindowsHookEx(terminal));
            BORROW_CHECK(wow_user_runtime_unbind(&runtime_binding));
            if (exercised)
                fprintf(stderr, "WOW_VISIBLE_FOCUS_CCPU errors=%u short_active=1 short_focus=1 clear_focus=1\n",
                    borrow_errors - before);
            else fprintf(stderr, "WOW_VISIBLE_FOCUS_DIAGNOSTIC_ONLY errors=%u\n",
                borrow_errors - before);
            return borrow_errors == before;
        }
    }
    BORROW_CHECK(wow_user_window_refresh_payload(NULL,NULL,0));
    callback_teb = teb;
    verify_native_mutation_group();
    verify_returned_windows();
    verify_message_window_operands();
    {
        HWND first = CreateWindowA("STATIC", "Mutation parent", WS_POPUP,
            10, 20, 80, 80, NULL, NULL, GetModuleHandle(NULL), NULL);
        HWND second = CreateWindowA("STATIC", "New parent", WS_POPUP,
            100, 120, 80, 80, NULL, NULL, GetModuleHandle(NULL), NULL);
        HWND child = CreateWindowA("STATIC", "Child", WS_CHILD,
            1, 2, 16, 16, first, (HMENU)71, GetModuleHandle(NULL), NULL);
        HWND sibling = CreateWindowA("STATIC", "Sibling", WS_CHILD,
            2, 3, 16, 16, second, (HMENU)72, GetModuleHandle(NULL), NULL);
        ULONG held = 0, parent = 0;
        RECT rect;
        HDWP positions;
        HDC dc;
        WORD dc_alias;
        fixture_dc_cache *dc_entry;
        BYTE dc_frame[52];
        unsigned before = borrow_errors;
        BORROW_CHECK(first && second && child && sibling);
        if (first && second && child && sibling) {
            HWND returned[] = {first, second, child, sibling};
            BORROW_CHECK(wow_user_window_refresh_payload(NULL, returned, ARRAYSIZE(returned)));
            BORROW_CHECK(wow_user_set_window_longA(child, GWL_ID, 91) == 71);
            held = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)child);
            BORROW_CHECK(held && GetDlgCtrlID(child) == 91);
            BORROW_CHECK(wow_native_SetParent(child, second) == first);
            parent = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)second);
            BORROW_CHECK(parent && held && GetParent(child) == second);
            positions = BeginDeferWindowPos(1);
            if (positions) positions = wow_native_DeferWindowPos(positions,
                (HWND)(ULONG_PTR)LOWORD(child), (HWND)(ULONG_PTR)0x1234,
                7, 9, 28, 30, SWP_NOZORDER | SWP_NOACTIVATE);
            BORROW_CHECK(positions && wow_native_EndDeferWindowPos(positions));
            BORROW_CHECK(GetWindowRect(child, &rect));
            BORROW_CHECK(rect.right - rect.left == 28 && rect.bottom - rect.top == 30);
            BORROW_CHECK(wow_user_window_refresh_payload(NULL,NULL,0));
            {
                HWND short_child = (HWND)(ULONG_PTR)LOWORD(child);
                HWND short_first = (HWND)(ULONG_PTR)LOWORD(first);
                WINDOWPLACEMENT placement = { sizeof(placement) };
                WINDOWPLACEMENT after = { sizeof(after) };
                CHAR title[16] = {0};
                BORROW_CHECK(wow_user_window_native_handle(short_child) == child);
                BORROW_CHECK(wow_user_window_native_handle(short_first) == first);
                BORROW_CHECK(wow_native_SetWindowTextA(short_child, "Carrier"));
                BORROW_CHECK(wow_native_GetWindowTextA(short_child, title,
                    ARRAYSIZE(title)) == 7 && !strcmp(title, "Carrier"));
                BORROW_CHECK(wow_native_BringWindowToTop(short_child));
                BORROW_CHECK(GetWindow(child, GW_HWNDPREV) == NULL &&
                    GetWindow(child, GW_HWNDNEXT) == sibling);
                {
                    POINT cursor = {0, 0};
                    /* Exercise the real modal drag detector on this owned
                     * child, then end it with a queued button release. */
                    BORROW_CHECK(PostMessageW(child, WM_LBUTTONUP, 0, 0));
                    BORROW_CHECK(!wow_native_DragDetect(short_child, cursor));
                }
                BORROW_CHECK(GetWindowPlacement(first, &placement));
                placement.showCmd = SW_HIDE;
                placement.rcNormalPosition.left = 40;
                placement.rcNormalPosition.top = 50;
                placement.rcNormalPosition.right = 120;
                placement.rcNormalPosition.bottom = 130;
                BORROW_CHECK(wow_native_SetWindowPlacement(short_first, &placement));
                BORROW_CHECK(GetWindowPlacement(first, &after));
                BORROW_CHECK(EqualRect(&after.rcNormalPosition,
                    &placement.rcNormalPosition));
                {
                    union { DWORD alignment; WORD words[12]; } dialog = {0};
                    INT_PTR modal_result;
                    dialog.words[0] = (WORD)(DS_MODALFRAME & 0xffffu);
                    dialog.words[1] = (WORD)(WS_POPUP >> 16);
                    dialog.words[7] = 50;
                    dialog.words[8] = 30;
                    modal_result = DialogBoxIndirectParamW(GetModuleHandleW(NULL),
                        (const DLGTEMPLATE *)dialog.words, first,
                        verify_modal_end_dialog, 0);
                    BORROW_CHECK(modal_result == 0x4473);
                }
            }
            dc = GetDC(wow_user_window_native_handle((HWND)(ULONG_PTR)LOWORD(child)));
            BORROW_CHECK(dc && WindowFromDC(dc) == child);
            if (dc) BORROW_CHECK(ReleaseDC(child, dc));
            dc = GetWindowDC(wow_user_window_native_handle((HWND)(ULONG_PTR)LOWORD(child)));
            BORROW_CHECK(dc && WindowFromDC(dc) == child);
            if (dc) BORROW_CHECK(ReleaseDC(child, dc));
            dc = GetDCEx(wow_user_window_native_handle((HWND)(ULONG_PTR)LOWORD(child)), NULL,
                DCX_CACHE);
            BORROW_CHECK(dc && WindowFromDC(dc) == child);
            if (dc) BORROW_CHECK(ReleaseDC(child, dc));
            dc = GetDC(NULL);
            BORROW_CHECK(dc != NULL);
            if (dc) BORROW_CHECK(ReleaseDC(NULL, dc));
            dc = GetDC(wow_user_window_native_handle((HWND)(ULONG_PTR)LOWORD(child)));
            dc_alias = mvdm_wow_gdi_handle_from_native(dc);
            BORROW_CHECK(dc && dc_alias && !iReleasedDCs);
            BORROW_CHECK(hWOWHeapSmall || CreateSmallHeap());
            if (dc && dc_alias && hWOWHeapSmall) {
                BORROW_CHECK(StoreDC(0x4321u, LOWORD(child), dc_alias));
                for (dc_entry = lpDCCache; dc_entry && dc_entry->dc != dc_alias;
                        dc_entry = dc_entry->next) {}
                BORROW_CHECK(dc_entry && dc_entry->native_window == (HWND)(INT_PTR)(SHORT)LOWORD(child) &&
                    dc_entry->window == LOWORD(child));
                BORROW_CHECK(CacheReleasedDC(0x4321u, LOWORD(child), dc_alias));
                BORROW_CHECK(CacheReleasedDC(0x4321u, LOWORD(child), dc_alias));
                BORROW_CHECK(iReleasedDCs == 1);
                BORROW_CHECK(ReleaseCachedDCs(0x4321u, LOWORD(child), 0,
                    NULL, 1));
                BORROW_CHECK(!iReleasedDCs);
                /* Alias allocated by this fixture, not owned by XP DC cache. */
                mvdm_wow_gdi_handle_retire(dc_alias);
                BORROW_CHECK(mvdm_wow_gdi_handle_to_native(dc_alias) == INVALID_HANDLE_VALUE);
            }
            dc = GetDC(wow_user_window_native_handle((HWND)(ULONG_PTR)LOWORD(child)));
            dc_alias = mvdm_wow_gdi_handle_from_native(dc);
            BORROW_CHECK(dc && dc_alias);
            if (dc && dc_alias && hWOWHeapSmall) {
                BORROW_CHECK(StoreDC(0x4321u, LOWORD(child), dc_alias));
                BORROW_CHECK(CacheReleasedDC(0x4321u, LOWORD(child), dc_alias));
                BORROW_CHECK(FreeCachedDCs(0x4321u));
                BORROW_CHECK(!iReleasedDCs);
                /* Alias allocated by this fixture, not owned by XP DC cache. */
                mvdm_wow_gdi_handle_retire(dc_alias);
                BORROW_CHECK(mvdm_wow_gdi_handle_to_native(dc_alias) == INVALID_HANDLE_VALUE);
            }
            /* The compiled original VDMFRAME has task at offset 0 and
             * bArgs at 42; GETWINDOWDC16 is a WORD, GETDCEX16 is
             * DWORD flags, WORD region, WORD window. */
            ZeroMemory(dc_frame, sizeof(dc_frame));
            { WORD task16 = 0x4321u, window16 = LOWORD(child);
              memcpy(dc_frame, &task16, sizeof(task16));
              memcpy(dc_frame + 42, &window16, sizeof(window16)); }
            dc_alias = (WORD)WU32GetWindowDC(dc_frame);
            dc = mvdm_wow_gdi_handle_to_native(dc_alias);
            BORROW_CHECK(dc_alias && dc != INVALID_HANDLE_VALUE && WindowFromDC(dc) == child);
            if (dc_alias) {
                BORROW_CHECK(CacheReleasedDC(0x4321u, LOWORD(child), dc_alias));
                BORROW_CHECK(ReleaseCachedDCs(0x4321u, LOWORD(child), 0, NULL, 1));
            }
            ZeroMemory(dc_frame + 42, sizeof(dc_frame) - 42);
            { DWORD flags = DCX_CACHE; WORD window16 = LOWORD(child);
              memcpy(dc_frame + 42, &flags, sizeof(flags));
              memcpy(dc_frame + 48, &window16, sizeof(window16)); }
            dc_alias = (WORD)WU32GetDCEx(dc_frame);
            dc = mvdm_wow_gdi_handle_to_native(dc_alias);
            BORROW_CHECK(dc_alias && dc != INVALID_HANDLE_VALUE && WindowFromDC(dc) == child);
            if (dc_alias) {
                BORROW_CHECK(CacheReleasedDC(0x4321u, LOWORD(child), dc_alias));
                BORROW_CHECK(FreeCachedDCs(0x4321u));
            }
            {
                HRGN clip = CreateRectRgn(0, 0, 8, 8);
                WORD region16 = mvdm_wow_gdi_handle_from_native(clip);
                DWORD flags = DCX_CACHE | DCX_INTERSECTRGN;
                WORD window16 = LOWORD(child);
                BORROW_CHECK(clip && region16);
                ZeroMemory(dc_frame + 42, sizeof(dc_frame) - 42);
                memcpy(dc_frame + 42, &flags, sizeof(flags));
                memcpy(dc_frame + 46, &region16, sizeof(region16));
                memcpy(dc_frame + 48, &window16, sizeof(window16));
                dc_alias = clip && region16 ? (WORD)WU32GetDCEx(dc_frame) : 0;
                dc = mvdm_wow_gdi_handle_to_native(dc_alias);
                BORROW_CHECK(dc_alias && dc != INVALID_HANDLE_VALUE &&
                    WindowFromDC(dc) == child);
                if (dc_alias) {
                    BORROW_CHECK(CacheReleasedDC(0x4321u, window16, dc_alias));
                    BORROW_CHECK(FreeCachedDCs(0x4321u));
                } else if (clip) {
                    /* Failed acquisition did not transfer region ownership. */
                    BORROW_CHECK(DeleteObject(clip));
                }
                if (region16) mvdm_wow_gdi_handle_retire(region16);
            }
            /* The original GetDC additionally reads the task's compatibility
             * flags through the project-owned WOW32Reserved TLS field. */
            {
                ULONG task_storage[32] = {0};
                POPENNT_SUPPORT_TEB thread_teb = opennt_support_current_teb();
                PVOID saved_task = thread_teb->WOW32Reserved;
                WORD window16 = LOWORD(child);
                ZeroMemory(dc_frame + 42, sizeof(dc_frame) - 42);
                memcpy(dc_frame + 42, &window16, sizeof(window16));
                thread_teb->WOW32Reserved = task_storage;
                dc_alias = (WORD)WU32GetDC(dc_frame);
                thread_teb->WOW32Reserved = saved_task;
                dc = mvdm_wow_gdi_handle_to_native(dc_alias);
                BORROW_CHECK(dc_alias && dc != INVALID_HANDLE_VALUE &&
                    WindowFromDC(dc) == child);
                if (dc_alias) {
                    BORROW_CHECK(CacheReleasedDC(0x4321u, LOWORD(child), dc_alias));
                    BORROW_CHECK(ReleaseCachedDCs(0x4321u, LOWORD(child), 0, NULL, 1));
                }
                task_storage[7] = 0x00000002u; /* WOWCF_UNIQUEHDCHWND */
                thread_teb->WOW32Reserved = task_storage;
                dc_alias = (WORD)WU32GetDC(dc_frame);
                thread_teb->WOW32Reserved = saved_task;
                BORROW_CHECK(dc_alias && (dc_alias & 1u));
                if (dc_alias) {
                    BORROW_CHECK(CacheReleasedDC(0x4321u, LOWORD(child), dc_alias));
                    BORROW_CHECK(ReleaseCachedDCs(0x4321u, LOWORD(child), 0, NULL, 1));
                }
                task_storage[7] = 0;
                task_storage[8] = 0x10000000u; /* WOWCFEX_FIXDCFONT4MENUSIZE */
                ZeroMemory(dc_frame + 42, sizeof(dc_frame) - 42);
                thread_teb->WOW32Reserved = task_storage;
                dc_alias = (WORD)WU32GetDC(dc_frame);
                thread_teb->WOW32Reserved = saved_task;
                BORROW_CHECK(dc_alias && task_storage[16] == dc_alias /* XP TD, production FE_SB adds three DWORDs */);
                if (dc_alias) {
                    BORROW_CHECK(CacheReleasedDC(0x4321u, 0, dc_alias));
                    BORROW_CHECK(ReleaseCachedDCs(0x4321u, 0, 0, NULL, 1));
                }
            }
            positions = BeginDeferWindowPos(1);
            if (positions) positions = wow_native_DeferWindowPos(positions,
                (HWND)(ULONG_PTR)LOWORD(child), (HWND)(ULONG_PTR)LOWORD(sibling),
                0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            BORROW_CHECK(positions && wow_native_EndDeferWindowPos(positions));
            BORROW_CHECK(GetWindow(sibling, GW_HWNDNEXT) == child);
        }
        if (held) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(held));
        if (parent) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(parent));
        if (child) BORROW_CHECK(wow_native_DestroyWindow(child));
        if (sibling) BORROW_CHECK(wow_native_DestroyWindow(sibling));
        if (first) BORROW_CHECK(wow_native_DestroyWindow(first));
        if (second) BORROW_CHECK(wow_native_DestroyWindow(second));
        fprintf(stderr, "WOW_GRAPH_NATIVE_MUTATION_CCPU errors=%u child_id=1 reparent=1 deferred_geometry=1\n",
            borrow_errors - before);
    }
    for (mode = 0; mode < 2; ++mode) {
        HWND window = CreateWindowExA(0, "STATIC", "S2 callback borrow",
            0, 20, 30, 180, 120, NULL, NULL, GetModuleHandle(NULL), NULL);
        wow_window_words_binding *borrow;
        const WW *held_words;
        ULONG held_backing;
        mvdm_softpc_wow_window_words_view held_view;
        WW words = {0};
        LONG result = 0x123456;
        ULONG free_before, free_after, largest;
        BOOL caught = FALSE;
        HMENU menu;
        words.hMod16 = 0x1234u; /* Target publication must replace this input. */
        if (!window) {
            BORROW_CHECK(UnhookWindowsHookEx(terminal));
            (void)wow_user_runtime_unbind(&runtime_binding);
            return 0;
        }
        BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_before, &largest) >= 0);
        menu = CreateMenu();
        BORROW_CHECK(menu && AppendMenuA(menu, MF_STRING, 17u, "Callback menu"));
        BORROW_CHECK(SetMenu(window, menu));
        BORROW_CHECK(wow_window_words_attach_target(window, &words, NULL, &target));
        borrow = wow_window_words_acquire(window);
        BORROW_CHECK(borrow != NULL);
        BORROW_CHECK(wow_window_words_publish_owner(window, borrow, &thread));
        /* Public USER return values cross a different boundary than original
         * HWND32 conversion. Verify the production runtime wrapper returns
         * only this exact live worker window, never a low-word collision. */
        BORROW_CHECK(wow_user_window_public_handle(
            (HWND)(ULONG_PTR)LOWORD(window)) == window);
        BORROW_CHECK(wow_user_window_public_handle(
            (HWND)(LONG_PTR)(SHORT)LOWORD(window)) == window);
        /* Menu and dialog ownership operations use the same worker-owned
         * identity, but deliberately do not inherit Clipboard's external
         * observation exception. */
        BORROW_CHECK(wow_user_window_owned_handle(
            (HWND)(ULONG_PTR)LOWORD(window), FALSE) == window);
        BORROW_CHECK(wow_user_window_owned_handle(
            (HWND)(LONG_PTR)(SHORT)LOWORD(window), FALSE) == window);
        BORROW_CHECK(wow_user_window_owned_handle(window, FALSE) == window);
        SetLastError(0);
        BORROW_CHECK(wow_user_window_owned_handle(
            (HWND)((ULONG_PTR)window ^ 0x10000u), FALSE) == NULL &&
            GetLastError() == ERROR_INVALID_PARAMETER);
        SetLastError(0);
        BORROW_CHECK(wow_user_window_public_handle(window) == NULL &&
            GetLastError() == ERROR_INVALID_PARAMETER);
        BORROW_CHECK(wow_user_window_public_guest_handle(window) ==
            (HWND)(ULONG_PTR)LOWORD(window));
        BORROW_CHECK(wow_user_window_public_guest_handle(
            (HWND)((ULONG_PTR)window ^ 0x10000u)) == NULL);
        {
            HWND observed = CreateWindowExA(0, "STATIC", "S3 observed public return",
                0, 30, 40, 160, 80, NULL, NULL, GetModuleHandle(NULL), NULL);
            BORROW_CHECK(observed && LOWORD(observed) != LOWORD(window));
            /* The normal public-result adapter must reuse the existing graph
             * observation mechanism for an unowned native window.  It may not
             * manufacture an owned table row, and it must reject the identity
             * after the observation is withdrawn. */
            BORROW_CHECK(wow_user_window_public_guest_handle(observed) ==
                (HWND)(ULONG_PTR)LOWORD(observed));
            BORROW_CHECK(wow_user_window_public_handle(
                (HWND)(ULONG_PTR)LOWORD(observed)) == observed);
            BORROW_CHECK(wow_user_window_owned_handle(
                (HWND)(ULONG_PTR)LOWORD(observed), FALSE) == NULL);
            BORROW_CHECK(IsWindow(observed) && DestroyWindow(observed));
            BORROW_CHECK(wow_user_window_refresh_payload(NULL,NULL,0));
            BORROW_CHECK(wow_user_window_public_guest_handle(observed) == NULL);
            BORROW_CHECK(wow_user_window_public_handle(
                (HWND)(ULONG_PTR)LOWORD(observed)) == NULL);
        }
        if (mode == 0) {
            wow_window_words_binding *retry_borrow;
            mvdm_softpc_wow_page_domain_leave_protected();
            BORROW_CHECK(!fixture_window_words_detach_if(window, borrow));
            retry_borrow = wow_window_words_acquire(window);
            BORROW_CHECK(retry_borrow == borrow);
            wow_window_words_release(retry_borrow);
            BORROW_CHECK(objects.entries[LOWORD(window)].bType == TYPE_WINDOW);
            BORROW_CHECK(mvdm_softpc_wow_page_domain_reenter_protected());
        }
        BORROW_CHECK(SetWindowLongA(window, GWL_WNDPROC, (LONG)entry) != 0);
        if (mode == 0) {
            /* Force only the graph owner lookup to fail. A zero native result
             * must not be evidence that the original callback ran. */
            callback_zero_count = 0;
            process.objects = NULL;
            SetLastError(0x1234);
            BORROW_CHECK(CallWindowProcA(entry,window, WM_APP + 70, 0, 0) == 0);
            BORROW_CHECK(GetLastError() == ERROR_INVALID_STATE);
            BORROW_CHECK(callback_zero_count == 0 && IsWindow(window));
            process.objects = &objects;
            BORROW_CHECK(CallWindowProcA(entry,window, WM_APP + 70, 0, 0) == 0);
            BORROW_CHECK(GetLastError() == 0x55bbu);
            BORROW_CHECK(callback_zero_count == 1 && IsWindow(window));
            BORROW_CHECK(CallWindowProcA(entry,(HWND)(ULONG_PTR)LOWORD(window),
                WM_APP+70,0,0)==0 && GetLastError()==0x55bbu);
            BORROW_CHECK(CallWindowProcA(entry,(HWND)(LONG_PTR)(SHORT)LOWORD(window),
                WM_APP+70,0,0)==0 && GetLastError()==0x55bbu);
            BORROW_CHECK(callback_zero_count==3 && IsWindow(window));
            fprintf(stderr,"WOW_IMMUTABLE_CARRIERS callbacks=%u full=1 zero16=1 signed16=1 live=%d\n",
                callback_zero_count,IsWindow(window));
        }
        held_words = wow_window_words_value(borrow);
        held_backing = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)window);
        BORROW_CHECK(held_words && held_backing);
        callback_backing = 0u;
        __try {
            BORROW_CHECK(wow_window_dispatch_immutable(window, WM_APP + 71 + mode,
                0, 0, &target, &result));
            BORROW_CHECK(mode == 0 && result == 0x55aa);
        } __except (GetExceptionCode() == 0xe0420057u ?
                EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
            caught = TRUE;
        }
        BORROW_CHECK(caught == (mode != 0));
        BORROW_CHECK(!IsWindow(window));
        BORROW_CHECK(!IsMenu(menu));
        BORROW_CHECK(objects.entries[LOWORD(window)].bType == TYPE_FREE);
        BORROW_CHECK(wow_user_window_public_handle(
            (HWND)(ULONG_PTR)LOWORD(window)) == NULL);
        BORROW_CHECK(wow_user_window_public_handle(
            (HWND)(LONG_PTR)(SHORT)LOWORD(window)) == NULL);
        BORROW_CHECK(wow_user_window_public_guest_handle(window) == NULL);
        BORROW_CHECK(fixture_callback_window() == 0u &&
            fixture_callback_token() == 0u);
        /* The caller's WW and explicit guest pins survive both callback exits. */
        BORROW_CHECK(held_words && wow_window_words_value(borrow) == held_words &&
            held_words->hMod16 == 0x5678u && callback_backing == held_backing);
        wow_window_words_release(borrow);
        BORROW_CHECK(held_backing &&
            mvdm_softpc_wow_page_domain_read_window_words_view(held_backing, &held_view) &&
            held_view.module16 == 0x5678u);
        if (held_backing) {
            BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(held_backing));
            BORROW_CHECK(!mvdm_softpc_wow_page_domain_read_window_words_view(held_backing, &held_view));
        }
        fprintf(stderr, "WOW_NESTED_FINAL_BORROW mode=%u errors=%u\n", mode, borrow_errors);
        /* Query the original allocator instead of attempting a double free.
         * Callback execution can also collect an older, deferred retired
         * backing: a larger free count is therefore valid.  A smaller count
         * would instead show that this callback leaked its guest backing. */
        BORROW_CHECK(callback_backing &&
            VdmQueryFreeVirtualMemory(&free_after, &largest) >= 0 &&
            free_after >= free_before);
        if (IsWindow(window)) DestroyWindow(window);
    }
    BORROW_CHECK(callback_module_queries == 2);
    {
        HWND window = CreateWindowExA(0, "STATIC", "Deferred terminal owner",
            WS_POPUP, 0, 0, 24, 24, NULL, NULL, GetModuleHandle(NULL), NULL);
        wow_window_words_binding *borrow;
        WW words = {0};
        ULONG before = 0, after = 0, largest;
        unsigned errors_before = borrow_errors;
        words.hMod16 = 0xcdefu;
        BORROW_CHECK(window != NULL);
        BORROW_CHECK(VdmQueryFreeVirtualMemory(&before, &largest) >= 0);
        BORROW_CHECK(wow_window_words_attach_target(window, &words, NULL, NULL));
        borrow = wow_window_words_acquire(window);
        BORROW_CHECK(borrow != NULL);
        BORROW_CHECK(wow_window_words_publish_owner(window, borrow, &thread));
        mvdm_softpc_wow_page_domain_leave_protected();
        BORROW_CHECK(!wow_window_words_terminal(window, borrow));
        BORROW_CHECK(GetPropW(window, L"NTVDM.WOW.WindowWords") == NULL);
        BORROW_CHECK(objects.entries[LOWORD(window)].bType == TYPE_WINDOW);
        SetLastError(0x1234u);
        BORROW_CHECK(!wow_window_words_collect_retired(&objects));
        BORROW_CHECK(GetLastError() == ERROR_INVALID_STATE);
        /* Drop the caller too: only the existing table now owns WW storage. */
        wow_window_words_release(borrow);
        BORROW_CHECK(DestroyWindow(window));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_reenter_protected());
        BORROW_CHECK(wow_window_words_collect_retired(&objects));
        BORROW_CHECK(objects.entries[LOWORD(window)].bType == TYPE_FREE);
        BORROW_CHECK(wow_window_words_collect_retired(&objects));
        BORROW_CHECK(VdmQueryFreeVirtualMemory(&after, &largest) >= 0 && after == before);
        fprintf(stderr, "WOW_TERMINAL_RETRY_CCPU errors=%u property_removed=1 table_retained=1 native_gone=1 released=1\n",
            borrow_errors - errors_before);
    }
    {
        HWND windows[2];
        wow_window_words_binding *bindings[2];
        WW words = {0};
        unsigned errors_before = borrow_errors, i, low, high;
        WORD saved_unique;
        DWORD low_error, high_error;
        for (i = 0; i < 2; ++i) {
            windows[i] = CreateWindowExA(0, "STATIC", "Two pending owners",
                WS_POPUP, 0, 0, 24, 24, NULL, NULL, GetModuleHandle(NULL), NULL);
            BORROW_CHECK(windows[i] != NULL);
            BORROW_CHECK(wow_window_words_attach_target(windows[i], &words, NULL, NULL));
            bindings[i] = wow_window_words_acquire(windows[i]);
            BORROW_CHECK(bindings[i] != NULL);
            BORROW_CHECK(wow_window_words_publish_owner(windows[i], bindings[i], &thread));
        }
        low = LOWORD(windows[0]) < LOWORD(windows[1]) ? 0u : 1u;
        high = 1u - low;
        mvdm_softpc_wow_page_domain_leave_protected();
        for (i = 0; i < 2; ++i) BORROW_CHECK(!wow_window_words_terminal(windows[i], bindings[i]));
        saved_unique = objects.entries[LOWORD(windows[low])].wUniq;
        objects.entries[LOWORD(windows[low])].wUniq ^= 1u;
        SetLastError(0x1234u);
        BORROW_CHECK(!wow_window_words_collect_retired(&objects));
        low_error = GetLastError();
        objects.entries[LOWORD(windows[low])].wUniq = saved_unique;
        saved_unique = objects.entries[LOWORD(windows[high])].wUniq;
        objects.entries[LOWORD(windows[high])].wUniq ^= 1u;
        SetLastError(0x1234u);
        BORROW_CHECK(!wow_window_words_collect_retired(&objects));
        high_error = GetLastError();
        objects.entries[LOWORD(windows[high])].wUniq = saved_unique;
        BORROW_CHECK(low_error == ERROR_NOT_FOUND && high_error == ERROR_INVALID_STATE);
        for (i = 0; i < 2; ++i) {
            wow_window_words_release(bindings[i]);
            BORROW_CHECK(DestroyWindow(windows[i]));
        }
        BORROW_CHECK(mvdm_softpc_wow_page_domain_reenter_protected());
        /* A failed earlier entry must not prevent a later entry from being
         * reclaimed, and its error must survive that successful cleanup. */
        saved_unique = objects.entries[LOWORD(windows[low])].wUniq;
        objects.entries[LOWORD(windows[low])].wUniq ^= 1u;
        SetLastError(0x1234u);
        BORROW_CHECK(!wow_window_words_collect_retired(&objects));
        low_error = GetLastError();
        BORROW_CHECK(low_error == ERROR_NOT_FOUND);
        BORROW_CHECK(objects.entries[LOWORD(windows[low])].bType == TYPE_WINDOW);
        BORROW_CHECK(objects.entries[LOWORD(windows[high])].bType == TYPE_FREE);
        objects.entries[LOWORD(windows[low])].wUniq = saved_unique;
        BORROW_CHECK(wow_window_words_collect_retired(&objects));
        for (i = 0; i < 2; ++i)
            BORROW_CHECK(objects.entries[LOWORD(windows[i])].bType == TYPE_FREE);
        fprintf(stderr, "WOW_TERMINAL_MULTI_ERROR errors=%u low=%lu high=%lu later_reclaimed=1\n",
            borrow_errors - errors_before, low_error, high_error);
    }
    BORROW_CHECK(wow_user_runtime_unbind(&runtime_binding));
    BORROW_CHECK(UnhookWindowsHookEx(terminal));
    fprintf(stderr, "WOW_WINDOW_BORROW_CCPU errors=%u normal=1 exception=1\n", borrow_errors);
    return borrow_errors == 0;
}

static DWORD WINAPI class_projection_version(HANDLE module)
{
    (void)module;
    return 0x030au;
}

static DWORD WINAPI class_projection_callback(HWND window, UINT message,
    UINT wp, LONG lp, DWORD procedure, PVOID words)
{
    (void)window; (void)message; (void)wp; (void)lp;
    (void)procedure; (void)words;
    BORROW_CHECK(FALSE); /* Register/query/unregister must not call a WNDPROC. */
    return 0;
}

static int verify_class_registration(ULONG teb)
{
    wow_class_lookup_context classes = {0};
    wow_task_order_thread thread = {0};
    wow_task_order_entry task = {0};
    wow_task_client_info class_info = {0,0x030a};
    wow_class_client_context context = {&classes,
        class_projection_version, class_projection_callback, &thread, NULL};
    WNDCLASSA wc = {0}, native_view;
    DWORD words[2] = {0x12345678u, 0x87654321u};
    unsigned mode, before = borrow_errors;
    classes.client_module = GetModuleHandleW(L"user32.dll");
    thread.ptdb = &task;
    task.hTaskWow = 0x4321u;
    wc.hInstance = (HINSTANCE)0x43211234u;
    wc.lpfnWndProc = (WNDPROC)(WOW_WINDOW_PROC_TAG | 0x01234567u);
    thread.pClientInfo = &class_info;
    wc.lpszClassName = "S2_CCPU_CLASS_COMMIT";
    for (mode = 0; mode < 2; ++mode) {
        wow_class_words_binding *binding;
        wow_class_lookup_entry *entry;
        ULONG free_before = 0, free_after = 0, largest = 0;
        ATOM atom;
        thread.TIF_flags = mode ? 0 : WOW_TASK_TIF_16BIT;
        wc.style = mode ? CS_GLOBALCLASS : 0;
        BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_before, &largest) >= 0);
        atom = wow_class_client_register_guest(&context, &wc, words);
        BORROW_CHECK(atom != 0);
        if (!atom) continue;
        binding = wow_class_words_acquire(&classes, atom, wc.hInstance);
        BORROW_CHECK(binding != NULL);
        entry = wow_class_words_entry(binding);
        BORROW_CHECK(entry != NULL);
        if (entry) {
            BORROW_CHECK(entry->hTaskWow == (mode ? 0u : task.hTaskWow));
            BORROW_CHECK(entry->adwWOW[0] == (mode ? 0u : words[0]) &&
                entry->adwWOW[1] == (mode ? 0u : words[1]));
        }
        wow_class_words_release(binding);
        BORROW_CHECK(wow_class_client_unregister(&context, wc.lpszClassName, wc.hInstance));
        BORROW_CHECK(!classes.pclsPrivateList && !classes.pclsPublicList);
        BORROW_CHECK(!GetClassInfoA(wc.hInstance, wc.lpszClassName, &native_view));
        BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_after, &largest) >= 0 &&
            free_after == free_before);
    }
    fprintf(stderr, "WOW_CLASS_COMMIT_CCPU errors=%u cases=2 original_words=1 original_task=1 released=1\n",
        borrow_errors - before);
    return borrow_errors == before;
}

static unsigned native_chain_calls;
static HWND vetoed_native;
static ATOM veto_native_atom;
static void verify_directory_name(HWND control, BOOL combo)
{
    char directory[MAX_PATH], path[MAX_PATH], actual[MAX_PATH + 3];
    char *leaf;
    UINT dir = combo ? CB_DIR : LB_DIR;
    UINT get = combo ? CB_GETLBTEXT : LB_GETTEXT;
    UINT reset = combo ? CB_RESETCONTENT : LB_RESETCONTENT;
    UINT count = combo ? CB_GETCOUNT : LB_GETCOUNT;
    DWORD length = GetTempPathA(MAX_PATH, directory);
    BOOL created = length && length < MAX_PATH &&
        GetTempFileNameA(directory, "WOB", 0, path);
    BORROW_CHECK(created);
    if (!created) return;
    __try {
        /* GetTempFileName guarantees a short leaf. Never assume an 8.3
         * alias exists on the test volume. */
        leaf = strrchr(path, '\\') + 1;
        BORROW_CHECK(SendMessageA(control, dir, 0, (LPARAM)path) == 0);
        BORROW_CHECK(SendMessageA(control, count, 0, 0) == 1);
        CharLowerBuffA(leaf, lstrlenA(leaf));
        BORROW_CHECK(SendMessageA(control, get, 0, (LPARAM)actual) == lstrlenA(leaf) &&
            !lstrcmpA(actual,leaf));
        SendMessageA(control,reset,0,0);
        {
            char cwd[MAX_PATH], selected[MAX_PATH];
            int id = GetDlgCtrlID(control);
            HWND parent = GetParent(control);
            DWORD n = GetCurrentDirectoryA(MAX_PATH, cwd);
            BORROW_CHECK(n && n < MAX_PATH);
            if (!n || n >= MAX_PATH) return;
            __try {
                char spec[MAX_PATH];
                lstrcpyA(spec,path);
                spec[lstrlenA(spec)-1]='?';
                BORROW_CHECK(combo ? wow_native_DlgDirListComboBoxA(parent,spec,id,0,0)
                    : wow_native_DlgDirListA(parent,spec,id,0,0));
                BORROW_CHECK(SendMessageA(control,count,0,0) == 1);
                BORROW_CHECK(SendMessageA(control,combo ? CB_SETCURSEL : LB_SETCURSEL,0,0)==0);
                selected[0] = 0;
                BORROW_CHECK(!(combo ? wow_native_DlgDirSelectComboBoxExA(parent,selected,MAX_PATH,id)
                    : wow_native_DlgDirSelectExA(parent,selected,MAX_PATH,id)));
                BORROW_CHECK(!lstrcmpA(selected,leaf));
                SendMessageA(control,reset,0,0);
            } __finally {
                BORROW_CHECK(SetCurrentDirectoryA(cwd));
            }
        }
        BORROW_CHECK(SendMessageA(control, count, 0, 0) == 0);
    } __finally {
        BORROW_CHECK(DeleteFileA(path));
    }
}

static BOOL selected_native_control(HWND window)
{
    DWORD saved=GetLastError();
    wow_window_words_binding *binding=wow_window_words_acquire(window);
    wow_cleanup_window *view=binding?wow_window_words_cleanup_value(binding):NULL;
    PWND state=binding?wow_window_words_client_state_value(binding):NULL;
    WNDPROC actual=(WNDPROC)GetWindowLongA(window,GWL_WNDPROC);
    WORD fnid=state?GETFNID(state):0;
    WCHAR classname[64] = {0};
    WNDPROC narrow, wide;
    BOOL matches;
    /* The original ComboListBox procedure uses LISTBOX state and message
     * rules (lb1.c), while retaining its distinct registered class entry. */
    if (fnid == FNID_LISTBOX && GetClassNameW(window, classname, ARRAYSIZE(classname)) &&
            lstrcmpiW(classname, L"ComboLBox") == 0) fnid = FNID_COMBOLISTBOX;
    narrow=state?wow_control_client_procedure(fnid,FALSE):NULL;
    wide=state?wow_control_client_procedure(fnid,TRUE):NULL;
    matches=view && !view->procedure_is_guest && actual &&
        actual==view->lpfnWndProc && (!(narrow || wide) || actual==narrow || actual==wide);
    if (!matches) {
        WCHAR classname[64] = {0};
        GetClassNameW(window, classname, ARRAYSIZE(classname));
        fprintf(stderr, "CONTROL_MISMATCH hwnd=%p class=%ls fnid=%x actual=%p view=%p guest=%d narrow=%p wide=%p\n",
            window, classname, state ? GETFNID(state) : 0, actual, view ? view->lpfnWndProc : NULL,
            view ? view->procedure_is_guest : -1, narrow, wide);
    }
    wow_window_words_release(binding);
    SetLastError(saved);
    return matches;
}
static LRESULT CALLBACK native_chain(HWND w, UINT m, WPARAM p, LPARAM l,
    UINT_PTR id, DWORD_PTR data)
{
    (void)data;
    if (m == WM_APP + 65) ++native_chain_calls;
    if (m == WM_NCDESTROY) RemoveWindowSubclass(w, native_chain, id);
    return DefSubclassProc(w, m, p, l);
}
static LRESULT CALLBACK veto_native_creation(int code, WPARAM wp, LPARAM lp)
{
    if (code == HCBT_CREATEWND && (!veto_native_atom ||
            (ATOM)GetClassLongA((HWND)wp, GCW_ATOM) == veto_native_atom)) {
        vetoed_native = (HWND)wp;
        BORROW_CHECK(selected_native_control((HWND)wp));
        return 1;
    }
    return CallNextHookEx(NULL, code, wp, lp);
}
static BOOL CALLBACK trace_reuse_owner(HWND window,LPARAM original)
{
    if(LOWORD((ULONG_PTR)window)==LOWORD(original)){
        char name[80]={0};GetClassNameA(window,name,sizeof(name));
        fprintf(stderr,"WOW_REUSE_SLOT_OWNER old=%08lx current=%p class=%s thread=%lu\n",
            (ULONG)original,window,name,GetWindowThreadProcessId(window,NULL));
    }
    return TRUE;
}
static BOOL CALLBACK trace_reuse_tree(HWND window,LPARAM original)
{trace_reuse_owner(window,original);EnumChildWindows(window,trace_reuse_owner,original);return TRUE;}

/* Native USER need not reuse one chosen dead slot. Re-arm the full observed
 * old generation after a miss; a pass still requires actual same-slot reuse
 * and every retained-generation assertion below, within the original bound. */
static BOOL rearm_observed_reuse_source(ULONG *full, ULONG *held, mvdm_softpc_wow_window_words_view *snapshot)
{
    HWND desktop = GetDesktopWindow(), old = NULL;
    BOOL result = FALSE;
    if (*held) {
        if (!mvdm_softpc_wow_page_domain_refresh_window((ULONG)desktop) ||
                !mvdm_softpc_wow_page_domain_release_window(*held)) return FALSE;
        *held = 0;
    }
    old = CreateWindowExA(0, "STATIC", "Rearmed observed reuse source", WS_POPUP,
        0, 0, 24, 24, NULL, NULL, GetModuleHandle(NULL), NULL);
    if (!old) return FALSE;
    *full = (ULONG)(ULONG_PTR)old;
    if (!mvdm_softpc_wow_page_domain_refresh_window((ULONG)old)) goto done;
    *held = mvdm_softpc_wow_page_domain_borrow_window(*full);
    if (!*held || !mvdm_softpc_wow_page_domain_read_window_words_view(*held, snapshot)) goto done;
    result = TRUE;
done:
    if (!DestroyWindow(old)) result = FALSE;
    return result;
}
static LRESULT CALLBACK managed_reuse_reservation(int code, WPARAM wp, LPARAM lp)
{
    return CallNextHookEx(NULL, code, wp, lp);
}
#include "compat/include/host_context.h"
typedef struct retained_text_reader {
    compat_host_context *host;
    HWND window;
    HANDLE ready, resume;
    BOOL entered, retained, left;
    WCHAR expected[64];
} retained_text_reader;

static DWORD WINAPI retain_text_on_other_thread(void *parameter)
{
    retained_text_reader *test = parameter;
    wow_user_borrow_scope scope = {0};
    BOOL bound = compat_host_thread_bind(test->host,
        COMPAT_HOST_THREAD_UNSPECIFIED, "retained-window-name");
    if (bound) {
        test->entered = wow_user_borrow_enter(&scope);
        if (test->entered) {
            wow_window_words_binding *binding = wow_user_borrow_enrolled_window(test->window);
            PWND state = binding ? wow_window_words_client_state_value(binding) : NULL;
            test->retained = state != NULL;
        }
    }
    SetEvent(test->ready);
    WaitForSingleObject(test->resume, 30000);
    if (test->entered) test->left = wow_user_borrow_leave(&scope);
    if (bound) compat_host_thread_unbind(test->host);
    return 0;
}

static void verify_retained_window_name(HWND window)
{
    retained_text_reader test = {0};
    HANDLE thread = NULL;
    DWORD ready, finished;
    unsigned before = borrow_errors;
    test.host = compat_host_context_current();
    test.window = window;
    test.ready = CreateEventW(NULL, TRUE, FALSE, NULL);
    test.resume = CreateEventW(NULL, TRUE, FALSE, NULL);
    BORROW_CHECK(test.ready && test.resume);
    if (!test.ready || !test.resume) goto done;
    thread = CreateThread(NULL, 0, retain_text_on_other_thread, &test, 0, NULL);
    BORROW_CHECK(thread != NULL);
    if (!thread) goto done;
    ready = WaitForSingleObject(test.ready, 10000);
    BORROW_CHECK(ready == WAIT_OBJECT_0 && test.retained);
    if (ready == WAIT_OBJECT_0 && test.retained) {
        wow_window_words_binding *binding = wow_window_words_acquire(window);
        PWND state = binding ? wow_window_words_client_state_value(binding) : NULL;
        (void)wow_native_GetParent(window);
        WCHAR text[64];
        BORROW_CHECK(state && GetWindowTextW(window, test.expected, ARRAYSIZE(test.expected)) > 0);
        BORROW_CHECK(wow_native_SendMessageA(window, WM_SETTEXT, 0, (LPARAM)"Replacement while retained"));
        BORROW_CHECK(state && wow_window_words_client_state_value(binding) == state);
        BORROW_CHECK(GetWindowTextW(window, text, ARRAYSIZE(text)) > 0 && !lstrcmpW(text, L"Replacement while retained"));
        if (binding) wow_window_words_release(binding);
    }
    SetEvent(test.resume);
    finished = WaitForSingleObject(thread, 10000);
    BORROW_CHECK(finished == WAIT_OBJECT_0 && test.left);
    if (finished != WAIT_OBJECT_0)
        RaiseFailFastException(NULL, NULL, 0); /* Never return past live stack state. */
    if (test.retained)
        BORROW_CHECK(SetWindowTextW(window, test.expected));
done:
    if (thread) CloseHandle(thread);
    if (test.ready) CloseHandle(test.ready);
    if (test.resume) CloseHandle(test.resume);
    fprintf(stderr, "WOW_RETAINED_WINDOW_NAME errors=%u unchanged=1 cross_thread=1 released=1\n",
        borrow_errors - before);
}

static void verify_managed_slot_reuse(wow_task_order_thread *thread)
{
    wow_user_object_table *objects = thread->ppi->objects;
    wow_standard_class_view descriptor;
    CREATESTRUCTA request = {0};
    WW words = {0};
    unsigned mode, before = borrow_errors;
    /* The caller's actual test window keeps native GUI/IME lifetime open.
     * create_bound allocates a CBT Hook before its HWND; free a same-role
     * Hook last so it does not consume the chosen old window slot. This is
     * fixture setup only; real HWND-generation reuse remains mandatory. */
    BORROW_CHECK(wow_standard_class_describe("BUTTON", &descriptor));
    request.lpszClass = "BUTTON"; request.lpszName = "Managed reuse";
    request.hInstance = GetModuleHandle(NULL); request.style = WS_POPUP;
    request.cx = 24; request.cy = 24;
    words.hMod16 = 0x2468u;
    for (mode = 0; mode < 2; ++mode) {
        HWND old = NULL, window = NULL, desktop = GetDesktopWindow();
        ULONG old_full = 0, full = 0, held = 0, fresh = 0;
        mvdm_softpc_wow_window_words_view actual, before_view, publication = {0};
        publication.module16 = words.hMod16;
        ULONG retired = 0;
        ULONG dc_original = 0;
        WORD dc_alias = 0;
        fixture_dc_cache *dc_entry = NULL;
        unsigned attempts = 0;
        ULONGLONG started;
        HHOOK reservation = mode ? NULL : SetWindowsHookExA(WH_CBT,
            managed_reuse_reservation, NULL, GetCurrentThreadId());
        BORROW_CHECK(mode || reservation != NULL);
        if (!mode && !reservation) continue;
        old = CreateWindowExA(0, "STATIC", "Observed before creation", WS_POPUP,
            0, 0, 24, 24, NULL, NULL, GetModuleHandle(NULL), NULL);
        BORROW_CHECK(old != NULL);
        if (!old) { UnhookWindowsHookEx(reservation); continue; }
        old_full = (ULONG)(ULONG_PTR)old;
        BORROW_CHECK(mvdm_softpc_wow_page_domain_refresh_window((ULONG)old));
        held = mvdm_softpc_wow_page_domain_borrow_window(old_full);
        BORROW_CHECK(held != 0);
        if (!held) { DestroyWindow(old); UnhookWindowsHookEx(reservation); continue; }
        if (mode) {
            HDC dc = GetDC(old);
            BORROW_CHECK(hWOWHeapSmall || CreateSmallHeap());
            dc_alias = mvdm_wow_gdi_handle_from_native(dc);
            BORROW_CHECK(dc && dc_alias && hWOWHeapSmall);
            if (dc && dc_alias && hWOWHeapSmall) {
                dc_original = old_full;
                BORROW_CHECK(StoreDC(0x4321u, LOWORD(old_full), dc_alias));
                BORROW_CHECK(CacheReleasedDC(0x4321u, LOWORD(old_full), dc_alias));
                for (dc_entry = lpDCCache; dc_entry && dc_entry->dc != dc_alias;
                        dc_entry = dc_entry->next) {}
                BORROW_CHECK(dc_entry && dc_entry->native_window == (HWND)(INT_PTR)(SHORT)LOWORD(old));
            }
        }
        BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(held, &before_view));
        BORROW_CHECK(DestroyWindow(old));
        if (reservation) BORROW_CHECK(UnhookWindowsHookEx(reservation));
        reservation = NULL;
        started = GetTickCount64();
        while (attempts < 131072u && GetTickCount64() - started < 15000u) {
            ++attempts;
            window = mode ? CreateWindowExA(0, "STATIC", "Null class carrier", WS_POPUP,
                0, 0, 24, 24, NULL, NULL, GetModuleHandle(NULL), NULL) :
                fixture_window_create_boundA(thread, descriptor.atom, &request, &words, NULL);
            if (!window) break;
            full = (ULONG)(ULONG_PTR)window;
            if(attempts==1 && LOWORD(full)!=LOWORD(old_full))
                EnumDesktopWindows(GetThreadDesktop(GetCurrentThreadId()),trace_reuse_tree,old_full);
            if (LOWORD(full) == LOWORD(old_full) && full != old_full) break;
            BORROW_CHECK(DestroyWindow(window)); window = NULL;
            reservation = mode ? NULL : SetWindowsHookExA(WH_CBT,
                managed_reuse_reservation, NULL, GetCurrentThreadId());
            if ((!mode && !reservation) || !rearm_observed_reuse_source(&old_full, &held, &before_view)) {
                BORROW_CHECK(FALSE); break;
            }
            if (reservation) BORROW_CHECK(UnhookWindowsHookEx(reservation));
            reservation = NULL;
        }
        BORROW_CHECK(window && LOWORD(full) == LOWORD(old_full) && full != old_full);
        if (mode && dc_original) {
            BORROW_CHECK(old_full == dc_original && window &&
                LOWORD(full) == LOWORD(dc_original) && full != dc_original);
            BORROW_CHECK(dc_entry && dc_entry->native_window == (HWND)(INT_PTR)(SHORT)LOWORD(dc_original));
            BORROW_CHECK(ReleaseCachedDCs(0x4321u, LOWORD(dc_original), 0, NULL, 1));
            /* XP ReleaseCachedDCs clears flState and the pending count even
             * when the old HWND has gone. It does not retire a host alias;
             * this fixture owns the alias it explicitly allocated above. */
            BORROW_CHECK(!iReleasedDCs && IsWindow(window) && dc_entry->state == 0);
            mvdm_wow_gdi_handle_retire(dc_alias);
            BORROW_CHECK(mvdm_wow_gdi_handle_to_native(dc_alias) == INVALID_HANDLE_VALUE);
        }
        if (window && LOWORD(full) == LOWORD(old_full) && full != old_full) {
            /* Dialog roots reach this same producer with no CLS. This mode
             * tests that storage contract, not a guest dialog implementation. */
            if (mode) BORROW_CHECK(mvdm_softpc_wow_page_domain_publish_handle(
                full, &publication));
            else BORROW_CHECK(objects->windows[LOWORD(full)] == window &&
                objects->entries[LOWORD(full)].bType == TYPE_WINDOW);
            fresh = mvdm_softpc_wow_page_domain_borrow_window(full);
            BORROW_CHECK(fresh && fresh != held);
            BORROW_CHECK(wow_user_full_handle(objects, LOWORD(full)) == full);
            BORROW_CHECK(!mvdm_softpc_wow_page_domain_borrow_window(old_full));
            BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(held, &actual) &&
                memcmp(&actual, &before_view, sizeof(actual)) == 0);
            BORROW_CHECK(fresh && mvdm_softpc_wow_page_domain_read_window_words_view(fresh, &actual) &&
                actual.module16 == (mode ? words.hMod16 : 0));
            if (!mode) {
                wow_user_borrow_scope identity_scope = {0};
                BOOL entered = wow_user_borrow_enter(&identity_scope);
                BORROW_CHECK(entered);
                if (entered) {
                    PWND live = wow_user_borrow_window_state(window);
                    BORROW_CHECK(live != NULL);
                    SetLastError(0x4321);
                    BORROW_CHECK(wow_window_client_validate_window(window) == live);
                    BORROW_CHECK(wow_window_client_validate_window(
                        (HWND)(ULONG_PTR)LOWORD(full)) == live);
                    BORROW_CHECK(wow_window_client_validate_window(
                        (HWND)(ULONG_PTR)(0xffff0000u | LOWORD(full))) == live);
                    BORROW_CHECK(!wow_window_client_validate_window(
                        (HWND)(ULONG_PTR)old_full));
                    BORROW_CHECK(GetLastError() == ERROR_INVALID_WINDOW_HANDLE);
                    BORROW_CHECK(wow_user_borrow_leave(&identity_scope));
                }
            }
            /* An existing managed/null-class publication is not replaceable
             * merely because the caller presents a different generation. */
            BORROW_CHECK(!mvdm_softpc_wow_page_domain_publish_handle(full, NULL));
            if (mode) {
                BORROW_CHECK(mvdm_softpc_wow_page_domain_retire_handle(LOWORD(full), &retired));
                if (retired) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_retained_window(retired));
            }
        }
        if (reservation) BORROW_CHECK(UnhookWindowsHookEx(reservation));
        if (window) BORROW_CHECK(DestroyWindow(window));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_refresh_window((ULONG)desktop));
        if (fresh) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(fresh));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(held));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_read_window_words_view(held, &actual));
        if (fresh) BORROW_CHECK(!mvdm_softpc_wow_page_domain_read_window_words_view(fresh, &actual));
        fprintf(stderr, "WOW_MANAGED_REUSE_CASE mode=%u attempts=%u old=%08lx new=%08lx\n",
            mode, attempts, old_full, full);
    }
    fprintf(stderr, "WOW_MANAGED_SLOT_REUSE_CCPU errors=%u creation=1 null_class=1 retained=1 released=1\n",
        borrow_errors - before);
}

static unsigned terminal_dialog_callbacks;
static unsigned modal_dialog_calls;
#if defined(WOW_ORIGINAL_MODAL_FIXTURE) && !defined(WOW_REAL_DIALOG_LIFECYCLE_FIXTURE)
static HWND modal_vetoed_window;
static DLGTEMPLATE *nested_hook_template;
static unsigned nested_hook_calls;
static INT_PTR CALLBACK nested_hook_dialog(HWND window, UINT message, WPARAM wp, LPARAM lp)
{
    (void)wp; (void)lp;
    if (message == WM_INITDIALOG) {
        BORROW_CHECK(SetTimer(window, 2, 10, NULL) != 0);
        return TRUE;
    }
    if (message == WM_TIMER) {
        BORROW_CHECK(KillTimer(window, 2));
        BORROW_CHECK(wow_user_end_dialog(window, 52));
        return TRUE;
    }
    return FALSE;
}
static LRESULT CALLBACK modal_nested_hook(int code, WPARAM wp, LPARAM lp)
{
    if (code == HCBT_CREATEWND && nested_hook_calls == 0) {
        wow_user_runtime_thread *runtime = wow_user_runtime_current();
        INT_PTR result;
        ++nested_hook_calls;
        BORROW_CHECK(runtime && !runtime->exclusive_held);
        result = wow_user_dialog_box_indirect_param(GetModuleHandleW(NULL),
            nested_hook_template, NULL, nested_hook_dialog, 0, SCDLG_ANSI);
        BORROW_CHECK(result == 52 && runtime && !runtime->exclusive_held);
    }
    return CallNextHookEx(NULL, code, wp, lp);
}
static LRESULT CALLBACK modal_veto_hook(int code, WPARAM wp, LPARAM lp)
{
    if (code == HCBT_CREATEWND && !modal_vetoed_window) {
        modal_vetoed_window = (HWND)wp;
        return 1;
    }
    return CallNextHookEx(NULL, code, wp, lp);
}
#endif
static wow_window_words_binding *modal_retained;
static unsigned modal_handle_form;
static INT_PTR CALLBACK original_modal_witness(HWND window,UINT message,
    WPARAM wp,LPARAM lp)
{
    (void)wp;(void)lp;
    if(message==WM_INITDIALOG){
        PWND state;
        fprintf(stderr,"WOW_MODAL_STAGE init hwnd=%p\n",window);
        ++modal_dialog_calls;
        modal_retained=wow_window_words_acquire(window);
        state=wow_window_words_client_state_value(modal_retained);
        BORROW_CHECK(state && GETFNID(state)==FNID_DIALOG &&
            TestWF(state,WFDIALOGWINDOW) && GetWindowLongPtrA(window,DWLP_DLGPROC));
        BORROW_CHECK(SetTimer(window,1,10,NULL)!=0);
        return TRUE;
    }
    if(message==WM_TIMER){
        fprintf(stderr,"WOW_MODAL_STAGE timer hwnd=%p\n",window);
        BORROW_CHECK(KillTimer(window,1));
        HWND carrier=modal_handle_form==1?(HWND)(ULONG_PTR)LOWORD(window):
            modal_handle_form==2?(HWND)(LONG_PTR)(SHORT)LOWORD(window):window;
        BORROW_CHECK(wow_user_end_dialog(carrier,49));
        return TRUE;
    }
    return FALSE;
}
static INT_PTR CALLBACK terminal_dialog_witness(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    UNREFERENCED_PARAMETER(window);
    UNREFERENCED_PARAMETER(wp);
    UNREFERENCED_PARAMETER(lp);
    if (message == WM_DESTROY || message == WM_NCDESTROY)
        ++terminal_dialog_callbacks;
    return FALSE;
}

static VOID WINAPI modal_task_ended(void) { BORROW_CHECK(FALSE); }
#ifdef WOW_REAL_DIALOG_LIFECYCLE_FIXTURE
#include "wow_dialog_real_lifecycle.h"
#endif
#ifdef WOW_TERMINAL_SCHEDULE_FIXTURE
#include "wow_terminal_schedule_witness.h"
#endif
static void verify_original_modal_task(void)
{
    wow_user_runtime runtime=WOW_USER_RUNTIME_INITIALIZER;
    wow_user_runtime_thread binding={0};
    wow_user_task_lifecycle *lifecycle;
    PFNWOWHANDLERSIN inputs=*wow_user_registered_callbacks();
    PFNWOWHANDLERSOUT outputs={0};
    DWORD resource[32]={0};DLGTEMPLATE *dialog=(DLGTEMPLATE *)resource;
    HANDLE wake=CreateEventW(NULL,FALSE,FALSE,NULL);
    unsigned before=borrow_errors,encoding,carrier;
    /* Modal Peek/Wait require InitTask's actual host_context/owner, not just
     * the controlled task words used by the native creation-only matrix. */
    BORROW_CHECK(wake && wow_user_runtime_initialize(&runtime));
    fprintf(stderr,"WOW_MODAL_STAGE runtime\n");
    BORROW_CHECK(wow_user_runtime_bind(&binding,&runtime,NULL,NULL));
    /* The original modal queue calls the registered bridge. Its owner must
     * be that bridge's lifecycle, not an unrelated directly-created model. */
    inputs.pfnLocalAlloc=W32LocalAlloc;inputs.pfnLocalReAlloc=W32LocalReAlloc;
    inputs.pfnLocalLock=W32LocalLock;inputs.pfnLocalUnlock=W32LocalUnlock;
    inputs.pfnLocalSize=W32LocalSize;inputs.pfnLocalFree=W32LocalFree;
    inputs.pfnGetExpWinVer=W32GetExpWinVer;
    inputs.pfn16GlobalAlloc=W32GlobalAlloc16;inputs.pfn16GlobalFree=W32GlobalFree16;
    inputs.pfnEmptyCB=W32EmptyClipboard;inputs.pfnWowEditNextWord=W32EditNextWord;
    inputs.pfnWowWndProcEx=destroy_in_callback;
    BORROW_CHECK(UserRegisterWowHandlers(&inputs,&outputs) == 0 && outputs.pfnWowGetDefWindowProcBits);
    BORROW_CHECK(outputs.pfnRegisterUserHungAppHandlers(modal_task_ended,wake));
    lifecycle=runtime.lifecycle;
    BORROW_CHECK(lifecycle && lifecycle->initialized);
    fprintf(stderr,"WOW_MODAL_STAGE registered\n");
#ifdef WOW_INITIAL_PUBLICATION_FIXTURE
    {
        /* This is W32Thread's actual output boundary: InitTask must leave a
         * task-visible base view before guest execution can make its first
         * direct USER16 query.  Do not manufacture a native window here:
         * original xxxInitTask does not own or publish arbitrary host windows;
         * their external graph path is covered by window-borrow separately. */
        BORROW_CHECK(outputs.pfnInitTask(0x0400,0, 0, "INITIAL.EXE", NULL,0x80004323u,0,0x6a77u,
            0,0,200,100));
        BORROW_CHECK(initial_publication_notifications == 1u);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_window_handle(
            LOWORD(GetDesktopWindow())) == (ULONG)(ULONG_PTR)GetDesktopWindow());
        fprintf(stderr,"WOW_INITIAL_TASK_PUBLICATION_CCPU errors=%u desktop=1 task_base=1\n",
            borrow_errors-before);
        BORROW_CHECK(outputs.pfnWOWCleanup((HANDLE)0x4323,0x4323));
        BORROW_CHECK(wow_user_task_lifecycle_unbind(&binding));
        BORROW_CHECK(wow_user_task_lifecycle_dispose(lifecycle));
        BORROW_CHECK(CloseHandle(wake));
        return;
    }
#endif
    /* Launcher metadata is outside this native-only modal row. Enter the
     * actual registered owner's original InitTask without inventing a launch. */
    BORROW_CHECK(wow_user_task_lifecycle_init(lifecycle,0x0400, 0, 0,"MODAL.EXE", NULL, 0x80000000u | (0x4323),0,0,0,0,200,100));
    {
        unsigned mode, before = borrow_errors;
        for (mode = 0; mode < 3; ++mode) {
            HMENU old_menu = wow_menu_native_CreateMenu(), fresh;
            HWND window = CreateWindowExA(0, "STATIC", "Menu terminal return",
                WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, NULL, old_menu,
                GetModuleHandleA(NULL), NULL);
            WW words = {0};
            wow_window_words_binding *wb;
            wow_user_native_call outer = {0};
            BORROW_CHECK(old_menu && window && wow_window_words_attach_target(window, &words, NULL, NULL));
            wb = wow_window_words_acquire(window);
            BORROW_CHECK(wb && wow_window_words_publish_owner(window, wb, binding.thread));
            wow_window_words_release(wb);
            BORROW_CHECK(GetMenu(window) == old_menu);
            BORROW_CHECK(wow_user_native_call_begin(&outer, NULL));
            if (!mode) BORROW_CHECK(wow_native_DestroyWindow(window));
            else if (mode == 1) (void)wow_native_DefWindowProcA(window, WM_CLOSE, 0, 0);
            else {
                MSG close_message = {0};
                close_message.hwnd = window; close_message.message = WM_CLOSE;
                (void)wow_native_DispatchMessageA(&close_message);
            }
            BORROW_CHECK(!IsWindow(window) && !IsMenu(old_menu));
            /* Identity retirement must complete before a suspended outer
             * call returns. Slot reuse need not be forced by the OS allocator. */
            BORROW_CHECK(binding.thread->ppi->objects->entries[LOWORD(old_menu)].bType == TYPE_FREE);
            fresh = CreateMenu();
            BORROW_CHECK(fresh && !wow_menu_client_full_handle(binding.thread->ppi->objects, fresh));
            if (fresh) BORROW_CHECK(wow_menu_native_DestroyMenu(fresh));
            BORROW_CHECK(wow_user_native_call_end(&outer));
        }
        fprintf(stderr, "WOW_MENU_TERMINAL_RETURN errors=%u explicit=1 default=1 dispatch=1 nested=1\n",
            borrow_errors - before);
    }
#ifdef WOW_TERMINAL_SCHEDULE_FIXTURE
    verify_terminal_schedule(&binding);
#endif
    {
        HWND w=CreateWindowExW(0,L"STATIC",L"",0,0,0,1,1,NULL,NULL,GetModuleHandleW(NULL),NULL);
        WW words={0};wow_window_words_binding *b;
        DWORD flags=binding.thread->TIF_flags;
        unsigned before=borrow_errors;
        BORROW_CHECK(w && wow_window_words_attach_target(w,&words, NULL, NULL));
        b=wow_window_words_acquire(w);
        binding.thread->TIF_flags|=WOW_TASK_TIF_INCLEANUP;
        BORROW_CHECK(!binding.resource_cleanup_live && b);
        BORROW_CHECK(wow_window_words_terminal(w,b));
        binding.thread->TIF_flags=flags;
        wow_window_words_release(b);
        BORROW_CHECK(DestroyWindow(w));
        fprintf(stderr,"WOW_TERMINAL_METADATA_ONLY errors=%u task_cleanup_closed=1 retired=1\n",borrow_errors-before);
    }
    {
        HWND window = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 1, 1,
            NULL, NULL, GetModuleHandleW(NULL), NULL);
        WW words = {0};
        wow_window_words_binding *retained;
        DWORD flags = binding.thread->TIF_flags;
        BOOL again;
        unsigned before_retirement = borrow_errors;
        BORROW_CHECK(window && wow_window_words_attach_target(window, &words, NULL, NULL));
        retained = wow_window_words_acquire(window);
        BORROW_CHECK(retained && wow_window_words_publish_owner(window,
            retained, binding.thread));
        BORROW_CHECK(wow_window_words_terminal(window, retained));
        BORROW_CHECK(GetPropW(window, L"NTVDM.WOW.WindowWords") == NULL);
        /* Nested native destruction/creation rollback can retain the old
         * binding after retirement. Repeating completed cleanup must not
         * require entry into a task whose cleanup admission has closed. */
        binding.thread->TIF_flags |= WOW_TASK_TIF_INCLEANUP;
        BORROW_CHECK(!binding.resource_cleanup_live);
        SetLastError(0x47311u);
        again = wow_window_words_terminal(window, retained);
        BORROW_CHECK(again && GetLastError() == 0x47311u);
        binding.thread->TIF_flags = flags;
        wow_window_words_release(retained);
        BORROW_CHECK(DestroyWindow(window));
        fprintf(stderr, "WOW_TERMINAL_RETIRED_NOOP errors=%u accepted=%u cleanup_scope_closed=1\n",
            borrow_errors - before_retirement, again);
    }
    {
        wow_task_order_thread second = {0};
        wow_task_client_info client = {0};
        ULONG teb = fixture_page_guest_teb();
        unsigned before_context = borrow_errors;
        /* Controlled second client view, not a second registered task or
         * scheduler witness. Exercise the actual production host operation
         * against the CCPU projection; original scheduling is tested apart. */
        client.dwExpWinVer = 0x030au;
        second.ppi = binding.thread->ppi;
        second.pClientInfo = &client;
        BORROW_CHECK(binding.thread->pClientInfo->dwExpWinVer == 0x0400u &&
            c_sas_dw_at(teb + 0x50u) == 0x0400u);
        BORROW_CHECK(wow_user_runtime_enter(&binding));
        binding.thread->host->client_context(binding.thread, &second);
        BORROW_CHECK(c_sas_dw_at(teb + 0x50u) == 0x030au);
        binding.thread->host->client_context(&second, binding.thread);
        BORROW_CHECK(c_sas_dw_at(teb + 0x50u) == 0x0400u);
        BORROW_CHECK(wow_user_runtime_leave(&binding));
        fprintf(stderr,"WOW_CLIENT_CONTEXT_BINDING_CCPU errors=%u production_op=1 controlled_views=2 scheduling=separate\n",
            borrow_errors - before_context);
    }
    fprintf(stderr,"WOW_MODAL_STAGE admitted\n");
#ifdef WOW_REAL_DIALOG_LIFECYCLE_FIXTURE
    verify_real_dialog_lifecycle(lifecycle);
#else
    dialog->style=WS_POPUP|WS_CAPTION|DS_MODALFRAME;dialog->cx=100;dialog->cy=40;
#ifdef WOW_ORIGINAL_MODAL_FIXTURE
    {
        HHOOK hook;
        INT_PTR outer;
        unsigned nested_before = borrow_errors, calls = modal_dialog_calls;
        nested_hook_template = dialog;
        nested_hook_calls = 0;
        modal_retained = NULL;
        modal_handle_form = 0;
        hook = SetWindowsHookExA(WH_CBT, modal_nested_hook, NULL, GetCurrentThreadId());
        BORROW_CHECK(hook != NULL);
        outer = wow_user_dialog_box_indirect_param(GetModuleHandleW(NULL), dialog,
            NULL, original_modal_witness, 0, SCDLG_ANSI);
        BORROW_CHECK(UnhookWindowsHookEx(hook));
        BORROW_CHECK(outer == 49 && nested_hook_calls == 1 &&
            modal_dialog_calls == calls + 1 && modal_retained);
        if (modal_retained) { wow_window_words_release(modal_retained); modal_retained = NULL; }
        BORROW_CHECK(binding.thread->ppi->pwpi->CSOwningThread == binding.thread &&
            !binding.exclusive_held);
        fprintf(stderr, "WOW_REAL_MODAL_NESTED_HOOK errors=%u outer=49 inner=52 owner=1\n",
            borrow_errors-nested_before);
    }
    {
        HHOOK hook;
        INT_PTR failed;
        unsigned calls = modal_dialog_calls, veto_before = borrow_errors;
        wow_window_words_binding *stale;
        modal_vetoed_window = NULL;
        hook = SetWindowsHookExA(WH_CBT, modal_veto_hook, NULL, GetCurrentThreadId());
        BORROW_CHECK(hook != NULL);
        failed = wow_user_dialog_box_indirect_param(GetModuleHandleW(NULL), dialog,
            NULL, original_modal_witness, 0, SCDLG_ANSI);
        BORROW_CHECK(UnhookWindowsHookEx(hook));
        BORROW_CHECK(failed == -1 && modal_vetoed_window &&
            !IsWindow(modal_vetoed_window) && modal_dialog_calls == calls);
        stale = wow_window_words_acquire(modal_vetoed_window);
        BORROW_CHECK(stale == NULL);
        if (stale) wow_window_words_release(stale);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_window_handle(
            LOWORD(modal_vetoed_window)) != (ULONG)(ULONG_PTR)modal_vetoed_window);
        BORROW_CHECK(binding.thread->ppi->pwpi->CSOwningThread == binding.thread &&
            !binding.exclusive_held);
        fprintf(stderr, "WOW_REAL_MODAL_VETO errors=%u failed=%ld callback=0 owner=1 retired=1\n",
            borrow_errors-veto_before, (LONG)failed);
    }
#endif
    for(encoding=0;encoding<2;++encoding)for(carrier=0;carrier<3;++carrier){
        INT_PTR result;PWND state;unsigned calls=modal_dialog_calls;
        modal_retained=NULL;
        modal_handle_form=carrier;
        fprintf(stderr,"WOW_MODAL_STAGE enter encoding=%u\n",encoding);
        result=wow_user_dialog_box_indirect_param(GetModuleHandleW(NULL),dialog,NULL,
            original_modal_witness,0,encoding?0:SCDLG_ANSI);
        fprintf(stderr,"WOW_MODAL_STAGE returned result=%ld error=%lu\n",(LONG)result,GetLastError());
        BORROW_CHECK(result==49 && modal_dialog_calls==calls+1 && modal_retained);
        state=wow_window_words_client_state_value(modal_retained);
        BORROW_CHECK(state && (state->fnid&FNID_CLEANEDUP_BIT) &&
            TestWF(state,WFDESTROYED) && !TestWF(state,WFDIALOGWINDOW) &&
            !IsWindow(state->head.h));
        wow_window_words_release(modal_retained);modal_retained=NULL;
    }
#endif
    BORROW_CHECK(outputs.pfnWOWCleanup((HANDLE)0x4323,0x4323));
    BORROW_CHECK(wow_user_task_lifecycle_unbind(&binding));
    BORROW_CHECK(wow_user_task_lifecycle_dispose(lifecycle));
    BORROW_CHECK(CloseHandle(wake));
#ifndef WOW_REAL_DIALOG_LIFECYCLE_FIXTURE
    fprintf(stderr,"WOW_ORIGINAL_MODAL_CARRIERS errors=%u full=1 zero16=1 signed16=1 original_end=1\n",borrow_errors-before);
    fprintf(stderr,"WOW_ORIGINAL_MODAL_CCPU errors=%u modes=1 aw=2 returned=49 dialog_retired=1\n",
        borrow_errors-before);
#else
    (void)before;(void)encoding;(void)carrier;
#endif
}

static void verify_native_class_creation(wow_class_lookup_context *classes, ULONG teb)
{
    static wow_user_object_table objects;
    wow_user_task_lifecycle native_owner = {0};
    wow_user_runtime runtime = WOW_USER_RUNTIME_INITIALIZER;
    wow_user_runtime_thread binding = {0};
    wow_task_order_entry task = {0};
    wow_task_order_state task_state = {0};
    wow_task_client_info client = {0};
    wow_class_client_context class_client = {0};
    PFNWOWHANDLERSIN callbacks = *wow_user_registered_callbacks();
    PFNWOWHANDLERSIN saved_callbacks = callbacks;
    PFNWOWHANDLERSOUT outputs = {0};
    wow_task_order_thread thread = {0};
    wow_standard_class_view native_class;
    CREATESTRUCTA request = {0};
    WW words = {0};
    HWND window;
    HHOOK veto, terminal;
    char text[32] = {0};
    unsigned before = borrow_errors;
    /* Supplemental native-module row: use the real original W32 callbacks,
     * not guest task initialization or native replacement control bodies. */
    callbacks.pfnLocalAlloc = W32LocalAlloc;
    callbacks.pfnLocalReAlloc = W32LocalReAlloc;
    callbacks.pfnLocalLock = W32LocalLock;
    callbacks.pfnLocalUnlock = W32LocalUnlock;
    callbacks.pfnLocalSize = W32LocalSize;
    callbacks.pfnLocalFree = W32LocalFree;
    callbacks.pfnGetExpWinVer = W32GetExpWinVer;

    callbacks.pfn16GlobalAlloc = W32GlobalAlloc16;
    callbacks.pfn16GlobalFree = W32GlobalFree16;
    callbacks.pfnEmptyCB = W32EmptyClipboard;
    callbacks.pfnWowEditNextWord = W32EditNextWord;
    {
        ULONG_PTR registered = UserRegisterWowHandlers(&callbacks, &outputs);
        BORROW_CHECK(!registered && outputs.pfnWowGetDefWindowProcBits);
    }
    native_owner.process.classes = classes;
    native_owner.process.objects = &objects;
    native_owner.process.pwpi = &task_state;
    native_owner.cleanup.shared = &native_owner.cleanup_shared;
    BORROW_CHECK(wow_standard_classes_bind_cleanup(&native_owner.cleanup));
    native_owner.initialized = TRUE;
    runtime.lifecycle = &native_owner;
    task.hTaskWow = 0x4321;
    thread.ppi = &native_owner.process;
    thread.ptdb = &task;
    thread.pClientInfo = &client;
    thread.dwExpWinVer = client.dwExpWinVer = W32GetExpWinVer(GetModuleHandle(NULL));
    task_state.CSOwningThread = &thread;
    class_client.classes = classes;
    class_client.thread = &thread;

    class_client.get_version = W32GetExpWinVer;
    if (!wow_user_runtime_bind(&binding, &runtime, &thread, &class_client)) {
        BORROW_CHECK(FALSE);
        BORROW_CHECK(UserRegisterWowHandlers(&saved_callbacks, &outputs) == 0 && outputs.pfnWowGetDefWindowProcBits);
        return;
    }
    terminal = SetWindowsHookExA(WH_CALLWNDPROCRET,
        wow_window_terminal_observer,NULL,GetCurrentThreadId());
    BORROW_CHECK(terminal != NULL);
    if (!terminal) {
        BORROW_CHECK(wow_user_runtime_unbind(&binding));
        BORROW_CHECK(UserRegisterWowHandlers(&saved_callbacks,&outputs) == 0 && outputs.pfnWowGetDefWindowProcBits);
        return;
    }
    BORROW_CHECK(wow_standard_class_describe("BUTTON", &native_class));
    request.lpszClass = "BUTTON"; request.lpszName = "Native original";
    request.hInstance = GetModuleHandle(NULL); request.style = WS_POPUP;
    request.cx = 100; request.cy = 30;
    window = fixture_window_create_boundA(&thread, native_class.atom, &request, &words, NULL);
    BORROW_CHECK(window != NULL);
    if (window) {
        BORROW_CHECK(selected_native_control(window));
        /* Keep the actual test window live instead of repeatedly ending the
         * thread's native GUI/IME lifetime before the reuse witness. Terminal
         * children need owner setup, not another unrelated reuse matrix. */
        if (!native_failure_signal && !callback_cache_signal) {
            verify_retained_window_name(window);
            verify_managed_slot_reuse(&thread);
        }
        {
            HWND peer = fixture_window_create_boundA(&thread, native_class.atom,
                &request, &words, NULL);
            wow_class_words_binding *owner = wow_class_words_acquire(classes,
                native_class.atom, request.hInstance);
            ULONG first = mvdm_softpc_wow_page_domain_borrow_window((ULONG)window);
            ULONG second = peer ? mvdm_softpc_wow_page_domain_borrow_window((ULONG)peer) : 0;
            BORROW_CHECK(peer && owner && first && second);
            if (owner) BORROW_CHECK(wow_class_words_entry(owner)->cWndReferenceCount >= 2);
            if (second) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(second));
            if (first) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(first));
            wow_class_words_release(owner);
            if (peer) BORROW_CHECK(DestroyWindow(peer));
        }
        BORROW_CHECK(SetWindowSubclass(window, native_chain, 1, 0));
        SendMessageA(window, WM_APP + 65, 0, 0);
        BORROW_CHECK(native_chain_calls == 1);
        BORROW_CHECK(GetWindowTextA(window, text, sizeof(text)) > 0 &&
            !strcmp(text, "Native original"));
        {
            wow_standard_class_view combo_class;
            CREATESTRUCTA combo_request = {0};
            HWND combo;
            wow_window_words_binding *child;
            unsigned i;
            HWND children[2] = {0};
            BORROW_CHECK(wow_standard_class_describe("LISTBOX", &combo_class));
            combo_request.lpszClass = "LISTBOX";
            combo_request.hInstance = request.hInstance;
            combo_request.style = WS_CHILD | LBS_SORT;
            combo_request.hwndParent = window;
            combo_request.hMenu = (HMENU)0x702;
            combo_request.cx = combo_request.cy = 100;
            combo = fixture_window_create_boundA(&thread, combo_class.atom,
                &combo_request, &words, NULL);
            BORROW_CHECK(combo != NULL);
            if (combo) {
                LONG before = GetWindowLongA(combo,GWL_STYLE);
                LONG mask = LBS_OWNERDRAWFIXED|LBS_OWNERDRAWVARIABLE|LBS_HASSTRINGS;
                BORROW_CHECK(wow_user_set_window_longA(combo,GWL_STYLE,
                    (before ^ mask) | WS_BORDER) == before);
                BORROW_CHECK(GetWindowLongA(combo,GWL_STYLE) == (before | WS_BORDER));
                verify_directory_name(combo, FALSE);
                BORROW_CHECK(DestroyWindow(combo));
            }
            BORROW_CHECK(wow_standard_class_describe("COMBOBOX", &combo_class));
            combo_request.lpszClass = "COMBOBOX";
            combo_request.hInstance = request.hInstance;
            combo_request.style = WS_CHILD | CBS_DROPDOWN;
            combo_request.hwndParent = window;
            combo_request.hMenu = (HMENU)0x701;
            combo_request.cx = 100; combo_request.cy = 90;
            combo = fixture_window_create_boundA(&thread, combo_class.atom,
                &combo_request, &words, NULL);
            BORROW_CHECK(combo != NULL);
            if (combo) {
                wow_task_callback_scope scope;
                BOOL entered = wow_task_callback_enter(&scope);
                BORROW_CHECK(entered);
                if (entered) {
                    wow_window_words_binding *root = wow_window_words_acquire(combo);
                    COMBOBOXINFO info = {sizeof(info)};
                    BORROW_CHECK(root && GetComboBoxInfo(combo,&info) &&
                        info.hwndCombo==combo && IsWindow(info.hwndItem) && IsWindow(info.hwndList));
                    if (info.hwndCombo == combo) {
                        {
                            COMBOBOXINFO via_message = { sizeof(via_message) };
                            BORROW_CHECK(SendMessageA(combo, CB_GETCOMBOBOXINFO, 0,
                                (LPARAM)&via_message));
                            BORROW_CHECK(via_message.hwndCombo == combo &&
                                via_message.hwndList == info.hwndList &&
                                EqualRect(&via_message.rcItem, &info.rcItem));
                        }
                        SendMessageA(combo, CB_SHOWDROPDOWN, TRUE, 0);
                        BORROW_CHECK(SendMessageA(combo, CB_GETDROPPEDSTATE, 0, 0));
                        SendMessageA(combo, CB_SHOWDROPDOWN, FALSE, 0);
                        BORROW_CHECK(!SendMessageA(combo, CB_GETDROPPEDSTATE, 0, 0));
                        {
                            char selected[32] = {0};
                            BORROW_CHECK(SendMessageA(combo, CB_ADDSTRING, 0,
                                (LPARAM)"alpha") >= 0);
                            SendMessageA(combo, CB_SETCURSEL, 0, 0);
                            BORROW_CHECK(!wow_native_DlgDirSelectComboBoxExA(window,
                                selected, sizeof(selected), 0x701) &&
                                !strcmp(selected, "alpha."));
                            SendMessageA(combo, CB_RESETCONTENT, 0, 0);
                            BORROW_CHECK(SendMessageA(combo, CB_ADDSTRING, 0,
                                (LPARAM)"[folder]") >= 0);
                            SendMessageA(combo, CB_SETCURSEL, 0, 0);
                            BORROW_CHECK(wow_native_DlgDirSelectComboBoxExA(window,
                                selected, sizeof(selected), 0x701) &&
                                !strcmp(selected, "folder\\"));
                            SendMessageA(combo, CB_RESETCONTENT, 0, 0);
                        }
                        verify_directory_name(combo, TRUE);
                        children[0] = info.hwndItem;
                        children[1] = info.hwndList;
                        info.cbSize=0;
                        BORROW_CHECK(!GetComboBoxInfo(combo,&info) && !info.cbSize);
                    }
                    wow_window_words_release(root);
                    BORROW_CHECK(wow_task_callback_leave(&scope));
                }
                for (i = 0; i < ARRAYSIZE(children); ++i) {
                    child = wow_window_words_acquire(children[i]);
                    BORROW_CHECK(children[i] != NULL && child != NULL);
                    if (child) {
                        wow_user_borrow_scope read_scope;
                        WW *view;
                        BORROW_CHECK(wow_user_borrow_enter(&read_scope));
                        view = wow_user_borrow_window(children[i]);
                        WINDOWINFO child_info = {sizeof(child_info)};
                        BORROW_CHECK(GetWindowInfo(children[i], &child_info));
                        BORROW_CHECK(view && view->hMod16 == 0 &&
                            view->style == child_info.dwStyle &&
                            view->ExStyle == child_info.dwExStyle);
                        BORROW_CHECK(wow_user_borrow_leave(&read_scope));
                        BORROW_CHECK(wow_window_words_cleanup_value(child)->thread == &thread);
                        BORROW_CHECK(wow_window_class_words_value(child) != NULL);
                        BORROW_CHECK(selected_native_control(children[i]));
                    }
                    wow_window_words_release(child);
                }
                /* A list may have been reparented by native combo creation.
                 * Its metadata is retained independently of parent membership. */
                BORROW_CHECK(SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)"item") == 0);
                BORROW_CHECK(SendMessageA(combo, CB_GETCOUNT, 0, 0) == 1);
                veto_native_atom = (ATOM)GetClassLongA(children[1], GCW_ATOM);
                {
                    const HWND controls[] = {combo, children[0], children[1]};
                    wow_window_words_binding *retained[ARRAYSIZE(controls)] = {0};
                    PWND states[ARRAYSIZE(controls)] = {0};
                    unsigned end_before = borrow_errors;
                    for (i = 0; i < ARRAYSIZE(controls); ++i) {
                        retained[i] = wow_window_words_acquire(controls[i]);
                        if (retained[i])
                            states[i] = wow_window_words_client_state_value(retained[i]);
                        BORROW_CHECK(retained[i] && (!states[i] || !(states[i]->fnid & FNID_CLEANEDUP_BIT)));
                    }
                    BORROW_CHECK(DestroyWindow(combo));
                    for (i = 0; i < ARRAYSIZE(controls); ++i) {
                        BORROW_CHECK(!IsWindow(controls[i]) &&
                            objects.entries[LOWORD(controls[i])].bType == TYPE_FREE);
                        BORROW_CHECK(states[i] ==
                            wow_window_words_client_state_value(retained[i]) &&
                            !wow_window_words_acquire(controls[i]));
                        wow_window_words_release(retained[i]);
                    }
                    fprintf(stderr, "WOW_NATIVE_CONTROL_TERMINAL errors=%u controls=3\n",
                        borrow_errors - end_before);
                }
                vetoed_native = NULL;
                veto = SetWindowsHookExA(WH_CBT, veto_native_creation, NULL,
                    GetCurrentThreadId());
                BORROW_CHECK(veto != NULL && veto_native_atom != 0);
                if (veto) {
                    combo = fixture_window_create_boundA(&thread, combo_class.atom,
                        &combo_request, &words, NULL);
                    BORROW_CHECK(!combo && vetoed_native != NULL);
                    BORROW_CHECK(objects.entries[LOWORD(vetoed_native)].bType == TYPE_FREE);
                    BORROW_CHECK(UnhookWindowsHookEx(veto));
                    if (combo) DestroyWindow(combo);
                }
                veto_native_atom = 0;
            }
        }
        BORROW_CHECK(DestroyWindow(window));
        BORROW_CHECK(objects.entries[LOWORD(window)].bType == TYPE_FREE);
    }
    veto = SetWindowsHookExA(WH_CBT, veto_native_creation, NULL, GetCurrentThreadId());
    BORROW_CHECK(veto != NULL);
    if (veto) {
        window = fixture_window_create_boundA(&thread, native_class.atom, &request, &words, NULL);
        BORROW_CHECK(!window && vetoed_native != NULL);
        BORROW_CHECK(objects.entries[LOWORD(vetoed_native)].bType == TYPE_FREE);
        BORROW_CHECK(UnhookWindowsHookEx(veto));
        if (window) DestroyWindow(window);
    }
    {
        DWORD template_words[32] = {0};
        DLGTEMPLATE *dialog = (DLGTEMPLATE *)template_words;
        DLGITEMTEMPLATE *item = (DLGITEMTEMPLATE *)((BYTE *)dialog +
            ((sizeof(*dialog) + 3 * sizeof(WORD) + 3) & ~3u));
        WORD *tail = (WORD *)(item + 1);
        HWND button = NULL;
        wow_window_words_binding *child;
        unsigned terminal_case;
        dialog->style = WS_POPUP; dialog->cdit = 1;
        dialog->cx = 100; dialog->cy = 40;
        item->style = WS_CHILD | BS_PUSHBUTTON;
        item->x = 5; item->y = 5; item->cx = 30; item->cy = 12; item->id = 101;
        tail[0] = 0xffff; tail[1] = 0x0080; /* Standard BUTTON ordinal. */
        tail[2] = 'O'; tail[3] = 'K'; /* NUL title and zero extra bytes follow. */
        for (terminal_case = 0; terminal_case != 2; ++terminal_case) {
        window = wow_user_server_create_dialog(GetModuleHandle(NULL), dialog,
            sizeof(template_words), NULL, terminal_dialog_witness, 0,
            SCDLG_CLIENT | SCDLG_ANSI | SCDLG_NOREVALIDATE);
        BORROW_CHECK(window != NULL);
        if (window) {
            button = GetDlgItem(window, 101);
            child = wow_window_words_acquire(button);
            BORROW_CHECK(button != NULL && child != NULL);
            if (child) {
                BORROW_CHECK(wow_window_words_cleanup_value(child)->thread == &thread);
                BORROW_CHECK(wow_window_class_words_value(child) != NULL);
            }
            if (terminal_case) {
                wow_window_words_binding *root = wow_window_words_acquire(window);
                wow_task_callback_scope rejected;
                unsigned callbacks = terminal_dialog_callbacks;
                BORROW_CHECK(root != NULL);
                BORROW_CHECK(wow_user_runtime_enter(&binding));
                thread.TIF_flags |= WOW_TASK_TIF_INCLEANUP;
                if (child) {
                    DWORD target = 0;
                    WNDCLASSEXA narrow = {sizeof(narrow)};
                    WNDCLASSEXW wide = {sizeof(wide)};
                    HMODULE provider = NULL;
                    char provider_path[MAX_PATH] = {0};
                    fixture_window_procedure_read(button, &target);
                    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            (LPCSTR)(ULONG_PTR)target, &provider))
                        GetModuleFileNameA(provider, provider_path, sizeof(provider_path));
                    GetClassInfoExA(NULL, "BUTTON", &narrow);
                    GetClassInfoExW(NULL, L"BUTTON", &wide);
                    fprintf(stderr, "WOW_TERMINAL_NATIVE_TARGET hwnd=%p target=%08lx classA=%p classW=%p fnid=%04x cleanup=%p\n",
                        button, target, narrow.lpfnWndProc, wide.lpfnWndProc,
                        wow_window_words_cleanup_value(child)->fnid,
                        wow_window_words_cleanup_value(child)->native_cleanup);
                    fprintf(stderr, "WOW_TERMINAL_NATIVE_PROVIDER module=%s rva=%08lx\n",
                        provider_path, provider ? target - (DWORD)(ULONG_PTR)provider : 0);
                    /* Original controls clean up by retained client FNID;
                     * only native owners require the native fallback. */
                    BORROW_CHECK(wow_control_client_procedure(GETFNID(
                        wow_window_words_client_state_value(child)),FALSE) != NULL ||
                        wow_window_words_cleanup_value(child)->native_cleanup != NULL);
                    {
                        WNDPROC retained = wow_window_words_cleanup_value(child)->native_cleanup;
                        WORD retained_fnid = wow_window_words_cleanup_value(child)->fnid;
                        SetLastError(0x447a3002);
                        wow_window_note_native_procedure(button, (WNDPROC)(ULONG_PTR)1);
                        BORROW_CHECK(GetLastError() == 0x447a3002 && binding.exclusive_held);
                        BORROW_CHECK(wow_window_words_cleanup_value(child)->native_cleanup == retained &&
                            wow_window_words_cleanup_value(child)->fnid == retained_fnid);
                    }
                    BORROW_CHECK(wow_window_words_prepare_exit(button, child));
                }
                if (root) BORROW_CHECK(wow_window_words_prepare_exit(window, root));
                BORROW_CHECK(wow_user_runtime_leave(&binding));
                BORROW_CHECK(!wow_task_callback_enter(&rejected));
                BORROW_CHECK(GetLastError() == ERROR_INVALID_STATE && !binding.exclusive_held);
                BORROW_CHECK(!wow_task_resource_cleanup_enter(&rejected));
                BORROW_CHECK(GetLastError() == ERROR_INVALID_STATE);
                binding.resource_cleanup_live = TRUE;
                BORROW_CHECK(!wow_task_callback_enter(&rejected));
                BORROW_CHECK(wow_task_resource_cleanup_enter(&rejected));
                BORROW_CHECK(wow_task_callback_leave(&rejected));
                binding.resource_cleanup_live = FALSE;
                BORROW_CHECK(!wow_task_resource_cleanup_enter(&rejected));
                BORROW_CHECK(!fixture_window_create_boundA(&thread, native_class.atom,
                    &request, &words, NULL));
                BORROW_CHECK(GetLastError() == ERROR_INVALID_STATE);
                /* Match prepare_exit's whole destruction scope. Application
                 * callbacks remain denied, but original resource finalizers
                 * must run before their owning task storage disappears. */
                binding.resource_cleanup_live = TRUE;
                __try { BORROW_CHECK(wow_native_DestroyWindow(window)); }
                __finally { binding.resource_cleanup_live = FALSE; }
                BORROW_CHECK(terminal_dialog_callbacks == callbacks);
                wow_window_words_release(root);
                thread.TIF_flags &= ~WOW_TASK_TIF_INCLEANUP;
            } else {
                unsigned callbacks = terminal_dialog_callbacks;
                BORROW_CHECK(wow_native_DestroyWindow(window));
                BORROW_CHECK(terminal_dialog_callbacks == callbacks + 2);
            }
            wow_window_words_release(child);
            BORROW_CHECK(wow_window_words_collect_retired(&objects));
            BORROW_CHECK(objects.entries[LOWORD(window)].bType == TYPE_FREE);
            BORROW_CHECK(button && !IsWindow(button) &&
                objects.entries[LOWORD(button)].bType == TYPE_FREE);
        }
        }
        fprintf(stderr, "WOW_TERMINAL_PREPARE_CCPU errors=%u dialog_suppressed=1 native_button=1 creation_denied=1 callback_denied=1\n",
            borrow_errors - before);
    }
    /* The next case measures allocations for one dialog. Reconcile the
     * previous terminal windows first so their release is not counted as
     * part of that independent dialog's create/destroy cycle. */
    {
        HWND desktop = GetDesktopWindow();
        BORROW_CHECK(mvdm_softpc_wow_page_domain_refresh_window((ULONG)desktop));
    }
    verify_dialog_cache(teb, &objects);
    BORROW_CHECK(UnhookWindowsHookEx(terminal));
    BORROW_CHECK(wow_user_runtime_unbind(&binding));
    BORROW_CHECK(UserRegisterWowHandlers(&saved_callbacks, &outputs) == 0 && outputs.pfnWowGetDefWindowProcBits);
    fprintf(stderr, "WOW_NATIVE_CREATE_CCPU errors=%u forward=1 subclass=1 veto=1 retired=1 internal_combo=1 internal_dialog=1\n",
        borrow_errors - before);
}

static unsigned host_storage_disposals;
static unsigned host_storage_cookie;
static void __cdecl dispose_host_storage_witness(void *storage)
{
    BORROW_CHECK(storage == &host_storage_cookie);
    ++host_storage_disposals;
    SetLastError(0x7447); /* Deallocation must not replace caller error. */
}


#ifdef WOW_RECLAIM_FAILURE_FIXTURE
static void verify_window_release(void)
{
    unsigned pass;
    HWND w = CreateWindowExA(0, "STATIC", "", WS_POPUP, 0,0,1,1, NULL,NULL,NULL,NULL);
    BORROW_CHECK(w);
    for (pass=0; w && pass<2; ++pass) {
        ULONG pin, retained = 0;
        BORROW_CHECK(mvdm_softpc_wow_page_domain_refresh_window((ULONG)w));
        pin = mvdm_softpc_wow_page_domain_borrow_window((ULONG)w);
        BORROW_CHECK(pin && mvdm_softpc_wow_page_domain_bind_window_host_storage(
            pin, &host_storage_cookie, dispose_host_storage_witness));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_bind_window_host_storage(
            pin, &host_storage_cookie, dispose_host_storage_witness));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_publish_handle((ULONG)w, NULL));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_window_host_storage(pin) == &host_storage_cookie);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_retire_handle(LOWORD(w), &retained));
        BORROW_CHECK(retained == pin && !mvdm_softpc_wow_page_domain_borrow_window((ULONG)w));
        if (pass) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(pin));
        else BORROW_CHECK(mvdm_softpc_wow_page_domain_release_retained_window(pin));
        BORROW_CHECK(host_storage_disposals == pass);
        SetLastError(0x1234u);
        if (pass) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_retained_window(pin));
        else BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(pin));
        BORROW_CHECK(GetLastError() == 0x1234u);
        BORROW_CHECK(host_storage_disposals == pass + 1);
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_release_window(pin));
    }
    BORROW_CHECK(DestroyWindow(w));
    fprintf(stderr, "WOW_GENERATION_RELEASE orders=2 disposals=%u errors=%u\n", host_storage_disposals, borrow_errors);
}
#endif

static unsigned adopted_callback_calls;
static DWORD WINAPI adopted_guest_callback(HWND window, UINT message, UINT wp,
    LONG lp, DWORD procedure, PVOID words)
{
    /* Explicit guest callback double. Real CCPU publication and original
     * dispatch boundary are exercised, not execution of guest instructions. */
    if (message == WM_APP + 47) {
        BORROW_CHECK(words != NULL && procedure == (WOW_WINDOW_PROC_TAG | 0x12340056u));
        ++adopted_callback_calls;
        return procedure;
    }
    return (DWORD)DefWindowProcA(window, message, wp, lp);
}
static LRESULT CALLBACK adoption_native_proc(HWND window, UINT message, WPARAM wp, LPARAM lp)
{
    if (message == WM_APP + 47) return 73;
    return DefWindowProcA(window, message, wp, lp);
}
static void verify_native_window_first_subclass_case(BOOL existing_subclass)
{
    static wow_user_object_table objects;
    wow_user_runtime runtime = WOW_USER_RUNTIME_INITIALIZER;
    wow_user_runtime_thread runtime_binding = {0};
    wow_task_order_process process = {0};
    wow_task_order_thread thread = {0};
    wow_task_order_entry task = {0};
    wow_task_order_state task_state = {0};
    wow_user_task_lifecycle native_owner = {0};
    wow_class_client_context context = {0};
    wow_user_borrow_scope scope;
    WNDCLASSEXA cls = {sizeof(cls)};
    HWND window;
    PWW words;
    ULONG backing, previous, native_predecessor;
    BOOL previous_guest;
    HHOOK terminal = NULL;
    unsigned before = borrow_errors, callbacks = adopted_callback_calls;
    cls.lpfnWndProc = adoption_native_proc;
    cls.hInstance = GetModuleHandleA(NULL);
    cls.lpszClassName = "S3_NATIVE_FIRST_SUBCLASS";
    BORROW_CHECK(RegisterClassExA(&cls));
    window = CreateWindowExA(0, cls.lpszClassName, "", 0, 0, 0, 16, 16,
        NULL, NULL, cls.hInstance, NULL);
    BORROW_CHECK(window != NULL);
    if (!window) goto class_cleanup;
    if (existing_subclass) BORROW_CHECK(SetWindowSubclass(window, native_chain, 47, 0));
    native_predecessor = (ULONG)GetWindowLongA(window, GWL_WNDPROC);
    BORROW_CHECK(native_predecessor != 0);
    process.objects = &objects;
    /* Match the real callback/menu boundary: an enrolled WOW thread owns a
     * task and execution state, not just an object table. */
    process.pwpi = &task_state;
    task_state.CSOwningThread = &thread;
    thread.ppi = &process;
    thread.ptdb = &task;
    task.hTaskWow = 0x4321u;
    runtime.lifecycle = &native_owner;
    context.thread = &thread;
    context.callback = adopted_guest_callback;
    if (!wow_user_runtime_bind(&runtime_binding, &runtime, &thread, &context)) {
        BORROW_CHECK(FALSE); goto window_cleanup;
    }
    terminal = SetWindowsHookExA(WH_CALLWNDPROCRET,
        wow_window_terminal_observer,NULL,GetCurrentThreadId());
    BORROW_CHECK(terminal != NULL);
    if (!terminal) goto unbind;
    BORROW_CHECK(wow_user_window_refresh_payload(NULL, &window, 1));
    if (!wow_user_borrow_enter(&scope)) {
        BORROW_CHECK(FALSE); goto unbind;
    }
    words = wow_user_borrow_window(window);
    backing = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)window);
    BORROW_CHECK(words && backing);
    if (words && backing) {
        /* Fail ownership publication before native installation. The same
         * borrowed WW and observed identity must remain usable for retry. */
        objects.entries[LOWORD(window)].bType = TYPE_MENU;
        BORROW_CHECK(!wow_user_set_procedure(window,FALSE,(WOW_WINDOW_PROC_TAG | 0x12340056u),TRUE,&previous_guest));
        ZeroMemory(&objects.entries[LOWORD(window)], sizeof(objects.entries[0]));
        BORROW_CHECK(!GetPropW(window, L"NTVDM.WOW.WindowWords"));
        BORROW_CHECK((ULONG)GetWindowLongA(window, GWL_WNDPROC) == native_predecessor);
        BORROW_CHECK(wow_user_borrow_window(window) == words);
        previous = wow_user_set_procedure(window,FALSE,(WOW_WINDOW_PROC_TAG | 0x12340056u),TRUE,&previous_guest);
        BORROW_CHECK(previous == native_predecessor && !previous_guest);
        BORROW_CHECK(wow_user_borrow_window(window) == words);
        BORROW_CHECK(objects.entries[LOWORD(window)].pOwner == &thread);
        BORROW_CHECK((ULONG)SendMessageA(window, WM_APP + 47, 0, 0) == (WOW_WINDOW_PROC_TAG | 0x12340056u));
        BORROW_CHECK(adopted_callback_calls == callbacks + 1);
        BORROW_CHECK(wow_user_set_procedure(window,FALSE,previous,FALSE,
            &previous_guest) == (WOW_WINDOW_PROC_TAG | 0x12340056u) && previous_guest);
        BORROW_CHECK(SendMessageA(window, WM_APP + 47, 0, 0) == 73);
        if (existing_subclass) {
            DWORD_PTR data = 1;
            unsigned chain_calls = native_chain_calls;
            /* Retaining the comctl predecessor must retain its chain, not
             * substitute the raw leaf procedure. This is a carrier test;
             * it does not claim host rendering or guest execution. */
            BORROW_CHECK(GetWindowSubclass(window, native_chain, 47, &data) && data == 0);
            (void)SendMessageA(window, WM_APP + 65, 0, 0);
            BORROW_CHECK(native_chain_calls == chain_calls + 1);
        }
    }
    BORROW_CHECK(DestroyWindow(window));
    BORROW_CHECK(objects.entries[LOWORD(window)].bType == TYPE_FREE);
    window = NULL;
    if (backing) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
    BORROW_CHECK(wow_user_borrow_leave(&scope));
    /* Native destruction completed outside a native-call wrapper. Reconcile
     * its copied graph before the next independent allocation-balance case. */
    BORROW_CHECK(wow_user_window_refresh_payload(NULL,NULL,0));
unbind:
    BORROW_CHECK(wow_user_runtime_unbind(&runtime_binding));
window_cleanup:
    if (window) BORROW_CHECK(DestroyWindow(window));
    if (terminal) BORROW_CHECK(UnhookWindowsHookEx(terminal));
class_cleanup:
    BORROW_CHECK(UnregisterClassA(cls.lpszClassName, cls.hInstance));
    fprintf(stderr, "WOW_NATIVE_FIRST_SUBCLASS_CCPU errors=%u existing_subclass=%u callback_double=1 rollback_retry=1 identity_retained=1\n",
        borrow_errors - before, existing_subclass);
}

static void verify_native_window_first_subclass(void)
{
    verify_native_window_first_subclass_case(FALSE);
    verify_native_window_first_subclass_case(TRUE);
}

static void verify_native_class_window_ownership(void)
{
    unsigned mode, before = borrow_errors;
    /* Both creator WW and observation-only publication must
     * retain the same WND generation. This is not a WNDPROC dispatch test. */
    for (mode = 0; mode != 2; ++mode) {
        HWND window = CreateWindowExA(0, "STATIC", "Native class owner", WS_POPUP,
            0, 0, 24, 24, NULL, NULL, GetModuleHandleA(NULL), NULL);
        WINDOWINFO info = {sizeof(info)};
        ULONG full = (ULONG)(ULONG_PTR)window, backing;
        mvdm_softpc_wow_window_words_view words, replacement = {0};
        char name[256];
        int length;
        BORROW_CHECK(window != NULL);
        if (!window) continue;
        BORROW_CHECK(GetWindowInfo(window, &info));
        replacement.style = info.dwStyle; replacement.exstyle = info.dwExStyle;
        replacement.module = (ULONG)(ULONG_PTR)GetModuleHandleA(NULL);
        replacement.module16 = mode ? 0x5678 : 0;
        length = GetClassNameA(window, name, sizeof(name));
        BORROW_CHECK(length > 0);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_refresh_window(full));
        backing = mvdm_softpc_wow_page_domain_borrow_window(full);
        BORROW_CHECK(backing != 0);
        if (backing) {
            BORROW_CHECK(mvdm_softpc_wow_page_domain_publish_handle(full, mode ? &replacement : NULL));
            BORROW_CHECK(GetClassLongA(window, GCW_ATOM) == info.atomWindowType);
            BORROW_CHECK(mvdm_softpc_wow_page_domain_window_handle(LOWORD(full)) == full);
            BORROW_CHECK(!fixture_page_is_observed(full));
            BORROW_CHECK(!mvdm_softpc_wow_page_domain_publish_handle(full, NULL));
            BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(backing, &words) &&
                words.module16 == replacement.module16 && words.fnid == replacement.fnid);
            BORROW_CHECK(!mvdm_softpc_wow_page_domain_cancel_native_adoption(full, backing + 4));
            BORROW_CHECK(mvdm_softpc_wow_page_domain_cancel_native_adoption(full, backing));
            BORROW_CHECK(!mvdm_softpc_wow_page_domain_cancel_native_adoption(full, backing));
            BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(backing, &words) &&
                words.module16 == replacement.module16 && words.fnid == replacement.fnid);
            BORROW_CHECK(mvdm_softpc_wow_page_domain_publish_handle(full, NULL));
            BORROW_CHECK(DestroyWindow(window));
            window = NULL;
            /* Even after native destruction the explicit managed owner,
             * not an observation sweep, must retire the shared identity. */
            BORROW_CHECK(mvdm_softpc_wow_page_domain_window_handle(LOWORD(full)) == full);
            BORROW_CHECK(mvdm_softpc_wow_page_domain_retire_handle(LOWORD(full), NULL));
            BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(backing, &words));
            BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
            BORROW_CHECK(!mvdm_softpc_wow_page_domain_read_window_words_view(backing, &words));
        }
        if (window) BORROW_CHECK(DestroyWindow(window));
    }
    fprintf(stderr, "WOW_NATIVE_CLASS_WND_OWNER_CCPU errors=%u same_class=1 same_generation=1 managed_retirement=1 modes=2\n",
        borrow_errors - before);
}

#ifdef WOW_GRAPH_SNAPSHOT_FIXTURE
#include "compat/include/wow_native_controls.h"

static void verify_terminal_failure(const char *option, const char *marker)
{
    char exe[MAX_PATH], command[4 * MAX_PATH], name[96], error_log[2 * MAX_PATH];
    HANDLE event;
    STARTUPINFOA startup = {sizeof(startup)};
    PROCESS_INFORMATION process = {0};
    DWORD code = 0;
    unsigned before = borrow_errors;
    sprintf_s(name, sizeof(name), "Local\\T447RemovedMessage-%lu", GetCurrentProcessId());
    event = CreateEventA(NULL, TRUE, FALSE, name);
    BORROW_CHECK(event != NULL);
    if (!event) return;
    GetModuleFileNameA(NULL, exe, sizeof(exe));
    sprintf_s(error_log, sizeof(error_log), "%s.%s.stderr.txt", exe, option + 2);
    sprintf_s(command, sizeof(command), "\"%s\" --terminal-log \"%s\" %s %s",
        exe, error_log, option, name);
    BORROW_CHECK(CreateProcessA(exe, command, NULL, NULL, FALSE, CREATE_NO_WINDOW,
        NULL, NULL, &startup, &process));
    if (process.hProcess) {
        if (WaitForSingleObject(process.hProcess, 20000) != WAIT_OBJECT_0) {
            BORROW_CHECK(FALSE); TerminateProcess(process.hProcess, 4);
            WaitForSingleObject(process.hProcess, 10000);
        }
        GetExitCodeProcess(process.hProcess, &code);
        fprintf(stderr, "WOW_TERMINAL_CHILD option=%s reached=%d exit=%08lx log=%s\n",
            option, WaitForSingleObject(event, 0) == WAIT_OBJECT_0, code, error_log);
        BORROW_CHECK(code == 0xc0000420u && WaitForSingleObject(event, 0) == WAIT_OBJECT_0);
        CloseHandle(process.hThread); CloseHandle(process.hProcess);
    }
    CloseHandle(event);
    fprintf(stderr, "%s errors=%u consumed_once=1 worker_exit=%08lx\n",
        marker, borrow_errors - before, code);
}

static const WCHAR foreign_window_property[] = L"NTVDM.WOW.WindowWords";
static const HANDLE foreign_window_marker = (HANDLE)(ULONG_PTR)1;

static int external_window_churn(const char *stop_name, const char *ready_name, BOOL hold)
{
    HANDLE stop = OpenEventA(SYNCHRONIZE, FALSE, stop_name);
    HANDLE ready = OpenEventA(EVENT_MODIFY_STATE, FALSE, ready_name);
    ULONGLONG deadline = GetTickCount64() + 120000u;
    int result = 0;
    if (!stop || !ready) return 2;
    do {
        HWND window = CreateWindowExA(0, "STATIC", "External observation churn",
            WS_POPUP, 0, 0, 24, 24, NULL, NULL, GetModuleHandle(NULL), NULL);
        HWND child;
        if (!window) return 3;
        child = CreateWindowExA(0, "STATIC", "External child", WS_CHILD,
            0, 0, 8, 8, window, (HMENU)19, GetModuleHandle(NULL), NULL);
        if (hold) {
            if (!SetPropW(window, foreign_window_property, foreign_window_marker)) result = 4;
            else {
                SetEvent(ready);
                /* The parent issues synchronous position changes on this HWND. */
                for (;;) {
                    MSG message;
                    ULONGLONG now = GetTickCount64();
                    DWORD wait = MsgWaitForMultipleObjects(1, &stop, FALSE,
                        now < deadline ? (DWORD)(deadline - now) : 0, QS_SENDMESSAGE);
                    if (wait == WAIT_OBJECT_0) break;
                    if (wait != WAIT_OBJECT_0 + 1 || now >= deadline) { result = 4; break; }
                    PeekMessageW(&message, NULL, 0, 0, PM_NOREMOVE);
                }
                /* The child owns this process-private property. Its final
                 * removal must return the exact value installed before the parent ran. */
                if (RemovePropW(window, foreign_window_property) != foreign_window_marker) result = 4;
            }
        } else SetEvent(ready);
        SetWindowPos(window, HWND_TOP, 4, 6, 32, 32, SWP_NOACTIVATE);
        if (child) DestroyWindow(child);
        DestroyWindow(window);
        if (hold) break;
    } while (WaitForSingleObject(stop, 1) == WAIT_TIMEOUT && GetTickCount64() < deadline);
    CloseHandle(ready); CloseHandle(stop);
    return result;
}

static void verify_foreign_window_ownership(HWND foreign, HWND local)
{
    const HWND aliases[] = {foreign, (HWND)(ULONG_PTR)LOWORD(foreign),
        (HWND)(LONG_PTR)(SHORT)LOWORD(foreign)};
    unsigned before = borrow_errors, index;
    HDC dc = GetDC(local);
    WW words = {0};

    BORROW_CHECK(dc != NULL);
    for (index = 0; index < ARRAYSIZE(aliases); ++index) {
        HWND window = aliases[index];
        wow_window_words_binding *binding;
        SetLastError(ERROR_SUCCESS);
        BORROW_CHECK(!GetWindowLongA(window, GWL_WNDPROC));
        BORROW_CHECK(GetLastError() == ERROR_ACCESS_DENIED);
        binding = wow_window_words_acquire(window);
        BORROW_CHECK(!binding && GetLastError() == ERROR_ACCESS_DENIED);
        wow_window_words_release(binding);
        BORROW_CHECK(!wow_window_words_attach_target(window, &words, NULL, NULL));
        BORROW_CHECK(GetLastError() == ERROR_ACCESS_DENIED);
        if (dc) BORROW_CHECK(wow_edit_native_NtUserFillWindow(window, local, dc,
            (HBRUSH)(ULONG_PTR)CTLCOLOR_STATIC));
    }
    if (dc) BORROW_CHECK(ReleaseDC(local, dc));
    fprintf(stderr, "WOW_FOREIGN_WINDOW_OWNERSHIP errors=%u identities=3 painting=1\n",
        borrow_errors - before);
}

static void verify_external_observation_churn(BOOL hold)
{
    char exe[MAX_PATH], command[2 * MAX_PATH + 256], desktop[128], stop_name[96], ready_name[96];
    STARTUPINFOA startup = {sizeof(startup)};
    PROCESS_INFORMATION process = {0};
    HANDLE stop = NULL, ready = NULL;
    HWND local = NULL, root = GetDesktopWindow();
    DWORD needed, exit_code = 1;
    unsigned before = borrow_errors, iteration;
    sprintf_s(stop_name, sizeof(stop_name), "Local\\T447ObservationStop-%lu", GetCurrentProcessId());
    sprintf_s(ready_name, sizeof(ready_name), "Local\\T447ObservationReady-%lu", GetCurrentProcessId());
    stop = CreateEventA(NULL, TRUE, FALSE, stop_name);
    ready = CreateEventA(NULL, TRUE, FALSE, ready_name);
    BORROW_CHECK(stop && ready);
    if (!stop || !ready) goto cleanup;
    BORROW_CHECK(GetModuleFileNameA(NULL, exe, sizeof(exe)) != 0);
    BORROW_CHECK(GetUserObjectInformationA(GetThreadDesktop(GetCurrentThreadId()),
        UOI_NAME, desktop, sizeof(desktop), &needed));
    startup.lpDesktop = desktop;
    sprintf_s(command, sizeof(command), "\"%s\" %s %s %s", exe,
        hold ? "--external-window-hold" : "--external-window-churn", stop_name, ready_name);
    BORROW_CHECK(CreateProcessA(exe, command, NULL, NULL, FALSE, CREATE_NO_WINDOW,
        NULL, NULL, &startup, &process));
    if (!process.hProcess) goto cleanup;
    BORROW_CHECK(WaitForSingleObject(ready, 10000) == WAIT_OBJECT_0);
    local = CreateWindowExA(0, "STATIC", "Required local observation", WS_POPUP,
        0, 0, 24, 24, NULL, NULL, GetModuleHandle(NULL), NULL);
    BORROW_CHECK(local != NULL);
    if (!local) goto cleanup;
    for (iteration = 0; iteration < 32u; ++iteration) {
        ULONG backing;
        BORROW_CHECK(SetWindowPos(local, NULL, 10 + iteration, 20, 24, 24,
            SWP_NOZORDER | SWP_NOACTIVATE));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_refresh_window((ULONG)local));
        backing = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)local);
        BORROW_CHECK(backing && mvdm_softpc_wow_page_domain_release_window(backing));
    }
    if (hold) {
        HWND foreign = FindWindowA("STATIC", "External observation churn");
        DWORD pid;
        BORROW_CHECK(foreign && GetWindowThreadProcessId(foreign,&pid) && pid == process.dwProcessId);
        if (foreign) {
            ULONG token, owner, tid;
            BORROW_CHECK(mvdm_softpc_wow_page_domain_refresh_window((ULONG)foreign));
            token = mvdm_softpc_wow_page_domain_borrow_window((ULONG)foreign);
            BORROW_CHECK(token && mvdm_softpc_wow_page_domain_read_window_identity(token, &owner, &tid));
            BORROW_CHECK(owner == process.dwProcessId && tid == process.dwThreadId);
            verify_foreign_window_ownership(foreign, local);
            SetEvent(stop);
            BORROW_CHECK(WaitForSingleObject(process.hProcess, 10000) == WAIT_OBJECT_0);
            BORROW_CHECK(!mvdm_softpc_wow_page_domain_window_handle(LOWORD(foreign)));
            BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_identity(token, &owner, &tid));
            BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(token));
        }
    }
cleanup:
    if (stop) SetEvent(stop);
    if (process.hProcess) {
        if (WaitForSingleObject(process.hProcess, 10000) != WAIT_OBJECT_0) {
            BORROW_CHECK(FALSE); TerminateProcess(process.hProcess, 4);
            WaitForSingleObject(process.hProcess, 10000);
        }
        GetExitCodeProcess(process.hProcess, &exit_code);
        BORROW_CHECK(exit_code == 0);
        CloseHandle(process.hThread); CloseHandle(process.hProcess);
    }
    if (local) DestroyWindow(local);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_refresh_window((ULONG)root));
    if (stop) CloseHandle(stop);
    if (ready) CloseHandle(ready);
    if (hold) {
        fprintf(stderr, "WOW_FOREIGN_CHILD_PROPERTY exit=%lu\n", exit_code);
        fprintf(stderr, "WOW_EXTERNAL_CAPTURE_CCPU errors=%u dead_native=1 committed_observation=1\n",
            borrow_errors - before);
    }
    else fprintf(stderr, "WOW_EXTERNAL_OBSERVATION_CCPU errors=%u separate_process=1 local_updates=32\n",
        borrow_errors - before);
}

static void verify_native_slot_reuse(void)
{
    static wow_user_object_table no_cleanup_owner;
    HWND old_window = NULL, replacement = NULL, desktop = GetDesktopWindow();
    ULONG old_full = 0, new_full = 0, held = 0, fresh = 0;
    mvdm_softpc_wow_window_words_view words, before_view;
    unsigned attempts = 0, before = borrow_errors;
    ULONGLONG started;
    old_window = CreateWindowExA(0, "STATIC", "Reuse old", WS_POPUP,
        0, 0, 24, 24, NULL, NULL, GetModuleHandleA(NULL), NULL);
    BORROW_CHECK(old_window != NULL);
    if (!old_window) goto cleanup;
    old_full = (ULONG)old_window;
    BORROW_CHECK(mvdm_softpc_wow_page_domain_refresh_window(old_full));
    held = mvdm_softpc_wow_page_domain_borrow_window(old_full);
    BORROW_CHECK(held != 0);
    if (!held) goto cleanup;
    BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(held, &before_view));
    BORROW_CHECK(DestroyWindow(old_window)); old_window = NULL;
    /* Keep the old publication and its actual CCPU-backed borrow until USER
     * supplies a different generation in the same slot. Never manufacture a
     * handle, and never count failure to witness reuse as a passing skip. */
    started = GetTickCount64();
    while (attempts < 131072u && GetTickCount64() - started < 30000u) {
        ++attempts;
        replacement = CreateWindowExA(0, "STATIC", "Reuse new", WS_POPUP,
            0, 0, 24, 24, NULL, NULL, GetModuleHandleA(NULL), NULL);
        if (!replacement) break;
        new_full = (ULONG)(ULONG_PTR)replacement;
        if (LOWORD(new_full) == LOWORD(old_full) && new_full != old_full) break;
        BORROW_CHECK(DestroyWindow(replacement)); replacement = NULL;
        if (!rearm_observed_reuse_source(&old_full, &held, &before_view)) {
            BORROW_CHECK(FALSE); break;
        }
    }
    BORROW_CHECK(replacement && LOWORD(new_full) == LOWORD(old_full) &&
        new_full != old_full && !IsWindow((HWND)(ULONG_PTR)old_full));
    if (!replacement || LOWORD(new_full) != LOWORD(old_full) ||
            new_full == old_full) goto cleanup;
    BORROW_CHECK(mvdm_softpc_wow_page_domain_refresh_window((ULONG)replacement));
    BORROW_CHECK(wow_user_full_handle(&no_cleanup_owner, LOWORD(old_full)) == new_full);
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_borrow_window(old_full));
    fresh = mvdm_softpc_wow_page_domain_borrow_window(new_full);
    BORROW_CHECK(fresh && fresh != held);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(held, &words) &&
        memcmp(&words, &before_view, sizeof(words)) == 0);
    BORROW_CHECK(fresh && mvdm_softpc_wow_page_domain_read_window_words_view(fresh, &words) &&
        words.module16 == 0);
cleanup:
    if (old_window) BORROW_CHECK(DestroyWindow(old_window));
    if (replacement) BORROW_CHECK(DestroyWindow(replacement));
    if (fresh) BORROW_CHECK(!mvdm_softpc_wow_page_domain_window_handle(LOWORD(new_full)));
    if (fresh) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(fresh));
    if (held) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(held));
    if (fresh) BORROW_CHECK(!mvdm_softpc_wow_page_domain_read_window_words_view(fresh, &words));
    if (held) BORROW_CHECK(!mvdm_softpc_wow_page_domain_read_window_words_view(held, &words));
    fprintf(stderr, "WOW_NATIVE_SLOT_REUSE_CCPU errors=%u attempts=%u old=%08lx new=%08lx old_backing=%08lx new_backing=%08lx\n",
        borrow_errors - before, attempts, old_full, new_full, held, fresh);
}

typedef struct discovery_fixture {
    HWND parent, child;
    unsigned calls, children;
    BOOL stop, raise;
} discovery_fixture;

static BOOL CALLBACK discovery_child(HWND window, LPARAM parameter)
{
    discovery_fixture *scope = (discovery_fixture *)parameter;
    ULONG backing = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)window);
    BORROW_CHECK(!wow_user_runtime_current()->exclusive_held);
    BORROW_CHECK(window == scope->child && backing != 0);
    if (backing) {
        BORROW_CHECK(GetDlgCtrlID(window) == 173);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
    }
    ++scope->children;
    if (scope->raise) RaiseException(0xE0470012u, 0, 0, NULL);
    return !scope->stop;
}

static BOOL CALLBACK discovery_window(HWND window, LPARAM parameter)
{
    discovery_fixture *scope = (discovery_fixture *)parameter;
    BORROW_CHECK(!wow_user_runtime_current()->exclusive_held);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_window_handle(LOWORD(window)) ==
        (ULONG)(ULONG_PTR)window);
    if (window != scope->parent) return TRUE;
    ++scope->calls;
    scope->child = CreateWindowExA(0, "STATIC", "Discovered child", WS_CHILD,
        0, 0, 16, 16, window, (HMENU)173, GetModuleHandle(NULL), NULL);
    BORROW_CHECK(scope->child != NULL);
    if (scope->child) {
        (void)wow_native_EnumChildWindows(window, discovery_child, parameter);
        BORROW_CHECK(DestroyWindow(scope->child));
        scope->child = NULL;
    }
    return TRUE;
}

typedef struct property_fixture {
    HWND window;
    unsigned calls, atoms, strings;
    BOOL stop, raise, remove;
} property_fixture;

static int CALLBACK property_callback(HWND window, LPCSTR name, HANDLE data)
{
    property_fixture *scope = (property_fixture *)data;
    BORROW_CHECK(!wow_user_runtime_current()->exclusive_held);
    BORROW_CHECK(LOWORD(window) == LOWORD(scope->window));
    BORROW_CHECK(mvdm_softpc_wow_page_domain_window_handle(LOWORD(window)) ==
        (ULONG)(ULONG_PTR)scope->window);
    ++scope->calls;
    if (HIWORD(name)) {
        BORROW_CHECK(strcmp(name, "T447 property string") == 0);
        ++scope->strings;
    } else {
        BORROW_CHECK(LOWORD(name) == 0x1234);
        ++scope->atoms;
    }
    if (scope->remove) BORROW_CHECK(RemovePropA(window, name) == data);
    if (scope->raise) RaiseException(0xE0470014u, 0, 0, NULL);
    return scope->stop ? 0 : -7;
}

static void verify_property_discovery(BOOL held)
{
    property_fixture scope = {0};
    unsigned before = borrow_errors;
    BOOL caught = FALSE;
    DWORD error;
    int native;
    scope.window = CreateWindowA("STATIC", "Property discovery", WS_POPUP,
        0, 0, 32, 32, NULL, NULL, GetModuleHandle(NULL), NULL);
    BORROW_CHECK(scope.window != NULL);
    if (!scope.window) return;
    SetLastError(0x4567);
    native = EnumPropsA(scope.window, property_callback); error = GetLastError();
    SetLastError(0x4567);
    BORROW_CHECK(wow_native_EnumPropsA(scope.window, property_callback) == native);
    BORROW_CHECK(GetLastError() == error && scope.calls == 0);
    BORROW_CHECK(SetPropA(scope.window, "T447 property string", (HANDLE)&scope));
    BORROW_CHECK(SetPropA(scope.window, MAKEINTATOM(0x1234), (HANDLE)&scope));
    BORROW_CHECK(wow_native_EnumPropsA(scope.window, property_callback) == -7);
    BORROW_CHECK(scope.calls == 2 && scope.atoms == 1 && scope.strings == 1);
    BORROW_CHECK(wow_user_runtime_current()->exclusive_held == held);
    scope.stop = TRUE;
    BORROW_CHECK(wow_native_EnumPropsA((HWND)(LONG_PTR)(SHORT)LOWORD(scope.window), property_callback) == 0);
    BORROW_CHECK(scope.calls == 3 && wow_user_runtime_current()->exclusive_held == held);
    scope.stop = FALSE; scope.raise = TRUE;
    __try { (void)wow_native_EnumPropsA(scope.window, property_callback); }
    __except(GetExceptionCode() == 0xE0470014u ?
        EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { caught = TRUE; }
    BORROW_CHECK(caught && scope.calls == 4 &&
        wow_user_runtime_current()->exclusive_held == held);
    scope.raise = FALSE; scope.remove = TRUE;
    BORROW_CHECK(wow_native_EnumPropsA(scope.window, property_callback) == -7);
    BORROW_CHECK(scope.calls == 6 && !GetPropA(scope.window, "T447 property string") &&
        !GetPropA(scope.window, MAKEINTATOM(0x1234)));
    BORROW_CHECK(DestroyWindow(scope.window));
    SetLastError(0x4567);
    native = EnumPropsA(scope.window, property_callback); error = GetLastError();
    SetLastError(0x4567);
    BORROW_CHECK(wow_native_EnumPropsA(scope.window, property_callback) == native);
    BORROW_CHECK(GetLastError() == error && scope.calls == 6 &&
        wow_user_runtime_current()->exclusive_held == held);
    fprintf(stderr, "WOW_PROPERTY_DISCOVERY_CCPU errors=%u held=%d atom=1 string=1 signed=1 stop=1 exception=1 removal=1 invalid=1\n",
        borrow_errors - before, held);
}

static void verify_native_window_thread_query(HWND window, BOOL dead, BOOL held)
{
    HWND forms[3] = {window, (HWND)(ULONG_PTR)LOWORD(window),
        (HWND)(LONG_PTR)(SHORT)LOWORD(window)};
    DWORD expected_pid = 0xcccccccc, expected_tid, expected_error;
    unsigned i, before = borrow_errors;
    SetLastError(0x4567);
    expected_tid = GetWindowThreadProcessId(window, &expected_pid);
    expected_error = GetLastError();
    if (dead) BORROW_CHECK(!expected_tid && expected_pid == 0xcccccccc);
    else BORROW_CHECK(expected_tid == GetCurrentThreadId() &&
        expected_pid == GetCurrentProcessId());
    for (i = 0; i < 3; ++i) {
        DWORD process = 0xcccccccc;
        SetLastError(0x4567);
        BORROW_CHECK(wow_native_GetWindowThreadProcessId(forms[i], &process) == expected_tid);
        BORROW_CHECK(process == expected_pid && GetLastError() == expected_error &&
            wow_user_runtime_current()->exclusive_held == held);
    }
    fprintf(stderr, "WOW_WINDOW_THREAD_QUERY_CCPU errors=%u held=%d dead=%d full=1 unsigned16=1 signed16=1 native_output=1\n",
        borrow_errors - before, held, dead);
}

static void verify_native_discovery(BOOL held)
{
    static wow_user_object_table objects;
    wow_task_order_process process = {0};
    wow_task_order_thread thread = {0};
    wow_user_runtime runtime = WOW_USER_RUNTIME_INITIALIZER;
    wow_user_runtime_thread binding = {0};
    discovery_fixture scope = {0};
    HWND desktop = GetDesktopWindow();
    DWORD native_error;
    BOOL caught = FALSE;
    unsigned before = borrow_errors;
    ZeroMemory(&objects, sizeof(objects));
    process.objects = &objects; thread.ppi = &process;
    BORROW_CHECK(wow_user_runtime_bind(&binding, &runtime, &thread, NULL));
    BORROW_CHECK(mvdm_softpc_wow_page_domain_refresh_window((ULONG)desktop));
    scope.parent = CreateWindowExA(0, "STATIC", "S2 discovery after snapshot",
        WS_POPUP, 0, 0, 32, 32, NULL, NULL, GetModuleHandle(NULL), NULL);
    BORROW_CHECK(scope.parent != NULL);
    if (!scope.parent) goto cleanup;
    BORROW_CHECK(mvdm_softpc_wow_page_domain_window_handle(LOWORD(scope.parent)) !=
        (ULONG)(ULONG_PTR)scope.parent);
    if (held) BORROW_CHECK(wow_user_runtime_enter(&binding));
    verify_property_discovery(held);
    SetLastError(0x1234);
    BORROW_CHECK(wow_native_FindWindowA("STATIC", "S2 discovery after snapshot") == scope.parent);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_window_handle(LOWORD(scope.parent)) ==
        (ULONG)(ULONG_PTR)scope.parent && binding.exclusive_held == held);
    BORROW_CHECK(wow_native_EnumWindows(discovery_window, (LPARAM)&scope));
    BORROW_CHECK(scope.calls == 1 && scope.children == 1 && binding.exclusive_held == held);
    BORROW_CHECK(wow_native_EnumThreadWindows(GetCurrentThreadId(), discovery_window, (LPARAM)&scope));
    BORROW_CHECK(scope.calls == 2 && scope.children == 2 && binding.exclusive_held == held);
    scope.child = CreateWindowExA(0, "STATIC", "Stop child", WS_CHILD,
        0, 0, 16, 16, scope.parent, (HMENU)173, GetModuleHandle(NULL), NULL);
    BORROW_CHECK(scope.child != NULL); scope.stop = TRUE;
    (void)wow_native_EnumChildWindows(scope.parent, discovery_child, (LPARAM)&scope);
    BORROW_CHECK(scope.children == 3);
    scope.raise = TRUE;
    __try { (void)wow_native_EnumChildWindows(scope.parent, discovery_child, (LPARAM)&scope); }
    __except(GetExceptionCode() == 0xE0470012u ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { caught = TRUE; }
    BORROW_CHECK(caught && binding.exclusive_held == held);
    scope.raise = FALSE;
    thread.ppi = NULL; /* Deliberate publication failure, not a native failure. */
    BORROW_CHECK(!wow_native_EnumChildWindows(scope.parent, discovery_child, (LPARAM)&scope));
    BORROW_CHECK(GetLastError() == ERROR_INVALID_STATE && scope.children == 4);
    BORROW_CHECK(!wow_native_FindWindowA("STATIC", "S2 discovery after snapshot"));
    BORROW_CHECK(GetLastError() == ERROR_INVALID_STATE);
    thread.ppi = &process;
    SetLastError(0x1234); BORROW_CHECK(!FindWindowA("S2 absent class", NULL)); native_error = GetLastError();
    SetLastError(0x1234); BORROW_CHECK(!wow_native_FindWindowA("S2 absent class", NULL));
    BORROW_CHECK(GetLastError() == native_error);
    BORROW_CHECK(wow_native_FindWindowA("STATIC", "S2 discovery after snapshot") == scope.parent);
    verify_native_window_thread_query(scope.parent, FALSE, held);
cleanup:
    if (binding.exclusive_held) BORROW_CHECK(wow_user_runtime_leave(&binding));
    if (scope.parent) {
        BORROW_CHECK(DestroyWindow(scope.parent));
        if (held) BORROW_CHECK(wow_user_runtime_enter(&binding));
        verify_native_window_thread_query(scope.parent, TRUE, held);
        if (binding.exclusive_held) BORROW_CHECK(wow_user_runtime_leave(&binding));
    }
    BORROW_CHECK(mvdm_softpc_wow_page_domain_refresh_window((ULONG)desktop));
    BORROW_CHECK(wow_user_runtime_unbind(&binding));
    fprintf(stderr, "WOW_DISCOVERY_CCPU errors=%u held=%d fresh=1 nested=1 stop=1 exception=1 failure=1 recovery=1\n", borrow_errors - before, held);
}

#endif

static BOOL verify_callback_borrow(HWND window, ULONG expected);
static void verify_observed_words_enrollment(void)
{
    wow_user_runtime runtime = WOW_USER_RUNTIME_INITIALIZER;
    wow_user_runtime_thread runtime_binding = {0};
    HWND window = CreateWindowExA(0, "STATIC", "Observed words", WS_POPUP,
        0, 0, 24, 24, NULL, NULL, GetModuleHandleA(NULL), NULL);
    WINDOWINFO info = {sizeof(info)};
    wow_user_borrow_scope outer = {0}, inner = {0};
    WW initial = {0}, *alias, *nested;
    ULONG full = (ULONG)(ULONG_PTR)window, before_free = 0, after_free = 0, largest;
    unsigned before = borrow_errors;
    BORROW_CHECK(window != NULL);
    if (!window) return;
    /* Public validation requires the same real execution-domain carrier
     * as its production caller. This row has no original task/callback,
     * so do not invent a TDB or register a success-only control provider. */
    if (!wow_user_runtime_bind(&runtime_binding, &runtime, NULL, NULL)) {
        BORROW_CHECK(FALSE);
        DestroyWindow(window);
        return;
    }
    BORROW_CHECK(GetWindowInfo(window, &info));
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&before_free, &largest) >= 0);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_refresh_window(full));
    BORROW_CHECK(wow_user_borrow_enter(&outer));
    alias = wow_user_borrow_window(window);
    BORROW_CHECK(alias != NULL);
    BORROW_CHECK(GetPropW(window, L"NTVDM.WOW.WindowWords") == NULL);
    {
        struct tagWND *state;
        ULONG stale = ((HIWORD(full) == 1u ? 2u : 1u) << 16) | LOWORD(full);
        SetLastError(0x7654);
        state = wow_user_borrow_window_state(window);
        BORROW_CHECK(!state && GetLastError() == 0x7654);
        BORROW_CHECK(wow_user_borrow_window((HWND)(ULONG_PTR)LOWORD(full)) == alias);
        BORROW_CHECK(wow_user_borrow_window((HWND)(LONG_PTR)(SHORT)LOWORD(full)) == alias);
        SetLastError(0x7654);
        BORROW_CHECK(wow_window_client_validate_window(window) == state);
        BORROW_CHECK(GetLastError() == 0x7654);
        BORROW_CHECK(wow_user_borrow_window_state((HWND)(ULONG_PTR)LOWORD(full)) == state);
        BORROW_CHECK(wow_user_borrow_window_state(
            (HWND)(ULONG_PTR)(0xffff0000u | LOWORD(full))) == state);
        BORROW_CHECK(wow_user_borrow_window_state((HWND)(ULONG_PTR)stale) == NULL);
        BORROW_CHECK(GetLastError() == ERROR_INVALID_WINDOW_HANDLE);
        BORROW_CHECK(wow_user_borrow_window_state(NULL) == NULL);
        BORROW_CHECK(GetLastError() == ERROR_INVALID_WINDOW_HANDLE);
        BORROW_CHECK(wow_window_client_validate_window((HWND)(ULONG_PTR)stale) == NULL);
        BORROW_CHECK(GetLastError() == ERROR_INVALID_WINDOW_HANDLE);
    }
    initial.hMod16 = 0x5678u;
    BORROW_CHECK(wow_window_words_attach_target(window, &initial, NULL, NULL));
    BORROW_CHECK(alias && alias->hMod16 == initial.hMod16);
    {
        wow_user_borrow_scope callback_outer = {0}, callback_inner = {0};
        ULONG backing = mvdm_softpc_wow_page_domain_borrow_window(full);
        BORROW_CHECK(backing != 0);
        BORROW_CHECK(wow_user_borrow_enter(&callback_outer));
        SetLastError(0x7654);
        BORROW_CHECK(wow_user_borrow_set_callback(window));
        BORROW_CHECK(GetLastError() == 0x7654 && verify_callback_borrow(window, backing));
        BORROW_CHECK(!wow_user_borrow_set_callback(window) &&
            GetLastError() == ERROR_ALREADY_EXISTS);
        BORROW_CHECK(wow_user_borrow_enter(&callback_inner));
        BORROW_CHECK(verify_callback_borrow(window, backing));
        BORROW_CHECK(wow_user_borrow_set_callback(window));
        BORROW_CHECK(wow_user_borrow_leave(&callback_inner));
        BORROW_CHECK(verify_callback_borrow(window, backing));
        BORROW_CHECK(wow_user_borrow_leave(&callback_outer));
        BORROW_CHECK(verify_callback_borrow(window, 0));
        if (backing) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
    }
    BORROW_CHECK(wow_user_borrow_enter(&inner));
    nested = wow_user_borrow_window(window);
    BORROW_CHECK(alias && nested == alias);
    initial.hMod16 = 0u;
    BORROW_CHECK(!wow_window_words_attach_target(window, &initial, NULL, NULL));
    BORROW_CHECK(alias && alias->hMod16 == 0x5678u);
    wow_window_words_detach(window);
    BORROW_CHECK(fixture_page_is_observed(full));
    BORROW_CHECK(DestroyWindow(window));
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_window_handle(LOWORD(full)));
    BORROW_CHECK(wow_user_borrow_leave(&inner));
    BORROW_CHECK(alias && alias->hMod16 == 0x5678u);
    BORROW_CHECK(wow_user_borrow_leave(&outer));
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&after_free, &largest) >= 0 &&
        before_free == after_free);
    BORROW_CHECK(wow_user_runtime_unbind(&runtime_binding));
    fprintf(stderr, "WOW_VIEW_WORDS_CCPU errors=%u same_alias=1 creator_words=1 duplicate_safe=1 nested_retirement=1\n",
        borrow_errors - before);
}

static int verify_native_class_ownership(ULONG teb)
{
    wow_class_lookup_context classes = {0};
    wow_class_lookup_entry *entry;
    ULONG free_before = 0, free_after = 0, largest = 0;
    unsigned before = borrow_errors, projected = 0;
    classes.client_module = GetModuleHandleW(L"user32.dll");
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_before, &largest) >= 0);
    BORROW_CHECK(wow_standard_classes_prepare(&classes, class_projection_callback));
    for (entry = classes.pclsPublicList; entry; entry = entry->next) {
        wow_standard_class_view native_class, by_name;
        wow_class_words_binding *again;
        BORROW_CHECK(wow_standard_class_describe(MAKEINTATOM(entry->atomClassName), &native_class));
        {
            WNDPROC selected_a = wow_control_client_procedure(entry->fnid, FALSE);
            WNDPROC selected_w = wow_control_client_procedure(entry->fnid, TRUE);
            BOOL list_alias = (entry->fnid == FNID_LISTBOX ||
                entry->fnid == FNID_COMBOLISTBOX) &&
                wow_control_client_procedure(FNID_LISTBOX, FALSE) ==
                wow_control_client_procedure(FNID_COMBOLISTBOX, FALSE);
            WNDCLASSEXW wide = {sizeof(wide)};
            if (entry->fnid == FNID_DIALOG) {
                selected_a = wow_dialog_window_procA;
                selected_w = wow_dialog_window_procW;
            }
            BORROW_CHECK(GetClassInfoExW(NULL, MAKEINTRESOURCEW(entry->atomClassName), &wide));
            if (!selected_a) selected_a = native_class.native.lpfnWndProc;
            if (!selected_w) selected_w = wide.lpfnWndProc;
            SetLastError(0x447a3001);
            /* /OPT:ICF may fold identical list procedures. Such an address
             * cannot identify either FNID. Only the ANSI entry is matched. */
            if (list_alias)
                BORROW_CHECK(wow_control_client_procedure(FNID_LISTBOX, TRUE) ==
                    wow_control_client_procedure(FNID_COMBOLISTBOX, TRUE));
            BORROW_CHECK(wow_class_words_match_native(&classes, selected_a) ==
                (list_alias ? 0 : entry->fnid));
            BORROW_CHECK(selected_w != NULL);
            if (selected_a != native_class.native.lpfnWndProc)
                BORROW_CHECK(!wow_class_words_match_native(&classes, native_class.native.lpfnWndProc));
            BORROW_CHECK(!wow_class_words_match_native(&classes, (WNDPROC)(ULONG_PTR)1));
            BORROW_CHECK(GetLastError() == 0x447a3001);
        }
        BORROW_CHECK(wow_standard_class_describe(native_class.native.lpszClassName, &by_name));
        BORROW_CHECK(by_name.atom == entry->atomClassName);
        again = wow_class_words_acquire(&classes, entry->atomClassName, (HANDLE)0x12345678u);
        BORROW_CHECK(wow_class_words_entry(again) == entry);
        wow_class_words_release(again);
        ++projected;
    }
    BORROW_CHECK(projected == 9);
    verify_native_class_creation(&classes, teb);
    BORROW_CHECK(wow_class_words_forget_native(&classes));
    BORROW_CHECK(classes.pclsPublicList == NULL);
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_after, &largest) >= 0 && free_after == free_before);
    fprintf(stderr, "WOW_CLASS_ALLOCATION before=%lu after=%lu\n", free_before, free_after);
    verify_native_class_window_ownership();
    verify_native_window_first_subclass();
#ifdef WOW_RECLAIM_FAILURE_FIXTURE
    verify_window_release();
#endif
    verify_observed_words_enrollment();
    fprintf(stderr, "WOW_NATIVE_CLASS_CCPU errors=%u registered=%u released=1\n",
        borrow_errors - before, projected);
    return borrow_errors == before;
}
#endif

static unsigned menu_callouts, menu_locked_callouts;
static BOOL cancel_menu_tracking;
static unsigned menu_tracking_callbacks;
static HMENU menu_tracking_other;
static wow_user_object_table *terminal_menu_objects;
static wow_cleanup_window *terminal_menu_window;
static BOOL terminal_menu_failed;
/* This low-level fixture owns the published WND directly rather than WW.
 * Match the production terminal owner's retained-backing contract now that
 * desktop relationships actually reference the published node. */
static BOOL retire_menu_fixture_window(wow_user_object_table *objects,
    HWND window, wow_cleanup_window *record)
{
    ULONG backing = 0;
    if (!wow_user_window_retire(objects, window, record, &backing)) return FALSE;
    return mvdm_softpc_wow_page_domain_release_retained_window(backing);
}

#ifdef WOW_WINDOW_BORROW_FIXTURE
static HWND rejected_menu_window;
static HMENU rejected_menu;

static LRESULT CALLBACK reject_menu_creation(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    if (message == WM_CREATE) {
        rejected_menu_window = window;
        rejected_menu = GetMenu(window);
        return -1;
    }
    return DefWindowProcA(window, message, wp, lp);
}

static BOOL verify_menu_creation_rollback(wow_user_runtime_thread *binding)
{
    static const WCHAR text[] = L"S2MenuCreationRollback";
    UNICODE_STRING name = {sizeof(text) - sizeof(WCHAR), sizeof(text), (PWSTR)text};
    wow_class_lookup_context classes = {0};
    wow_task_order_process *process = binding->thread->ppi;
    wow_class_lookup_context *previous = process->classes;
    WNDCLASSEXA cls = {sizeof(cls)};
    wow_window_dispatch_target target = {(DWORD)reject_menu_creation, NULL};
    CREATESTRUCTA request = {0};
    WW words = {0};
    DWORD class_words[2] = {0};
    ATOM atom = 0;
    HMENU menu = NULL;
    HWND window = NULL;
    unsigned mode;
    BOOL result = FALSE;
    process->classes = &classes;
    cls.hInstance = GetModuleHandleA(NULL);
    cls.lpfnWndProc = wow_window_class_creation_proc;
    cls.lpszClassName = "S2MenuCreationRollback";
    atom = wow_class_words_register_target(&classes, &cls, &name,
        class_words, NULL, &target);
    if (!atom) goto cleanup;
    request.lpszClass = cls.lpszClassName;
    request.hInstance = cls.hInstance;
    request.style = WS_OVERLAPPEDWINDOW;
    request.cx = request.cy = 100;
    for (mode = 0; mode != 2; ++mode) {
        menu = wow_menu_native_CreateMenu();
        if (!menu) goto cleanup;
        request.hMenu = menu;
        rejected_menu_window = NULL;
        rejected_menu = NULL;
        if (mode && !wow_user_runtime_enter(binding)) goto cleanup;
        window = fixture_window_create_boundA(binding->thread, atom, &request, &words, NULL);
        if (window || !rejected_menu_window || rejected_menu != menu ||
                IsWindow(rejected_menu_window) || IsMenu(menu) ||
                process->objects->entries[LOWORD(rejected_menu_window)].bType != TYPE_FREE ||
                process->objects->entries[LOWORD(menu)].bType != TYPE_FREE ||
                binding->exclusive_held != (BOOL)mode) goto cleanup;
        if (mode && !wow_user_runtime_leave(binding)) goto cleanup;
        menu = NULL;
    }
    result = TRUE;
cleanup:
    if (binding->exclusive_held && !wow_user_runtime_leave(binding)) result = FALSE;
    if (window) wow_native_DestroyWindow(window);
    if (menu && IsMenu(menu)) wow_menu_native_DestroyMenu(menu);
    if (atom && !wow_class_words_unregister(&classes, atom, cls.hInstance, NULL))
        result = FALSE;
    process->classes = previous;
    fprintf(stderr, "WOW_MENU_CREATION_ROLLBACK_CCPU result=%u modes=2\n", result);
    return result;
}
#endif

static LRESULT CALLBACK menu_callout_window(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    if (message == WM_NCCALCSIZE) {
        wow_user_runtime_thread *binding = wow_user_runtime_current();
        ++menu_callouts;
        if (binding && binding->exclusive_held) ++menu_locked_callouts;
    }
    if (message == WM_INITMENUPOPUP && cancel_menu_tracking) {
        wow_user_runtime_thread *binding = wow_user_runtime_current();
        ++menu_tracking_callbacks;
        if (binding && binding->exclusive_held) ++menu_locked_callouts;
        /* Native tracking reenters before any user interaction. Mutate the
         * menu, then cancel synchronously. The changes must persist. */
        if (wow_menu_native_CheckMenuItem((HMENU)wp, 71u, MF_UNCHECKED) == (DWORD)-1)
            ++menu_locked_callouts;
        /* The callback can also change an unrelated detached native menu. */
        if (CheckMenuItem(menu_tracking_other, 99u, MF_CHECKED) == (DWORD)-1)
            ++menu_locked_callouts;
        if (!EndMenu()) ++menu_locked_callouts;
        return 0;
    }
    if (message == WM_NCDESTROY && terminal_menu_objects) {
        if (!retire_menu_fixture_window(terminal_menu_objects, window,
                terminal_menu_window)) terminal_menu_failed = TRUE;
    }
    return DefWindowProcA(window, message, wp, lp);
}

static int __cdecl compare_menu_low_word(const void *left, const void *right)
{
    WORD a = LOWORD(*(const HMENU *)left), b = LOWORD(*(const HMENU *)right);
    return (a > b) - (a < b);
}
static BOOL verify_menu_retirement_cost(wow_task_order_process *process)
{
    const unsigned counts[] = {1, 8, 16, 32};
    HMENU survivors[16] = {0}, menus[32] = {0};
    unsigned mode, sample, i, count = 0;
    unsigned samples = GetEnvironmentVariableW(L"WOW_MENU_RETIRE_BENCH", NULL, 0) ? 9 : 1;
    LARGE_INTEGER frequency, start, end;
    BOOL result = FALSE;
    QueryPerformanceFrequency(&frequency);
    for (i = 0; i < ARRAYSIZE(survivors); ++i) {
        survivors[i] = CreatePopupMenu();
        if (!survivors[i] || !wow_menu_client_register_created(process, 0x4321u, survivors[i])) goto done;
    }
    for (mode = 0; mode < ARRAYSIZE(counts); ++mode) for (sample = 0; sample < samples; ++sample) {
        ULONG table_limit;
        result = FALSE;
        count = counts[mode];
        for (i = 0; i < count; ++i) {
            menus[i] = CreatePopupMenu();
            if (!menus[i] || !wow_menu_client_register_created(process, 0x4321u, menus[i])) goto done;
        }
        qsort(menus, count, sizeof(*menus), compare_menu_low_word);
        /* Reverse table order forces the old repeated-pass dependency path.
         * Wide mode has one parent; the other modes form a native chain. */
        for (i = 1; i < count; ++i)
            if (!AppendMenuA(menus[mode == 3 ? count - 1 : i], MF_POPUP,
                    (UINT_PTR)menus[i-1], "Retirement")) goto done;
        if (!DestroyMenu(menus[count-1])) goto done;
        table_limit = process->objects->last_handle;
        QueryPerformanceCounter(&start);
        result = wow_menu_client_retire_destroyed(process);
        QueryPerformanceCounter(&end);
        if (!result) goto done;
        for (i = 0; i < count; ++i) {
            if (IsMenu(menus[i]) || process->objects->entries[LOWORD(menus[i])].bType != TYPE_FREE) {
                result = FALSE; goto done;
            }
            menus[i] = NULL;
        }
        for (i = 0; i < ARRAYSIZE(survivors); ++i)
            if (!IsMenu(survivors[i]) || wow_menu_client_full_handle(process->objects, survivors[i]) != survivors[i]) {
                result = FALSE; goto done;
            }
        fprintf(stderr, "menu_retirement mode=%u sample=%u count=%u wide=%u table=%lu us=%.3f\n",
            mode, sample, count, mode == 3, table_limit,
            (double)(end.QuadPart-start.QuadPart)*1e6/frequency.QuadPart);
    }
    result = TRUE;
done:
    for (i = ARRAYSIZE(menus); i; --i) if (menus[i-1] && IsMenu(menus[i-1])) DestroyMenu(menus[i-1]);
    for (i = 0; i < ARRAYSIZE(survivors); ++i) if (survivors[i] && IsMenu(survivors[i])) DestroyMenu(survivors[i]);
    if (!wow_menu_client_retire_destroyed(process)) result = FALSE;
    if (result) fprintf(stderr, "WOW_MENU_RETIREMENT_COST chain=3 wide=1 survivors=16 retired=1\n");
    return result;
}

static BOOL menu_checked(HMENU menu, UINT id)
{
    UINT state = GetMenuState(menu, id, MF_BYCOMMAND);
    return state != (UINT)-1 && (state & MF_CHECKED) != 0;
}

static BOOL verify_native_menu_entry(wow_task_order_process *process)
{
    wow_user_runtime runtime = WOW_USER_RUNTIME_INITIALIZER;
    wow_user_task_lifecycle native_owner = {0};
    wow_user_runtime_thread binding = {0};
    wow_task_order_thread thread = {0};
    wow_task_order_entry task = {0};
    wow_task_client_info client = {0};
    HMENU root = NULL, child = NULL, alias;
    HWND window = NULL, short_window;
    wow_cleanup_window window_record = {0};
    WNDCLASSA window_class = {0};
    BOOL published = FALSE;
    BOOL result = FALSE;
    const char *step = "bind";
    thread.ppi = process;
    thread.ptdb = &task;
    /* Resource-only fixture has no scheduler; CLIENTINFO selects the format. */
    thread.pClientInfo = &client;
    client.dwTIFlags = WOW_TASK_TIF_16BIT;
    task.hTaskWow = 0x4321u;
    runtime.lifecycle = &native_owner; /* No second task/handoff in this fixture. */
    if (!wow_user_runtime_bind(&binding, &runtime, &thread, NULL)) return FALSE;
    if (!verify_menu_retirement_cost(process)) goto cleanup;
#ifdef WOW_WINDOW_BORROW_FIXTURE
    if (callback_failure_kind) {
        HANDLE signal = OpenEventA(EVENT_MODIFY_STATE, FALSE, native_failure_signal);
        if (!signal) goto cleanup;
        if (!strcmp(callback_failure_kind, "--native-entry-failure")) {
            wow_user_native_call call;
            if (!wow_user_runtime_enter(&binding)) { CloseHandle(signal); goto cleanup; }
            runtime.owner_thread_id ^= 1u;
            SetEvent(signal); CloseHandle(signal);
            (void)wow_user_native_call_begin(&call, NULL);
        } else if (!strcmp(callback_failure_kind, "--callback-owner-failure")) {
            wow_task_callback_scope scope = {0};
            /* Inject a lock already held at the actual return boundary.
             * Production leave must not report a normal callback result.
             * This tests restoration rejection, not entry/scheduler policy. */
            scope.binding = &binding;
            if (!wow_user_runtime_enter(&binding)) { CloseHandle(signal); goto cleanup; }
            SetEvent(signal); CloseHandle(signal);
            (void)wow_task_callback_leave(&scope);
        } else {
            wow_user_borrow_scope outer, inner;
            if (!wow_user_borrow_enter(&outer) || !wow_user_borrow_enter(&inner)) {
                CloseHandle(signal); goto cleanup;
            }
            SetEvent(signal); CloseHandle(signal);
            wow_user_borrow_leave_required(&outer);
        }
        /* Reaching this point is failure even if ordinary cleanup succeeds. */
        return FALSE;
    }
#endif
    {
        wow_user_native_call call;
        MSG message;
        step = "native-removed-message";
        PeekMessageA(&message, NULL, WM_APP + 93, WM_APP + 93, PM_NOREMOVE);
        if (!PostThreadMessageA(GetCurrentThreadId(), WM_APP + 93, 173u, 97u) ||
                !wow_user_native_call_begin(&call, NULL)) goto cleanup;
        if (thread.execution != &call.execution || wow_task_execution_ready(&thread) ||
                call.execution_held) goto cleanup;
        if (!PeekMessageA(&message, NULL, WM_APP + 93, WM_APP + 93, PM_REMOVE) ||
                message.wParam != 173u || message.lParam != 97u) goto cleanup;
        if (PeekMessageA(&message, NULL, WM_APP + 93, WM_APP + 93, PM_NOREMOVE)) goto cleanup;
#ifdef WOW_WINDOW_BORROW_FIXTURE
        if (native_failure_signal) {
            HANDLE signal = OpenEventA(EVENT_MODIFY_STATE, FALSE, native_failure_signal);
            if (!signal) goto cleanup;
            SetEvent(signal); CloseHandle(signal);
            thread.ppi = NULL; /* Deliberate required-publication fault after consumption. */
        }
#endif
        if (!wow_user_native_call_end(&call)) goto cleanup;
#ifdef WOW_WINDOW_BORROW_FIXTURE
        if (native_failure_signal) goto cleanup;
#endif
        if (thread.execution || !wow_task_execution_ready(&thread)) goto cleanup;
        if (PeekMessageA(&message, NULL, WM_APP + 93, WM_APP + 93, PM_NOREMOVE)) goto cleanup;
        fprintf(stderr, "WOW_REMOVED_MESSAGE_CCPU consumed_once=1 restored=1 no_replay=1\n");
        fprintf(stderr, "WOW_RESOURCE_EXECUTION_SCOPE ready=1 restored=1 no_scheduler=1\n");
    }
    {
        wow_user_native_call call;
        BOOL accepted;
        DWORD error;
        step = "missing-lifecycle-rejected";
        runtime.lifecycle = NULL;
        accepted = wow_user_native_call_begin(&call, NULL);
        error = GetLastError();
        runtime.lifecycle = &native_owner;
        if (accepted || error != ERROR_INVALID_STATE || binding.exclusive_held)
            goto cleanup;
    }
#ifdef WOW_RESOURCE_CLIENT_FIXTURE
    {
        extern int __cdecl wow_original_menu_resource_fixture(void);
        extern int __cdecl wow_original_menu_thunk_fixture(void);
        step = "bound-original-resource-client";
        if (wow_original_menu_resource_fixture()) goto cleanup;
        step = "bound-original-menu-thunks";
        if (wow_original_menu_thunk_fixture()) goto cleanup;
    }
#endif
    {
        /* The selected provider ABI maps original FASTCALL to stdcall. */
        extern ULONG WINAPI WU32CreateMenu(PVOID);
        extern ULONG WINAPI WU32CreatePopupMenu(PVOID);
        ULONG menu16, popup16;
        step = "original-menu-thunk-creation";
        menu16 = WU32CreateMenu(NULL);
        popup16 = WU32CreatePopupMenu(NULL);
        root = wow_menu_client_full_handle(process->objects, (HMENU)(ULONG_PTR)menu16);
        child = wow_menu_client_full_handle(process->objects, (HMENU)(ULONG_PTR)popup16);
        if (!menu16 || !popup16 || !root || !child ||
                *(DWORD *)process->objects->entries[LOWORD(root)].phead != task.hTaskWow ||
                *(DWORD *)process->objects->entries[LOWORD(child)].phead != task.hTaskWow)
            goto cleanup;
        if (!wow_menu_native_DestroyMenu(root)) goto cleanup;
        root = NULL;
        if (!wow_menu_native_DestroyMenu(child)) goto cleanup;
        child = NULL;
        fprintf(stderr, "WOW_ORIGINAL_MENU_ENTRY_CCPU create=1 popup=1 registered=1\n");
    }
    {
        extern HMENU WINAPI CreateMenuFromResource(LPBYTE);
        WORD resource[] = {0, 0, MF_POPUP | MF_END, 'P', 0,
            MF_END, 31, 'C', 0};
        /* Extended root succeeds in allocating before its invalid item is
         * rejected; the original parser must retire that allocation too. */
        DWORD invalid[] = {0x00040001, 0, 0x80000000, 0, 23, 0x80, 0};
        DWORD invalid_child[] = {0x00040001,0,0,0,23,0x00500081,0,
            0,0x80000000,0,24,0x80,0};
        WORD version[] = {2,0};
        DWORD extended[] = {0x00040001,77,0,0,51,0x00580080,0};
        WORD empty_owner[] = {0,0,MF_OWNERDRAW | MF_END,41,0};
        WORD owner_resource[] = {0,0,MF_END | MF_OWNERDRAW,23,0x5678,0x1234,0};
        MENUITEMINFOW info = {sizeof(info)};
        ULONG i, before = 0, after = 0;
        step = "original-resource-creation";
        root = CreateMenuFromResource((LPBYTE)resource);
        child = root ? GetSubMenu(root, 0) : NULL;
        if (!root || !child ||
                process->objects->entries[LOWORD(root)].bType != TYPE_MENU ||
                process->objects->entries[LOWORD(child)].bType != TYPE_MENU ||
                *(DWORD *)process->objects->entries[LOWORD(root)].phead != task.hTaskWow ||
                *(DWORD *)process->objects->entries[LOWORD(child)].phead != task.hTaskWow)
            goto cleanup;
        if (GetMenuItemCount(root) != 1 || GetMenuItemCount(child) != 1 ||
                GetMenuItemID(child, 0) != 31u) goto cleanup;
        if (!wow_menu_native_DestroyMenu(root) || IsMenu(child) ||
                process->objects->entries[LOWORD(root)].bType != TYPE_FREE ||
                process->objects->entries[LOWORD(child)].bType != TYPE_FREE)
            goto cleanup;
        root = child = NULL;
        step = "original-resource-extended-and-ownerdraw";
        client.dwTIFlags = 0;
        root = CreateMenuFromResource((LPBYTE)extended);
        if (!root || GetMenuItemID(root, 0) != 51 ||
                !wow_menu_native_DestroyMenu(root)) goto cleanup;
        client.dwTIFlags = WOW_TASK_TIF_16BIT;
        root = CreateMenuFromResource((LPBYTE)empty_owner);
        info.fMask = MIIM_DATA | MIIM_FTYPE;
        if (!root || !GetMenuItemInfoW(root, 0, TRUE, &info) ||
                info.dwItemData || !(info.fType & MFT_OWNERDRAW) ||
                !wow_menu_native_DestroyMenu(root)) goto cleanup;
        client.dwTIFlags = 0;
        root = CreateMenuFromResource((LPBYTE)owner_resource);
        if (!root || !GetMenuItemInfoW(root, 0, TRUE, &info) ||
                info.dwItemData != (ULONG_PTR)&owner_resource[4] ||
                !wow_menu_native_DestroyMenu(root)) goto cleanup;
        root = NULL;
        for (i = 0; i <= process->objects->last_handle; ++i)
            if (process->objects->entries[i].bType != TYPE_FREE) ++before;
        step = "original-resource-failure-cleanup";
        client.dwTIFlags = WOW_TASK_TIF_16BIT;
        if (CreateMenuFromResource((LPBYTE)version) != NULL) goto cleanup;
        for (i = 0; i != 64; ++i) {
            if (CreateMenuFromResource((LPBYTE)invalid) != NULL ||
                    GetLastError() != ERROR_INVALID_DATA ||
                    CreateMenuFromResource((LPBYTE)invalid_child) != NULL)
                goto cleanup;
        }
        for (i = 0; i <= process->objects->last_handle; ++i)
            if (process->objects->entries[i].bType != TYPE_FREE) ++after;
        if (before != after) goto cleanup;
        fprintf(stderr, "WOW_RESOURCE_MENU_CCPU registered=1 nested=1 rollback=1\n");
    }
    {
        HMENU short_root;
        step = "unowned-native-menu-alias";
        root = CreatePopupMenu();
        child = CreatePopupMenu();
        if (!root || !child || !AppendMenuA(child, MF_STRING, 61, "Native") ||
                !AppendMenuA(root, MF_POPUP, (UINT_PTR)child, "Popup")) goto cleanup;
        short_root = (HMENU)(LONG_PTR)(SHORT)LOWORD(root);
        alias = (HMENU)(LONG_PTR)(SHORT)LOWORD(child);
        if (wow_menu_native_CheckMenuItem(alias, 61u, MF_CHECKED) == (DWORD)-1 ||
                !menu_checked(child, 61u) ||
                !wow_menu_native_AppendMenuA(short_root, MF_STRING, 62u, "Native sibling") ||
                GetSubMenu(root, 0) != child || GetMenuItemID(root, 1) != 62u ||
                process->objects->entries[LOWORD(root)].bType != TYPE_FREE ||
                process->objects->entries[LOWORD(child)].bType != TYPE_FREE ||
                !wow_menu_native_DestroyMenu(short_root) || IsMenu(child) || IsMenu(root))
            goto cleanup;
        root = child = NULL;
        fprintf(stderr, "WOW_MENU_EXTERNAL_ALIAS_CCPU unowned=1 short=1 recursive=1\n");
    }
    step = "create";
    root = wow_menu_native_CreateMenu();
    child = wow_menu_native_CreatePopupMenu();
    if (!root || !child) goto cleanup;
    alias = (HMENU)(LONG_PTR)(SHORT)LOWORD(child);
    /* Original HMENU32 sign-extends, including popup operands, not just roots. */
    step = "append";
    if (!wow_menu_native_AppendMenuA(alias, MF_STRING, 71u, "Leaf") ||
            !wow_menu_native_AppendMenuA(root, MF_POPUP, (UINT_PTR)alias, "Root"))
        goto cleanup;
    step = "native-tree-and-check";
    if (GetMenuItemCount(root) != 1 || GetSubMenu(root, 0) != child ||
            wow_menu_client_full_handle(process->objects,
                (HMENU)(ULONG_PTR)MAKELONG(LOWORD(child), HIWORD(child) == 1 ? 2 : 1)) ||
            wow_menu_native_CheckMenuItem(alias, 71u, MF_CHECKED) == (DWORD)-1 ||
            !menu_checked(child, 71u))
        goto cleanup;
    step = "set-menu-callout";
    window_class.lpfnWndProc = menu_callout_window;
    window_class.hInstance = GetModuleHandle(NULL);
    window_class.lpszClassName = "T447MenuCallout";
    if (!RegisterClassA(&window_class)) goto cleanup;
    window = CreateWindowA(window_class.lpszClassName, "Menu callout",
        WS_OVERLAPPEDWINDOW, 0, 0, 240, 160, NULL, NULL,
        window_class.hInstance, NULL);
    if (!window) goto cleanup;
    published = wow_user_window_publish(process->objects, window, &window_record, &thread);
    if (!published || !wow_user_runtime_enter(&binding)) goto cleanup;
    /* These are the exact HWND32-shaped original wuwind/wuser operations
     * admitted by T473 S9.  A current full handle remains a separate native
     * adapter contract; this witness proves that the low-word carrier reaches
     * the published window and that Z-order commands are not misread as an
     * object whose low word happens to be 0 or 1. */
    short_window = (HWND)(ULONG_PTR)LOWORD(window);
    step = "short-window-wrapper-identity";
    if (!wow_native_MoveWindow(short_window, 4, 6, 240, 160, FALSE) ||
            !wow_native_SetWindowPos(short_window, HWND_TOP, 0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE) ||
            !wow_native_SetWindowPos(short_window, HWND_BOTTOM, 0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE) ||
            !wow_native_SetWindowPos(short_window, HWND_TOPMOST, 0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE) ||
            !wow_native_SetWindowPos(short_window, HWND_NOTOPMOST, 0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE)) goto cleanup;
    (void)wow_native_ShowWindow(short_window, SW_SHOWNOACTIVATE);
    if (!IsWindowVisible(window)) goto cleanup;
    (void)wow_native_SetCapture(short_window);
    if (GetCapture() != window || !wow_native_ReleaseCapture()) goto cleanup;
    menu_callouts = menu_locked_callouts = 0;
    if (!wow_menu_native_SetMenu((HWND)(ULONG_PTR)LOWORD(window), root) ||
            wow_menu_native_GetMenu((HWND)(ULONG_PTR)LOWORD(window)) != root ||
            !binding.exclusive_held ||
            !menu_callouts || menu_locked_callouts ||
            GetMenu(window) != root) goto cleanup;
    step = "draw-menu-callout";
    if (!wow_menu_native_DrawMenuBar((HWND)(ULONG_PTR)LOWORD(window)) || !binding.exclusive_held ||
            menu_locked_callouts) goto cleanup;
    step = "highlight-short-window-carrier";
    if (!wow_menu_native_HiliteMenuItem((HWND)(ULONG_PTR)LOWORD(window), root,
            0u, MF_BYPOSITION | MF_HILITE) || !binding.exclusive_held ||
            !wow_menu_native_HiliteMenuItem((HWND)(ULONG_PTR)LOWORD(window), root,
            0u, MF_BYPOSITION | MF_UNHILITE) || !binding.exclusive_held)
        goto cleanup;
    step = "private-system-menu-observation-and-revert";
    {
        HMENU system_menu = wow_menu_native_GetSystemMenu((HWND)(ULONG_PTR)LOWORD(window), FALSE);
        if (!system_menu || !binding.exclusive_held ||
                process->objects->entries[LOWORD(system_menu)].bType != TYPE_FREE)
            goto cleanup;
        /* Querying a second time from another task is not proof that this
         * task allocated the private native copy. Revert remains USER-owned. */
        task.hTaskWow = 0x9876u;
        if (wow_menu_native_GetSystemMenu((HWND)(ULONG_PTR)LOWORD(window), FALSE) != system_menu ||
                process->objects->entries[LOWORD(system_menu)].bType != TYPE_FREE)
            goto cleanup;
        task.hTaskWow = 0x4321u;
        if (wow_menu_native_GetSystemMenu((HWND)(ULONG_PTR)LOWORD(window), TRUE) != NULL ||
                !binding.exclusive_held || IsMenu(system_menu) ||
                process->objects->entries[LOWORD(system_menu)].bType != TYPE_FREE)
            goto cleanup;
        fprintf(stderr, "WOW_SYSTEM_MENU_CCPU unowned=1 owner_preserved=1 revert_retired=1\n");
    }
    step = "popup-tracking-cancelled-mutation";
    menu_tracking_other = wow_menu_native_CreatePopupMenu();
    if (!menu_tracking_other || !wow_menu_native_AppendMenuA(menu_tracking_other,
            MF_STRING, 99u, "Detached callback target")) goto cleanup;
    cancel_menu_tracking = TRUE;
    menu_tracking_callbacks = 0;
    {
        BOOL tracked = wow_menu_native_TrackPopupMenu(alias, TPM_RETURNCMD,
            0, 0, 0, (HWND)(ULONG_PTR)LOWORD(window), NULL);
        cancel_menu_tracking = FALSE;
        if (tracked || menu_tracking_callbacks != 1 || menu_locked_callouts ||
                !binding.exclusive_held) goto cleanup;
        if (GetMenuState(child, 71u, MF_BYCOMMAND) & MF_CHECKED ||
                !menu_checked(menu_tracking_other, 99u)) goto cleanup;
        if (!wow_menu_native_DestroyMenu(menu_tracking_other)) goto cleanup;
        menu_tracking_other = NULL;
        fprintf(stderr, "WOW_MENU_TRACKING_CCPU cancelled=1 reentered=1 unlocked=1 mutation_visible=1 detached_visible=1\n");
    }
    step = "post-tracking-window-menu";
    if (wow_menu_native_GetMenu(short_window) != root || GetSubMenu(root, 0) != child)
        goto cleanup;
    /* Mutation wrappers must also preserve an inherited lock on success
     * and a native lookup failure, without changing task ownership. */
    step = "post-tracking-mutation-lock";
    if (wow_menu_native_CheckMenuItem(alias, 71u, MF_UNCHECKED) == (DWORD)-1 ||
            !binding.exclusive_held ||
            wow_menu_native_CheckMenuItem(alias, 999u, MF_CHECKED) != (DWORD)-1 ||
            !binding.exclusive_held ||
            wow_menu_native_CheckMenuItem(alias, 71u, MF_CHECKED) == (DWORD)-1 ||
            !binding.exclusive_held) goto cleanup;
    step = "post-tracking-detach";
    if (!wow_menu_native_SetMenu((HWND)(ULONG_PTR)LOWORD(window), NULL) || !binding.exclusive_held ||
            GetMenu(window) || !wow_user_runtime_leave(&binding)) goto cleanup;
    step = "post-tracking-retirement";
    if (!retire_menu_fixture_window(process->objects, window, &window_record))
        goto cleanup;
    published = FALSE;
    if (!wow_native_DestroyWindow(window)) goto cleanup;
    window = NULL;
    step = "delete-submenu-retirement";
    {
        HMENU nested = wow_menu_native_CreatePopupMenu();
        if (!nested) goto cleanup;
        if (!wow_menu_native_AppendMenuA(child, MF_POPUP, (UINT_PTR)nested, "Nested")) {
            wow_menu_native_DestroyMenu(nested);
            goto cleanup;
        }
        if (!wow_menu_native_DeleteMenu(child, 1u, MF_BYPOSITION) || IsMenu(nested) ||
                process->objects->entries[LOWORD(nested)].bType != TYPE_FREE ||
                GetMenuItemCount(child) != 1) goto cleanup;
    }
    step = "remove-and-destroy";
    if (!menu_checked(child, 71u) ||
            wow_menu_native_CheckMenuItem(alias, 999u, MF_CHECKED) != (DWORD)-1 ||
            !menu_checked(child, 71u) ||
            !wow_menu_native_RemoveMenu(root, 0u, MF_BYPOSITION) ||
            GetMenuItemCount(root) != 0 || !IsMenu(child) ||
            !wow_menu_native_DestroyMenu(root)) goto cleanup;
    root = NULL;
    if (!wow_menu_native_DestroyMenu(alias) || IsMenu(child) ||
            process->objects->entries[LOWORD(child)].bType != TYPE_FREE)
        goto cleanup;
    child = NULL;
    step = "implicit-window-destruction-menu-retirement";
    {
        unsigned mode;
        for (mode = 0; mode != 2; ++mode) {
            MSG message = {0};
            root = wow_menu_native_CreateMenu();
            if (!root) goto cleanup;
            window = CreateWindowA(window_class.lpszClassName, "Implicit close",
                WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, NULL, root,
                window_class.hInstance, NULL);
            if (!window) goto cleanup;
            published = wow_user_window_publish(process->objects, window, &window_record, &thread);
            if (!published || wow_menu_native_GetMenu(window) != root ||
                    wow_menu_native_GetMenu((HWND)(ULONG_PTR)LOWORD(window)) != root) goto cleanup;
            terminal_menu_objects = process->objects;
            terminal_menu_window = &window_record;
            terminal_menu_failed = FALSE;
            message.hwnd = window; message.message = WM_CLOSE;
            if (mode) (void)wow_native_DispatchMessageA(&message);
            else (void)wow_native_DefWindowProcA(window, WM_CLOSE, 0, 0);
            terminal_menu_objects = NULL;
            if (terminal_menu_failed || IsWindow(window) || IsMenu(root) ||
                    process->objects->entries[LOWORD(window)].bType != TYPE_FREE ||
                    process->objects->entries[LOWORD(root)].bType != TYPE_FREE ||
                    binding.exclusive_held) goto cleanup;
            published = FALSE;
            root = NULL; window = NULL;
        }
        fprintf(stderr, "WOW_MENU_NATIVE_RETURN_CCPU default_close=1 dispatch_close=1 retired=1 lock_restored=1\n");
    }
#ifdef WOW_WINDOW_BORROW_FIXTURE
    step = "implicit-creation-failure-menu-retirement";
    if (!verify_menu_creation_rollback(&binding)) goto cleanup;
#endif
    result = TRUE;
cleanup:
    cancel_menu_tracking = FALSE;
    if (menu_tracking_other) DestroyMenu(menu_tracking_other);
    menu_tracking_other = NULL;
    terminal_menu_objects = NULL;
    if (!result) fprintf(stderr, "WOW_NATIVE_MENU_ENTRY_FAILED step=%s error=%lu\n",
        step, GetLastError());
    if (binding.exclusive_held && !wow_user_runtime_leave(&binding)) result = FALSE;
    if (published && !retire_menu_fixture_window(process->objects, window,
            &window_record)) result = FALSE;
    if (window && !wow_native_DestroyWindow(window)) result = FALSE;
    if (window_class.lpszClassName)
        UnregisterClassA(window_class.lpszClassName, window_class.hInstance);
    if (root && IsMenu(root)) DestroyMenu(root);
    if (child && IsMenu(child)) DestroyMenu(child);
    if (!wow_menu_client_retire_destroyed(process)) result = FALSE;
    if (!wow_user_runtime_unbind(&binding)) result = FALSE;
    fprintf(stderr, "WOW_NATIVE_MENU_ENTRY_CCPU result=%u\n", result);
    return result;
}

static BOOL verify_callback_borrow(HWND window, ULONG expected)
{
    ULONG backing = 0xdeadbeefu;
    BOOL matched;
    SetLastError(0x7654);
    if (!mvdm_softpc_wow_page_domain_borrow_callback_window(
            (ULONG)(ULONG_PTR)window, &backing)) return FALSE;
    matched = backing == expected && GetLastError() == 0x7654;
    if (backing && !mvdm_softpc_wow_page_domain_release_window(backing)) return FALSE;
    return matched;
}

static BOOL verify_client_context_projection(ULONG teb, HWND window, ULONG backing)
{
    ULONG a[2] = {0}, b[2] = {0}, alias[2], rejected[2] = {0xdeadbeefu, 0xcafebabeu};
    ULONG pair[2] = {(ULONG)(ULONG_PTR)window, backing};
    ULONG bad[2] = {(ULONG)(ULONG_PTR)window ^ 0x10000u, backing};
    ULONG version = c_sas_dw_at(teb + 0x50u), cr3 = c_getCR3();
    ULONG self = c_sas_dw_at(teb + 0x18u), desktop = c_sas_dw_at(teb + 0x5cu);
    ULONG delta = c_sas_dw_at(teb + 0x60u);
    /* Actual CCPU/SAS view, including the currently retired but pinned WND.
     * The context snapshot never acquires or substitutes for its owner. */
    SetLastError(0x7654);
    if (!mvdm_softpc_wow_page_domain_exchange_client_context(a, 0x030au, NULL) ||
            GetLastError() != 0x7654 || a[0] != pair[0] || a[1] != pair[1] ||
            c_sas_dw_at(teb + 0x50u) != 0x030au ||
            fixture_callback_window() || fixture_callback_token()) return FALSE;
    if (!mvdm_softpc_wow_page_domain_exchange_client_context(b, 0x0400u, a) ||
            b[0] || b[1] || c_sas_dw_at(teb + 0x50u) != 0x0400u ||
            !verify_callback_borrow(window, backing)) return FALSE;
    if (mvdm_softpc_wow_page_domain_exchange_client_context(rejected, 0x9999u, bad) ||
            GetLastError() != ERROR_INVALID_STATE || rejected[0] != 0xdeadbeefu ||
            rejected[1] != 0xcafebabeu || c_sas_dw_at(teb + 0x50u) != 0x0400u ||
            !verify_callback_borrow(window, backing)) return FALSE;
    if (!mvdm_softpc_wow_page_domain_exchange_client_context(a, 0x030au, b) ||
            a[0] != pair[0] || a[1] != pair[1]) return FALSE;
    CopyMemory(alias, a, sizeof(alias));
    if (!mvdm_softpc_wow_page_domain_exchange_client_context(alias, 0x0400u, alias) ||
            alias[0] || alias[1] || !verify_callback_borrow(window, backing)) return FALSE;
    c_setCR3(cr3 ^ 0x1000u);
    {
        BOOL invalid = mvdm_softpc_wow_page_domain_exchange_client_context(
            rejected, 0x9999u, NULL);
        c_setCR3(cr3);
        if (invalid || rejected[0] != 0xdeadbeefu || rejected[1] != 0xcafebabeu ||
                c_sas_dw_at(teb + 0x50u) != 0x0400u ||
                !verify_callback_borrow(window, backing)) return FALSE;
    }
    if (!mvdm_softpc_wow_page_domain_exchange_client_context(NULL, version, pair) ||
            c_sas_dw_at(teb + 0x18u) != self ||
            c_sas_dw_at(teb + 0x5cu) != desktop ||
            c_sas_dw_at(teb + 0x60u) != delta ||
            !verify_callback_borrow(window, backing)) return FALSE;
    fprintf(stderr, "WOW_CLIENT_CONTEXT_CCPU versions=2 suspended=1 retired=1 alias=1 rejected=2 shared=unchanged errors=0\n");
    return TRUE;
}

static int run_fixture(void)
{
    session owner;
    uint32_t first_physical = 0u;
    uint32_t second_physical = 0u;
    uint32_t first_tick;
    uint32_t original_gdt = 0u;
    uint16_t original_gdt_limit = 0u;
    ULONG dosx_gdt = 0u;
    uint32_t wow_gdt;
    uint32_t low, high, teb;
    HWND geometry_window = NULL, id_window = NULL;
    HMENU native_root = NULL, native_submenu = NULL;
    static wow_user_object_table object_table;
    wow_task_order_process menu_process = { 0 };
    static wow_cleanup_window object_storage;
    static BYTE thread_storage;
    int sas_started = 0;
    int guest_memory_started = 0;
    int passed = 0;
    char const *stage = "initial";
#ifdef WOW_WINDOW_BORROW_FIXTURE
    unsigned shutdown_disposals = 0;
    BOOL shutdown_storage_armed = FALSE;
    HWND shutdown_window = NULL;
#endif

    /* A worker domain is never a process-global fallback: without a bound
     * session or protected mode, admission must leave no published view. */
    stage = "provider-binding";
    if (!ntvdm_dpmi_initialize()) goto done;
    stage = "unbound-rejection";
    if (mvdm_softpc_wow_page_domain_enter() ||
        mvdm_softpc_wow_page_domain_active() ||
        fixture_page_guest_teb() != 0u) goto done;
    stage = "session";
    session_initialize(&owner, 41u);
    if (!session_activate(&owner) || !session_thread_bind(&owner)) goto done;
    sas_init(0x00800000u);
    sas_started = 1;
    c_cpu_init();
    stage = "guest-memory";
    if (!mvdm_softpc_guest_memory_begin(&owner)) goto done;
    guest_memory_started = 1;
    if (!setup_global_data_ptr()) goto done;
    setup_vga_globals();
    /* sas_init owns the native arena; sas_term retires it once. */
    stage = "real-mode-rejection";
    if (mvdm_softpc_wow_page_domain_enter() ||
        mvdm_softpc_wow_page_domain_active()) goto done;
    original_gdt = c_getGDT_BASE();
    original_gdt_limit = c_getGDT_LIMIT();
    stage = "dosx-gdt";
    if (VdmAllocateVirtualMemory(&dosx_gdt, 4096u, TRUE) < 0) goto done;
    c_sas_fills(dosx_gdt, 0u, 4096u);
    c_setGDT_BASE_LIMIT(dosx_gdt, 0xfffu);
    c_setMSW((uint16_t)(c_getMSW() | CR0_PE));
    c_setCR0(CR0_PE);
    c_setCPL(3u);
    /* The page domain must reject the real-mode A20 view rather than silently
     * wrap its high clock page. DOSX owns the subsequent A20 transition. */
    c_sas_enable_20_bit_wrapping();
    stage = "a20-rejection";
    if (mvdm_softpc_wow_page_domain_enter() ||
        mvdm_softpc_wow_page_domain_active()) goto done;
    c_sas_disable_20_bit_wrapping();
    /* A20 toggling changes the high-memory alias. Seed the source view only
     * after DOSX's A20 state is established, as in the real startup path. */
    phy_w32(dosx_gdt + 0x20u, 0x11112222u);
    phy_w32(dosx_gdt + 0x24u, 0x33334444u);
    phy_w32(dosx_gdt + 0x38u, 0x55556666u);
    phy_w32(dosx_gdt + 0x3cu, 0x77778888u);
    phy_w32(dosx_gdt + 0x18u, 0x0000ffffu);
    phy_w32(dosx_gdt + 0x1cu, 0x0000fa00u);
    /* Deliberately retain DOSX's conflicting selectors. The product must
     * copy, not overwrite them, before it activates the WOW descriptor view. */
    if (c_sas_dw_at(dosx_gdt + 0x20u) != 0x11112222u ||
        c_sas_dw_at(dosx_gdt + 0x38u) != 0x55556666u) goto done;
    /* The inner domain uses the existing host resource owner, not product
     * session layout. Closed registration must roll back before publication. */
    stage = "domain-registration-closed";
    owner.host_context.state = COMPAT_HOST_CONTEXT_COMPLETED;
    {
        int rejected = !mvdm_softpc_wow_page_domain_enter() &&
            !mvdm_softpc_wow_page_domain_active();
        owner.host_context.state = COMPAT_HOST_CONTEXT_ACTIVE;
        if (!rejected) goto done;
    }
    stage = "domain-admission";
    {
        int entered = mvdm_softpc_wow_page_domain_enter();
        int readable = xtrn2phy(SHARED_CLOCK_LINEAR, PG_U | PG_R,
            &first_physical);
        int writable = xtrn2phy(SHARED_CLOCK_LINEAR, PG_U | PG_W,
            &second_physical);

        if (!entered ||
            (c_getCR0() & (CR0_PE | CR0_PG)) != (CR0_PE | CR0_PG) ||
            c_getCR3() == 0u || !readable || writable) {
            fprintf(stderr, "WOW_PAGE_DOMAIN_ADMISSION entered=%d cr0=%08lx cr3=%08lx read=%d write=%d read_phy=%08lx write_phy=%08lx\n",
                entered, (unsigned long)c_getCR0(),
                (unsigned long)c_getCR3(), readable, writable,
                (unsigned long)first_physical, (unsigned long)second_physical);
            goto done;
        }
    }
    stage = "domain-foreign-context";
    {
        compat_host_context foreign = {0};
        int rejected;
        if (!compat_host_context_unbind(&owner.host_context)) goto done;
        if (!compat_host_context_bind(&foreign)) {
            (void)compat_host_context_bind(&owner.host_context);
            goto done;
        }
        rejected = !mvdm_softpc_wow_page_domain_enter();
        (void)compat_host_context_unbind(&foreign);
        if (!compat_host_context_bind(&owner.host_context) || !rejected) goto done;
    }
    stage = "client-view";
    teb = fixture_page_guest_teb();
    if (!teb ||
        c_getGDT_BASE() != dosx_gdt) {
        goto done;
    }
    stage = "unselected-reentry";
    mvdm_softpc_wow_page_domain_leave_protected();
    if (!mvdm_softpc_wow_page_domain_reenter_protected() ||
        c_getGDT_BASE() != dosx_gdt ||
        teb != fixture_page_guest_teb()) goto done;
    stage = "native-menu-entry-publication";
    menu_process.objects = &object_table;
    if (!verify_native_menu_entry(&menu_process)) goto done;
    stage = "native-menu-enrollment";
    native_root = CreateMenu();
    native_submenu = CreatePopupMenu();
    if (!native_root || !native_submenu ||
            !wow_menu_client_register_created(&menu_process, 0x4321u, native_root) ||
            !wow_menu_client_register_created(&menu_process, 0x4321u, native_submenu) ||
            !AppendMenuA(native_submenu, MF_STRING | MF_CHECKED, 71u, "Leaf") ||
            !AppendMenuA(native_root, MF_POPUP, (UINT_PTR)native_submenu, "Root") ||
            GetSubMenu(native_root, 0) != native_submenu)
        goto done;
    {
        if (object_table.entries[LOWORD(native_root)].bType != TYPE_MENU ||
                object_table.entries[LOWORD(native_root)].pOwner != &menu_process ||
                GetMenuItemCount(native_root) != 1 || GetMenuItemCount(native_submenu) != 1 ||
                GetMenuItemID(native_submenu, 0) != 71u || !menu_checked(native_submenu, 71u) ||
                wow_menu_client_full_handle(&object_table,
                    (HMENU)(LONG_PTR)(SHORT)LOWORD(native_submenu)) != native_submenu)
            goto done;
        stage = "native-menu-mutation";
        if (CheckMenuItem(native_submenu, 71u, MF_BYCOMMAND | MF_UNCHECKED) == (DWORD)-1 ||
                (GetMenuState(native_submenu, 71u, MF_BYCOMMAND) & MF_CHECKED) ||
                !object_table.entries[LOWORD(native_submenu)].phead ||
                *(DWORD *)object_table.entries[LOWORD(native_submenu)].phead != 0x4321u) goto done;
        stage = "native-menu-remove-retains-submenu";
        if (!RemoveMenu(native_root, 0, MF_BYPOSITION) ||
                !wow_menu_client_destroy_object(&menu_process,
                    &object_table.entries[LOWORD(native_root)])) goto done;
        native_root = NULL;
        if (!IsMenu(native_submenu) ||
                object_table.entries[LOWORD(native_submenu)].bType != TYPE_MENU ||
                !wow_menu_client_destroy_object(&menu_process,
                    &object_table.entries[LOWORD(native_submenu)])) goto done;
        native_submenu = NULL;
        stage = "native-menu-recursive-destruction";
        native_root = CreateMenu();
        native_submenu = CreatePopupMenu();
        if (!native_root || !native_submenu ||
                !wow_menu_client_register_created(&menu_process, 0x4321u, native_root) ||
                !wow_menu_client_register_created(&menu_process, 0x4321u, native_submenu) ||
                !AppendMenuA(native_root, MF_POPUP, (UINT_PTR)native_submenu, "Sub") ||
                !wow_menu_client_destroy_object(&menu_process,
                    &object_table.entries[LOWORD(native_root)])) goto done;
        native_root = NULL;
        if (IsMenu(native_submenu) ||
                object_table.entries[LOWORD(native_submenu)].bType != TYPE_FREE)
            goto done;
        native_submenu = NULL;
    }
    stage = "original-menu-cleanup-phases";
    {
        wow_class_lookup_context classes = {0};
        wow_task_order_thread thread = {0};
        wow_task_order_entry task = {0};
        wow_input_desktop desktop = {0};
        wow_cleanup_shared cleanup_shared = {0};
        wow_cleanup_context cleanup = {0};
        menu_process.classes = &classes;
        thread.ppi = &menu_process;
        thread.ptdb = &task;
        task.hTaskWow = 0x4321u;
        thread.rpdesk = &desktop;
        cleanup.thread = &thread;
        cleanup.shared = &cleanup_shared;
        cleanup.destroy_object = wow_menu_client_cleanup;
#ifdef WOW_WINDOW_BORROW_FIXTURE
        /* Original cleanup caches its process-wide restore table on first
         * entry, including menu-only cleanup. Supply the production table
         * before that entry; a zeroed fixture table would poison later
         * original-control module-unload tests in this same process. */
        if (!wow_standard_classes_bind_cleanup(&cleanup)) goto done;
#endif
        native_root = CreateMenu();
        native_submenu = CreateMenu(); /* Independent other-task menu. */
        if (!native_root || !native_submenu ||
                !wow_menu_client_register_created(&menu_process, 0x4321u, native_root) ||
                !wow_menu_client_register_created(&menu_process, 0x9876u, native_submenu) ||
                wow_menu_client_register_created(&menu_process, 0x9876u, native_root) ||
                GetLastError() != ERROR_ALREADY_EXISTS ||
                !wow_user_cleanup_bound((HANDLE)0x4321u, 0x4321u, &cleanup) ||
                !IsMenu(native_root) || !IsMenu(native_submenu) ||
                !wow_user_cleanup_bound(NULL, 0x4321u, &cleanup) ||
                IsMenu(native_root) || !IsMenu(native_submenu) ||
                object_table.entries[LOWORD(native_root)].bType != TYPE_FREE ||
                object_table.entries[LOWORD(native_submenu)].bType != TYPE_MENU)
            goto done;
        native_root = NULL;
        if (!wow_user_cleanup_bound(NULL, 0x9876u, &cleanup) ||
                IsMenu(native_submenu) ||
                object_table.entries[LOWORD(native_submenu)].bType != TYPE_FREE)
            goto done;
        native_submenu = NULL;
        stage = "borrowed-menu-cleanup";
        native_root = CreateMenu();
        native_submenu = CreatePopupMenu();
        if (!native_root || !native_submenu ||
                !AppendMenuA(native_root, MF_POPUP, (UINT_PTR)native_submenu, "Native") ||
                GetSubMenu(native_root, 0) != native_submenu ||
                !wow_user_cleanup_bound(NULL, 0x4321u, &cleanup) ||
                object_table.entries[LOWORD(native_root)].bType != TYPE_FREE ||
                object_table.entries[LOWORD(native_submenu)].bType != TYPE_FREE ||
                !IsMenu(native_root) || !IsMenu(native_submenu) ||
                !DestroyMenu(native_root) || IsMenu(native_submenu)) goto done;
        native_root = native_submenu = NULL;
        fprintf(stderr, "WOW_MENU_OBSERVATION_CCPU unowned=1 cleanup_skips=1 native_survives=1 released=1\n");
        menu_process.classes = NULL;
    }
    stage = "live-window-geometry";
    geometry_window = CreateWindowExA(0, "STATIC", "S2 geometry fixture",
        WS_OVERLAPPEDWINDOW, 120, 140, 280, 190, NULL, NULL,
        GetModuleHandle(NULL), NULL);
    if (!geometry_window) goto done;
    {
        ULONG full = (ULONG)geometry_window, pin, saved[2], suspended[2], next, retained;
        ULONG version = c_sas_dw_at(teb + 0x50u);
        mvdm_softpc_wow_window_words_view ww = {0};
        stage = "callback-generation-reuse";
        if (!mvdm_softpc_wow_page_domain_publish_handle(full, NULL) ||
            /* As in WRITE WM_CREATE, no separate borrow spans the task switch. */
            !mvdm_softpc_wow_page_domain_callback_window(full, saved) ||
            !(pin = fixture_callback_token()) ||
            !mvdm_softpc_wow_page_domain_exchange_client_context(suspended, 0, NULL) ||
            !mvdm_softpc_wow_page_domain_exchange_client_context(NULL, version, suspended) ||
            mvdm_softpc_wow_page_domain_borrow_window(full) != pin ||
            !mvdm_softpc_wow_page_domain_retire_handle(LOWORD(full), &retained) ||
            retained != pin || !mvdm_softpc_wow_page_domain_publish_handle(full, NULL) ||
            !(next = mvdm_softpc_wow_page_domain_borrow_window(full)) || next == pin ||
            !verify_callback_borrow(geometry_window, pin) ||
            !verify_client_context_projection(teb, geometry_window, pin) ||
            !mvdm_softpc_wow_page_domain_restore_callback(saved) ||
            !verify_callback_borrow(geometry_window, 0) ||
            !mvdm_softpc_wow_page_domain_release_retained_window(pin) ||
            !mvdm_softpc_wow_page_domain_read_window_words_view(pin, &ww) ||
            !mvdm_softpc_wow_page_domain_release_window(pin) ||
            mvdm_softpc_wow_page_domain_read_window_words_view(pin, &ww) ||
            !mvdm_softpc_wow_page_domain_release_window(next) ||
            !mvdm_softpc_wow_page_domain_retire_handle(LOWORD(full), NULL) ||
            !DestroyWindow(geometry_window)) goto done;
        if (wow_user_window_publish(&object_table, geometry_window, &object_storage,
                (struct wow_task_order_thread *)&thread_storage) ||
            object_table.entries[LOWORD(full)].bType != TYPE_FREE ||
            object_table.windows[LOWORD(full)]) goto done;
        geometry_window = NULL;
    }
#ifdef WOW_WINDOW_BORROW_FIXTURE
#if defined(WOW_ORIGINAL_MODAL_FIXTURE) || defined(WOW_INITIAL_PUBLICATION_FIXTURE)
    /* One process-level registered owner per test process. Do not insert a
     * fresh process lifetime inside the unrelated class-allocation matrix. */
    stage="registered-original-modal";
    verify_original_modal_task();
    if(borrow_errors)goto done;
#ifdef WOW_INITIAL_PUBLICATION_FIXTURE
    fprintf(stderr,"WOW_INITIAL_TASK_PUBLICATION_SCOPE real_ccpu=1 registered_owner=1 normal_cleanup=1\n");
#else
    fprintf(stderr,"WOW_ORIGINAL_MODAL_SCOPE real_ccpu=1 registered_owner=1 normal_cleanup=1\n");
#endif
    passed=1;goto done;
#endif
    {
        char visible_mode[2];
        if (GetEnvironmentVariableA("MVDM_WOW_VISIBLE_FOCUS_PROBE",
                visible_mode, sizeof(visible_mode)) == 1 && visible_mode[0] == '1') {
            stage = "visible-focus";
            if (!verify_callback_scope(teb)) goto done;
            passed = 1;
            goto done;
        }
    }
    stage = "production-class-registration";
    if (!verify_class_registration(teb)) goto done;
    stage = "native-class-ownership";
    if (!verify_native_class_ownership(teb)) goto done;
    stage = "production-window-borrow";
    if (!verify_callback_scope(teb)) goto done;
#ifdef WOW_GRAPH_SNAPSHOT_FIXTURE
    stage = "native-window-generations";
    verify_native_slot_reuse();
    verify_external_observation_churn(FALSE);
    verify_external_observation_churn(TRUE);
    verify_terminal_failure("--post-native-failure", "WOW_POST_NATIVE_FAILURE_CCPU");
    verify_terminal_failure("--native-entry-failure", "WOW_NATIVE_ENTRY_FAILURE_CCPU");
    verify_terminal_failure("--callback-owner-failure", "WOW_CALLBACK_OWNER_FAILURE_CCPU");
    verify_terminal_failure("--callback-borrow-failure", "WOW_CALLBACK_BORROW_FAILURE_CCPU");
    verify_terminal_failure("--window-cache-failure", "WOW_WINDOW_CACHE_FAILURE_CCPU");
    verify_terminal_failure("--dialog-cache-failure", "WOW_DIALOG_CACHE_FAILURE_CCPU");
    verify_native_discovery(FALSE);
    verify_native_discovery(TRUE);
    if (borrow_errors) goto done;
#endif
#endif
#ifdef WOW_NATIVE_CREATION_FIXTURE
    {
        extern int __cdecl wow_native_creation_fixture(void);
        stage = "native-creation-owner";
        if (wow_native_creation_fixture()) goto done;
#ifdef WOW_DIRECT_DIALOG_NATIVE_FIXTURE
        {
            extern int __cdecl wow_dialog_native_creation_fixture(void);
            stage = "native-dialog-creation";
            if (wow_dialog_native_creation_fixture()) goto done;
        }
#endif
    }
#endif
#ifdef WOW_STANDARD_CLASS_FIXTURE
    {
        extern int __cdecl wow_standard_class_fixture(void);
        stage = "standard-class-owner";
        if (wow_standard_class_fixture()) goto done;
    }
#endif
#ifdef WOW_CLASS_PROCEDURE_FIXTURE
    {
        extern int __cdecl wow_class_procedure_fixture(void);
        stage = "class-procedure-owner";
        if (wow_class_procedure_fixture()) goto done;
    }
#endif
    stage = "wow-gdt";
    if (!mvdm_softpc_wow_page_domain_activate_wow_context() ||
        (wow_gdt = c_getGDT_BASE()) == dosx_gdt) goto done;
    low = c_sas_dw_at(wow_gdt + 0x20u);
    high = c_sas_dw_at(wow_gdt + 0x24u);
    if (low != 0x0000ffffu || high != 0x00cff200u) goto done;
    low = c_sas_dw_at(wow_gdt + 0x38u);
    high = c_sas_dw_at(wow_gdt + 0x3cu);
    teb = (low >> 16) | ((high & 0xffu) << 16) | (high & 0xff000000u);
    if (teb != (uint32_t)fixture_page_guest_teb() ||
        (low & 0xffffu) != 0x0fffu ||
        (high & 0x00ffff00u) != 0x0000f200u ||
        c_sas_dw_at(teb + 0x18u) != teb ||
        c_sas_dw_at(teb + 0x44u) != 0u || c_sas_dw_at(teb + 0x50u) != 0u ||
        c_sas_dw_at(teb + 0x5cu) || c_sas_dw_at(teb + 0x60u) ||
        fixture_callback_window() != 0u || fixture_callback_token() != 0u) goto done;
    stage = "expected-windows-version";
    if (!mvdm_softpc_wow_page_domain_set_expected_windows_version(0x0000030au) ||
        c_sas_dw_at(teb + 0x50u) != 0x0000030au ||
        !mvdm_softpc_wow_page_domain_set_expected_windows_version(0u) ||
        c_sas_dw_at(teb + 0x50u) != 0u) goto done;
    stage = "clock-instruction";
    first_tick = c_sas_dw_at(SHARED_CLOCK_LINEAR);
    Sleep(100u);
    stage = "clock-update";
    if (!xtrn2phy(SHARED_CLOCK_LINEAR, PG_U | PG_R, &second_physical) ||
        second_physical != first_physical ||
        c_sas_dw_at(SHARED_CLOCK_LINEAR) == first_tick) {
        goto done;
    }
    stage = "withdrawal";
    mvdm_softpc_wow_page_domain_leave_protected();
    if ((c_getCR0() & CR0_PG) != 0u || c_getGDT_BASE() != dosx_gdt) goto done;
    stage = "reentry";
    if (!mvdm_softpc_wow_page_domain_reenter_protected() ||
        (c_getCR0() & (CR0_PE | CR0_PG)) != (CR0_PE | CR0_PG) ||
        !xtrn2phy(SHARED_CLOCK_LINEAR, PG_U | PG_R, &second_physical) ||
        c_getGDT_BASE() != wow_gdt ||
        c_sas_dw_at(wow_gdt + 0x20u) != 0x0000ffffu ||
        c_sas_dw_at(wow_gdt + 0x24u) != 0x00cff200u ||
        c_sas_dw_at(dosx_gdt + 0x20u) != 0x11112222u ||
        c_sas_dw_at(dosx_gdt + 0x24u) != 0x33334444u) {
        fprintf(stderr, "WOW_PAGE_DOMAIN_REENTRY cr0=%08lx gdt=%08lx expected=%08lx flat=%08lx:%08lx dosx=%08lx:%08lx\n",
            (unsigned long)c_getCR0(), (unsigned long)c_getGDT_BASE(),
            (unsigned long)wow_gdt,
            (unsigned long)c_sas_dw_at(wow_gdt + 0x24u),
            (unsigned long)c_sas_dw_at(wow_gdt + 0x20u),
            (unsigned long)c_sas_dw_at(dosx_gdt + 0x24u),
            (unsigned long)c_sas_dw_at(dosx_gdt + 0x20u));
        goto done;
    }
    stage = "selected-entry";
    mvdm_softpc_wow_page_domain_leave_protected();
    if (!mvdm_softpc_wow_page_domain_enter() ||
        c_getGDT_BASE() != wow_gdt) goto done;
    stage = "repeated-withdrawal";
    mvdm_softpc_wow_page_domain_leave_protected();
    mvdm_softpc_wow_page_domain_leave_protected();
    if (c_getGDT_BASE() != dosx_gdt ||
        !mvdm_softpc_wow_page_domain_reenter_protected() ||
        c_getGDT_BASE() != wow_gdt) goto done;
#ifdef WOW_WINDOW_BORROW_FIXTURE
    {
        ULONG backing;
        stage = "host-storage-domain-exit";
        /* Original control graph traversal now owns the desktop's host WND.
         * Do not overwrite that owner with a disposal witness. A standalone
         * observed HWND supplies unused storage for the same domain-exit
         * assertion, remaining live until after session disposal. */
        shutdown_window = CreateWindowExA(0, "STATIC", "Domain exit witness",
            WS_POPUP, 0, 0, 24, 24, NULL, NULL, GetModuleHandle(NULL), NULL);
        if (!shutdown_window) goto done;
        stage = "host-storage-domain-exit-project";
        fprintf(stderr, "WOW_DOMAIN_EXIT_WITNESS hwnd=%08lx prior=%08lx\n",
            (ULONG)shutdown_window,
            mvdm_softpc_wow_page_domain_window_handle(LOWORD(shutdown_window)));
        /* Native-only test windows may have retired since the last callback
         * boundary and USER may reuse their slot. Use the production graph
         * transaction to reconcile generations, not the low-level observation
         * helper whose precondition is an empty or same-generation slot. */
        if (!mvdm_softpc_wow_page_domain_refresh_window((ULONG)shutdown_window) ||
                mvdm_softpc_wow_page_domain_window_handle(LOWORD(shutdown_window)) !=
                    (ULONG)shutdown_window) goto done;
        stage = "host-storage-domain-exit-borrow";
        backing = mvdm_softpc_wow_page_domain_borrow_window((ULONG)shutdown_window);
        if (!backing) goto done;
        stage = "host-storage-domain-exit-bind";
        fprintf(stderr, "WOW_DOMAIN_EXIT_STORAGE backing=%08lx existing=%p\n",
            backing, mvdm_softpc_wow_page_domain_window_host_storage(backing));
        if (!mvdm_softpc_wow_page_domain_bind_window_host_storage(backing,
                &host_storage_cookie, dispose_host_storage_witness)) {
            (void)mvdm_softpc_wow_page_domain_release_window(backing);
            goto done;
        }
        shutdown_disposals = host_storage_disposals;
        shutdown_storage_armed = TRUE;
        stage = "host-storage-domain-exit-release";
        if (!mvdm_softpc_wow_page_domain_release_window(backing) ||
                host_storage_disposals != shutdown_disposals) goto done;
    }
#endif
    passed = 1;
done:
    if (native_root && IsMenu(native_root)) DestroyMenu(native_root);
    if (native_submenu && IsMenu(native_submenu)) DestroyMenu(native_submenu);
    if (id_window) DestroyWindow(id_window);
    if (geometry_window) DestroyWindow(geometry_window);
    mvdm_softpc_wow_page_domain_leave_protected();
    if (original_gdt != 0u) c_setGDT_BASE_LIMIT(original_gdt, original_gdt_limit);
    if (dosx_gdt != 0u && VdmFreeVirtualMemory(dosx_gdt) < 0) passed = 0;
    if (guest_memory_started) mvdm_softpc_guest_memory_end(&owner);
    if (session_thread_current() == &owner) (void)session_thread_unbind(&owner);
    if (session_valid(&owner) && !session_dispose(&owner)) passed = 0;
#ifdef WOW_WINDOW_BORROW_FIXTURE
    if (shutdown_storage_armed && host_storage_disposals != shutdown_disposals + 1)
        passed = 0;
    if (shutdown_window && !DestroyWindow(shutdown_window)) passed = 0;
#endif
    if (mvdm_softpc_wow_page_domain_active() ||
        fixture_page_guest_teb()) passed = 0;
    if (sas_started) sas_term();
    if (!passed) {
        fprintf(stderr, "WOW_PAGE_DOMAIN_LIFECYCLE_FAILED stage=%s\n", stage);
        return 1;
    }
    /* Original fprt.c intentionally discards puts in PROD; keep this fixture
     * marker on the CRT stderr route already used for failure evidence. */
    fprintf(stderr, "WOW_PAGE_DOMAIN_LIFECYCLE_OK\n");
    return 0;
}

#if defined(WOW_WINDOW_BORROW_FIXTURE) && !defined(WOW_ORIGINAL_MODAL_FIXTURE) && \
    !defined(WOW_DIRECT_DIALOG_NATIVE_FIXTURE)
static DWORD WINAPI run_graph_desktop(void *desktop)
{
    if (!SetThreadDesktop((HDESK)desktop)) return 2;
    return (DWORD)run_fixture();
}
#endif

int main(int argc, char **argv)
{
#ifdef WOW_WINDOW_BORROW_FIXTURE
    if (!wow_menu_parser_bind(CreateMenuFromResource) ||
            !wow_default_messages_bind(&fixture_default_message_provider) ||
            !wow_control_fnid_bind(wow_edit_set_window_fnid) ||
            !wow_control_extent_bind(wow_control_registered_extent)) return 13;
    if (!wow_class_client_bind(&wow_fixture_class_client_provider) ||
            !wow_cleanup_bind(&wow_original_cleanup_provider) ||
            !wow_bitmap_bind_provider(WOWLoadBitmapA) ||
            !wow_window_access_bind(&wow_fixture_window_access_provider) ||
            !wow_task_lifecycle_bind(&wow_fixture_task_lifecycle_provider) ||
            !wow_registration_bind(&registration_provider) ||
            !wow_standard_class_bind(&class_provider) ||
            !wow_native_extension_bind(&fixture_extension_provider) ||
            !wow_thunk_bind(&thunk_provider)) return 13;
#ifndef WOW_INITIAL_PUBLICATION_FIXTURE
    if (!wow_task_state_bind(&fixture_task_state_callbacks) ||
            !wow_task_cleanup_bind(&cleanup_provider)) return 13;
#else
    { extern void WINAPI wow_fixture_startup_bind(void); wow_fixture_startup_bind(); }
#endif
#endif
    if (argc == 5 && !strcmp(argv[1], "--terminal-log")) {
        FILE *output;
        /* Test-only log protocol: retain CreateProcess(FALSE), original
         * fault event, injection and exit assertions without inheriting any
         * unrelated parent handles. Capture startup failures as well. */
        if (freopen_s(&output, argv[2], "w", stderr)) return 9;
        argv[1] = argv[3]; argv[2] = argv[4]; argc = 3;
    }
#ifdef WOW_GRAPH_SNAPSHOT_FIXTURE
    {
        DWORD result = 0x447a2001, error;
        BOOL accepted;
        /* Exercise the actual exported original's pre-frame rejection.
         * Invalid size must be refused before reading even a NULL argument
         * buffer, changing the output, or requiring any guest context. */
        SetLastError(ERROR_SUCCESS);
        accepted = WOWCallback16Ex(0, 0, MAXDWORD, NULL, &result);
        error = GetLastError();
        if (accepted || error != ERROR_INVALID_PARAMETER || result != 0x447a2001)
            return 12;
        fprintf(stderr, "WOW_EXPORTED_CALLBACK_REJECT errors=0 output_untouched=1 no_guest_entry=1\n");
    }
    if (argc == 4 && (strcmp(argv[1], "--external-window-churn") == 0 ||
            strcmp(argv[1], "--external-window-hold") == 0))
        return external_window_churn(argv[2], argv[3], strcmp(argv[1], "--external-window-hold") == 0);
    if (argc == 3 && strcmp(argv[1], "--post-native-failure") == 0) {
        native_failure_signal = argv[2];
        SetErrorMode(SEM_NOGPFAULTERRORBOX | SEM_FAILCRITICALERRORS);
    }
    if (argc == 3 && (!strcmp(argv[1], "--native-entry-failure") ||
            !strcmp(argv[1], "--callback-owner-failure") ||
            !strcmp(argv[1], "--callback-borrow-failure"))) {
        native_failure_signal = argv[2];
        callback_failure_kind = argv[1];
        SetErrorMode(SEM_NOGPFAULTERRORBOX | SEM_FAILCRITICALERRORS);
    }
    if (argc == 3 && (!strcmp(argv[1], "--window-cache-failure") ||
            !strcmp(argv[1], "--dialog-cache-failure"))) {
        callback_cache_signal = argv[2];
        dialog_cache_failure = !strcmp(argv[1], "--dialog-cache-failure");
        SetErrorMode(SEM_NOGPFAULTERRORBOX | SEM_FAILCRITICALERRORS);
    }
#endif
#if defined(WOW_ORIGINAL_MODAL_FIXTURE) || defined(WOW_DIRECT_DIALOG_NATIVE_FIXTURE)
    {
        WCHAR name[80];PROCESS_INFORMATION child={0};
        HDESK desktop;DWORD result=3;
        if(argc==2 && !strcmp(argv[1],"--private-desktop-worker"))return run_fixture();
        wsprintfW(name,L"T447Gui-%lu",GetCurrentProcessId());
        desktop=CreateDesktopW(name,NULL,NULL,0,GENERIC_ALL,NULL);
        if(!desktop){
            fprintf(stderr,"WOW_PAGE_DOMAIN_DESKTOP_UNAVAILABLE error=%lu\n",GetLastError());
            return 2;
        }
        /* The parent never joins the test desktop. A complete child-process
         * lifetime also bounds USER/UxTheme's auxiliary GUI threads. */
        {
            STARTUPINFOW wide={sizeof(wide)};WCHAR executable[MAX_PATH],command[MAX_PATH+40];
            if(!GetModuleFileNameW(NULL,executable,MAX_PATH)){CloseDesktop(desktop);return 3;}
            swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" --private-desktop-worker",executable);
            wide.lpDesktop=name;wide.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;
            wide.wShowWindow=SW_HIDE;wide.hStdInput=GetStdHandle(STD_INPUT_HANDLE);
            wide.hStdOutput=GetStdHandle(STD_OUTPUT_HANDLE);wide.hStdError=GetStdHandle(STD_ERROR_HANDLE);
            if(CreateProcessW(executable,command,NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,NULL,&wide,&child)){
                if(WaitForSingleObject(child.hProcess,55000)!=WAIT_OBJECT_0){
                    TerminateProcess(child.hProcess,ERROR_TIMEOUT);WaitForSingleObject(child.hProcess,5000);
                }
                GetExitCodeProcess(child.hProcess,&result);CloseHandle(child.hThread);CloseHandle(child.hProcess);
            }
        }
        if(!CloseDesktop(desktop)){
            fprintf(stderr,"WOW_PAGE_DOMAIN_DESKTOP_CLOSE_FAILED error=%lu\n",GetLastError());
            result=4;
        }
        return (int)result;
    }
#elif defined(WOW_WINDOW_BORROW_FIXTURE) && !defined(WOW_INITIAL_PUBLICATION_FIXTURE)
    WCHAR name[64];
    HDESK desktop;
    HANDLE thread;
    DWORD result = 3;
    {
        char visible_mode[2];
        if (GetEnvironmentVariableA("MVDM_WOW_VISIBLE_FOCUS_PROBE",
                visible_mode, sizeof(visible_mode)) == 1 && visible_mode[0] == '1')
            return run_fixture();
    }
    wsprintfW(name, L"T447Graph-%lu", GetCurrentProcessId());
    desktop = CreateDesktopW(name, NULL, NULL, 0, GENERIC_ALL, NULL);
    if (!desktop) {
        fprintf(stderr, "WOW_PAGE_DOMAIN_DESKTOP_UNAVAILABLE error=%lu\n",
            GetLastError());
        return 2;
    }
    thread = CreateThread(NULL, 0, run_graph_desktop, desktop, 0, NULL);
    if (thread) {
        WaitForSingleObject(thread, INFINITE); /* Outer harness owns deadline. */
        GetExitCodeThread(thread, &result);
        CloseHandle(thread);
    }
    if (!CloseDesktop(desktop)) result = 4;
    return (int)result;
#else
    return run_fixture();
#endif
}
