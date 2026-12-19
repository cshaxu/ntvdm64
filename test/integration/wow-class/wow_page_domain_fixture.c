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
#include "compat/include/wow_task_profile_bindings.h"
#include "compat/include/wow_cleanup_bindings.h"
extern const wow_cleanup_provider wow_original_cleanup_provider;
#include "compat/include/wow_native_text_descriptor.h"
#include "compat/include/wow_default_window_provider.h"
extern void WINAPI wow_original_text_capture(wow_native_text_descriptor *, const struct _LARGE_STRING *);
extern LONG WINAPI wow_original_default_window_proc(struct tagWND *, UINT, WPARAM, LPARAM, DWORD);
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
    GetStdClassNumber, wow_original_class_name, wow_original_class_atom, wow_original_class_capture, { 0, 0, FNID_BUTTON, FNID_COMBOBOX, FNID_EDIT, FNID_LISTBOX, FNID_MDICLIENT, FNID_SCROLLBAR, FNID_STATIC, FNID_DESKTOP, FNID_DIALOG, FNID_ICONTITLE, FNID_MENU, FNID_SWITCH, FNID_COMBOLISTBOX } };
#undef UserRegisterWowHandlers
#endif

#include "ntvdm-exe/session/session.h"
extern void *setup_global_data_ptr(void);
extern void setup_vga_globals(void);
#include "ntvdm-exe/softpc/include/mvdm_softpc_guest_memory.h"
#include "compat/include/physical_mapping_host.h"
#include "compat/include/mvdm_softpc_wow_page_domain.h"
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
/* Fixture is /Gd; bind the actual product /Gz symbols without changing their ABI. */
HWND WINAPI fixture_InternalCreateDialog(HANDLE, LPDLGTEMPLATE, DWORD, HWND, DLGPROC, LONG, UINT);
int WINAPI wow_original_DialogBoxIndirectParamAorW(HINSTANCE, LPCDLGTEMPLATEW, HWND, DLGPROC, LPARAM, UINT);
#pragma comment(linker, "/alternatename:_fixture_InternalCreateDialog@28=_InternalCreateDialog@28")
static const wow_dialog_creation_provider fixture_dialog_creation_provider = {
    fixture_InternalCreateDialog, wow_original_DialogBoxIndirectParamAorW
};
static const wow_default_message_provider fixture_default_message_provider = {
    InitMessageTables, wow_default_message_copy, wow_default_message_reset
};
#include "../../support/wow_control_entry_fixture_provider.h"
#include "compat/include/wow_menu_parser_bindings.h"
#include "compat/include/wow_edit_conversion_bindings.h"
#include "wow_user_client_view_layout.h"
static const wow_edit_conversion_provider fixture_edit_conversion_provider = {
    fixture_EditWndProcA, fixture_EditWndProcW, FNID_CALLWINDOWPROC,
    CPD_WND | CPD_ANSI_TO_UNICODE, CPD_WND | CPD_UNICODE_TO_ANSI
};
#include "compat/include/wow_dialog_keyboard_provider.h"
BOOL WINAPI fixture_IsDialogMessageA(HWND, LPMSG);
BOOL WINAPI fixture_IsDialogMessageW(HWND, LPMSG);
#pragma comment(linker, "/alternatename:_fixture_IsDialogMessageA@8=_wow_original_IsDialogMessageA@8")
#pragma comment(linker, "/alternatename:_fixture_IsDialogMessageW@8=_wow_original_IsDialogMessageW@8")
static const wow_dialog_keyboard_provider fixture_dialog_keyboard_provider = {
    fixture_IsDialogMessageA, fixture_IsDialogMessageW
};
#include "compat/include/wow_dialog_finalization_provider.h"
LONG WINAPI fixture_DefDlgProcWorker(struct tagWND *, UINT, WPARAM, LPARAM, DWORD);
BOOL WINAPI fixture_EndDialog(HWND, int);
BOOL WINAPI fixture_MapDialogRect(HWND, LPRECT);
#pragma comment(linker, "/alternatename:_fixture_DefDlgProcWorker@20=_DefDlgProcWorker@20")
#pragma comment(linker, "/alternatename:_fixture_EndDialog@8=_wow_original_EndDialog@8")
#pragma comment(linker, "/alternatename:_fixture_MapDialogRect@8=_wow_original_MapDialogRect@8")
BOOL WINAPI wow_original_dialog_owned(struct tagWND *);
BOOL WINAPI wow_original_dialog_finalize(struct tagWND *, LONG (WINAPI *)(struct tagWND *, UINT, WPARAM, LPARAM, DWORD));
BOOL WINAPI wow_original_dialog_set_pointer(struct tagWND *, struct _DLG *);
static const wow_dialog_finalization_provider fixture_dialog_finalization_provider = {
    fixture_DefDlgProcWorker, fixture_EndDialog, fixture_MapDialogRect,
    wow_original_dialog_owned, wow_original_dialog_finalize, wow_original_dialog_set_pointer
};
#include "compat/include/wow_control_state_provider.h"
#include "compat/include/wow_control_fnid_provider.h"
#include "compat/include/wow_control_extent_bindings.h"
BOOL WINAPI wow_edit_set_window_fnid(HWND, WORD);
void WINAPI fixture_SetWindowState(struct tagWND *, UINT);
void WINAPI fixture_ClearWindowState(struct tagWND *, UINT);
#pragma comment(linker, "/alternatename:_fixture_SetWindowState@8=_SetWindowState@8")
#pragma comment(linker, "/alternatename:_fixture_ClearWindowState@8=_ClearWindowState@8")
void WINAPI wow_original_change_compat_state(struct tagWND *, BOOL);
static const wow_control_state_providers fixture_control_state_provider = {
    fixture_SetWindowState, fixture_ClearWindowState, WFWIN40COMPAT,
    wow_original_change_compat_state
};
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
static const char *class_failure_signal;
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

extern int __cdecl mvdm_softpc_wow_page_domain_copy_process_window_view(
    ULONG, ULONG, mvdm_softpc_wow_window_observation *, ULONG *);

/* Compare the optimized whole-copy path to an independently pinned scalar
 * read of the same actual CCPU backing, not a duplicate membership model. */
static void verify_full_class_projection(ULONG backing, BOOL valid)
{
    mvdm_softpc_wow_window_observation scalar = {0}, *rows = NULL;
    ULONG count = 0, i, matches = 0;
    BOOL copied;
    SetLastError(0x447492u);
    copied = mvdm_softpc_wow_page_domain_read_window_view(backing, &scalar);
    BORROW_CHECK(copied == valid);
    BORROW_CHECK(GetLastError() == (valid ? 0x447492u : ERROR_INSUFFICIENT_BUFFER));
    BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_window_view(0, NULL, &count));
    if (!count) { BORROW_CHECK(count != 0); return; }
    rows = HeapAlloc(GetProcessHeap(), 0, count * sizeof(*rows));
    BORROW_CHECK(rows != NULL);
    if (!rows) return;
    SetLastError(0x447492u);
    copied = mvdm_softpc_wow_page_domain_copy_window_view(count, rows, &count);
    BORROW_CHECK(copied == valid);
    BORROW_CHECK(GetLastError() == (valid ? 0x447492u : ERROR_INSUFFICIENT_BUFFER));
    if (valid && copied) {
        for (i = 0; i < count; ++i) if (rows[i].links.window == scalar.links.window) {
            BORROW_CHECK(!memcmp(&scalar, &rows[i], sizeof(scalar)));
            ++matches;
        }
        BORROW_CHECK(matches == 1);
        if (scalar.process_id == GetCurrentProcessId()) {
            ULONG local = 0, needed = 0;
            BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_process_window_view(
                scalar.process_id, 0, NULL, &local) && local && local <= count);
            rows[0].links.window = 0;
            BORROW_CHECK(!mvdm_softpc_wow_page_domain_copy_process_window_view(
                scalar.process_id, local - 1, rows, &needed));
            BORROW_CHECK(GetLastError() == ERROR_INSUFFICIENT_BUFFER && needed == local &&
                !rows[0].links.window);
            SetLastError(0x447492u);
            BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_process_window_view(
                scalar.process_id, count, rows, &needed) && needed == local);
            BORROW_CHECK(GetLastError() == 0x447492u);
            matches = 0;
            for (i = 0; i < needed; ++i) {
                BORROW_CHECK(rows[i].process_id == scalar.process_id &&
                    (!i || LOWORD(rows[i - 1].links.window) < LOWORD(rows[i].links.window)));
                if (!memcmp(&rows[i], &scalar, sizeof(scalar))) ++matches;
            }
            BORROW_CHECK(matches == 1);
        }
    }
    HeapFree(GetProcessHeap(), 0, rows);
}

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
        callback_backing = c_sas_dw_at(callback_teb + 0x70u);
        BORROW_CHECK(c_sas_dw_at(callback_teb + 0x6cu) == (ULONG)(ULONG_PTR)window);
        BORROW_CHECK(callback_backing != 0u);
        {
            ULONG menu = c_sas_dw_at(callback_backing + 120u);
            ULONG delta = c_sas_dw_at(callback_teb + 0x60u);
            BORROW_CHECK(menu && c_sas_dw_at(menu - delta) ==
                (ULONG)(ULONG_PTR)GetMenu(window));
            BORROW_CHECK(menu && c_sas_dw_at(menu - delta + 32u) == 1u);
        }
        BORROW_CHECK(wow_native_DestroyWindow(window));
        /* WM_DESTROY/WM_NCDESTROY recursively dispatch through production
         * bindings. Their restoration must preserve this outer borrow. */
        BORROW_CHECK(!IsWindow(window));
        BORROW_CHECK(c_sas_dw_at(callback_teb + 0x70u) == callback_backing);
        BORROW_CHECK(c_sas_dw_at(callback_backing) == (ULONG)(ULONG_PTR)window);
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
    ULONG backing = c_sas_dw_at(callback_teb + 0x70u);
    (void)wp; (void)lp;
    BORROW_CHECK(c_sas_dw_at(callback_teb + 0x6cu) == (ULONG)(ULONG_PTR)window);
    BORROW_CHECK(backing && c_sas_dw_at(backing) == (ULONG)(ULONG_PTR)window);
    if (callback_cache_signal && dialog_cache_failure) {
        HANDLE signal = OpenEventA(EVENT_MODIFY_STATE, FALSE, callback_cache_signal);
        if (!signal) ExitProcess(7);
        SetEvent(signal); CloseHandle(signal);
        c_setCR3(c_getCR3() ^ 0x1000u);
        return FALSE; /* Production dialog finally must reject this return. */
    }
    if (message == WM_APP + 99) {
        BORROW_CHECK(wow_native_DestroyWindow(window));
        BORROW_CHECK(c_sas_dw_at(callback_teb + 0x70u) == backing);
        BORROW_CHECK(c_sas_dw_at(backing) == (ULONG)(ULONG_PTR)window);
        BORROW_CHECK(c_sas_dw_at(backing + 56u) == 0u &&
            c_sas_dw_at(backing + 60u) == 0u);
    }
    return FALSE;
}

static ULONG verify_mutated_window(HWND window, ULONG delta)
{
    ULONG backing = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)window);
    ULONG cls = 0;
    WINDOWINFO info = {sizeof(info)};
    BORROW_CHECK(backing && GetWindowInfo(window, &info));
    if (backing) {
        BORROW_CHECK(c_sas_dw_at(backing + 32u) == info.dwStyle);
        BORROW_CHECK(c_sas_dw_at(backing + 28u) == info.dwExStyle);
        BORROW_CHECK(c_sas_dw_at(backing + 64u) == (ULONG)info.rcWindow.left &&
            c_sas_dw_at(backing + 68u) == (ULONG)info.rcWindow.top &&
            c_sas_dw_at(backing + 72u) == (ULONG)info.rcWindow.right &&
            c_sas_dw_at(backing + 76u) == (ULONG)info.rcWindow.bottom);
        BORROW_CHECK(c_sas_dw_at(backing + 80u) == (ULONG)info.rcClient.left &&
            c_sas_dw_at(backing + 84u) == (ULONG)info.rcClient.top &&
            c_sas_dw_at(backing + 88u) == (ULONG)info.rcClient.right &&
            c_sas_dw_at(backing + 92u) == (ULONG)info.rcClient.bottom);
        cls = c_sas_dw_at(backing + 100u);
        BORROW_CHECK(cls > delta);
        if (cls > delta) {
            BORROW_CHECK(c_sas_dw_at(cls - delta + 48u) == GetClassLongA(window, GCL_STYLE));
            BORROW_CHECK(c_sas_dw_at(cls - delta + 60u) == GetClassLongA(window, GCL_CBWNDEXTRA));
        }
        BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
    }
    return cls;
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

static void verify_native_mutation_group(ULONG delta)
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
        short_parent = (HWND)(ULONG_PTR)LOWORD(parent);
        short_child = (HWND)(ULONG_PTR)LOWORD(child);
        short_scrollbar = (HWND)(ULONG_PTR)LOWORD(scrollbar);
        (void)wow_native_ShowWindow(parent, SW_SHOWNOACTIVATE);
        child_class = verify_mutated_window(child, delta);
        peer_class = verify_mutated_window(peer, delta);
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
        BORROW_CHECK(verify_mutated_window(child, delta) == child_class);
        BORROW_CHECK(verify_mutated_window(peer, delta) == peer_class);

        BORROW_CHECK(wow_native_ShowOwnedPopups(short_parent, FALSE));
        BORROW_CHECK(!IsWindowVisible(popup));
        (void)verify_mutated_window(popup, delta);
        BORROW_CHECK(wow_native_ShowOwnedPopups(short_parent, TRUE));
        BORROW_CHECK(IsWindowVisible(popup));
        (void)verify_mutated_window(popup, delta);
        BORROW_CHECK(wow_user_set_class_longA(child, GCL_STYLE, previous_style) ==
            (previous_style ^ CS_DBLCLKS));
        BORROW_CHECK(verify_mutated_window(peer, delta) == peer_class);

        BORROW_CHECK(GetWindowRect(child, &before));
        BORROW_CHECK(wow_native_ScrollWindow(short_parent, 3, 4, NULL, NULL));
        BORROW_CHECK(GetWindowRect(child, &after));
        BORROW_CHECK(after.left == before.left + 3 && after.top == before.top + 4);
        (void)verify_mutated_window(child, delta);
        before = after;
        BORROW_CHECK(wow_native_ScrollWindowEx(short_parent, -2, 5, NULL, NULL, NULL,
            NULL, SW_SCROLLCHILDREN | SW_INVALIDATE) != ERROR);
        BORROW_CHECK(GetWindowRect(child, &after));
        BORROW_CHECK(after.left == before.left - 2 && after.top == before.top + 5);
        (void)verify_mutated_window(child, delta);

        BORROW_CHECK(wow_native_ShowScrollBar(short_parent, SB_BOTH, TRUE));
        BORROW_CHECK((GetWindowLongA(parent, GWL_STYLE) & (WS_HSCROLL | WS_VSCROLL)) ==
            (WS_HSCROLL | WS_VSCROLL));
        (void)verify_mutated_window(parent, delta);
        BORROW_CHECK(wow_native_SetScrollRange(short_parent, SB_HORZ, 0, 100, FALSE));
        (void)wow_native_SetScrollPos(short_parent, SB_HORZ, 7, FALSE);
        BORROW_CHECK(GetScrollPos(parent, SB_HORZ) == 7);
        BORROW_CHECK(wow_native_SetScrollRange(short_parent, SB_HORZ, 0, 0, FALSE));
        BORROW_CHECK(!(GetWindowLongA(parent, GWL_STYLE) & WS_HSCROLL));
        (void)verify_mutated_window(parent, delta);
        BORROW_CHECK(wow_native_ShowScrollBar(short_parent, SB_BOTH, FALSE));
        (void)verify_mutated_window(parent, delta);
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
            BORROW_CHECK(wow_native_SendMessageW(wow_user_window_native_handle(short_child),
                SBM_SETSCROLLINFO, FALSE, (LPARAM)&info) == 77);
            BORROW_CHECK(GetLastError() == 0x7448);
            BORROW_CHECK(mutation_scroll_calls == scroll_before + 1);
            BORROW_CHECK(wow_native_SendMessageW(wow_user_window_native_handle(short_scrollbar),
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
                BORROW_CHECK(wow_native_SetCursor(cursor) == cursor && GetCursor() == cursor);
            }
            SetLastError(ERROR_SUCCESS);
            BORROW_CHECK(wow_native_GetWindowTextLengthA(NULL) == 0 &&
                GetLastError() == ERROR_INVALID_WINDOW_HANDLE);
            BORROW_CHECK(runtime->exclusive_held == held);
            (void)verify_mutated_window(child, delta);
            (void)verify_mutated_window(scrollbar, delta);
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
        (void)verify_mutated_window(scrollbar, delta);
        BORROW_CHECK(wow_native_EnableScrollBar(short_scrollbar, SB_CTL, ESB_ENABLE_BOTH));
        BORROW_CHECK(IsWindowEnabled(scrollbar));
        (void)verify_mutated_window(scrollbar, delta);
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
        (void)verify_mutated_window(parent, delta);
        (void)wow_native_ArrangeIconicWindows(GetDesktopWindow());
        (void)verify_mutated_window(parent, delta);
        BORROW_CHECK(wow_native_OpenIcon(short_parent));
        BORROW_CHECK(!IsIconic(parent));
        (void)verify_mutated_window(parent, delta);
        BORROW_CHECK(wow_native_OpenIcon(short_parent)); /* Already restored. */
        BORROW_CHECK(!wow_native_SetScrollRange(NULL, SB_HORZ, 0, 10, FALSE));
        BORROW_CHECK(wow_native_ScrollWindowEx(NULL, 1, 1, NULL, NULL, NULL, NULL, 0) == ERROR);
        BORROW_CHECK(verify_mutated_window(child, delta) == child_class);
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
    BORROW_CHECK(c_sas_dw_at(teb + 0x6cu) == 0u &&
        c_sas_dw_at(teb + 0x70u) == 0u);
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
                        BOOL foreground = wow_native_SetForegroundWindow(
                            (HWND)(ULONG_PTR)LOWORD(parent));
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
    BORROW_CHECK(wow_user_window_refresh_graph(NULL));
    callback_teb = teb;
    verify_native_mutation_group(c_sas_dw_at(teb + 0x60u));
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
        ULONG held = 0, parent = 0, delta = c_sas_dw_at(teb + 0x60u);
        RECT rect;
        HDWP positions;
        HDC dc;
        WORD dc_alias;
        fixture_dc_cache *dc_entry;
        BYTE dc_frame[52];
        unsigned before = borrow_errors;
        BORROW_CHECK(first && second && child && sibling);
        if (first && second && child && sibling) {
            BORROW_CHECK(wow_user_set_window_longA(child, GWL_ID, 91) == 71);
            held = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)child);
            BORROW_CHECK(held && c_sas_dw_at(held + 120u) == 91u);
            BORROW_CHECK(wow_native_SetParent(child, second) == first);
            parent = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)second);
            BORROW_CHECK(parent && held && c_sas_dw_at(held + 52u) == parent + delta);
            positions = BeginDeferWindowPos(1);
            if (positions) positions = wow_native_DeferWindowPos(positions,
                (HWND)(ULONG_PTR)LOWORD(child), (HWND)(ULONG_PTR)0x1234,
                7, 9, 28, 30, SWP_NOZORDER | SWP_NOACTIVATE);
            BORROW_CHECK(positions && wow_native_EndDeferWindowPos(positions));
            BORROW_CHECK(GetWindowRect(child, &rect));
            BORROW_CHECK(held && c_sas_dw_at(held + 64u) == (ULONG)rect.left &&
                c_sas_dw_at(held + 68u) == (ULONG)rect.top &&
                c_sas_dw_at(held + 72u) == (ULONG)rect.right &&
                c_sas_dw_at(held + 76u) == (ULONG)rect.bottom);
            BORROW_CHECK(wow_user_window_refresh_graph(NULL));
            {
                HWND short_child = (HWND)(ULONG_PTR)LOWORD(child);
                HWND short_first = (HWND)(ULONG_PTR)LOWORD(first);
                WINDOWPLACEMENT placement = { sizeof(placement) };
                WINDOWPLACEMENT after = { sizeof(after) };
                WCHAR title[16] = {0};
                BORROW_CHECK(wow_user_window_native_handle(short_child) == child);
                BORROW_CHECK(wow_user_window_native_handle(short_first) == first);
                BORROW_CHECK(wow_native_SetWindowTextA(short_child, "Carrier"));
                BORROW_CHECK(wow_native_GetWindowTextW(short_child, title,
                    ARRAYSIZE(title)) == 7 && !wcscmp(title, L"Carrier"));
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
            BORROW_CHECK(wow_user_window_refresh_graph(NULL));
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
        BORROW_CHECK(wow_menu_native_refresh_menu(NULL));
        BORROW_CHECK(objects.entries[LOWORD(window)].bType == TYPE_FREE);
        BORROW_CHECK(wow_user_window_public_handle(
            (HWND)(ULONG_PTR)LOWORD(window)) == NULL);
        BORROW_CHECK(wow_user_window_public_handle(
            (HWND)(LONG_PTR)(SHORT)LOWORD(window)) == NULL);
        BORROW_CHECK(wow_user_window_public_guest_handle(window) == NULL);
        BORROW_CHECK(c_sas_dw_at(teb + 0x6cu) == 0u &&
            c_sas_dw_at(teb + 0x70u) == 0u);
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
        BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_retired_windows());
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
    if (class_failure_signal) {
        /* Test-owned stale publication after native destruction. Do not
         * mutate an original guest or insert a production failure hook. */
        WNDCLASSEXA native = {sizeof(native)};
        WCHAR class_name[] = L"T447_CLASS_RELEASE_FAILURE";
        UNICODE_STRING name = {sizeof(class_name) - sizeof(WCHAR),
            sizeof(class_name), class_name};
        wow_class_words_binding *storage;
        wow_class_lookup_entry *entry;
        HWND window;
        HANDLE signal;
        ATOM atom;
        native.hInstance = GetModuleHandleA(NULL);
        native.lpfnWndProc = DefWindowProcA;
        native.lpszClassName = "T447_CLASS_RELEASE_FAILURE";
        atom = wow_class_words_register_target(&classes, &native, &name, words, NULL, NULL);
        if (!atom) return FALSE;
        storage = wow_class_words_acquire(&classes, atom, native.hInstance);
        entry = wow_class_words_entry(storage);
        if (!entry || !wow_class_words_publish_guest(entry, &native)) return FALSE;
        window = CreateWindowExA(0, MAKEINTATOM(atom), "", WS_POPUP,
            0, 0, 16, 16, NULL, NULL, native.hInstance, NULL);
        if (!window || !mvdm_softpc_wow_page_domain_publish_handle(LOWORD(window),
                HIWORD(window), 1, 0, (ULONG)(ULONG_PTR)window,
                entry->guest_server, NULL) || !DestroyWindow(window)) return FALSE;
        wow_class_words_release(storage);
        signal = OpenEventA(EVENT_MODIFY_STATE, FALSE, class_failure_signal);
        if (!signal) return FALSE;
        SetEvent(signal); CloseHandle(signal);
        (void)wow_class_words_destroy_native(&classes.pclsPrivateList,
            native.hInstance, TRUE);
        return FALSE; /* Native success plus failed release cannot return. */
    }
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
        BORROW_CHECK(entry && entry->guest_server);
        if (entry && entry->guest_server) {
            ULONG client = entry->guest_server - c_sas_dw_at(teb + 0x60u);
            /* Real CCPU reads of XP's trailing WC and CLS.hTaskWow. No mocked
             * parent export: this case links the selected worker page owner. */
            BORROW_CHECK(c_sas_dw_at(client + 92u) == (mode ? 0u : words[0]));
            BORROW_CHECK(c_sas_dw_at(client + 96u) == (mode ? 0u : words[1]));
            BORROW_CHECK(LOWORD(c_sas_dw_at(client + 20u)) == (mode ? 0u : task.hTaskWow));
            BORROW_CHECK(c_sas_dw_at(client + 52u) == (ULONG)wc.lpfnWndProc);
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
        if (!fixture_user_window_project_graph(&desktop, 1) ||
                !mvdm_softpc_wow_page_domain_release_window(*held)) return FALSE;
        *held = 0;
        if (!mvdm_softpc_wow_page_domain_collect_observed_classes()) return FALSE;
    }
    old = CreateWindowExA(0, "STATIC", "Rearmed observed reuse source", WS_POPUP,
        0, 0, 24, 24, NULL, NULL, GetModuleHandle(NULL), NULL);
    if (!old) return FALSE;
    *full = (ULONG)(ULONG_PTR)old;
    if (!fixture_user_window_project_graph(&old, 1)) goto done;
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
    const WCHAR *text;
    ULONG bytes;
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
            if (state && !state->strName.bAnsi && state->strName.Buffer &&
                    state->strName.Length < sizeof(test->expected)) {
                test->text = state->strName.Buffer;
                test->bytes = state->strName.Length;
                memcpy(test->expected, test->text, test->bytes);
                test->retained = TRUE;
            }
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
    BORROW_CHECK(ready == WAIT_OBJECT_0 && test.retained && test.bytes);
    if (ready == WAIT_OBJECT_0 && test.retained) {
        wow_window_words_binding *binding = wow_window_words_acquire(window);
        PWND state = binding ? wow_window_words_client_state_value(binding) : NULL;
        /* An unchanged refresh must keep the counted string allocation. */
        (void)wow_native_GetParent(window);
        BORROW_CHECK(state && state->strName.Buffer == test.text);
        BORROW_CHECK(wow_native_SendMessageW(window, WM_SETTEXT, 0, (LPARAM)L"Replacement while retained"));
        BORROW_CHECK(state && state->strName.Buffer != test.text);
        /* Another thread still owns the old allocation even after the
         * publishing thread has left its own native-return borrow scopes. */
        BORROW_CHECK(!memcmp(test.text, test.expected, test.bytes));
        if (binding) wow_window_words_release(binding);
    }
    SetEvent(test.resume);
    finished = WaitForSingleObject(thread, 10000);
    BORROW_CHECK(finished == WAIT_OBJECT_0 && test.left);
    if (finished != WAIT_OBJECT_0)
        RaiseFailFastException(NULL, NULL, 0); /* Never return past live stack state. */
    if (test.retained)
        BORROW_CHECK(wow_native_SendMessageW(window, WM_SETTEXT, 0, (LPARAM)test.expected));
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
        BORROW_CHECK(fixture_user_window_project_graph(&old, 1));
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
                LOWORD(full), HIWORD(full), 1, 0, full, 0, &publication));
            else BORROW_CHECK(objects->windows[LOWORD(full)] == window &&
                objects->entries[LOWORD(full)].bType == TYPE_WINDOW);
            fresh = mvdm_softpc_wow_page_domain_borrow_window(full);
            BORROW_CHECK(fresh && fresh != held);
            BORROW_CHECK(wow_user_full_handle(objects, LOWORD(full)) == full);
            BORROW_CHECK(!mvdm_softpc_wow_page_domain_borrow_window(old_full));
            BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(held, &actual) &&
                memcmp(&actual, &before_view, sizeof(actual)) == 0 && c_sas_dw_at(held) == old_full);
            BORROW_CHECK(fresh && mvdm_softpc_wow_page_domain_read_window_words_view(fresh, &actual) &&
                actual.module16 == (mode ? words.hMod16 : 0) && c_sas_dw_at(fresh) == full);
            if (mode && fresh) BORROW_CHECK(c_sas_dw_at(fresh + 100u) == 0);
            if (!mode) {
                wow_user_borrow_scope identity_scope = {0};
                BOOL entered = wow_user_borrow_enter(&identity_scope);
                BORROW_CHECK(entered);
                if (entered) {
                    PWND live = wow_user_borrow_window_state(window);
                    BORROW_CHECK(live != NULL);
                    SetLastError(0x4321);
                    BORROW_CHECK(wow_window_client_revalidate_window(window) == live);
                    BORROW_CHECK(wow_window_client_revalidate_window(
                        (HWND)(ULONG_PTR)LOWORD(full)) == live);
                    BORROW_CHECK(wow_window_client_revalidate_window(
                        (HWND)(ULONG_PTR)(0xffff0000u | LOWORD(full))) == live);
                    BORROW_CHECK(!wow_window_client_revalidate_window(
                        (HWND)(ULONG_PTR)old_full));
                    BORROW_CHECK(GetLastError() == 0x4321);
                    BORROW_CHECK(wow_user_borrow_leave(&identity_scope));
                }
            }
            /* An existing managed/null-class publication is not replaceable
             * merely because the caller presents a different generation. */
            BORROW_CHECK(!mvdm_softpc_wow_page_domain_publish_handle(LOWORD(full),
                HIWORD(full) ^ 1u, 1, 0, full, 0, NULL));
            if (mode) {
                BORROW_CHECK(mvdm_softpc_wow_page_domain_retire_handle(LOWORD(full), &retired));
                if (retired) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_retained_window(retired));
            }
        }
        if (reservation) BORROW_CHECK(UnhookWindowsHookEx(reservation));
        if (window) BORROW_CHECK(DestroyWindow(window));
        BORROW_CHECK(fixture_user_window_project_graph(&desktop, 1));
        if (fresh) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(fresh));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(held));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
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
int WINAPI wow_original_DialogBoxIndirectParamAorW(HINSTANCE, LPCDLGTEMPLATEW,
    HWND, DLGPROC, LPARAM, UINT);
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
            TestWF(state,WFDIALOGWINDOW) && ((PDIALOG)state)->pdlg);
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
    BORROW_CHECK(UserRegisterWowHandlers(&inputs,&outputs)!=0);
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
            BORROW_CHECK(wow_menu_native_refresh_window(window));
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
            BORROW_CHECK(!wow_menu_client_full_handle(binding.thread->ppi->objects, old_menu));
            fresh = CreateMenu();
            BORROW_CHECK(fresh && wow_menu_native_refresh_menu(fresh));
            BORROW_CHECK(wow_menu_client_full_handle(binding.thread->ppi->objects, fresh) == fresh);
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
            ((PDIALOG)state)->pdlg==NULL && !IsWindow(state->head.h));
        wow_window_words_release(modal_retained);modal_retained=NULL;
    }
#endif
    BORROW_CHECK(outputs.pfnWOWCleanup((HANDLE)0x4323,0x4323));
    BORROW_CHECK(wow_user_task_lifecycle_unbind(&binding));
    BORROW_CHECK(wow_user_task_lifecycle_dispose(lifecycle));
    BORROW_CHECK(CloseHandle(wake));
#ifndef WOW_REAL_DIALOG_LIFECYCLE_FIXTURE
    fprintf(stderr,"WOW_ORIGINAL_MODAL_CARRIERS errors=%u full=1 zero16=1 signed16=1 original_end=1\n",borrow_errors-before);
    fprintf(stderr,"WOW_ORIGINAL_MODAL_CCPU errors=%u modes=1 aw=2 returned=49 pdlg_retired=1\n",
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
        BORROW_CHECK(registered && registered == mvdm_softpc_wow_page_domain_guest_shared_info());
        BORROW_CHECK(c_sas_dw_at((ULONG)registered) == registered + 4096u);
        fprintf(stderr, "WOW_REGISTERED_SHARED guest=%08lx\n", (ULONG)registered);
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
        BORROW_CHECK(UserRegisterWowHandlers(&saved_callbacks, &outputs) != 0);
        return;
    }
    terminal = SetWindowsHookExA(WH_CALLWNDPROCRET,
        wow_window_terminal_observer,NULL,GetCurrentThreadId());
    BORROW_CHECK(terminal != NULL);
    if (!terminal) {
        BORROW_CHECK(wow_user_runtime_unbind(&binding));
        BORROW_CHECK(UserRegisterWowHandlers(&saved_callbacks,&outputs) != 0);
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
        if (!native_failure_signal && !class_failure_signal && !callback_cache_signal) {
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
            if (owner && first && second) {
                ULONG shared = wow_class_words_entry(owner)->guest_server;
                BORROW_CHECK(shared && c_sas_dw_at(first + 100u) == shared &&
                    c_sas_dw_at(second + 100u) == shared);
            }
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
                        WW *view = wow_window_words_value(child);
                        WINDOWINFO child_info = {sizeof(child_info)};
                        BORROW_CHECK(GetWindowInfo(children[i], &child_info));
                        BORROW_CHECK(view->hMod16 == 0 &&
                            view->style == child_info.dwStyle &&
                            view->ExStyle == child_info.dwExStyle);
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
                        wow_window_note_native_procedure(button, (WNDPROC)(ULONG_PTR)1, FALSE);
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
            BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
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
        BORROW_CHECK(fixture_user_window_project_graph(&desktop, 1));
    }
    verify_dialog_cache(teb, &objects);
    BORROW_CHECK(UnhookWindowsHookEx(terminal));
    BORROW_CHECK(wow_user_runtime_unbind(&binding));
    BORROW_CHECK(UserRegisterWowHandlers(&saved_callbacks, &outputs) != 0);
    fprintf(stderr, "WOW_NATIVE_CREATE_CCPU errors=%u forward=1 subclass=1 veto=1 retired=1 internal_combo=1 internal_dialog=1\n",
        borrow_errors - before);
}

static void verify_unowned_window_projection(ULONG teb)
{
    /* The foreign desktop already has the one real shared root. Never
     * publish a second ordinary WND for it. Exercise an unowned native
     * window separately; neither observation installs a WW property. */
    HWND desktop = GetDesktopWindow();
    HWND window = CreateWindowExA(0, "STATIC", "Unowned view", WS_POPUP,
        0, 0, 24, 24, NULL, NULL, GetModuleHandleA(NULL), NULL);
    WINDOWINFO info = {sizeof(info)};
    DWORD process_id = 0;
    ULONG server = 0, handle_table, client, cls, name;
    ULONG free_before = 0, free_after = 0, largest;
    ULONG delta = c_sas_dw_at(teb + 0x60u);
    char class_name[256] = {0}, copied[256] = {0};
    int count;
    BOOL published = FALSE;
    unsigned before = borrow_errors;
    BORROW_CHECK(GetWindowThreadProcessId(desktop, &process_id) != 0 &&
        process_id != GetCurrentProcessId());
    BORROW_CHECK(mvdm_softpc_wow_page_domain_window_handle(LOWORD(desktop)) ==
        (ULONG)(ULONG_PTR)desktop);
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_publish_handle(LOWORD(desktop),
        HIWORD(desktop), 1u, 0u, (ULONG)(ULONG_PTR)desktop, 0u, NULL));
    BORROW_CHECK(window != NULL);
    if (!window) return;
    BORROW_CHECK(GetWindowInfo(window, &info));
    count = GetClassNameA(window, class_name, sizeof(class_name));
    BORROW_CHECK(count > 0 && count < sizeof(class_name) - 1);
    BORROW_CHECK(GetPropW(window, L"NTVDM.WOW.WindowWords") == NULL);
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_before, &largest) >= 0);
    if (count > 0 && info.atomWindowType) {
        server = mvdm_softpc_wow_page_domain_publish_named_class(
            info.atomWindowType, 0, 0, 0, 0, 0,
            GetClassLongA(window, GCL_STYLE), 0,
            GetClassLongA(window, GCL_CBWNDEXTRA), 0,
            class_name, (ULONG)count + 1u);
    }
    BORROW_CHECK(server != 0);
    if (server) {
        published = mvdm_softpc_wow_page_domain_publish_handle(LOWORD(window),
            HIWORD(window), 1u, 0u, (ULONG)(ULONG_PTR)window, server, NULL);
        BORROW_CHECK(published);
        if (published) {
            handle_table = c_sas_dw_at(mvdm_softpc_wow_page_domain_guest_shared_info() + 4u);
            client = c_sas_dw_at(handle_table + LOWORD(window) * 16u) - delta;
            cls = c_sas_dw_at(client + 100u) - c_sas_dw_at(client + 16u) + client;
            name = c_sas_dw_at(cls + 84u) - c_sas_dw_at(client + 16u) + client;
            c_sas_loads(name, (uint8_t *)copied, (ULONG)count + 1u);
            BORROW_CHECK(!strcmp(copied, class_name));
            BORROW_CHECK(LOWORD(c_sas_dw_at(cls + 20u)) == 0 &&
                c_sas_dw_at(cls + 52u) == 0 && c_sas_dw_at(cls + 64u) == 0);
            BORROW_CHECK(!mvdm_softpc_wow_page_domain_retire_class(server));
            BORROW_CHECK(c_sas_dw_at(client + 100u) == server);
            {
                wow_user_borrow_scope outer = {0}, inner = {0};
                PWW words;
                PWW previous_words = NULL;
                ULONG held;
                wow_window_words_binding *stored;
                BOOL entered;
                BOOL first_scope = wow_user_borrow_enter(&inner);
                BORROW_CHECK(first_scope);
                if (first_scope) {
                    previous_words = (PWW)wow_user_get_window_longA(window, GWL_WOWWORDS);
                    BORROW_CHECK(previous_words != NULL);
                    BORROW_CHECK(wow_user_borrow_leave(&inner));
                }
                held = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)window);
                BORROW_CHECK(held != 0);
                if (held) {
                    stored = mvdm_softpc_wow_page_domain_window_host_storage(held);
                    BORROW_CHECK(stored && wow_window_words_value(stored) == previous_words);
                    BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(held));
                }
                entered = wow_user_borrow_enter(&outer);
                BORROW_CHECK(entered);
                if (entered) {
                    words = (PWW)wow_user_get_window_longA(window, GWL_WOWWORDS); /* XP FindPWW macro uses GWL_WOWWORDS. */
                    BORROW_CHECK(words == previous_words);
                    BORROW_CHECK(words && GetIClass(words, window) == GetStdClassNumber(class_name));
                    BORROW_CHECK(words && words->style == info.dwStyle &&
                        words->ExStyle == info.dwExStyle);
                    BORROW_CHECK(words && LOWORD(c_sas_dw_at(client + 40u)) == words->hMod16);
                    entered = wow_user_borrow_enter(&inner);
                    BORROW_CHECK(entered);
                    if (entered) {
                        BORROW_CHECK(wow_user_borrow_window(window) == words);
                        BORROW_CHECK(wow_user_borrow_leave(&inner));
                    }
                    BORROW_CHECK(mvdm_softpc_wow_page_domain_retire_handle(LOWORD(window), NULL));
                    BORROW_CHECK(!mvdm_softpc_wow_page_domain_retire_class(server));
                    BORROW_CHECK(words && GetIClass(words, window) == GetStdClassNumber(class_name));
                    BORROW_CHECK(wow_user_borrow_leave(&outer));
                }
            }
        }
        BORROW_CHECK(mvdm_softpc_wow_page_domain_retire_class(server));
    }
    BORROW_CHECK(IsWindow(window) && GetDesktopWindow() == desktop);
    BORROW_CHECK(GetPropW(window, L"NTVDM.WOW.WindowWords") == NULL);
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_after, &largest) >= 0 &&
        free_after == free_before);
    BORROW_CHECK(DestroyWindow(window));
    fprintf(stderr, "WOW_UNOWNED_VIEW_CCPU errors=%u foreign_root=1 local_unowned=1 class_guard=1 native_untouched=1 released=1\n",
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

static void verify_observed_window_promotion(ULONG teb)
{
    HWND window = CreateWindowExA(0, "STATIC", "Observed promotion", WS_POPUP,
        0, 0, 24, 24, NULL, NULL, GetModuleHandleA(NULL), NULL);
    WINDOWINFO info = {sizeof(info)};
    char name[256];
    int length;
    ULONG full = (ULONG)(ULONG_PTR)window, before_free = 0, after_free = 0, largest;
    ULONG backing, observed_class, managed_class;
    ULONG identity_process = 0, identity_thread = 0;
    mvdm_softpc_wow_window_words_view view, sentinel;
    const mvdm_softpc_wow_window_words_view creator_words = {
        0x87654321u, 0x11112222u, 0x33334444u, 0x55556666u,
        0x77778888u, 0x9999u, 0xaaaau};
    ULONG delta = c_sas_dw_at(teb + 0x60u);
    unsigned before = borrow_errors;
    unsigned disposals_before = host_storage_disposals;
    BORROW_CHECK(window != NULL);
    if (!window) return;
    BORROW_CHECK(GetWindowInfo(window, &info));
    length = GetClassNameA(window, name, sizeof(name));
    BORROW_CHECK(length > 0 && length < sizeof(name) - 1);
    if (length <= 0 || length >= sizeof(name) - 1) {
        DestroyWindow(window);
        return;
    }
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&before_free, &largest) >= 0);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_observe_window(full, info.atomWindowType,
        GetClassLongA(window, GCL_STYLE), GetClassLongA(window, GCL_CBWNDEXTRA),
        name, (ULONG)length + 1u));
    backing = mvdm_softpc_wow_page_domain_borrow_window(full);
    BORROW_CHECK(backing != 0);
    if (backing) {
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_window_host_storage(backing));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_bind_window_host_storage(backing,
            NULL, dispose_host_storage_witness));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_bind_window_host_storage(backing,
            &host_storage_cookie, NULL));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_bind_window_host_storage(backing,
            &host_storage_cookie, dispose_host_storage_witness));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_retain_host_window(backing, NULL));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_retain_host_window(backing, &host_storage_disposals));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_retain_host_window(backing, &host_storage_cookie));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_bind_window_host_storage(backing,
            &host_storage_cookie, dispose_host_storage_witness));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_window_host_storage(backing) ==
            &host_storage_cookie && host_storage_disposals == disposals_before);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_window_host_storage(backing));
        BORROW_CHECK(host_storage_disposals == disposals_before);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_borrow_window(full) == backing);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_window_host_storage(backing) ==
            &host_storage_cookie);
        observed_class = c_sas_dw_at(backing + 100u);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_identity(backing,
            &identity_process, &identity_thread));
        BORROW_CHECK(identity_process == GetCurrentProcessId() &&
            identity_thread == GetCurrentThreadId());
        BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(backing, &view));
        BORROW_CHECK(view.style == info.dwStyle && view.exstyle == info.dwExStyle &&
            view.module == (ULONG)(ULONG_PTR)GetModuleHandleA(NULL));
        {
            /* Actual CCPU-owned projection, not a host observation mock.
             * Bulk reads must see backing edits immediately and preserve
             * retained identity/LastError and rejection output semantics. */
            mvdm_softpc_wow_window_observation row, rejected, untouched;
            ULONG cls = observed_class - delta, directory = c_getCR3();
            ULONG old_left = c_sas_dw_at(backing + 64u);
            ULONG old_name = c_sas_dw_at(cls + 84u), alternate = 0;
            unsigned membership_before = borrow_errors, membership_phases = 0;
            BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_view(backing, &row));
            BORROW_CHECK(row.links.window == full && row.process_id == GetCurrentProcessId() &&
                row.descriptor.atom == info.atomWindowType && !strcmp(row.descriptor.name, name));
            {
                ULONG relation, target;
                const ULONG identities[4] = {row.links.next, row.links.parent,
                    row.links.child, row.links.owner};
                for (relation = 0; relation < 4; ++relation) {
                    target = 0;
                    BORROW_CHECK(mvdm_softpc_wow_page_domain_borrow_window_relation(
                        backing, relation, &target));
                    BORROW_CHECK(identities[relation] == (target ? c_sas_dw_at(target) : 0));
                    if (target) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(target));
                }
            }
            verify_full_class_projection(backing, TRUE); ++membership_phases;
            c_sas_storedw(backing + 64u, 0x74478080u);
            SetLastError(0x74478001u);
            BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_view(backing, &row));
            BORROW_CHECK((ULONG)row.window_rect[0] == 0x74478080u && GetLastError() == 0x74478001u);
            c_sas_storedw(backing + 64u, old_left);
            BORROW_CHECK(VdmAllocateVirtualMemory(&alternate, 8192u, TRUE) >= 0);
            if (alternate) {
                ULONG old_next = c_sas_dw_at(backing + 44u);
                BOOL read_foreign;
                /* A noncanonical target is not a domain-owned WND. Its
                 * identity must still use the scalar SAS fallback. */
                c_sas_storedw(alternate, 0x13570042u);
                c_sas_storedw(backing + 44u, alternate + delta);
                read_foreign = mvdm_softpc_wow_page_domain_read_window_view(backing, &row);
                c_sas_storedw(backing + 44u, old_next);
                BORROW_CHECK(read_foreign && row.links.next == 0x13570042u);
                c_sas_loads(cls + 100u, (BYTE *)row.descriptor.name, (ULONG)length + 1u);
                /* Noncanonical pointer crossing a page retains scalar SAS.
                 * This test edits only its independently allocated view. */
                { extern void c_sas_stores(uint32_t, uint8_t *, uint32_t);
                    c_sas_stores(alternate + 4094u, (BYTE *)"XYZ", 4u); }
                c_sas_storedw(cls + 84u, alternate + 4094u + delta);
                BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_view(backing, &row));
                BORROW_CHECK(row.descriptor.name_bytes == 4u && !strcmp(row.descriptor.name, "XYZ") &&
                    row.descriptor.name[4] == 0);
                verify_full_class_projection(backing, TRUE); ++membership_phases;
                {
                    BYTE foreign_class[100];
                    /* Independently allocated fixture CLS is deliberately
                     * absent from the production ownership list. Preserve
                     * the non-owned scalar route, including a name that
                     * crosses a real CCPU page, without changing any guest. */
                    c_sas_loads(cls, foreign_class, sizeof(foreign_class));
                    c_sas_stores(alternate, foreign_class, sizeof(foreign_class));
                    c_sas_storedw(backing + 100u, alternate + delta);
                    verify_full_class_projection(backing, TRUE); ++membership_phases;
                    c_sas_fills(alternate + 4094u, 'X', sizeof(row.descriptor.name));
                    verify_full_class_projection(backing, FALSE); ++membership_phases;
                    c_sas_storedw(backing + 100u, observed_class);
                }
                c_sas_storedw(cls + 84u, old_name);
                BORROW_CHECK(VdmFreeVirtualMemory(alternate) >= 0);
            }
            fprintf(stderr, "WOW_CLASS_MEMBERSHIP_COPY_CCPU errors=%u phases=%u owned=2 nonowned=2 page_crossing=1 invalid_name=1\n",
                borrow_errors - membership_before, membership_phases);
            memset(&untouched, 0xa5, sizeof(untouched));rejected = untouched;
            c_setCR3(0);
            BORROW_CHECK(!mvdm_softpc_wow_page_domain_read_window_view(backing, &rejected));
            BORROW_CHECK(!memcmp(&rejected, &untouched, sizeof(rejected)));
            c_setCR3(directory);
            BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_view(backing, &row));
            BORROW_CHECK(row.window_rect[0] == (LONG)old_left && !strcmp(row.descriptor.name, name));
        }
        {
            /* Publish exactly the original public fields, not an entire WND
             * overwrite. Exercise two successive publications using the
             * actual original CCPU domain in this fixture. */
            const ULONG offsets[4] = {FIELD_OFFSET(WND, cbwndExtra),
                FIELD_OFFSET(WND, lpfnWndProc), FIELD_OFFSET(WND, dwUserData),
                FIELD_OFFSET(WND, pActCtx)};
            ULONG saved_fields[4], pass, k;
            mvdm_softpc_wow_window_observation row;
            for (k = 0; k < 4u; ++k) {
                saved_fields[k] = c_sas_dw_at(backing + offsets[k]);
                c_sas_storedw(backing + offsets[k], 0x74478100u + k);
            }
            for (pass = 0; pass < 2u; ++pass) {
                BORROW_CHECK(SetWindowPos(window, NULL, 11 + pass, 21 + pass,
                    31 + pass, 41 + pass, SWP_NOZORDER | SWP_NOACTIVATE));
                BORROW_CHECK(GetWindowInfo(window, &info));
                BORROW_CHECK(mvdm_softpc_wow_page_domain_refresh_window(full));
                BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_view(backing, &row));
                BORROW_CHECK(!memcmp(row.window_rect, &info.rcWindow, sizeof(RECT)) &&
                    !memcmp(row.client_rect, &info.rcClient, sizeof(RECT)) &&
                    row.style == info.dwStyle && row.exstyle == info.dwExStyle &&
                    row.links.window == full && c_sas_dw_at(backing + 100u) == observed_class);
                for (k = 0; k < 4u; ++k)
                    BORROW_CHECK(c_sas_dw_at(backing + offsets[k]) == 0x74478100u + k);
            }
            for (k = 0; k < 4u; ++k)
                c_sas_storedw(backing + offsets[k], saved_fields[k]);
        }
        /* Native mutation is not a new committed observation. Reading the
         * retained carrier must not secretly resample half of the fields. */
        SetLastError(ERROR_SUCCESS);
        BORROW_CHECK(SetWindowLongA(window, GWL_EXSTYLE,
            info.dwExStyle | WS_EX_TOOLWINDOW) != 0 || GetLastError() == ERROR_SUCCESS);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(backing, &view));
        BORROW_CHECK(view.exstyle == info.dwExStyle);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_observe_window(full, info.atomWindowType,
            GetClassLongA(window, GCL_STYLE), GetClassLongA(window, GCL_CBWNDEXTRA),
            name, (ULONG)length + 1u));
        BORROW_CHECK(c_sas_dw_at(backing + 100u) == observed_class);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(backing, &view));
        BORROW_CHECK(view.exstyle == (info.dwExStyle | WS_EX_TOOLWINDOW) &&
            view.module == (ULONG)(ULONG_PTR)GetModuleHandleA(NULL));
        managed_class = mvdm_softpc_wow_page_domain_publish_named_class(
            info.atomWindowType, 0, 0, 0, 0, 0,
            GetClassLongA(window, GCL_STYLE), 0, 0, 0,
            name, (ULONG)length + 1u);
        BORROW_CHECK(managed_class != 0);
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_publish_handle(LOWORD(full),
            (WORD)(HIWORD(full) ^ 1u), 1, 0, full, managed_class, NULL));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_publish_handle(LOWORD(full),
            HIWORD(full), 1, 0, full, 0xdeadbeefu, NULL));
        BORROW_CHECK(c_sas_dw_at(backing + 100u) == observed_class);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_publish_handle(LOWORD(full),
            HIWORD(full), 1, 0, full, managed_class, &creator_words));
        BORROW_CHECK(c_sas_dw_at(backing) == full &&
            c_sas_dw_at(backing + 100u) == managed_class &&
            c_sas_dw_at(backing + 16u) == backing + delta);
        BORROW_CHECK(!fixture_page_is_observed(full));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_publish_handle(LOWORD(full),
            HIWORD(full), 1, 0, full, managed_class, NULL));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(backing, &view) &&
            memcmp(&view, &creator_words, sizeof(view)) == 0);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
        BORROW_CHECK(mvdm_softpc_wow_page_domain_retire_handle(LOWORD(full), NULL));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_retain_host_window(backing, &host_storage_cookie));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_window_host_storage(backing) ==
            &host_storage_cookie && host_storage_disposals == disposals_before);
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_bind_window_host_storage(backing,
            &host_storage_cookie, dispose_host_storage_witness));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_retire_class(managed_class));
        identity_process = identity_thread = 0;
        BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_identity(backing,
            &identity_process, &identity_thread));
        BORROW_CHECK(identity_process == GetCurrentProcessId() &&
            identity_thread == GetCurrentThreadId());
        BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(backing, &view) &&
            memcmp(&view, &creator_words, sizeof(view)) == 0);
        SetLastError(0x4473);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
        /* The independent host scope pin must outlive the earlier ordinary
         * backing borrow, even after logical retirement. */
        BORROW_CHECK(host_storage_disposals == disposals_before);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_window_host_storage(backing) ==
            &host_storage_cookie);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(backing, &view));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
        BORROW_CHECK(host_storage_disposals == disposals_before + 1 &&
            GetLastError() != 0x7447);
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_retain_host_window(backing, &host_storage_cookie));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_window_host_storage(backing));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_release_window(backing));
        BORROW_CHECK(host_storage_disposals == disposals_before + 1);
        FillMemory(&sentinel, sizeof(sentinel), 0xa5);
        view = sentinel;
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_read_window_words_view(backing, &view));
        BORROW_CHECK(memcmp(&view, &sentinel, sizeof(view)) == 0);
        identity_process = 0x1234;
        identity_thread = 0x5678;
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_read_window_identity(backing,
            &identity_process, &identity_thread));
        BORROW_CHECK(identity_process == 0x1234 && identity_thread == 0x5678);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_retire_class(managed_class));
    }
    BORROW_CHECK(GetPropW(window, L"NTVDM.WOW.WindowWords") == NULL && IsWindow(window));
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&after_free, &largest) >= 0 &&
        before_free == after_free);
    BORROW_CHECK(DestroyWindow(window));
    fprintf(stderr, "WOW_VIEW_PROMOTION_CCPU errors=%u same_backing=1 words=1 stale_rejected=1 ownership=1 released=1\n",
        borrow_errors - before);
}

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
    ULONG backing, class_server, previous, native_predecessor;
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
        class_server = c_sas_dw_at(backing + 100u);
        /* Fail ownership publication before native installation. The same
         * borrowed WW and observed identity must remain usable for retry. */
        objects.entries[LOWORD(window)].bType = TYPE_MENU;
        BORROW_CHECK(!wow_user_set_procedure(window,FALSE,(WOW_WINDOW_PROC_TAG | 0x12340056u),TRUE,&previous_guest));
        ZeroMemory(&objects.entries[LOWORD(window)], sizeof(objects.entries[0]));
        BORROW_CHECK(!GetPropW(window, L"NTVDM.WOW.WindowWords"));
        BORROW_CHECK((ULONG)GetWindowLongA(window, GWL_WNDPROC) == native_predecessor);
        BORROW_CHECK(c_sas_dw_at(backing + 100u) == class_server);
        BORROW_CHECK(wow_user_borrow_window(window) == words);
        previous = wow_user_set_procedure(window,FALSE,(WOW_WINDOW_PROC_TAG | 0x12340056u),TRUE,&previous_guest);
        BORROW_CHECK(previous == native_predecessor && !previous_guest);
        BORROW_CHECK(wow_user_borrow_window(window) == words);
        BORROW_CHECK(c_sas_dw_at(backing + 100u) == class_server);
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
    BORROW_CHECK(wow_user_window_refresh_graph(NULL));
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
    /* Both explicit native CLS and preserve-current-CLS publication must
     * retain the same WND generation. This is not a WNDPROC dispatch test. */
    for (mode = 0; mode != 2; ++mode) {
        HWND window = CreateWindowExA(0, "STATIC", "Native class owner", WS_POPUP,
            0, 0, 24, 24, NULL, NULL, GetModuleHandleA(NULL), NULL);
        WINDOWINFO info = {sizeof(info)};
        ULONG full = (ULONG)(ULONG_PTR)window, backing, cls;
        mvdm_softpc_wow_window_words_view words, replacement = {0};
        char name[256];
        int length;
        BORROW_CHECK(window != NULL);
        if (!window) continue;
        BORROW_CHECK(GetWindowInfo(window, &info));
        replacement.style = info.dwStyle; replacement.exstyle = info.dwExStyle;
        replacement.module = (ULONG)(ULONG_PTR)GetModuleHandleA(NULL);
        replacement.module16 = 0x5678;
        length = GetClassNameA(window, name, sizeof(name));
        BORROW_CHECK(length > 0);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_observe_window(full, info.atomWindowType,
            GetClassLongA(window, GCL_STYLE), GetClassLongA(window, GCL_CBWNDEXTRA),
            name, (ULONG)length + 1u));
        backing = mvdm_softpc_wow_page_domain_borrow_window(full);
        BORROW_CHECK(backing != 0);
        if (backing) {
            cls = c_sas_dw_at(backing + 100u);
            BORROW_CHECK(cls != 0);
            BORROW_CHECK(mvdm_softpc_wow_page_domain_publish_handle(LOWORD(full),
                HIWORD(full), 1, 0, full, mode ? cls : 0, &replacement));
            BORROW_CHECK(c_sas_dw_at(backing + 100u) == cls);
            BORROW_CHECK(GetClassLongA(window, GCW_ATOM) == info.atomWindowType);
            BORROW_CHECK(mvdm_softpc_wow_page_domain_window_handle(LOWORD(full)) == full);
            BORROW_CHECK(!fixture_page_is_observed(full));
            BORROW_CHECK(!mvdm_softpc_wow_page_domain_publish_handle(LOWORD(full),
                HIWORD(full), 1, 0, full, cls, NULL));
            BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(backing, &words) &&
                memcmp(&words, &replacement, sizeof(words)) == 0);
            BORROW_CHECK(!mvdm_softpc_wow_page_domain_cancel_native_adoption(full, backing + 4));
            BORROW_CHECK(mvdm_softpc_wow_page_domain_cancel_native_adoption(full, backing));
            BORROW_CHECK(!mvdm_softpc_wow_page_domain_cancel_native_adoption(full, backing));
            BORROW_CHECK(c_sas_dw_at(backing + 100u) == cls);
            BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(backing, &words) &&
                memcmp(&words, &replacement, sizeof(words)) == 0);
            BORROW_CHECK(mvdm_softpc_wow_page_domain_publish_handle(LOWORD(full),
                HIWORD(full), 1, 0, full, 0, NULL));
            BORROW_CHECK(DestroyWindow(window));
            window = NULL;
            /* Even after native destruction the explicit managed owner,
             * not an observation sweep, must retire the shared identity. */
            BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_windows());
            BORROW_CHECK(mvdm_softpc_wow_page_domain_window_handle(LOWORD(full)) == full);
            BORROW_CHECK(mvdm_softpc_wow_page_domain_retire_handle(LOWORD(full), NULL));
            BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(backing, &words));
            BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
            BORROW_CHECK(!mvdm_softpc_wow_page_domain_read_window_words_view(backing, &words));
            BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
        }
        if (window) BORROW_CHECK(DestroyWindow(window));
    }
    fprintf(stderr, "WOW_NATIVE_CLASS_WND_OWNER_CCPU errors=%u same_class=1 same_generation=1 managed_retirement=1 modes=2\n",
        borrow_errors - before);
}

static void verify_released_class_borrow(ULONG teb)
{
    HWND window = CreateWindowExA(0, "STATIC", "Class release", WS_POPUP,
        0, 0, 24, 24, NULL, NULL, GetModuleHandleA(NULL), NULL);
    WINDOWINFO info = {sizeof(info)};
    ULONG full = (ULONG)(ULONG_PTR)window, cls, backing;
    ULONG delta = c_sas_dw_at(teb + 0x60u), free_before, free_after, largest;
    unsigned before = borrow_errors;
    BORROW_CHECK(window && GetWindowInfo(window, &info));
    if (!window) return;
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_before, &largest) >= 0);
    cls = mvdm_softpc_wow_page_domain_publish_named_class(info.atomWindowType,
        0, 0, 0, 0, 0, 0, 0, 0, 0, "STATIC", 7);
    BORROW_CHECK(cls != 0);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_publish_handle(LOWORD(full),
        HIWORD(full), 1, 0, full, cls, NULL));
    backing = mvdm_softpc_wow_page_domain_borrow_window(full);
    BORROW_CHECK(backing != 0);
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_release_class(cls));
    BORROW_CHECK(mvdm_softpc_wow_page_domain_retire_handle(LOWORD(full), NULL));
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_retire_class(cls));
    BORROW_CHECK(mvdm_softpc_wow_page_domain_release_class(cls));
    BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
    BORROW_CHECK(c_sas_dw_at(backing + 100u) == cls &&
        (WORD)c_sas_dw_at(cls - delta + 4u) == info.atomWindowType);
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_publish_handle(LOWORD(full),
        HIWORD(full), 1, 0, full, cls, NULL));
    BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
    BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_release_class(cls));
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_after, &largest) >= 0 &&
        free_before == free_after);
    BORROW_CHECK(DestroyWindow(window));
    fprintf(stderr, "WOW_CLASS_RELEASE_CCPU errors=%u live_rejected=1 borrowed_safe=1 no_resurrection=1 reclaimed=1\n",
        borrow_errors - before);
}

static void verify_class_collection_reference_set(ULONG teb)
{
    enum { count = 32 };
    HWND windows[count] = {0};
    ULONG classes[count] = {0}, backings[count] = {0};
    ULONG delta = c_sas_dw_at(teb + 0x60u), before_free = 0, after_free = 0, largest;
    unsigned i, iteration, before = borrow_errors;
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&before_free, &largest) >= 0);
    for (i = 0; i < count; ++i) {
        WINDOWINFO info = {sizeof(info)};
        ULONG full;
        windows[i] = CreateWindowExA(0, "STATIC", "Class set", WS_POPUP,
            0, 0, 24, 24, NULL, NULL, GetModuleHandleA(NULL), NULL);
        BORROW_CHECK(windows[i] && GetWindowInfo(windows[i], &info));
        if (!windows[i]) break;
        full = (ULONG)(ULONG_PTR)windows[i];
        classes[i] = mvdm_softpc_wow_page_domain_publish_named_class(info.atomWindowType,
            0, 0, 0, 0, 0, 0, 0, 0, 0, "STATIC", 7);
        BORROW_CHECK(classes[i] && (!i || classes[i] != classes[i - 1]));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_publish_handle(LOWORD(full),
            HIWORD(full), 1, 0, full, classes[i], NULL));
        backings[i] = mvdm_softpc_wow_page_domain_borrow_window(full);
        BORROW_CHECK(backings[i] != 0);
    }
    BORROW_CHECK(i == count);
    for (i = 0; i < count; ++i) if (classes[i]) {
        if (!(i & 1u)) {
            BORROW_CHECK(mvdm_softpc_wow_page_domain_retire_handle(LOWORD(windows[i]), NULL));
            BORROW_CHECK(mvdm_softpc_wow_page_domain_release_class(classes[i]));
        } else BORROW_CHECK(!mvdm_softpc_wow_page_domain_release_class(classes[i]));
    }
    for (iteration = 0; iteration < 16u; ++iteration)
        BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
    for (i = 0; i < count; ++i) if (backings[i]) {
        BORROW_CHECK(c_sas_dw_at(backings[i] + 100u) == classes[i]);
        BORROW_CHECK((WORD)c_sas_dw_at(classes[i] - delta + 4u) != 0);
        if (i & 1u) {
            BORROW_CHECK(mvdm_softpc_wow_page_domain_retire_handle(LOWORD(windows[i]), NULL));
            BORROW_CHECK(mvdm_softpc_wow_page_domain_release_class(classes[i]));
        }
        BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backings[i]));
    }
    BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
    for (i = 0; i < count; ++i) {
        if (classes[i]) BORROW_CHECK(!mvdm_softpc_wow_page_domain_release_class(classes[i]));
        if (windows[i]) BORROW_CHECK(DestroyWindow(windows[i]));
    }
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&after_free, &largest) >= 0 && before_free == after_free);
    fprintf(stderr, "WOW_CLASS_REFERENCE_SET_CCPU errors=%u classes=32 live=16 retired_borrowed=16 retained=1 reclaimed=1\n",
        borrow_errors - before);
}

static void verify_observed_window_retirement(void)
{
    static wow_user_object_table no_cleanup_owner;
    HWND window = CreateWindowExA(0, "STATIC", "Observed retirement", WS_POPUP,
        0, 0, 24, 24, NULL, NULL, GetModuleHandleA(NULL), NULL);
    WINDOWINFO info = {sizeof(info)};
    ULONG full = (ULONG)(ULONG_PTR)window, first, second, cls;
    ULONG before_free = 0, after_free = 0, largest;
    mvdm_softpc_wow_window_words_view view, before_view;
    unsigned before = borrow_errors;
    BORROW_CHECK(window != NULL);
    if (!window) return;
    BORROW_CHECK(GetWindowInfo(window, &info));
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&before_free, &largest) >= 0);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_observe_window(full,
        info.atomWindowType, GetClassLongA(window, GCL_STYLE),
        GetClassLongA(window, GCL_CBWNDEXTRA), "Static", sizeof("Static")));
    BORROW_CHECK(wow_user_full_handle(&no_cleanup_owner, LOWORD(full)) == full);
    BORROW_CHECK(!wow_user_window_full_handle(&no_cleanup_owner, LOWORD(full)));
    BORROW_CHECK(no_cleanup_owner.entries[LOWORD(full)].bType == TYPE_FREE);
    BORROW_CHECK(wow_user_full_handle(&no_cleanup_owner, LOWORD(GetDesktopWindow())) ==
        (ULONG)(ULONG_PTR)GetDesktopWindow());
    first = mvdm_softpc_wow_page_domain_borrow_window(full);
    second = mvdm_softpc_wow_page_domain_borrow_window(full);
    BORROW_CHECK(first && first == second);
    if (first && second) {
        cls = c_sas_dw_at(first + 100u);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_windows());
        BORROW_CHECK(mvdm_softpc_wow_page_domain_window_handle(LOWORD(full)) == full);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(first, &before_view));
        BORROW_CHECK(DestroyWindow(window));
        window = NULL;
        BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_windows());
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_window_handle(LOWORD(full)));
        BORROW_CHECK(wow_user_full_handle(&no_cleanup_owner, LOWORD(full)) == LOWORD(full));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_retire_handle(LOWORD(full), NULL));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_retire_class(cls));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(first));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_retire_class(cls));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(second, &view));
        BORROW_CHECK(memcmp(&view, &before_view, sizeof(view)) == 0 && view.style == info.dwStyle &&
            view.exstyle == info.dwExStyle &&
            view.module == (ULONG)(ULONG_PTR)GetModuleHandleA(NULL));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(second));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_release_window(second));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_windows());
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_retire_class(cls));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
    }
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&after_free, &largest) >= 0 &&
        before_free == after_free);
    if (window) DestroyWindow(window);
    fprintf(stderr, "WOW_VIEW_RETIREMENT_CCPU errors=%u nested_borrow=1 class_guard=1 consumed_once=1 released=1\n",
        borrow_errors - before);
}

#ifdef WOW_RECLAIM_FAILURE_FIXTURE
extern void __cdecl wow_fixture_fail_window_free(ULONG);
extern unsigned __cdecl wow_fixture_window_free_failures(void);
extern int __cdecl wow_fixture_class_index_fault(void);
extern int __cdecl wow_fixture_menu_retirement_batch(void);
extern int __cdecl wow_fixture_window_index_collision(void);
extern int __cdecl wow_fixture_class_storage_empty(void);
static void verify_failed_window_reclamation_case(BOOL retained_owner)
{
    HWND window = CreateWindowExA(0, "STATIC", "Deferred reclaim", WS_POPUP,
        0, 0, 24, 24, NULL, NULL, GetModuleHandleA(NULL), NULL);
    WINDOWINFO info = {sizeof(info)};
    ULONG full = (ULONG)(ULONG_PTR)window, backing, cls, retained = 0;
    mvdm_softpc_wow_window_words_view words;
    ULONG before_free = 0, after_free = 0, largest;
    unsigned disposals_before = host_storage_disposals;
    BORROW_CHECK(window != NULL);
    if (!window) return;
    BORROW_CHECK(GetWindowInfo(window, &info));
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&before_free, &largest) >= 0);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_observe_window(full,
        info.atomWindowType, 0, 0, "Static", sizeof("Static")));
    backing = mvdm_softpc_wow_page_domain_borrow_window(full);
    BORROW_CHECK(backing != 0);
    if (backing) {
        cls = c_sas_dw_at(backing + 100u);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_bind_window_host_storage(backing,
            &host_storage_cookie, dispose_host_storage_witness));
        if (retained_owner) {
            BORROW_CHECK(mvdm_softpc_wow_page_domain_retire_handle(LOWORD(full), &retained));
            BORROW_CHECK(retained == backing);
            BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
        } else {
            BORROW_CHECK(fixture_page_is_observed(full) &&
                mvdm_softpc_wow_page_domain_retire_handle(LOWORD(full), NULL));
        }
        wow_fixture_fail_window_free(backing);
        BORROW_CHECK(retained_owner ?
            mvdm_softpc_wow_page_domain_release_retained_window(backing) :
            mvdm_softpc_wow_page_domain_release_window(backing));
        BORROW_CHECK(wow_fixture_window_free_failures() == 1);
        BORROW_CHECK(host_storage_disposals == disposals_before);
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_release_window(backing));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_release_retained_window(backing));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_read_window_words_view(backing, &words));
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_collect_retired_windows());
        BORROW_CHECK(host_storage_disposals == disposals_before);
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_retire_class(cls));
        BORROW_CHECK(c_sas_dw_at(backing) == full);
        wow_fixture_fail_window_free(0);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_retired_windows());
        BORROW_CHECK(host_storage_disposals == disposals_before + 1);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_retired_windows());
        BORROW_CHECK(host_storage_disposals == disposals_before + 1);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
    }
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&after_free, &largest) >= 0 &&
        before_free == after_free);
    BORROW_CHECK(DestroyWindow(window));
}

extern void __cdecl wow_fixture_collect_read_counts(ULONGLONG *, ULONGLONG *);
extern unsigned __cdecl wow_fixture_window_free_attempts(void);
extern unsigned __cdecl wow_fixture_window_record_bytes(void);
static void verify_window_collection_batch(void)
{
    const unsigned live_counts[] = {8, 16, 64, 128};
    const unsigned retired_counts[] = {0, 1, 16, 64};
    BOOL benchmark = GetEnvironmentVariableW(L"WOW_WINDOW_COLLECT_BENCH", NULL, 0) != 0;
    unsigned mode, i, sample, n, before = borrow_errors;
    LARGE_INTEGER frequency, start, end;
    QueryPerformanceFrequency(&frequency);
    for (mode = 0; mode < ARRAYSIZE(live_counts); ++mode) {
        HWND windows[192] = {0};
        ULONG backings[192] = {0};
        unsigned live = live_counts[mode], retired = retired_counts[mode], total = live + retired;
        ULONGLONG linear, scalar;
        for (i = 0; i < total; ++i) {
            WINDOWINFO info = {sizeof(info)};
            windows[i] = CreateWindowExA(0, "STATIC", "Collection batch", WS_POPUP,
                0, 0, 8, 8, NULL, NULL, GetModuleHandleA(NULL), NULL);
            BORROW_CHECK(windows[i] && GetWindowInfo(windows[i], &info));
            if (!windows[i]) goto cleanup;
            BORROW_CHECK(mvdm_softpc_wow_page_domain_observe_window((ULONG)(ULONG_PTR)windows[i],
                info.atomWindowType, 0, 0, "Static", sizeof("Static")));
            backings[i] = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)windows[i]);
            BORROW_CHECK(backings[i] != 0);
        }
        for (i = live; i < total; ++i)
            BORROW_CHECK(fixture_page_is_observed((ULONG)(ULONG_PTR)windows[i]) &&
                mvdm_softpc_wow_page_domain_retire_handle(LOWORD((ULONG)(ULONG_PTR)windows[i]), NULL));
        wow_fixture_fail_window_free(MAXDWORD);
        for (i = live; i < total; ++i) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backings[i]));
        for (sample = 0; sample < (benchmark ? 9u : 1u); ++sample) {
            wow_fixture_fail_window_free(MAXDWORD);
            wow_fixture_collect_read_counts(&linear, &scalar);
            QueryPerformanceCounter(&start);
            for (n = 0; n < (benchmark ? 100u : 1u); ++n)
                BORROW_CHECK(!!mvdm_softpc_wow_page_domain_collect_retired_windows() == !retired);
            QueryPerformanceCounter(&end);
            wow_fixture_collect_read_counts(&linear, &scalar);
            BORROW_CHECK(wow_fixture_window_free_failures() == retired * n);
            fprintf(stderr, "window_collect mode=%u sample=%u calls=%u live=%u retired=%u linear=%llu scalar=%llu frees=%u us=%.3f\n",
                mode, sample, n, live, retired, linear, scalar, wow_fixture_window_free_failures(),
                (double)(end.QuadPart-start.QuadPart)*1e6/frequency.QuadPart);
        }
        if (retired > 1) {
            ULONG delta = c_sas_dw_at(backings[0] + 16u) - backings[0];
            /* Recompute from actual copied incoming edges every time, even
             * when all physical frees fail and no membership changes. */
            for (i = 0; i < 2; ++i) {
                c_sas_storedw(backings[0] + 60u, backings[live + i] + delta);
                wow_fixture_fail_window_free(MAXDWORD);
                BORROW_CHECK(!mvdm_softpc_wow_page_domain_collect_retired_windows());
                BORROW_CHECK(wow_fixture_window_free_failures() == retired - 1);
                BORROW_CHECK(c_sas_dw_at(backings[live + i]) == (ULONG)(ULONG_PTR)windows[live + i]);
            }
            c_sas_storedw(backings[0] + 60u, 0);
        }
cleanup:
        wow_fixture_fail_window_free(0);
        QueryPerformanceCounter(&start);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_retired_windows());
        QueryPerformanceCounter(&end);
        BORROW_CHECK(wow_fixture_window_free_attempts() == retired);
        fprintf(stderr, "window_collect_success mode=%u live=%u retired=%u frees=%u record_bytes=%u us=%.3f\n",
            mode, live, retired, wow_fixture_window_free_attempts(), wow_fixture_window_record_bytes(),
            (double)(end.QuadPart-start.QuadPart)*1e6/frequency.QuadPart);
        for (i = 0; i < live; ++i) if (backings[i]) {
            BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backings[i]));
            BORROW_CHECK(fixture_page_is_observed((ULONG)(ULONG_PTR)windows[i]) &&
                mvdm_softpc_wow_page_domain_retire_handle(LOWORD((ULONG)(ULONG_PTR)windows[i]), NULL));
        }
        for (i = 0; i < total; ++i) if (windows[i]) BORROW_CHECK(DestroyWindow(windows[i]));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
    }
    fprintf(stderr, "WOW_COLLECTION_BATCH errors=%u incoming_refresh=1 failed_free_retry=1\n", borrow_errors - before);
}

static void verify_scope_release_batches(void)
{
    const unsigned retired_counts[] = {1, 16, 64};
    wow_user_runtime runtime = WOW_USER_RUNTIME_INITIALIZER;
    wow_user_runtime_thread binding = {0};
    HWND live[64] = {0};
    unsigned mode, i, sample, before = borrow_errors;
    unsigned samples = GetEnvironmentVariableW(L"WOW_SCOPE_RELEASE_BENCH", NULL, 0) ? 9 : 1;
    LARGE_INTEGER frequency, start, end;
    BOOL bound = wow_user_runtime_bind(&binding, &runtime, NULL, NULL);
    BORROW_CHECK(bound);
    if (!bound) return;
    QueryPerformanceFrequency(&frequency);
    for (i = 0; i < ARRAYSIZE(live); ++i) {
        WINDOWINFO info = {sizeof(info)};
        live[i] = CreateWindowExA(0, "STATIC", "Scope survivors", WS_POPUP,
            0, 0, 8, 8, NULL, NULL, GetModuleHandleA(NULL), NULL);
        BORROW_CHECK(live[i] && GetWindowInfo(live[i], &info));
        if (!live[i]) goto cleanup;
        BORROW_CHECK(mvdm_softpc_wow_page_domain_observe_window((ULONG)(ULONG_PTR)live[i],
            info.atomWindowType, 0, 0, "Static", sizeof("Static")));
    }
    for (mode = 0; mode < ARRAYSIZE(retired_counts); ++mode)
        for (sample = 0; sample <= samples + 1; ++sample) {
            HWND windows[64] = {0};
            ULONG backing[64] = {0};
            ULONG class_backing = 0;
            wow_user_borrow_scope scope = {0};
            ULONGLONG linear, scalar;
            BOOL released, fail = sample >= samples;
            unsigned count = retired_counts[mode];
            BORROW_CHECK(wow_user_borrow_enter(&scope));
            for (i = 0; i < count; ++i) {
                WINDOWINFO info = {sizeof(info)};
                PWND held;
                windows[i] = CreateWindowExA(0, "STATIC", "Scope retirement", WS_POPUP,
                    0, 0, 8, 8, NULL, NULL, GetModuleHandleA(NULL), NULL);
                BORROW_CHECK(windows[i] && GetWindowInfo(windows[i], &info));
                if (!windows[i]) break;
                BORROW_CHECK(mvdm_softpc_wow_page_domain_observe_window((ULONG)(ULONG_PTR)windows[i],
                    info.atomWindowType, 0, 0, "Static", sizeof("Static")));
                held = wow_user_borrow_window_state(windows[i]);
                BORROW_CHECK(held && held->head.h == windows[i]);
                backing[i] = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)windows[i]);
                BORROW_CHECK(backing[i] && mvdm_softpc_wow_page_domain_release_window(backing[i]));
                if (!i) class_backing = c_sas_dw_at(backing[i] + 100u) -
                    c_sas_dw_at(fixture_page_guest_teb() + 0x60u);
                BORROW_CHECK(fixture_page_is_observed((ULONG)(ULONG_PTR)windows[i]) &&
                    mvdm_softpc_wow_page_domain_retire_handle(LOWORD((ULONG)(ULONG_PTR)windows[i]), NULL));
                /* Retired aliases remain valid until the scope is consumed. */
                BORROW_CHECK(held && held->head.h == windows[i]);
            }
            wow_fixture_fail_window_free(sample > samples ? class_backing : (fail ? backing[0] : 0));
            wow_fixture_collect_read_counts(&linear, &scalar);
            SetLastError(0x6123);
            QueryPerformanceCounter(&start);
            released = wow_user_borrow_leave(&scope);
            QueryPerformanceCounter(&end);
            BORROW_CHECK(released == !fail);
            if (!fail) BORROW_CHECK(GetLastError() == 0x6123);
            wow_fixture_collect_read_counts(&linear, &scalar);
            fprintf(stderr, "scope_release mode=%u sample=%u retired=%u failed=%d linear=%llu scalar=%llu frees=%u us=%.3f\n",
                mode, sample, count, sample > samples ? 2 : fail, linear, scalar, wow_fixture_window_free_attempts(),
                (double)(end.QuadPart-start.QuadPart)*1e6/frequency.QuadPart);
            wow_fixture_fail_window_free(0);
            BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
            for (i = 0; i < count; ++i) if (windows[i]) BORROW_CHECK(DestroyWindow(windows[i]));
        }
cleanup:
    wow_fixture_fail_window_free(0);
    for (i = 0; i < ARRAYSIZE(live); ++i) if (live[i]) {
        BORROW_CHECK(fixture_page_is_observed((ULONG)(ULONG_PTR)live[i]) &&
            mvdm_softpc_wow_page_domain_retire_handle(LOWORD((ULONG)(ULONG_PTR)live[i]), NULL));
        BORROW_CHECK(DestroyWindow(live[i]));
    }
    BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
    BORROW_CHECK(wow_user_runtime_unbind(&binding));
    fprintf(stderr, "WOW_SCOPE_RELEASE_BATCH errors=%u pinned_alias=1 failed_scope_consumed=1 failed_class_retry=1 retry=1\n", borrow_errors-before);
}

static void verify_failed_window_reclamation(void)
{
    unsigned before = borrow_errors;
    verify_failed_window_reclamation_case(FALSE);
    verify_failed_window_reclamation_case(TRUE);
    verify_window_collection_batch();
    verify_scope_release_batches();
    BORROW_CHECK(wow_fixture_class_index_fault());
    BORROW_CHECK(wow_fixture_menu_retirement_batch());
    BORROW_CHECK(wow_fixture_window_index_collision());
    fprintf(stderr, "WOW_DEFERRED_RECLAIM_CCPU errors=%u consumed_once=1 class_guard=1 retry=1 retained_owner=1 released=1\n",
        borrow_errors - before);
}

static void verify_failed_menu_reclamation(ULONG delta)
{
    mvdm_softpc_wow_menu_query_item item = {0, 0, 71, 0};
    ULONG server, client, old_items, metadata, before_free, after_free, largest;
    unsigned before = borrow_errors;
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&before_free, &largest) >= 0);
    server = mvdm_softpc_wow_page_domain_publish_menu(0x45670003u, 0x4321u, 1, &item);
    BORROW_CHECK(server != 0);
    if (!server) return;
    client = server - delta;
    old_items = c_sas_dw_at(client + 52u) - delta;
    wow_fixture_fail_window_free(old_items);
    item.id = 72;
    BORROW_CHECK(mvdm_softpc_wow_page_domain_publish_menu(0x45670003u, 0x4321u, 1, &item) == server);
    BORROW_CHECK(wow_fixture_window_free_failures() == 1 && c_sas_dw_at(old_items + 8u) == 71);
    BORROW_CHECK(c_sas_dw_at(c_sas_dw_at(client + 52u) - delta + 8u) == 72);
    wow_fixture_fail_window_free(0);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_publish_menu(0x45670003u, 0x4321u, 1, &item) == server);
    wow_fixture_fail_window_free(client);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_retire_menu(0x45670003u));
    BORROW_CHECK(wow_fixture_window_free_failures() == 1 && c_sas_dw_at(client) == 0x45670003u);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_handle_metadata(3, &metadata) && !(metadata & 0xffu));
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_retire_menu(0x45670003u));
    wow_fixture_fail_window_free(0);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_publish_menu(0x98760003u, 0x4321u, 0, NULL));
    BORROW_CHECK(mvdm_softpc_wow_page_domain_retire_menu(0x98760003u));
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&after_free, &largest) >= 0 && before_free == after_free);
    fprintf(stderr, "WOW_MENU_DEFERRED_RECLAIM_CCPU errors=%u atomic_update=1 logical_retirement=1 retry=1 released=1\n",
        borrow_errors - before);
}
#endif

static void verify_dead_graph_retirement(ULONG teb)
{
    HWND a = CreateWindowExA(0, "STATIC", "Dead graph A", WS_POPUP,
        0, 0, 24, 24, NULL, NULL, GetModuleHandleA(NULL), NULL);
    HWND b = CreateWindowExA(0, "STATIC", "Dead graph B", WS_POPUP,
        0, 0, 24, 24, NULL, NULL, GetModuleHandleA(NULL), NULL);
    ULONG dead[2] = {(ULONG)(ULONG_PTR)a, (ULONG)(ULONG_PTR)b};
    ULONG desktop = (ULONG)(ULONG_PTR)GetDesktopWindow();
    ULONG held = 0, free_before = 0, free_after = 0, largest;
    ULONG delta = c_sas_dw_at(teb + 0x60u), root, i;
    mvdm_softpc_wow_window_links links[3] = {0}, replacement = {0};
    unsigned before = borrow_errors;
    unsigned disposals_before = host_storage_disposals;
    BORROW_CHECK(a && b);
    if (!a || !b) goto cleanup;
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_before, &largest) >= 0);
    for (i = 0; i < 2; ++i) {
        WINDOWINFO info = {sizeof(info)};
        BORROW_CHECK(GetWindowInfo((HWND)(ULONG_PTR)dead[i], &info));
        BORROW_CHECK(mvdm_softpc_wow_page_domain_observe_window(dead[i],
            info.atomWindowType, 0, 0, "Static", sizeof("Static")));
    }
    links[0].window = desktop; links[0].child = dead[0];
    links[1].window = dead[0]; links[1].parent = desktop; links[1].next = dead[1];
    links[2].window = dead[1]; links[2].parent = desktop; links[2].owner = dead[0];
    BORROW_CHECK(mvdm_softpc_wow_page_domain_publish_window_links(3, links));
    held = mvdm_softpc_wow_page_domain_borrow_window(dead[0]);
    BORROW_CHECK(held != 0);
    if (held) BORROW_CHECK(mvdm_softpc_wow_page_domain_bind_window_host_storage(held,
        &host_storage_cookie, dispose_host_storage_witness));
    root = mvdm_softpc_wow_page_domain_borrow_window(desktop);
    BORROW_CHECK(root != 0);
    replacement.window = desktop;
    SetLastError(0x1234);
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_replace_window_links(0, &replacement, 0, NULL));
    BORROW_CHECK(GetLastError() == ERROR_INVALID_PARAMETER);
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_replace_window_links(1, &replacement, 1, NULL));
    BORROW_CHECK(GetLastError() == ERROR_INVALID_PARAMETER);
    BORROW_CHECK(root && c_sas_dw_at(root + 56u) == held + delta);
    /* Live native identities cannot be withdrawn even with a valid new tree. */
    SetLastError(0x1234);
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_replace_window_links(1, &replacement, 2, dead));
    BORROW_CHECK(GetLastError() == ERROR_INVALID_STATE);
    BORROW_CHECK(root && c_sas_dw_at(root + 56u) == held + delta);
    BORROW_CHECK(DestroyWindow(a)); a = NULL;
    BORROW_CHECK(DestroyWindow(b)); b = NULL;
    {
        ULONG stale[2] = {dead[0], dead[1] ^ 0x10000u};
        mvdm_softpc_wow_window_links duplicate[2];
        duplicate[0] = duplicate[1] = replacement;
        /* Failure after an earlier valid retirement must discard only its
         * prepared retention node, not consume the actual publication. */
        SetLastError(0x1234);
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_replace_window_links(1, &replacement, 2, stale));
        BORROW_CHECK(GetLastError() == ERROR_INVALID_STATE);
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_replace_window_links(2, duplicate, 2, dead));
        BORROW_CHECK(GetLastError() == ERROR_INVALID_PARAMETER);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_window_handle(LOWORD(dead[0])) == dead[0] &&
            mvdm_softpc_wow_page_domain_window_handle(LOWORD(dead[1])) == dead[1]);
        BORROW_CHECK(root && c_sas_dw_at(root + 56u) == held + delta);
    }
    /* A source outside the replacement still points at B: refuse atomically. */
    SetLastError(0x1234);
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_replace_window_links(1, &replacement, 1, &dead[1]));
    BORROW_CHECK(GetLastError() == ERROR_INVALID_STATE);
    BORROW_CHECK(root && c_sas_dw_at(root + 56u) == held + delta);
    SetLastError(0x55bb);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_replace_window_links(1, &replacement, 2, dead));
    BORROW_CHECK(GetLastError() == 0x55bb);
    BORROW_CHECK(root && c_sas_dw_at(root + 56u) == 0);
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_window_handle(LOWORD(dead[0])) &&
        !mvdm_softpc_wow_page_domain_window_handle(LOWORD(dead[1])));
    BORROW_CHECK(held && c_sas_dw_at(held) == dead[0] &&
        c_sas_dw_at(held + 52u) == root + delta && c_sas_dw_at(held + 44u) == 0);
    BORROW_CHECK(host_storage_disposals == disposals_before &&
        mvdm_softpc_wow_page_domain_window_host_storage(held) == &host_storage_cookie);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(held));
    BORROW_CHECK(host_storage_disposals == disposals_before + 1);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(root));
    BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_after, &largest) >= 0 && free_after == free_before);
cleanup:
    if (a) DestroyWindow(a);
    if (b) DestroyWindow(b);
    fprintf(stderr, "WOW_DEAD_GRAPH_CCPU errors=%u atomic=1 live_guard=1 retained=1 released=1\n",
        borrow_errors - before);
}

static void verify_graph_preparation_rollback(void)
{
    HWND windows[2];
    mvdm_softpc_wow_window_links links[2] = {0};
    mvdm_softpc_wow_window_descriptor descriptors[2] = {0};
    mvdm_softpc_wow_window_observation observations[2] = {0};
    ULONG free_before = 0, free_after = 0, largest, i;
    unsigned before = borrow_errors;
    windows[0] = CreateWindowExA(0, "STATIC", "Prepare A", WS_POPUP,
        0, 0, 24, 24, NULL, NULL, GetModuleHandleA(NULL), NULL);
    windows[1] = CreateWindowExA(0, "STATIC", "Prepare B", WS_POPUP,
        0, 0, 24, 24, NULL, NULL, GetModuleHandleA(NULL), NULL);
    BORROW_CHECK(windows[0] && windows[1]);
    if (!windows[0] || !windows[1]) goto cleanup;
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_before, &largest) >= 0);
    for (i = 0; i < 2u; ++i) {
        WINDOWINFO info = {sizeof(info)};
        int length;
        links[i].window = (ULONG)(ULONG_PTR)windows[i];
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_window_handle(LOWORD(windows[i])));
        BORROW_CHECK(GetWindowInfo(windows[i], &info));
        descriptors[i].atom = info.atomWindowType;
        descriptors[i].class_style = GetClassLongA(windows[i], GCL_STYLE);
        descriptors[i].window_extra = GetClassLongA(windows[i], GCL_CBWNDEXTRA);
        length = GetClassNameA(windows[i], descriptors[i].name, sizeof(descriptors[i].name));
        BORROW_CHECK(length > 0);
        descriptors[i].name_bytes = (ULONG)length + 1u;
        CopyMemory(observations[i].window_rect, &info.rcWindow, sizeof(RECT));
        CopyMemory(observations[i].client_rect, &info.rcClient, sizeof(RECT));
        observations[i].style = info.dwStyle;
        observations[i].exstyle = info.dwExStyle;
        observations[i].thread_id = GetWindowThreadProcessId(windows[i],
            &observations[i].process_id);
    }
    {
        WORD atom = descriptors[1].atom;
        descriptors[1].atom = 0; /* Fail after the first WND/CLS preparation. */
        SetLastError(0x1234);
        observations[0].links = links[0]; observations[1].links = links[1];
        observations[0].descriptor = descriptors[0]; observations[1].descriptor = descriptors[1];
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_project_window_graph(2, observations));
        BORROW_CHECK(GetLastError() == ERROR_INVALID_PARAMETER);
        descriptors[1].atom = atom;
    }
    for (i = 0; i < 2u; ++i)
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_window_handle(LOWORD(windows[i])));
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_after, &largest) >= 0 && free_after == free_before);
    /* Projection reuses the validator's slot index during commit. Two full
     * identities with the same slot must be rejected before either is
     * prepared, even when their generation words differ. */
    observations[0].links = links[0]; observations[1].links = links[1];
    observations[0].descriptor = descriptors[0]; observations[1].descriptor = descriptors[1];
    observations[1].links.window = links[0].window ^ 0x10000u;
    SetLastError(0x1234);
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_project_window_graph(2, observations));
    BORROW_CHECK(GetLastError() == ERROR_INVALID_PARAMETER);
    for (i = 0; i < 2u; ++i)
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_window_handle(LOWORD(windows[i])));
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_after, &largest) >= 0 && free_after == free_before);
    fprintf(stderr, "WOW_GRAPH_DUPLICATE_SLOT_CCPU errors=%u no_publication=1 released=1\n",
        borrow_errors - before);
    /* Native stability cannot prove copied traversal safety. Reject cycles
     * in each reader chain before allocating/publishing any guest object. */
    for (i = 0; i < 3u; ++i) {
        if (i == 0) { links[0].next = links[1].window; links[1].next = links[0].window; }
        if (i == 1) { links[0].parent = links[1].window; links[1].parent = links[0].window; }
        if (i == 2) { links[0].owner = links[1].window; links[1].owner = links[0].window; }
        observations[0].links = links[0]; observations[1].links = links[1];
        observations[0].descriptor = descriptors[0]; observations[1].descriptor = descriptors[1];
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_project_window_graph(2, observations));
        BORROW_CHECK(GetLastError() == ERROR_INVALID_DATA);
        links[0].next = links[1].next = 0;
        links[0].parent = links[1].parent = 0;
        links[0].owner = links[1].owner = 0;
    }
    links[0].child = 0x12340001u;
    observations[0].links = links[0]; observations[1].links = links[1];
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_project_window_graph(2, observations));
    BORROW_CHECK(GetLastError() == ERROR_INVALID_DATA);
    links[0].child = 0;
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_after, &largest) >= 0 && free_after == free_before);
    /* Both descriptors are valid, but a complete view must include desktop.
     * Reject after preparation, without testing later native freshness. */
    SetLastError(0x1234);
    observations[0].links = links[0]; observations[1].links = links[1];
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_project_window_graph(2, observations));
    BORROW_CHECK(GetLastError() == ERROR_INVALID_DATA);
    for (i = 0; i < 2u; ++i)
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_window_handle(LOWORD(windows[i])));
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_after, &largest) >= 0 && free_after == free_before);
cleanup:
    for (i = 0; i < 2u; ++i) if (windows[i]) DestroyWindow(windows[i]);
    fprintf(stderr, "WOW_GRAPH_PREPARATION_CCPU errors=%u descriptor_failure=1 missing_desktop=1 unpublished=1 released=1\n",
        borrow_errors - before);
}

#ifdef WOW_GRAPH_SNAPSHOT_FIXTURE
#include "compat/include/wow_edit_native_bindings.h"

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

static void verify_class_retirement_failure(void)
{
    char path[MAX_PATH + 32], previous[32768], line[256];
    DWORD count;
    FILE *trace = NULL;
    BOOL native_removed = FALSE, terminal_release = FALSE;
    unsigned before = borrow_errors;
    if (!GetModuleFileNameA(NULL, path, MAX_PATH)) { BORROW_CHECK(FALSE); return; }
    strcat_s(path, sizeof(path), ".class-retirement.txt");
    DeleteFileA(path); /* This executable's disposable diagnostic only. */
    count = GetEnvironmentVariableA("MVDM_WOW_WINDOW_TRACE_PATH", previous, sizeof(previous));
    BORROW_CHECK(count < sizeof(previous));
    if (count >= sizeof(previous)) return;
    BORROW_CHECK(SetEnvironmentVariableA("MVDM_WOW_WINDOW_TRACE_PATH", path));
    verify_terminal_failure("--class-retirement-failure", "WOW_CLASS_RETIREMENT_TERMINAL_CCPU");
    BORROW_CHECK(SetEnvironmentVariableA("MVDM_WOW_WINDOW_TRACE_PATH", count ? previous : NULL));
    if (!fopen_s(&trace, path, "r") && trace) {
        while (fgets(line, sizeof(line), trace)) {
            if (strstr(line, "ClassRetirement") && strstr(line, "native-unregistered=1")) native_removed = TRUE;
            if (strstr(line, "stage=release-class-after-native-unregister")) terminal_release = TRUE;
        }
        fclose(trace);
    }
    BORROW_CHECK(native_removed && terminal_release);
    fprintf(stderr, "WOW_CLASS_RETIREMENT_FAILURE_CCPU errors=%u native_removed=1 stale_projection_rejected=1 terminal=1\n",
        borrow_errors - before);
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
        mvdm_softpc_wow_window_observation local_view;
        BORROW_CHECK(SetWindowPos(local, NULL, 10 + iteration, 20, 24, 24,
            SWP_NOZORDER | SWP_NOACTIVATE));
        BORROW_CHECK(fixture_user_window_project_graph(&local, 1));
        backing = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)local);
        BORROW_CHECK(backing && c_sas_dw_at(backing + 64u) == 10u + iteration);
        if (backing) {
            BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_view(backing, &local_view));
            BORROW_CHECK(local_view.window_rect[0] == (LONG)(10u + iteration));
            BORROW_CHECK(SetWindowPos(local, NULL, 100 + iteration, 20, 24, 24,
                SWP_NOZORDER | SWP_NOACTIVATE));
            /* A retained read cannot requery native HWND behind the
             * transaction. Only the next publication changes this value. */
            BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_view(backing, &local_view));
            BORROW_CHECK(local_view.window_rect[0] == (LONG)(10u + iteration));
            BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
        }
    }
    if (hold) {
        mvdm_softpc_wow_window_observation *view;
        ULONG count = 0, at, external = 0;
        BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_window_view(0, NULL, &count));
        view = HeapAlloc(GetProcessHeap(), 0, count * sizeof(*view));
        BORROW_CHECK(view != NULL);
        if (view) {
            BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_window_view(count, view, &count));
            for (at = 0; at < count; ++at) if (view[at].process_id == process.dwProcessId)
                ++external;
            BORROW_CHECK(external >= 2u);
            for (at = 0; at < count; ++at) {
                HWND foreign;
                ULONG backing;
                LONG previous;
                mvdm_softpc_wow_window_observation retained;
                if (view[at].process_id != process.dwProcessId ||
                        (view[at].style & WS_CHILD)) continue;
                foreign = (HWND)(ULONG_PTR)view[at].links.window;
                verify_foreign_window_ownership(foreign, local);
                previous = view[at].window_rect[0];
                /* Original route-E contract: native resource authority may
                 * change without becoming a global freshness gate. Local
                 * publication retains the committed external observation;
                 * explicit discovery then synchronously refreshes it. */
                BORROW_CHECK(SetWindowPos(foreign, NULL, previous + 7, 0, 24, 24,
                    SWP_NOZORDER | SWP_NOACTIVATE));
                BORROW_CHECK(fixture_user_window_project_graph(&local, 1));
                backing = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)foreign);
                BORROW_CHECK(backing != 0);
                if (backing) {
                    BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_view(backing, &retained));
                    BORROW_CHECK(retained.window_rect[0] == previous);
                    BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
                }
                BORROW_CHECK(fixture_user_window_project_graph(&foreign, 1));
                backing = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)foreign);
                BORROW_CHECK(backing != 0);
                if (backing) {
                    BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_view(backing, &retained));
                    BORROW_CHECK(retained.window_rect[0] == previous + 7 &&
                        retained.process_id == process.dwProcessId);
                    BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
                }
                {
                    static wow_user_object_table objects;
                    wow_task_order_process owner = {0};
                    wow_task_order_thread thread = {0};
                    wow_task_order_entry task = {0};
                    wow_user_runtime runtime = WOW_USER_RUNTIME_INITIALIZER;
                    wow_user_task_lifecycle lifecycle = {0};
                    wow_user_runtime_thread binding = {0};
                    ZeroMemory(&objects, sizeof(objects));
                    owner.objects = &objects;thread.ppi = &owner;thread.ptdb = &task;
                    task.hTaskWow = 0x4321u;runtime.lifecycle = &lifecycle;
                    BORROW_CHECK(wow_user_runtime_bind(&binding, &runtime, &thread, NULL));
                    /* Explicit native mutation of a foreign operand must
                     * publish on return without a separate discovery call. */
                    BORROW_CHECK(SetWindowPos(foreign, NULL, previous + 9, 0, 24, 24,
                        SWP_NOZORDER | SWP_NOACTIVATE));
                    BORROW_CHECK(wow_native_SetWindowContextHelpId(foreign, 0x74478202u));
                    BORROW_CHECK(GetWindowContextHelpId(foreign) == 0x74478202u);
                    backing = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)foreign);
                    BORROW_CHECK(backing != 0);
                    if (backing) {
                        BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_view(backing, &retained));
                        BORROW_CHECK(retained.window_rect[0] == previous + 9);
                        BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
                    }
                    BORROW_CHECK(wow_user_runtime_unbind(&binding));
                }
                break;
            }
            BORROW_CHECK(at < count);
            fprintf(stderr, "WOW_EXTERNAL_REFRESH_BOUNDARY_CCPU errors=%u retained=1 explicit_refresh=1 native_mutation=1 local_fresh=1\n",
                borrow_errors - before);
            SetEvent(stop);
            BORROW_CHECK(WaitForSingleObject(process.hProcess, 10000) == WAIT_OBJECT_0);
            /* Every captured external HWND is now dead. Committing this
             * observation must not query native USER and deny the local view. */
            for (at = 0; at < count; ++at) if (view[at].process_id == process.dwProcessId)
                BORROW_CHECK(!IsWindow((HWND)(ULONG_PTR)view[at].links.window));
            BORROW_CHECK(mvdm_softpc_wow_page_domain_project_window_graph(count, view));
            {
                ULONG k, check_count=0, target=0, peer=0, held;
                static wow_user_object_table partial_handle_table;
                mvdm_softpc_wow_window_observation update, check, invalid;
                for(k=0;k<count;++k) if(view[k].links.window==(ULONG)(ULONG_PTR)local) target=k+1;
                BORROW_CHECK(target!=0);
                if(target) {
                    update=view[target-1];update.module=0x51525354;
                    BORROW_CHECK(mvdm_softpc_wow_page_domain_update_window_observations(1,&update));
                    BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_window_view(0,NULL,&check_count));
                    BORROW_CHECK(check_count==count);
                    for(k=0;k<count;++k) {
                        held=mvdm_softpc_wow_page_domain_borrow_window(view[k].links.window);
                        BORROW_CHECK(held!=0);
                        BORROW_CHECK(wow_user_full_handle(&partial_handle_table,LOWORD(view[k].links.window))==view[k].links.window);
                        if(held) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(held));
                    }
                    for(k=0;k<count;++k) if(k!=target-1 && view[k].links.window!=(ULONG)(ULONG_PTR)root && !view[k].links.owner) {peer=k+1;break;}
                    BORROW_CHECK(peer!=0);
                    if(peer) {
                        ULONG alias=mvdm_softpc_wow_page_domain_borrow_window(view[peer-1].links.window);
                        BORROW_CHECK(alias!=0);
                        update.links.owner=view[peer-1].links.window;
                        BORROW_CHECK(mvdm_softpc_wow_page_domain_update_window_observations(1,&update));
                        invalid=view[peer-1];invalid.links.owner=update.links.window;
                        BORROW_CHECK(!mvdm_softpc_wow_page_domain_update_window_observations(1,&invalid));
                        if(alias) {
                            BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_view(alias,&check));
                            BORROW_CHECK(check.links.owner==view[peer-1].links.owner);
                            BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(alias));
                        }
                        update.links.owner=view[target-1].links.owner;
                        BORROW_CHECK(mvdm_softpc_wow_page_domain_update_window_observations(1,&update));
                    }
                    invalid=update;invalid.links.window^=0x10000u;invalid.module=0xbad;
                    BORROW_CHECK(!mvdm_softpc_wow_page_domain_update_window_observations(1,&invalid));
                    invalid=update;invalid.links.parent=invalid.links.window;invalid.module=0xbad;
                    BORROW_CHECK(!mvdm_softpc_wow_page_domain_update_window_observations(1,&invalid));
                    invalid=update;invalid.links.child=0xffffffffu;invalid.module=0xbad;
                    BORROW_CHECK(!mvdm_softpc_wow_page_domain_update_window_observations(1,&invalid));
                    held=mvdm_softpc_wow_page_domain_borrow_window(update.links.window);
                    BORROW_CHECK(held!=0);
                    if(held) {
                        BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_view(held,&check));
                        BORROW_CHECK(check.module==0x51525354);
                        BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(held));
                    }
                    BORROW_CHECK(mvdm_softpc_wow_page_domain_update_window_observations(1,&view[target-1]));
                    fprintf(stderr,"PARTIAL_EXISTING_OBSERVATION retained=%lu omitted=%lu rollback=checked cross_cycle=1 lowword=1 generation=1 alias=1\n",count,count-1);
                    {
                        extern ULONGLONG ResearchPartialWalk[4];
                        HWND nodes[128]; ULONG sizes[2]={32,128},si,n,j,k,total;
                        BORROW_CHECK(SetWindowPos(local,NULL,view[target-1].window_rect[0],20,
                            24,24,SWP_NOZORDER | SWP_NOACTIVATE));
                        mvdm_softpc_wow_window_observation *all=NULL,rows[128],original[128],bad;
                        for(si=0;si<2;++si) {
                            ULONGLONG before_reads,reads;
                            n=sizes[si];ZeroMemory(nodes,sizeof(nodes));
                            for(j=0;j<n;++j) {nodes[j]=CreateWindowExW(0,L"STATIC",L"",0,0,0,1,1,NULL,NULL,GetModuleHandleW(NULL),NULL);BORROW_CHECK(nodes[j]!=NULL);}
                            BORROW_CHECK(fixture_user_window_project_graph(&root,1));
                            BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_window_view(0,NULL,&total));
                            all=HeapAlloc(GetProcessHeap(),0,total*sizeof(*all));BORROW_CHECK(all!=NULL);
                            if(all) {
                                BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_window_view(total,all,&total));
                                for(j=0;j<n;++j) {
                                    for(k=0;k<total;++k)if(all[k].links.window==(ULONG)(ULONG_PTR)nodes[j])break;
                                    BORROW_CHECK(k<total);if(k==total)break;rows[j]=original[j]=all[k];
                                    rows[j].links.owner=j+1<n?(ULONG)(ULONG_PTR)nodes[j+1]:0;
                                }
                                if(j==n) {
                                    before_reads=ResearchPartialWalk[1];
                                    BORROW_CHECK(mvdm_softpc_wow_page_domain_update_window_observations(n,rows));
                                    reads=ResearchPartialWalk[1]-before_reads;
                                    fprintf(stderr,"PARTIAL_CHAIN_SCALE n=%lu edge_reads=%llu\n",n,reads);
                                    BORROW_CHECK(reads<=12u*n+32u);
                                    bad=rows[n-1];bad.links.owner=rows[0].links.window;
                                    BORROW_CHECK(!mvdm_softpc_wow_page_domain_update_window_observations(1,&bad));
                                    BORROW_CHECK(mvdm_softpc_wow_page_domain_update_window_observations(n,original));
                                }
                                HeapFree(GetProcessHeap(),0,all);all=NULL;
                            }
                            for(j=0;j<n;++j)if(nodes[j])BORROW_CHECK(DestroyWindow(nodes[j]));
                            BORROW_CHECK(fixture_user_window_project_graph(&root,1));
                        }
                    }

                }
            }

            HeapFree(GetProcessHeap(), 0, view);
        }
    }
    {
        ULONG backing = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)local);
        mvdm_softpc_wow_window_observation local_view;
        BORROW_CHECK(backing != 0);
        BORROW_CHECK(DestroyWindow(local));
        local = NULL;
        BORROW_CHECK(fixture_user_window_project_graph(&root, 1));
        if (backing) {
            /* Old generation remains readable after native destruction and
             * withdrawal; there is no native lookup in this retained read. */
            BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_view(backing, &local_view));
            BORROW_CHECK(local_view.window_rect[0] == 41);
            BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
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
    BORROW_CHECK(fixture_user_window_project_graph(&root, 1));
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

static void verify_local_observation_commit(void)
{
    HWND windows[2] = {0}, desktop = GetDesktopWindow();
    wow_window_words_binding *bindings[2] = {0};
    ULONG backings[2] = {0}, indices[2] = {~0u, ~0u};
    DWORD styles[2] = {0}, modules[2] = {0};
    mvdm_softpc_wow_window_observation *view = NULL;
    ULONG count = 0, i, j;
    WW words = {0};
    unsigned before = borrow_errors;
    for (i = 0; i < 2; ++i) {
        windows[i] = CreateWindowExA(0, "STATIC", "Local commit",
            i ? WS_CHILD : WS_POPUP, 0, 0, 24, 24, i ? windows[0] : NULL,
            i ? (HMENU)71 : NULL, GetModuleHandleA(NULL), NULL);
        BORROW_CHECK(windows[i] != NULL);
        if (!windows[i]) goto done;
        BORROW_CHECK(wow_window_words_attach_target(windows[i], &words, NULL, NULL));
        bindings[i] = wow_window_words_acquire(windows[i]);
        BORROW_CHECK(bindings[i] != NULL);
        if (!bindings[i]) goto done;
    }
    BORROW_CHECK(fixture_user_window_project_graph(windows, 2));
    BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_window_view(0, NULL, &count));
    if (!count) goto done;
    view = HeapAlloc(GetProcessHeap(), 0, count * sizeof(*view));
    BORROW_CHECK(view != NULL);
    if (!view) goto done;
    BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_window_view(count, view, &count));
    for (i = 0; i < 2; ++i) {
        for (j = 0; j < count; ++j)
            if (view[j].links.window == (ULONG)(ULONG_PTR)windows[i]) indices[i] = j;
        BORROW_CHECK(indices[i] != ~0u);
        if (indices[i] == ~0u) goto done;
        styles[i] = wow_window_words_value(bindings[i])->style;
        modules[i] = (DWORD)(ULONG_PTR)wow_window_words_value(bindings[i])->hModule;
        backings[i] = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)windows[i]);
        BORROW_CHECK(backings[i] != 0);
        if (!backings[i]) goto done;
        /* Synthetic observations test the commit, not native style policy. */
        view[indices[i]].style ^= WS_DISABLED;
        view[indices[i]].module = i ? 0 : 0x12340000u;
    }
    BORROW_CHECK(view[indices[1]].control_id == 71);
    view[indices[1]].control_id = 0x4321u;
    {
        WORD atom = view[indices[1]].descriptor.atom;
        view[indices[1]].descriptor.atom = 0;
        BORROW_CHECK(!wow_window_words_project_observed(count, view));
        for (i = 0; i < 2; ++i) {
            BORROW_CHECK(wow_window_words_value(bindings[i])->style == styles[i]);
            BORROW_CHECK((DWORD)(ULONG_PTR)wow_window_words_value(bindings[i])->hModule == modules[i]);
            BORROW_CHECK(c_sas_dw_at(backings[i] + 32u) == styles[i]);
        }
        view[indices[1]].descriptor.atom = atom;
    }
    {
        unsigned position, repeat, pin_before = borrow_errors;
        /* Direct parent entry, not the managed wrapper's own validation.
         * Fail before any row is pinned and after earlier rows were pinned.
         * Repetition exposes an accidental release of raw, unowned record
         * associations by exhausting the independently held readers. */
        for (position = 0; position < 2u; ++position) {
            ULONG invalid = position ? count - 1u : 0u;
            WORD atom = view[invalid].descriptor.atom;
            view[invalid].descriptor.atom = 0;
            for (repeat = 0; repeat < 16u; ++repeat) {
                SetLastError(0x1234);
                BORROW_CHECK(!mvdm_softpc_wow_page_domain_project_window_graph(count, view));
                BORROW_CHECK(GetLastError() == ERROR_INVALID_PARAMETER);
                for (i = 0; i < 2u; ++i) {
                    mvdm_softpc_wow_window_observation held = {0};
                    BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_view(backings[i], &held));
                    BORROW_CHECK(held.links.window == (ULONG)(ULONG_PTR)windows[i] &&
                        held.style == styles[i]);
                    BORROW_CHECK(wow_window_words_value(bindings[i])->style == styles[i]);
                }
            }
            view[invalid].descriptor.atom = atom;
        }
        fprintf(stderr, "WOW_KNOWN_RECORD_ROLLBACK_CCPU errors=%u failures=32 positions=2 retained=2\n",
            borrow_errors - pin_before);
    }
    SetLastError(0x4473);
    BORROW_CHECK(wow_window_words_project_observed(count, view));
    BORROW_CHECK(GetLastError() == 0x4473);
    {
        ULONG row, checked = 0;
        unsigned resolved_before = borrow_errors;
        /* Read the actual CCPU publication, not a second resolver double.
         * The completed prepared batch must retain every full identity and
         * rebased next/parent/child/owner field, including the desktop. */
        for (row = 0; row < count; ++row) {
            mvdm_softpc_wow_window_observation actual = {0};
            ULONG backing = mvdm_softpc_wow_page_domain_borrow_window(view[row].links.window);
            BORROW_CHECK(backing != 0);
            if (backing) {
                BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_view(backing, &actual));
                BORROW_CHECK(!memcmp(&actual.links, &view[row].links, sizeof(actual.links)));
                BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
                ++checked;
            }
        }
        BORROW_CHECK(count && checked == count);
        fprintf(stderr, "WOW_PREPARED_EDGE_RESOLUTION_CCPU errors=%u rows=%lu fields=5 staged=1 full_generation=1\n",
            borrow_errors - resolved_before, checked);
    }
    for (i = 0; i < 2; ++i) {
        BORROW_CHECK(wow_window_words_value(bindings[i])->style == view[indices[i]].style);
        BORROW_CHECK((DWORD)(ULONG_PTR)wow_window_words_value(bindings[i])->hModule == view[indices[i]].module);
        BORROW_CHECK(c_sas_dw_at(backings[i] + 32u) == view[indices[i]].style);
    }
    {
        mvdm_softpc_wow_window_observation observed = {0};
        BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_view(backings[1], &observed));
        BORROW_CHECK(observed.control_id == 0x4321u && observed.module == 0);
        BORROW_CHECK(GetWindowLongA(windows[1], GWL_ID) == 71 && GetParent(windows[1]) == windows[0]);
        BORROW_CHECK(c_sas_dw_at(backings[1] + 120u) == 0x4321u);
    }
done:
    if (view) HeapFree(GetProcessHeap(), 0, view);
    for (i = 2; i-- > 0;) {
        if (windows[i]) wow_window_words_detach(windows[i]);
        wow_window_words_release(bindings[i]);
        if (backings[i]) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backings[i]));
        if (windows[i]) BORROW_CHECK(DestroyWindow(windows[i]));
    }
    BORROW_CHECK(fixture_user_window_project_graph(&desktop, 1));
    fprintf(stderr, "WOW_LOCAL_OBSERVATION_COMMIT_CCPU errors=%u rows=2 rollback=1 commit=1\n",
        borrow_errors - before);
}

static int verify_menu_projection(ULONG expected, ULONG excluded)
{
    mvdm_softpc_wow_window_observation *full = NULL;
    mvdm_softpc_wow_window_menu_observation *menus = NULL, sentinel = {0};
    ULONG count = 0, menu_count = 0, returned = 0, row;
    unsigned before = borrow_errors;
    BOOL found = FALSE;
    BORROW_CHECK(sizeof(sentinel) == 12u);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_window_view(0, NULL, &count));
    SetLastError(0x55bbu);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_window_menu_view(0, NULL, &menu_count));
    BORROW_CHECK(count == menu_count && count > 0 && GetLastError() == 0x55bbu);
    if (!count || count != menu_count) return 0;
    sentinel.window = 0x76543210u;
    sentinel.style = 0x12345678u; sentinel.process_id = 0x23456789u;
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_copy_window_menu_view(0, &sentinel, &returned));
    BORROW_CHECK(GetLastError() == ERROR_INSUFFICIENT_BUFFER && returned == count);
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_copy_window_menu_view(count - 1u, &sentinel, &returned));
    BORROW_CHECK(GetLastError() == ERROR_INSUFFICIENT_BUFFER && returned == count &&
        sentinel.window == 0x76543210u && sentinel.style == 0x12345678u &&
        sentinel.process_id == 0x23456789u);
    returned = 0x4479u;
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_copy_window_menu_view(1, NULL, &returned));
    BORROW_CHECK(GetLastError() == ERROR_INVALID_PARAMETER && returned == 0x4479u);
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_copy_window_menu_view(0, NULL, NULL));
    BORROW_CHECK(GetLastError() == ERROR_INVALID_PARAMETER);
    full = HeapAlloc(GetProcessHeap(), 0, count * sizeof(*full));
    menus = HeapAlloc(GetProcessHeap(), 0, (count + 1u) * sizeof(*menus));
    BORROW_CHECK(full && menus);
    if (full && menus) {
        menus[count] = sentinel;
        BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_window_view(count, full, &returned));
        BORROW_CHECK(returned == count);
        SetLastError(0x55bbu);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_window_menu_view(count, menus, &returned));
        BORROW_CHECK(returned == count && GetLastError() == 0x55bbu &&
            !memcmp(&menus[count], &sentinel, sizeof(sentinel)));
        for (row = 0; row < count; ++row) {
            ULONG backing = mvdm_softpc_wow_page_domain_borrow_window(full[row].links.window);
            mvdm_softpc_wow_window_observation scalar = {0};
            BORROW_CHECK(backing != 0);
            if (backing) {
                BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_view(backing, &scalar));
                BORROW_CHECK(!memcmp(&scalar, &full[row], sizeof(scalar)));
                BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
            }
            BORROW_CHECK(menus[row].window == full[row].links.window &&
                menus[row].style == full[row].style &&
                menus[row].process_id == full[row].process_id);
            if (row) BORROW_CHECK(LOWORD(menus[row - 1u].window) < LOWORD(menus[row].window));
            if (menus[row].window == expected) found = TRUE;
            if (excluded) BORROW_CHECK(menus[row].window != excluded);
        }
        BORROW_CHECK(found);
    }
    if (menus) HeapFree(GetProcessHeap(), 0, menus);
    if (full) HeapFree(GetProcessHeap(), 0, full);
    return borrow_errors == before;
}

static void verify_native_slot_reuse(void)
{
    static wow_user_object_table no_cleanup_owner;
    HWND old_window = NULL, replacement = NULL, desktop = GetDesktopWindow();
    ULONG old_full = 0, new_full = 0, held = 0, fresh = 0;
    mvdm_softpc_wow_window_words_view words, before_view;
    unsigned attempts = 0, before = borrow_errors, menu_phases = 0;
    ULONGLONG started;
    old_window = CreateWindowExA(0, "STATIC", "Reuse old", WS_POPUP,
        0, 0, 24, 24, NULL, NULL, GetModuleHandleA(NULL), NULL);
    BORROW_CHECK(old_window != NULL);
    if (!old_window) goto cleanup;
    old_full = (ULONG)(ULONG_PTR)old_window;
    BORROW_CHECK(fixture_user_window_project_graph(&old_window, 1));
    {
        mvdm_softpc_wow_window_observation *view, sentinel;
        ULONG count = 0, returned = 0, row;
        BOOL found = FALSE;
        SetLastError(0x55bbu);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_window_view(0, NULL, &count));
        BORROW_CHECK(count > 1 && GetLastError() == 0x55bbu);
        ZeroMemory(&sentinel, sizeof(sentinel));
        sentinel.links.window = 0x76543210u;
        BORROW_CHECK(!mvdm_softpc_wow_page_domain_copy_window_view(1, &sentinel, &returned));
        BORROW_CHECK(GetLastError() == ERROR_INSUFFICIENT_BUFFER && returned == count &&
            sentinel.links.window == 0x76543210u);
        view = HeapAlloc(GetProcessHeap(), 0, count * sizeof(*view));
        BORROW_CHECK(view != NULL);
        if (view) {
            SetLastError(0x55bbu);
            BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_window_view(count, view, &returned));
            BORROW_CHECK(returned == count && GetLastError() == 0x55bbu);
            for (row = 1; row < returned; ++row)
                BORROW_CHECK(LOWORD(view[row - 1u].links.window) < LOWORD(view[row].links.window));
            for (row = 0; row < returned; ++row) if (view[row].links.window == old_full) {
                found = TRUE;
                BORROW_CHECK(view[row].descriptor.atom != 0 &&
                    _stricmp(view[row].descriptor.name, "STATIC") == 0);
                BORROW_CHECK(view[row].style & WS_POPUP);
                BORROW_CHECK(view[row].process_id == GetCurrentProcessId() &&
                    view[row].thread_id == GetCurrentThreadId());
                BORROW_CHECK(view[row].module == (ULONG)(ULONG_PTR)GetModuleHandleA(NULL));
                BORROW_CHECK(view[row].links.parent == (ULONG)(ULONG_PTR)desktop);
                BORROW_CHECK(view[row].window_rect[2] - view[row].window_rect[0] == 24);
                {
                    DWORD original_style = view[row].style;
                    ULONG backing;
                    /* Synthetic copied observation, not a mutation of native
                     * window styles: original TestwndChild excludes a popup
                     * even when WS_CHILD is also set. Its menu slot must not
                     * be overwritten or exported as an arbitrary child ID. */
                    view[row].style |= WS_CHILD | WS_POPUP;
                    view[row].control_id = 0xfedcba98u;
                    BORROW_CHECK(mvdm_softpc_wow_page_domain_project_window_graph(returned, view));
                    backing = mvdm_softpc_wow_page_domain_borrow_window(old_full);
                    BORROW_CHECK(backing != 0);
                    if (backing) {
                        BORROW_CHECK(c_sas_dw_at(backing + 120u) == 0u);
                        BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
                    }
                    BORROW_CHECK(mvdm_softpc_wow_page_domain_window_menu(old_full, 0));
                    BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_window_view(count, view, &returned));
                    BORROW_CHECK(view[row].links.window == old_full && view[row].control_id == 0);
                    view[row].style = original_style;
                    BORROW_CHECK(mvdm_softpc_wow_page_domain_project_window_graph(returned, view));
                }
            }
            BORROW_CHECK(found);
            HeapFree(GetProcessHeap(), 0, view);
        }
    }
    menu_phases += verify_menu_projection(old_full, 0);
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
    BORROW_CHECK(fixture_user_window_project_graph(&replacement, 1));
    menu_phases += verify_menu_projection(new_full, old_full);
    BORROW_CHECK(wow_user_full_handle(&no_cleanup_owner, LOWORD(old_full)) == new_full);
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_borrow_window(old_full));
    fresh = mvdm_softpc_wow_page_domain_borrow_window(new_full);
    BORROW_CHECK(fresh && fresh != held);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_read_window_words_view(held, &words) &&
        memcmp(&words, &before_view, sizeof(words)) == 0 && c_sas_dw_at(held) == old_full);
    BORROW_CHECK(fresh && mvdm_softpc_wow_page_domain_read_window_words_view(fresh, &words) &&
        words.module16 == 0 && c_sas_dw_at(fresh) == new_full);
    {
        mvdm_softpc_wow_window_observation *view;
        ULONG count = 0, returned = 0, row;
        BOOL found = FALSE;
        /* Pinned retired storage must not appear beside its replacement in
         * the copied live view, even though both lifetime records still exist. */
        BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_window_view(0, NULL, &count));
        view = HeapAlloc(GetProcessHeap(), 0, (count + 1u) * sizeof(*view));
        BORROW_CHECK(view != NULL);
        if (view) {
            ZeroMemory(&view[count], sizeof(*view));
            view[count].links.window = 0x76543210u;
            SetLastError(0x55bbu);
            BORROW_CHECK(mvdm_softpc_wow_page_domain_copy_window_view(count, view, &returned));
            BORROW_CHECK(returned == count && GetLastError() == 0x55bbu &&
                view[count].links.window == 0x76543210u);
            for (row = 0; row < returned; ++row) {
                BORROW_CHECK(view[row].links.window != old_full);
                if (view[row].links.window == new_full) found = TRUE;
                if (row) BORROW_CHECK(LOWORD(view[row - 1u].links.window) <
                    LOWORD(view[row].links.window));
            }
            BORROW_CHECK(found);
            HeapFree(GetProcessHeap(), 0, view);
        }
    }
cleanup:
    if (old_window) BORROW_CHECK(DestroyWindow(old_window));
    if (replacement) BORROW_CHECK(DestroyWindow(replacement));
    BORROW_CHECK(fixture_user_window_project_graph(&desktop, 1));
    menu_phases += verify_menu_projection((ULONG)(ULONG_PTR)desktop, new_full);
    if (fresh) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(fresh));
    if (held) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(held));
    BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
    if (fresh) BORROW_CHECK(!mvdm_softpc_wow_page_domain_read_window_words_view(fresh, &words));
    if (held) BORROW_CHECK(!mvdm_softpc_wow_page_domain_read_window_words_view(held, &words));
    fprintf(stderr, "WOW_NATIVE_SLOT_REUSE_CCPU errors=%u attempts=%u old=%08lx new=%08lx old_backing=%08lx new_backing=%08lx\n",
        borrow_errors - before, attempts, old_full, new_full, held, fresh);
    fprintf(stderr, "WOW_MENU_PROJECTION_CCPU errors=%u phases=%u fields=3 capacity=1 retired=1\n",
        borrow_errors - before, menu_phases);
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
        BORROW_CHECK(c_sas_dw_at(backing + 120u) == 173u);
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
    /* Negative witness: a short carrier cannot itself be a full graph root.
     * The discovery entrance must recover its already-published identity. */
    BORROW_CHECK(!wow_user_window_refresh_graph((HWND)(LONG_PTR)(SHORT)LOWORD(scope.window)));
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
    BORROW_CHECK(fixture_user_window_project_graph(&desktop, 1));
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
    BORROW_CHECK(fixture_user_window_project_graph(&desktop, 1));
    BORROW_CHECK(wow_user_runtime_unbind(&binding));
    fprintf(stderr, "WOW_DISCOVERY_CCPU errors=%u held=%d fresh=1 nested=1 stop=1 exception=1 failure=1 recovery=1\n", borrow_errors - before, held);
}

static void verify_graph_snapshot_commit(ULONG teb)
{
    HWND desktop = GetDesktopWindow(), window = NULL, child = NULL;
    ULONG full = 0, held = 0, child_backing = 0;
    ULONG delta = c_sas_dw_at(teb + 0x60u), root;
    unsigned before = borrow_errors;
    BORROW_CHECK(fixture_user_window_project_graph(&desktop, 1));
    window = CreateWindowExA(0, "STATIC", "Snapshot parent", WS_POPUP,
        0, 0, 32, 32, NULL, NULL, GetModuleHandleA(NULL), NULL);
    BORROW_CHECK(window != NULL);
    if (!window) goto cleanup;
    child = CreateWindowExA(0, "STATIC", "Snapshot child", WS_CHILD,
        1, 1, 16, 16, window, (HMENU)71, GetModuleHandleA(NULL), NULL);
    BORROW_CHECK(child != NULL);
    if (!child) goto cleanup;
    full = (ULONG)(ULONG_PTR)window;
    {
        HWND roots[2] = {window, window};
        BORROW_CHECK(fixture_user_window_project_graph(roots, 2));
    }
    held = mvdm_softpc_wow_page_domain_borrow_window(full);
    child_backing = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)child);
    root = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)desktop);
    BORROW_CHECK(held && child_backing && root);
    if (held && child_backing && root) {
        BORROW_CHECK(c_sas_dw_at(held + 52u) == root + delta);
        BORROW_CHECK(c_sas_dw_at(held + 56u) == child_backing + delta);
        BORROW_CHECK(c_sas_dw_at(child_backing + 52u) == held + delta);
        BORROW_CHECK(c_sas_dw_at(child_backing + 120u) == 71u);
    }
    if (root) BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(root));
    if (child_backing) {
        BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(child_backing));
        child_backing = 0;
    }
    BORROW_CHECK(DestroyWindow(window)); window = child = NULL;
    {
        HWND expired = (HWND)(ULONG_PTR)full;
        DWORD error;
        /* A required root may disappear after it was captured. Failure must
         * not partially commit a new graph or silently recycle its identity;
         * a subsequent desktop-only transaction owns normal withdrawal. */
        SetLastError(ERROR_SUCCESS);
        BORROW_CHECK(!fixture_user_window_project_graph(&expired, 1));
        error = GetLastError();
        BORROW_CHECK(error == ERROR_INVALID_WINDOW_HANDLE);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_window_handle(LOWORD(full)) == full);
    }
    BORROW_CHECK(fixture_user_window_project_graph(&desktop, 1));
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_window_handle(LOWORD(full)));
    if (held) {
        BORROW_CHECK(c_sas_dw_at(held) == full &&
            c_sas_dw_at(held + 44u) == 0 && c_sas_dw_at(held + 56u) == 0);
        BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(held));
        held = 0;
    }
    BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
cleanup:
    if (window) DestroyWindow(window);
    if (child_backing) mvdm_softpc_wow_page_domain_release_window(child_backing);
    if (held) mvdm_softpc_wow_page_domain_release_window(held);
    fprintf(stderr, "WOW_GRAPH_SNAPSHOT_CCPU errors=%u fresh=1 child_id=1 dead_root_rejected=1 dead_withdrawal=1 retained_reader=1\n",
        borrow_errors - before);
}

/* The menu refresh has its own local-window validation after graph refresh.
 * Construct only the enrollment needed to exercise that failure boundary;
 * do not imply that production can naturally retain this stale entry. */
static void verify_menu_refresh_dead_enrollment(void)
{
    static wow_user_object_table objects;
    wow_task_order_process process = {0};
    HWND window = CreateWindowExA(0, "STATIC", "menu validation", WS_POPUP,
        0, 0, 16, 16, NULL, NULL, GetModuleHandleA(NULL), NULL);
    ULONG slot;
    DWORD error;
    unsigned before = borrow_errors;
    BORROW_CHECK(window != NULL);
    if (!window) return;
    slot = LOWORD((ULONG_PTR)window);
    process.objects = &objects;
    objects.last_handle = slot;
    objects.entries[slot].bType = TYPE_WINDOW;
    objects.windows[slot] = window;
    BORROW_CHECK(DestroyWindow(window));
    SetLastError(ERROR_SUCCESS);
    BORROW_CHECK(!wow_menu_client_refresh_all(&process));
    error = GetLastError();
    BORROW_CHECK(error == ERROR_INVALID_WINDOW_HANDLE);
    objects.entries[slot].bType = TYPE_FREE;
    objects.windows[slot] = NULL;
    objects.last_handle = 0;
    fprintf(stderr, "WOW_MENU_DEAD_ENROLLMENT_CCPU errors=%u error=%lu controlled=1\n",
        borrow_errors - before, error);
}
#endif

static BOOL verify_callback_borrow(HWND window, ULONG expected);
static void verify_same_scope_graph_mutation(void)
{
    wow_user_runtime runtime = WOW_USER_RUNTIME_INITIALIZER;
    wow_user_runtime_thread binding = {0};
    wow_user_borrow_scope scope = {0};
    HWND desktop = GetDesktopWindow(), parent = NULL, child = NULL;
    struct tagWND *original, *after;
    unsigned before = borrow_errors;
    BOOL bound = FALSE, borrowed = FALSE;
    parent = CreateWindowExA(0, "STATIC", "same scope parent", WS_POPUP,
        0, 0, 24, 24, NULL, NULL, GetModuleHandleA(NULL), NULL);
    BORROW_CHECK(parent != NULL);
    if (!parent) goto done;
    bound = wow_user_runtime_bind(&binding, &runtime, NULL, NULL);
    BORROW_CHECK(bound); if (!bound) goto done;
    BORROW_CHECK(fixture_user_window_project_graph(&parent, 1));
    borrowed = wow_user_borrow_enter(&scope);
    BORROW_CHECK(borrowed); if (!borrowed) goto done;
    original = wow_user_borrow_window_state(parent);
    BORROW_CHECK(original && !original->spwndChild);
    if (original) {
        ULONG backing = mvdm_softpc_wow_page_domain_borrow_window((ULONG)(ULONG_PTR)parent);
        BORROW_CHECK(backing != 0);
        if (backing) {
            ULONG delta = c_sas_dw_at(backing + offsetof(WND, head.pSelf)) - backing;
            ULONG cls = c_sas_dw_at(backing + offsetof(WND, pcls)) - delta;
            ULONG name_field = cls + offsetof(CLS, lpszAnsiClassName);
            ULONG name = c_sas_dw_at(name_field);
            DWORD error;
            mvdm_softpc_wow_window_observation full_view;
            BOOL full_result;
            /* Graph publication does not consume class text. Corrupt only
             * this copied name field; the full data reader must still reject
             * it, while graph access keeps the exact retained alias. */
            c_sas_storedw(name_field, 0);
            /* Identity and graph reads do not request a class-name query. */
            BORROW_CHECK(wow_window_client_revalidate_window(parent) == original);
            after = wow_user_borrow_window_state(parent);
            full_result = mvdm_softpc_wow_page_domain_read_window_view(backing, &full_view);
            error = GetLastError();
            c_sas_storedw(name_field, name);
            BORROW_CHECK(after == original && !full_result && error == ERROR_INVALID_DATA);
            BORROW_CHECK(wow_user_borrow_window_state(parent) == original);
            /* Direct guest-side scalar writes must refresh the held WND
             * without changing relationship ownership. Module identity remains
             * native-observed metadata, not the arbitrary guest hModule word. */
            {
                ULONG offset[] = {offsetof(WND, rcWindow.left), offsetof(WND, rcClient.top),
                    offsetof(WND, style), offsetof(WND, ExStyle), offsetof(WND, spmenu),
                    offsetof(WND, hModule)};
                ULONG values[6], j;
                HANDLE native_module = original->hModule;
                for (j = 0; j < ARRAYSIZE(offset); ++j) {
                    values[j] = c_sas_dw_at(backing + offset[j]);
                    c_sas_storedw(backing + offset[j], values[j] ^ 1u);
                }
                after = wow_user_borrow_window_state(parent);
                BORROW_CHECK(after == original);
                BORROW_CHECK((ULONG)after->rcWindow.left == (values[0] ^ 1u));
                BORROW_CHECK((ULONG)after->rcClient.top == (values[1] ^ 1u));
                BORROW_CHECK(after->style == (values[2] ^ 1u) && after->ExStyle == (values[3] ^ 1u));
                BORROW_CHECK(after->hModule == native_module);
                for (j = 0; j < ARRAYSIZE(offset); ++j) c_sas_storedw(backing + offset[j], values[j]);
                BORROW_CHECK(wow_user_borrow_window_state(parent) == original);
            }
            if (GetEnvironmentVariableW(L"WOW_GRAPH_SCALAR_BENCH", NULL, 0)) {
                extern ULONGLONG ResearchValidated[4], ResearchReuse[7];
                LARGE_INTEGER frequency, start, end;
                ULONG field = backing + offsetof(WND, rcWindow.left), value = c_sas_dw_at(field);
                unsigned sample, n;
                QueryPerformanceFrequency(&frequency);
                for (sample = 0; sample < 9; ++sample) {
                    ULONGLONG rows = ResearchValidated[2], builds = ResearchReuse[6], reads = ResearchReuse[4];
                    QueryPerformanceCounter(&start);
                    for (n = 0; n < 1000; ++n) {
                        c_sas_storedw(field, value ^ ((n + 1) & 1));
                        after = wow_user_borrow_window_state(parent);
                        BORROW_CHECK(after == original && (ULONG)after->rcWindow.left == (value ^ ((n + 1) & 1)));
                    }
                    QueryPerformanceCounter(&end);
                    fprintf(stderr, "graph_scalar sample=%u calls=1000 rows=%llu builds=%llu total_reads=%llu us=%.3f\n",
                        sample, ResearchValidated[2]-rows, ResearchReuse[6]-builds,
                        ResearchValidated[2]-rows + ResearchReuse[4]-reads,
                        (double)(end.QuadPart-start.QuadPart)*1e6/frequency.QuadPart);
                }
                c_sas_storedw(field, value);
            }
            BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
        }
    }
    child = CreateWindowExA(0, "STATIC", "same scope child", WS_CHILD,
        0, 0, 8, 8, parent, (HMENU)771, GetModuleHandleA(NULL), NULL);
    BORROW_CHECK(child != NULL);
    if (child && original) {
        BORROW_CHECK(fixture_user_window_project_graph(&parent, 1));
        after = wow_user_borrow_window_state(parent);
        BORROW_CHECK(after == original && after->spwndChild && after->spwndChild->head.h == child);
        {
            wow_user_borrow_scope nested = {0};
            BOOL entered = wow_user_borrow_enter(&nested);
            BORROW_CHECK(entered);
            if (entered) {
                /* A new traversal in a nested scope must see the new committed
                 * observation, even when an outer traversal retained both
                 * directions of this parent/child relationship. */
                BORROW_CHECK(SetWindowLongPtrA(child, GWLP_ID, 772) == 771);
                BORROW_CHECK(fixture_user_window_project_graph(&parent, 1));
                after = wow_user_borrow_window_state(parent);
                BORROW_CHECK(after == original && after->spwndChild &&
                    after->spwndChild->spwndParent == original &&
                    (ULONG_PTR)after->spwndChild->spmenu == 772);
                BORROW_CHECK(wow_user_borrow_leave(&nested));
                /* Nested publication updates the retained aliases; leaving
                 * the scope must not restore the earlier child ID. */
                BORROW_CHECK(original->spwndChild &&
                    (ULONG_PTR)original->spwndChild->spmenu == 772);
            }
        }
        BORROW_CHECK(DestroyWindow(child)); child = NULL;
        BORROW_CHECK(fixture_user_window_project_graph(&parent, 1));
        after = wow_user_borrow_window_state(parent);
        BORROW_CHECK(after == original && after->spwndChild == NULL);
    }
done:
    if (child) DestroyWindow(child);
    if (parent) DestroyWindow(parent);
    if (bound) BORROW_CHECK(fixture_user_window_project_graph(&desktop, 1));
    if (borrowed) BORROW_CHECK(wow_user_borrow_leave(&scope));
    if (bound) BORROW_CHECK(wow_user_runtime_unbind(&binding));
    fprintf(stderr, "WOW_SAME_SCOPE_GRAPH_MUTATION errors=%u create_destroy=1 alias_stable=1 nested_publication=1 existing_state_validation=1\n", borrow_errors - before);
}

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
    BORROW_CHECK(mvdm_softpc_wow_page_domain_observe_window(full,
        info.atomWindowType, GetClassLongA(window, GCL_STYLE),
        GetClassLongA(window, GCL_CBWNDEXTRA), "Static", sizeof("Static")));
    BORROW_CHECK(wow_user_borrow_enter(&outer));
    alias = wow_user_borrow_window(window);
    BORROW_CHECK(alias != NULL);
    BORROW_CHECK(GetPropW(window, L"NTVDM.WOW.WindowWords") == NULL);
    {
        struct tagWND *state;
        ULONG stale = ((HIWORD(full) == 1u ? 2u : 1u) << 16) | LOWORD(full);
        SetLastError(0x7654);
        state = wow_user_borrow_window_state(window);
        BORROW_CHECK(state != NULL && GetLastError() == 0x7654);
        BORROW_CHECK(wow_window_client_validate_window(window) == state);
        BORROW_CHECK(GetLastError() == 0x7654);
        BORROW_CHECK(wow_window_client_validate_window_no_rip(window) == state);
        BORROW_CHECK(wow_window_client_revalidate_window(window) == state);
        BORROW_CHECK(wow_window_client_revalidate_window(
            (HWND)(ULONG_PTR)LOWORD(full)) == state);
        BORROW_CHECK(wow_window_client_revalidate_window(
            (HWND)(ULONG_PTR)(0xffff0000u | LOWORD(full))) == state);
        BORROW_CHECK(GetLastError() == 0x7654);
        BORROW_CHECK(wow_window_client_desktop() != NULL);
        BORROW_CHECK(wow_window_client_desktop() ==
            wow_window_client_validate_window(GetDesktopWindow()));
        BORROW_CHECK(!wow_window_words_owns_client_state(
            wow_user_borrow_observed_binding(window), state));
        BORROW_CHECK(wow_user_borrow_window_state((HWND)(ULONG_PTR)LOWORD(full)) == state);
        BORROW_CHECK(wow_user_borrow_window_state(
            (HWND)(ULONG_PTR)(0xffff0000u | LOWORD(full))) == state);
        BORROW_CHECK(wow_user_borrow_window_state((HWND)(ULONG_PTR)stale) == NULL);
        BORROW_CHECK(GetLastError() == ERROR_INVALID_WINDOW_HANDLE);
        BORROW_CHECK(wow_user_borrow_window_state(NULL) == NULL);
        BORROW_CHECK(GetLastError() == ERROR_INVALID_WINDOW_HANDLE);
        SetLastError(0x7654);
        BORROW_CHECK(wow_window_client_revalidate_window((HWND)(ULONG_PTR)stale) == NULL);
        BORROW_CHECK(GetLastError() == 0x7654);
        BORROW_CHECK(wow_window_client_validate_window_no_rip((HWND)(ULONG_PTR)stale) == NULL);
        BORROW_CHECK(GetLastError() == 0x7654);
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
    BORROW_CHECK(DestroyWindow(window));
    BORROW_CHECK(fixture_page_is_observed(full) &&
        mvdm_softpc_wow_page_domain_retire_handle(LOWORD(full), NULL));
    BORROW_CHECK(wow_user_borrow_leave(&inner));
    BORROW_CHECK(alias && alias->hMod16 == 0x5678u);
    BORROW_CHECK(wow_user_borrow_leave(&outer));
    BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&after_free, &largest) >= 0 &&
        before_free == after_free);
    BORROW_CHECK(wow_user_runtime_unbind(&runtime_binding));
    fprintf(stderr, "WOW_VIEW_WORDS_CCPU errors=%u same_alias=1 creator_words=1 duplicate_safe=1 nested_retirement=1\n",
        borrow_errors - before);
}

static void verify_desktop_query_projection(ULONG teb)
{
    HWND desktop = GetDesktopWindow();
    ULONG full = (ULONG)(ULONG_PTR)desktop, backing, server, cls, name_address;
    ULONG delta = c_sas_dw_at(teb + 0x60u), free_before = 0, free_after = 0, largest;
    WINDOWINFO info = {sizeof(info)};
    char name[256], copied[256] = {0};
    int length;
    unsigned before = borrow_errors;
    BORROW_CHECK(GetWindowInfo(desktop, &info));
    length = GetClassNameA(desktop, name, sizeof(name));
    BORROW_CHECK(length > 0 && length < sizeof(name) - 1);
    if (length <= 0 || length >= sizeof(name) - 1) return;
    BORROW_CHECK(mvdm_softpc_wow_page_domain_observe_window(full,
        info.atomWindowType, GetClassLongA(desktop, GCL_STYLE),
        GetClassLongA(desktop, GCL_CBWNDEXTRA), name, (ULONG)length + 1u));
    backing = mvdm_softpc_wow_page_domain_borrow_window(full);
    BORROW_CHECK(backing != 0);
    if (!backing) return;
    server = c_sas_dw_at(backing + 100u);
    BORROW_CHECK(server > delta);
    if (server > delta) {
        cls = server - delta;
        name_address = c_sas_dw_at(cls + 84u);
        BORROW_CHECK(name_address > delta);
        if (name_address > delta) {
            c_sas_loads(name_address - delta, (uint8_t *)copied, (ULONG)length + 1u);
            BORROW_CHECK(strcmp(name, copied) == 0);
        }
    }
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_retire_handle(LOWORD(full), NULL));
    BORROW_CHECK(!mvdm_softpc_wow_page_domain_retire_class(server));
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_before, &largest) >= 0);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_observe_window(full,
        info.atomWindowType, 0, 0, name, (ULONG)length + 1u));
    BORROW_CHECK(c_sas_dw_at(backing + 100u) == server);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_release_window(backing));
    BORROW_CHECK(mvdm_softpc_wow_page_domain_collect_observed_classes());
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_after, &largest) >= 0 &&
        free_before == free_after);
    fprintf(stderr, "WOW_DESKTOP_QUERY_CCPU errors=%u single_root=1 class_name=1 retained=1 idempotent=1\n",
        borrow_errors - before);
}

static void trace_class_lifetime_view(const char *phase)
{
    ULONG count = 0, i;
    mvdm_softpc_wow_window_observation *rows;
    if (!mvdm_softpc_wow_page_domain_copy_window_view(0, NULL, &count)) return;
    rows = HeapAlloc(GetProcessHeap(), 0, count * sizeof(*rows));
    if (!rows) return;
    if (mvdm_softpc_wow_page_domain_copy_window_view(count, rows, &count)) {
        for (i = 0; i < count; ++i)
            fprintf(stderr, "WOW_CLASS_LIFETIME_VIEW phase=%s hwnd=%08lx live=%d class=%s next=%08lx parent=%08lx child=%08lx owner=%08lx\n",
                phase, rows[i].links.window,
                IsWindow((HWND)(ULONG_PTR)rows[i].links.window),
                rows[i].descriptor.name, rows[i].links.next,
                rows[i].links.parent, rows[i].links.child, rows[i].links.owner);
    }
    HeapFree(GetProcessHeap(), 0, rows);
}

static int verify_native_class_projection(ULONG teb)
{
    wow_class_lookup_context classes = {0};
    wow_class_lookup_entry *entry;
    ULONG free_before = 0, free_after = 0, largest = 0;
    ULONG delta = c_sas_dw_at(teb + 0x60u);
    unsigned before = borrow_errors, projected = 0;
    classes.client_module = GetModuleHandleW(L"user32.dll");
    verify_desktop_query_projection(teb);
    {
        HWND desktop = GetDesktopWindow();
        /* Prior native menu tests leave observations, not managed owners.
         * Reconcile those completed native destructions before measuring
         * this independent class-allocation lifetime. */
        BORROW_CHECK(fixture_user_window_project_graph(&desktop, 1));
    }
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_before, &largest) >= 0);
    trace_class_lifetime_view("before-native-classes");
    BORROW_CHECK(wow_standard_classes_prepare(&classes, class_projection_callback));
    mvdm_softpc_wow_page_domain_leave_protected();
    BORROW_CHECK(!wow_standard_classes_publish(&classes));
    for (entry = classes.pclsPublicList; entry; entry = entry->next)
        BORROW_CHECK(entry->guest_server == 0);
    BORROW_CHECK(mvdm_softpc_wow_page_domain_reenter_protected());
    BORROW_CHECK(wow_standard_classes_publish(&classes));
    for (entry = classes.pclsPublicList; entry; entry = entry->next) {
        wow_standard_class_view native_class, by_name;
        wow_class_words_binding *again;
        ULONG server, client, name, remaining_before = 0, remaining_after = 0;
        char text[64] = {0};
        unsigned i;
        BORROW_CHECK(wow_standard_class_describe(MAKEINTATOM(entry->atomClassName), &native_class));
        {
            WORD matched = 0;
            WNDPROC canonical = NULL;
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
            /* /OPT:ICF may fold the two original identical list procedures
             * and their wrappers. An address alone then has no unique FNID;
             * rejection must leave both outputs and last-error unchanged. */
            if (list_alias) {
                BORROW_CHECK(wow_control_client_procedure(FNID_LISTBOX, TRUE) ==
                    wow_control_client_procedure(FNID_COMBOLISTBOX, TRUE));
                BORROW_CHECK(!wow_class_words_match_native(&classes,
                    selected_a, FALSE, &matched, &canonical));
                BORROW_CHECK(!wow_class_words_match_native(&classes,
                    selected_w, TRUE, &matched, &canonical));
                BORROW_CHECK(!matched && !canonical && GetLastError() == 0x447a3001);
            } else {
            BORROW_CHECK(wow_class_words_match_native(&classes,
                selected_a, FALSE, &matched, &canonical));
            BORROW_CHECK(GetLastError() == 0x447a3001 && matched == entry->fnid &&
                canonical == selected_a);
            BORROW_CHECK(wow_class_words_match_native(&classes,
                selected_w, TRUE, &matched, &canonical));
            BORROW_CHECK(matched == entry->fnid && canonical == selected_a);
            }
            /* Recovering a control must not silently classify its unrelated
             * modern implementation as the original canonical owner. */
            if (selected_a != native_class.native.lpfnWndProc)
                BORROW_CHECK(!wow_class_words_match_native(&classes,
                    native_class.native.lpfnWndProc, FALSE, &matched, &canonical));
            matched = 0x1234;
            canonical = (WNDPROC)(ULONG_PTR)1;
            BORROW_CHECK(!wow_class_words_match_native(&classes,
                (WNDPROC)(ULONG_PTR)1, FALSE, &matched, &canonical));
            BORROW_CHECK(matched == 0x1234 && canonical == (WNDPROC)(ULONG_PTR)1);
        }
        server = entry->guest_server;
        BORROW_CHECK(server != 0);
        if (!server) continue;
        client = server - delta;
        BORROW_CHECK((WORD)c_sas_dw_at(client + 4u) == entry->atomClassName);
        BORROW_CHECK(LOWORD(c_sas_dw_at(client + 8u)) == entry->fnid);
        BORROW_CHECK(c_sas_dw_at(client + 92u) == 0 && c_sas_dw_at(client + 96u) == 0);
        BORROW_CHECK(LOWORD(c_sas_dw_at(client + 20u)) == 0);
        BORROW_CHECK(c_sas_dw_at(client + 48u) == native_class.native.style);
        BORROW_CHECK(c_sas_dw_at(client + 52u) == 0); /* No native/CPD address. */
        BORROW_CHECK(c_sas_dw_at(client + 60u) == (ULONG)native_class.native.cbWndExtra);
        BORROW_CHECK(c_sas_dw_at(client + 64u) == 0); /* No native module. */
        name = c_sas_dw_at(client + 84u);
        BORROW_CHECK(name == server + 100u);
        for (i = 0; i < sizeof(text) - 1u; ++i) {
            c_sas_loads(name - delta + i, (uint8_t *)&text[i], 1);
            if (!text[i]) break;
        }
        BORROW_CHECK(i < sizeof(text) - 1u);
        BORROW_CHECK(wow_standard_class_describe(text, &by_name));
        BORROW_CHECK(by_name.atom == entry->atomClassName);
        again = wow_class_words_acquire(&classes, entry->atomClassName, (HANDLE)0x12345678u);
        BORROW_CHECK(wow_class_words_entry(again) == entry);
        wow_class_words_release(again);
        BORROW_CHECK(VdmQueryFreeVirtualMemory(&remaining_before, &largest) >= 0);
        BORROW_CHECK(!wow_class_words_publish_guest(entry, &native_class.native));
        BORROW_CHECK(GetLastError() == ERROR_ALREADY_EXISTS && entry->guest_server == server);
        BORROW_CHECK(VdmQueryFreeVirtualMemory(&remaining_after, &largest) >= 0 &&
            remaining_after == remaining_before);
        ++projected;
    }
    BORROW_CHECK(projected == 9);
    {
        ULONG remaining_before = 0, remaining_after = 0;
        BORROW_CHECK(VdmQueryFreeVirtualMemory(&remaining_before, &largest) >= 0);
        BORROW_CHECK(wow_standard_classes_publish(&classes));
        BORROW_CHECK(VdmQueryFreeVirtualMemory(&remaining_after, &largest) >= 0 &&
            remaining_after == remaining_before);
    }
    verify_native_class_creation(&classes, teb);
    BORROW_CHECK(wow_class_words_forget_native(&classes));
    BORROW_CHECK(classes.pclsPublicList == NULL);
    BORROW_CHECK(VdmQueryFreeVirtualMemory(&free_after, &largest) >= 0 && free_after == free_before);
    fprintf(stderr, "WOW_CLASS_ALLOCATION before=%lu after=%lu\n", free_before, free_after);
    if (free_before != free_after) trace_class_lifetime_view("after-native-classes");
    verify_unowned_window_projection(teb);
    verify_observed_window_promotion(teb);
    verify_native_class_window_ownership();
    verify_native_window_first_subclass();
    verify_released_class_borrow(teb);
    verify_class_collection_reference_set(teb);
    verify_observed_window_retirement();
    verify_dead_graph_retirement(teb);
    verify_graph_preparation_rollback();
#ifdef WOW_RECLAIM_FAILURE_FIXTURE
    verify_failed_window_reclamation();
    verify_failed_menu_reclamation(c_sas_dw_at(teb + 0x60u));
#endif
    verify_observed_words_enrollment();
    verify_same_scope_graph_mutation();
    fprintf(stderr, "WOW_NATIVE_CLASS_CCPU errors=%u projected=%u owned_handle=1 native_pointers=0 released=1\n",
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
static BOOL rejected_menu_published;

static LRESULT CALLBACK reject_menu_creation(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    if (message == WM_CREATE) {
        rejected_menu_window = window;
        rejected_menu_published = wow_menu_native_refresh_window(window);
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
        rejected_menu_published = FALSE;
        if (mode && !wow_user_runtime_enter(binding)) goto cleanup;
        window = fixture_window_create_boundA(binding->thread, atom, &request, &words, NULL);
        if (window || !rejected_menu_window || !rejected_menu_published ||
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
         * menu, then cancel synchronously; FALSE must not skip publication. */
        if (wow_menu_native_CheckMenuItem((HMENU)wp, 71u, MF_UNCHECKED) == (DWORD)-1)
            ++menu_locked_callouts;
        /* Native code can change a different, detached menu without going
         * through any WOW mutation wrapper. Only the common return boundary
         * can make that change visible to USER16's local queries. */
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
#ifdef WOW_MENU_RETIRE_MEASURE
extern void __cdecl wow_fixture_collect_read_counts(ULONGLONG *, ULONGLONG *);
extern ULONG __cdecl wow_fixture_menu_native_queries(void);
#endif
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
        if (!survivors[i] || !wow_menu_client_publish_local_tree(process, survivors[i])) goto done;
    }
    for (mode = 0; mode < ARRAYSIZE(counts); ++mode) for (sample = 0; sample < samples; ++sample) {
        ULONGLONG linear = 0, scalar = 0;
        ULONG native_queries = 0, table_limit;
        result = FALSE;
        count = counts[mode];
        for (i = 0; i < count; ++i) if (!(menus[i] = CreatePopupMenu())) goto done;
        qsort(menus, count, sizeof(*menus), compare_menu_low_word);
        /* Reverse table order forces the old repeated-pass dependency path.
         * Wide mode has one parent; the other modes form a native chain. */
        for (i = 1; i < count; ++i)
            if (!AppendMenuA(menus[mode == 3 ? count - 1 : i], MF_POPUP,
                    (UINT_PTR)menus[i-1], "Retirement")) goto done;
        if (!wow_menu_client_publish_local_tree(process, menus[count-1]) ||
                !DestroyMenu(menus[count-1])) goto done;
        table_limit = process->objects->last_handle;
#ifdef WOW_MENU_RETIRE_MEASURE
        wow_fixture_collect_read_counts(&linear, &scalar);
        (void)wow_fixture_menu_native_queries();
#endif
        QueryPerformanceCounter(&start);
        result = wow_menu_client_retire_destroyed(process);
        QueryPerformanceCounter(&end);
#ifdef WOW_MENU_RETIRE_MEASURE
        wow_fixture_collect_read_counts(&linear, &scalar);
        native_queries = wow_fixture_menu_native_queries();
#endif
        if (!result) goto done;
        for (i = 0; i < count; ++i) {
            if (process->objects->entries[LOWORD(menus[i])].bType != TYPE_FREE) {
                result = FALSE; goto done;
            }
            menus[i] = NULL;
        }
        fprintf(stderr, "menu_retirement mode=%u sample=%u count=%u wide=%u table=%lu native=%lu linear=%llu scalar=%llu us=%.3f\n",
            mode, sample, count, mode == 3, table_limit, native_queries, linear, scalar,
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

static BOOL verify_native_menu_entry(wow_task_order_process *process,
    ULONG handles, ULONG delta)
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
    ULONG root_client, child_client, items;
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
        root_client = c_sas_dw_at(handles + LOWORD(root) * 16u) - delta;
        child_client = c_sas_dw_at(handles + LOWORD(child) * 16u) - delta;
        items = c_sas_dw_at(root_client + 52u) - delta;
        if (c_sas_dw_at(root_client + 32u) != 1u ||
                c_sas_dw_at(items + 12u) != child_client + delta ||
                c_sas_dw_at(child_client + 32u) != 1u)
            goto cleanup;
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
        UINT messages[] = { WM_INITMENU, WM_INITMENUPOPUP,
            WM_MENUSELECT, WM_MENUCHAR };
        unsigned n;
        step = "message-carried-borrowed-menu";
        /* Deliberately not created through the WOW wrapper and not attached
         * to a window: the message is the first observation of this tree. */
        root = CreatePopupMenu();
        child = CreatePopupMenu();
        if (!root || !child || !AppendMenuA(child, MF_STRING, 61, "Native") ||
                !AppendMenuA(root, MF_POPUP, (UINT_PTR)child, "Popup"))
            goto cleanup;
        for (n = 0; n < ARRAYSIZE(messages); ++n) {
            BOOL in_wp = messages[n] == WM_INITMENU || messages[n] == WM_INITMENUPOPUP;
            SetLastError(0x1234);
            if (!wow_menu_native_refresh_message(messages[n],
                    in_wp ? (WPARAM)root : MAKEWPARAM(0, MF_POPUP),
                    in_wp ? 0 : (LPARAM)root) || GetLastError() != 0x1234 ||
                    process->objects->entries[LOWORD(root)].bType != TYPE_MENU ||
                    process->objects->entries[LOWORD(root)].pOwner ||
                    process->objects->entries[LOWORD(child)].pOwner)
                goto cleanup;
            root_client = c_sas_dw_at(handles + LOWORD(root) * 16u) - delta;
            child_client = c_sas_dw_at(handles + LOWORD(child) * 16u) - delta;
            items = c_sas_dw_at(root_client + 52u) - delta;
            if (c_sas_dw_at(items + 12u) != child_client + delta ||
                    c_sas_dw_at(child_client + 32u) != 1u) goto cleanup;
        }
        SetLastError(0x4321);
        if (!wow_menu_native_refresh_message(WM_MENUSELECT, MAKEWPARAM(0, 0xffff), 0) ||
                GetLastError() != 0x4321 ||
                !wow_menu_native_refresh_message(WM_INITMENU, (WPARAM)0x12340001, 0) ||
                GetLastError() != 0x4321 ||
                !wow_menu_native_DestroyMenu(root) || IsMenu(child)) goto cleanup;
        root = child = NULL;
        fprintf(stderr, "WOW_MENU_MESSAGE_CCPU borrowed=1 detached=1 terminal=1 invalid_passthrough=1\n");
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
    root_client = c_sas_dw_at(handles + LOWORD(root) * 16u) - delta;
    child_client = c_sas_dw_at(handles + LOWORD(child) * 16u) - delta;
    items = c_sas_dw_at(root_client + 52u) - delta;
    step = "published-tree-and-check";
    if (c_sas_dw_at(root_client + 32u) != 1u ||
            c_sas_dw_at(items + 12u) != child_client + delta ||
            wow_menu_native_CheckMenuItem(alias, 71u, MF_CHECKED) == (DWORD)-1)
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
            c_sas_dw_at(c_sas_dw_at(handles + LOWORD(window) * 16u) - delta + 120u)
                != root_client + delta) goto cleanup;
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
                process->objects->entries[LOWORD(system_menu)].bType != TYPE_MENU ||
                process->objects->entries[LOWORD(system_menu)].pOwner)
            goto cleanup;
        /* Querying a second time from another task is not proof that this
         * task allocated the private native copy. Revert remains USER-owned. */
        task.hTaskWow = 0x9876u;
        if (wow_menu_native_GetSystemMenu((HWND)(ULONG_PTR)LOWORD(window), FALSE) != system_menu ||
                process->objects->entries[LOWORD(system_menu)].pOwner)
            goto cleanup;
        task.hTaskWow = 0x4321u;
        if (wow_menu_native_GetSystemMenu((HWND)(ULONG_PTR)LOWORD(window), TRUE) != NULL ||
                !binding.exclusive_held || IsMenu(system_menu) ||
                process->objects->entries[LOWORD(system_menu)].bType != TYPE_FREE)
            goto cleanup;
        fprintf(stderr, "WOW_SYSTEM_MENU_CCPU borrowed=1 observer_preserved=1 revert_retired=1\n");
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
        items = c_sas_dw_at(child_client + 52u) - delta;
        if (c_sas_dw_at(items + 4u) & MF_CHECKED) goto cleanup;
        {
            /* Standard menu queries consume native USER state. An unrelated
             * detached menu does not require eager copied ITEM publication. */
            if (!(GetMenuState(menu_tracking_other, 99u, MF_BYCOMMAND) & MF_CHECKED))
                goto cleanup;
        }
        if (!wow_menu_native_DestroyMenu(menu_tracking_other)) goto cleanup;
        menu_tracking_other = NULL;
        fprintf(stderr, "WOW_MENU_TRACKING_CCPU cancelled=1 reentered=1 unlocked=1 mutation_published=1 detached_published=1\n");
    }
    step = "post-tracking-window-menu";
    {
        ULONG wnd = c_sas_dw_at(handles + LOWORD(window) * 16u) - delta;
        ULONG query = c_sas_dw_at(wnd + 120u);
        /* USER16 _GetMenu@4 uses REBASEPTR, not an unconditional delta
         * subtraction. Compare before dereference so a bad projection
         * fails here rather than faulting the fixture's CCPU data access. */
        if (query > 0x7ffeffffu) query = query - c_sas_dw_at(wnd + 16u) + wnd;
        if (query != root_client || c_sas_dw_at(query) != (ULONG)(ULONG_PTR)root)
            goto cleanup;
    }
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
            !wow_user_runtime_leave(&binding)) goto cleanup;
    step = "post-tracking-retirement";
    if (!retire_menu_fixture_window(process->objects, window, &window_record))
        goto cleanup;
    published = FALSE;
    if (!wow_native_DestroyWindow(window)) goto cleanup;
    window = NULL;
    items = c_sas_dw_at(child_client + 52u) - delta;
    step = "delete-submenu-publication-before-retirement";
    {
        HMENU nested = wow_menu_native_CreatePopupMenu();
        if (!nested) goto cleanup;
        if (!wow_menu_native_AppendMenuA(child, MF_POPUP, (UINT_PTR)nested, "Nested")) {
            wow_menu_native_DestroyMenu(nested);
            goto cleanup;
        }
        if (!wow_menu_native_DeleteMenu(child, 1u, MF_BYPOSITION) || IsMenu(nested) ||
                process->objects->entries[LOWORD(nested)].bType != TYPE_FREE ||
                c_sas_dw_at(child_client + 32u) != 1u) goto cleanup;
        items = c_sas_dw_at(child_client + 52u) - delta;
    }
    step = "remove-and-destroy";
    if (!(c_sas_dw_at(items + 4u) & MF_CHECKED) ||
            wow_menu_native_CheckMenuItem(alias, 999u, MF_CHECKED) != (DWORD)-1 ||
            !(c_sas_dw_at(items + 4u) & MF_CHECKED) ||
            !wow_menu_native_RemoveMenu(root, 0u, MF_BYPOSITION) ||
            c_sas_dw_at(root_client + 32u) != 0u || !IsMenu(child) ||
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
            if (!published || !wow_menu_native_refresh_window(window) ||
                    !wow_menu_native_refresh_window((HWND)(ULONG_PTR)LOWORD(window))) goto cleanup;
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
            c_sas_dw_at(teb + 0x6cu) || c_sas_dw_at(teb + 0x70u)) return FALSE;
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

static const char *verify_menu_external_edge(uint32_t teb, uint32_t handles)
{
    const char *stage;
    mvdm_softpc_wow_menu_observation rows[2] = {
        {0x98760004u, 0u, 0u, 0u, 1u},
        {0x98760003u, 0u, 0u, 1u, 0u}
    };
    mvdm_softpc_wow_menu_query_item item = {0u, 0u, 4u, 0x98760004u};
    ULONG parent, child, items, delta = c_sas_dw_at(teb + 0x60u);
    stage = "guest-menu-external-edge-withdrawal";
    if (!mvdm_softpc_wow_page_domain_publish_menus(2, rows, 1, &item)) return stage;
    parent = c_sas_dw_at(handles + 3u * 16u) - delta;
    child = c_sas_dw_at(handles + 4u * 16u);
    items = c_sas_dw_at(parent + 52u) - delta;
    if (c_sas_dw_at(items + 12u) != child ||
            !mvdm_softpc_wow_page_domain_retire_menu(0x98760004u) ||
            c_sas_dw_at(items + 12u) != 0u ||
            !mvdm_softpc_wow_page_domain_retire_menu(0x98760003u)) return stage;
    fprintf(stderr, "WOW_MENU_EXTERNAL_EDGE_CCPU external_unlink=1 local_guard=1\n");
    return NULL;
}

static const char *verify_window_link_lifetime(uint32_t teb, uint32_t handles)
{
    const char *stage;
    mvdm_softpc_wow_window_links links[4] = {
        { 0u, 0u, 0u, 0x23450002u, 0u },
        { 0x23450002u, 0u, 0u, 0x34560005u, 0u },
        { 0x34560005u, 0x34560006u, 0x23450002u, 0u, 0u },
        { 0x34560006u, 0u, 0x23450002u, 0u, 0x23450002u }
    };
    ULONG delta = c_sas_dw_at(teb + 0x60u);
    ULONG parent = c_sas_dw_at(handles + 32u) - delta;
    ULONG native_desktop = (ULONG)(ULONG_PTR)GetDesktopWindow();
    ULONG root = c_sas_dw_at(handles + LOWORD(native_desktop) * 16u) - delta;
    ULONG child, sibling, retired = 0u;
    mvdm_softpc_wow_window_observation retained_view;
    ULONG relation_backing;
    links[0].window = links[1].parent = native_desktop;
    stage = "window-links-publication";
    if (!mvdm_softpc_wow_page_domain_publish_handle(5u, 0x3456u, 1u, 0u, 0u, 0u, NULL) ||
        !mvdm_softpc_wow_page_domain_publish_handle(6u, 0x3456u, 1u, 0u, 0u, 0u, NULL) ||
        !mvdm_softpc_wow_page_domain_publish_window_links(4u, links)) return stage;
    child = c_sas_dw_at(parent + 56u) - c_sas_dw_at(parent + 16u) + parent;
    sibling = c_sas_dw_at(child + 44u) - c_sas_dw_at(child + 16u) + child;
    if (c_sas_dw_at(child) != 0x34560005u || c_sas_dw_at(sibling) != 0x34560006u ||
        c_sas_dw_at(child + 52u) != parent + delta ||
        c_sas_dw_at(sibling + 60u) != parent + delta ||
        c_sas_dw_at(parent + 52u) != root + delta) return stage;
    stage = "window-view-borrow";
    if (mvdm_softpc_wow_page_domain_borrow_window(0x34560005u) != child ||
        mvdm_softpc_wow_page_domain_borrow_window(0x34560005u) != child ||
        mvdm_softpc_wow_page_domain_borrow_window(0x34560006u) != sibling ||
        mvdm_softpc_wow_page_domain_borrow_window(0x99990005u)) return stage;
    stage = "window-links-failure-atomicity";
    relation_backing = 0x12345678u;
    if (!mvdm_softpc_wow_page_domain_borrow_window_relation(child, 0, &relation_backing) ||
            relation_backing != sibling ||
            !mvdm_softpc_wow_page_domain_release_window(relation_backing) ||
            !mvdm_softpc_wow_page_domain_borrow_window_relation(child, 1, &relation_backing) ||
            relation_backing != parent ||
            !mvdm_softpc_wow_page_domain_release_window(relation_backing) ||
            !mvdm_softpc_wow_page_domain_borrow_window_relation(child, 2, &relation_backing) ||
            relation_backing) return stage;
    relation_backing = 0x12345678u;
    if (mvdm_softpc_wow_page_domain_borrow_window_relation(child, 4, &relation_backing) ||
            relation_backing != 0x12345678u) return stage;
    if (!mvdm_softpc_wow_page_domain_read_window_view(child, &retained_view) ||
            retained_view.links.window != 0x34560005u ||
            retained_view.links.parent != 0x23450002u ||
            retained_view.links.next != 0x34560006u) return stage;
    links[0].child = 0u; /* Earlier valid change must not commit on failure. */
    links[3].owner = 0x98760002u; /* Full generation, not just slot. */
    if (mvdm_softpc_wow_page_domain_publish_window_links(4u, links) ||
        c_sas_dw_at(root + 56u) != parent + delta ||
        c_sas_dw_at(sibling + 60u) != parent + delta ||
        mvdm_softpc_wow_page_domain_retire_handle(2u, NULL) ||
        mvdm_softpc_wow_page_domain_retire_handle(5u, NULL)) return stage;
    stage = "window-links-update-and-retire";
    /* Represent original pre-link creation: a parent backpointer does
     * not require membership in that parent's child list yet. */
    links[1].child = 0u;
    links[2].next = 0u;
    links[3].owner = 0u;
    if (!mvdm_softpc_wow_page_domain_publish_window_links(4u, links) ||
        c_sas_dw_at(parent + 56u) != 0u ||
        c_sas_dw_at(child + 52u) != parent + delta ||
        !mvdm_softpc_wow_page_domain_retire_handle(5u, NULL) ||
        !mvdm_softpc_wow_page_domain_retire_handle(6u, &retired)) return stage;
    if (retired != sibling || c_sas_dw_at(retired + 44u) != 0u ||
        c_sas_dw_at(retired + 52u) != root + delta ||
        c_sas_dw_at(retired + 56u) != 0u ||
        c_sas_dw_at(retired + 60u) != 0u ||
        !mvdm_softpc_wow_page_domain_release_retained_window(retired) ||
        c_sas_dw_at(retired) != 0x34560006u ||
        !mvdm_softpc_wow_page_domain_release_window(retired)) return stage;
    stage = "window-links-reused-slot";
    if (!mvdm_softpc_wow_page_domain_publish_handle(5u, 0x3457u, 1u, 0u, 0u, 0u, NULL)) return stage;
    /* A retained old generation must not resolve the newly reused slot.
     * Its terminal links come from the existing withdrawal owner. */
    if (!mvdm_softpc_wow_page_domain_read_window_view(child, &retained_view) ||
            retained_view.links.window != 0x34560005u ||
            retained_view.links.parent != native_desktop ||
            retained_view.links.next || retained_view.links.child ||
            retained_view.links.owner) return stage;
    if (c_sas_dw_at(handles + 5u * 16u) - delta == child ||
        c_sas_dw_at(child) != 0x34560005u ||
        !mvdm_softpc_wow_page_domain_release_window(child) ||
        c_sas_dw_at(child) != 0x34560005u ||
        !mvdm_softpc_wow_page_domain_release_window(child) ||
        mvdm_softpc_wow_page_domain_release_window(child)) return stage;
    retained_view.links.window = 0x12345678u;
    if (mvdm_softpc_wow_page_domain_read_window_view(child, &retained_view) ||
            retained_view.links.window != 0x12345678u) return stage;
    links[1].child = 0x34560005u;
    if (mvdm_softpc_wow_page_domain_publish_window_links(2u, links) ||
        c_sas_dw_at(parent + 56u) != 0u) return stage;
    links[1].child = 0x34570005u;
    if (!mvdm_softpc_wow_page_domain_publish_window_links(2u, links)) return stage;
    links[1].child = links[1].parent = 0u;
    if (!mvdm_softpc_wow_page_domain_publish_window_links(2u, links) ||
        !mvdm_softpc_wow_page_domain_retire_handle(5u, NULL)) return stage;
    /* The desktop is the only remaining incoming reference to parent.
     * It is stored outside the ordinary window-borrow list. */
    stage = "desktop-only-incoming-edge";
    links[0].child = 0x23450002u;
    links[1].parent = native_desktop;
    if (!mvdm_softpc_wow_page_domain_publish_window_links(2u, links) ||
        mvdm_softpc_wow_page_domain_retire_handle(2u, NULL) ||
        c_sas_dw_at(root + 56u) != parent + delta) return stage;
    links[0].child = links[1].parent = 0u;
    if (!mvdm_softpc_wow_page_domain_publish_window_links(2u, links)) return stage;
    fprintf(stderr, "WOW_DESKTOP_INCOMING_EDGE_CCPU guarded=1\n");
    fprintf(stderr, "WOW_WINDOW_LINKS_CCPU atomic=1 rebase=1 intermediate=1 retirement=1 reuse=1\n");
    return NULL;
}

static const char *verify_retained_window_class(void)
{
    const char *stage;
    ULONG sample_class, sample, retained = 0;
    mvdm_softpc_wow_window_words_view initial = {0}, view;
    static const char sample_name[] = "Borrowed class";
    initial.module16 = 0x1234;
    stage = "window-view-retained-class";
    sample_class = mvdm_softpc_wow_page_domain_publish_named_class(
        0xc123u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
        sample_name, sizeof(sample_name));
    if (!sample_class ||
        !mvdm_softpc_wow_page_domain_publish_handle(7u, 0x4567u,
            1u, 0u, 0u, sample_class, &initial)) return stage;
    sample = mvdm_softpc_wow_page_domain_borrow_window(0x45670007u);
    if (!sample ||
        !mvdm_softpc_wow_page_domain_read_window_words_view(sample, &view) ||
        memcmp(&initial, &view, sizeof(view)) ||
        !mvdm_softpc_wow_page_domain_retire_handle(7u, &retained) ||
        sample != retained ||
        !mvdm_softpc_wow_page_domain_read_window_words_view(sample, &view) ||
        memcmp(&initial, &view, sizeof(view)) ||
        mvdm_softpc_wow_page_domain_retire_class(sample_class) ||
        !mvdm_softpc_wow_page_domain_release_window(sample) ||
        mvdm_softpc_wow_page_domain_retire_class(sample_class) ||
        !mvdm_softpc_wow_page_domain_release_retained_window(retained) ||
        mvdm_softpc_wow_page_domain_release_retained_window(retained) ||
        mvdm_softpc_wow_page_domain_read_window_words_view(sample, &view) ||
        memcmp(&initial, &view, sizeof(view)) ||
        !mvdm_softpc_wow_page_domain_retire_class(sample_class)) return stage;
    /* Retained ownership alone must also be registered and validated. */
    if (!mvdm_softpc_wow_page_domain_publish_handle(7u, 0x4568u,
            1u, 0u, 0u, 0u, NULL) ||
        !mvdm_softpc_wow_page_domain_retire_handle(7u, &retained) ||
        !mvdm_softpc_wow_page_domain_release_retained_window(retained) ||
        mvdm_softpc_wow_page_domain_release_retained_window(retained)) return stage;
    fprintf(stderr, "WOW_WINDOW_VIEW_BORROWS_CCPU retained_class=1 release_orders=2 duplicate=1 words=1\n");
    return NULL;
}

static const char *verify_menu_graph_lifetime(uint32_t teb, uint32_t handles)
{
    const char *stage;
    mvdm_softpc_wow_menu_query_item leaf = { 0u, MF_CHECKED, 7u, 0u };
    mvdm_softpc_wow_menu_query_item entries[2] = {
        { 0u, 0u, 4u, 0x45670004u }, { MF_SEPARATOR, MF_DISABLED, 8u, 0u }
    };
    ULONG child_menu, root_menu, root_client, item_array, window_client;
    ULONG delta = c_sas_dw_at(teb + 0x60u);
    stage = "guest-menu-graph-publication";
    child_menu = mvdm_softpc_wow_page_domain_publish_menu(0x45670004u,
        0x4321u, 1u, &leaf);
    root_menu = mvdm_softpc_wow_page_domain_publish_menu(0x45670003u,
        0x4321u, 2u, entries);
    if (!child_menu || !root_menu) return stage;
    root_client = root_menu - delta;
    item_array = c_sas_dw_at(root_client + 52u) - delta;
    window_client = c_sas_dw_at(handles + 32u) - delta;
    stage = "guest-menu-unchanged-publication";
    if (mvdm_softpc_wow_page_domain_publish_menu(0x45670003u,
            0x4321u, 2u, entries) != root_menu ||
            c_sas_dw_at(root_client + 52u) != item_array + delta) return stage;
    if (!child_menu || !root_menu || c_sas_dw_at(root_client) != 0x45670003u ||
            c_sas_dw_at(root_client + 16u) != root_menu ||
            c_sas_dw_at(root_client + 8u) != 0x4321u ||
            c_sas_dw_at(root_client + 32u) != 2u ||
            c_sas_dw_at(item_array + 12u) != child_menu ||
            c_sas_dw_at(item_array + 76u) != MF_SEPARATOR ||
            c_sas_dw_at(item_array + 80u) != MF_DISABLED ||
            c_sas_dw_at(handles + 48u) != root_menu ||
            c_sas_dw_at(handles + 56u) != 0x45670002u ||
            !mvdm_softpc_wow_page_domain_window_menu(0x23450002u, 0x45670003u) ||
            c_sas_dw_at(window_client + 120u) != root_menu) return stage;
    stage = "guest-menu-incoming-reference-retention";
    {
        ULONG original_style = c_sas_dw_at(window_client + 32u);
        /* Synthetic carrier WND, not a live guest window: preserve the
         * original TestwndChild distinction for a nonempty menu edge. */
        c_sas_storedw(window_client + 32u,
            original_style | WS_CHILD | WS_POPUP);
        stage = "guest-menu-mixed-style-reference-retention";
        if (!mvdm_softpc_wow_page_domain_window_menu(0x23450002u, 0x45670003u) ||
                mvdm_softpc_wow_page_domain_retire_menu(0x45670003u) ||
                GetLastError() != ERROR_BUSY ||
                c_sas_dw_at(window_client + 120u) != root_menu ||
                !mvdm_softpc_wow_page_domain_window_menu(0x23450002u, 0u) ||
                c_sas_dw_at(window_client + 120u) != 0u ||
                !mvdm_softpc_wow_page_domain_window_menu(0x23450002u, 0x45670003u))
            return stage;
        c_sas_storedw(window_client + 32u, original_style);
    }
    stage = "guest-menu-incoming-reference-retention";
    if (mvdm_softpc_wow_page_domain_retire_menu(0x45670003u) ||
            GetLastError() != ERROR_BUSY ||
            mvdm_softpc_wow_page_domain_retire_menu(0x45670004u) ||
            GetLastError() != ERROR_BUSY ||
            c_sas_dw_at(handles + 48u) != root_menu ||
            c_sas_dw_at(root_client + 32u) != 2u ||
            c_sas_dw_at(item_array + 12u) != child_menu ||
            c_sas_dw_at(window_client + 120u) != root_menu) return stage;
    stage = "guest-menu-rejection-preserves-graph";
    entries[0].submenu = 0x98760004u; /* stale identity, same slot */
    if (mvdm_softpc_wow_page_domain_publish_menu(0x45670003u, 0x4321u, 2u, entries) ||
            mvdm_softpc_wow_page_domain_publish_menu(0x45670003u, 1u, 0u, NULL) ||
            mvdm_softpc_wow_page_domain_publish_menu(0x98760003u, 0x4321u, 0u, NULL) ||
            mvdm_softpc_wow_page_domain_publish_menu(0x23450002u, 0x4321u, 0u, NULL) ||
            mvdm_softpc_wow_page_domain_publish_handle(3u, 0x4567u, 1u, 0u, 0u, 0u, NULL) ||
            mvdm_softpc_wow_page_domain_publish_menu(0x45670003u, 0x4321u, 0x4000000u, entries) ||
            mvdm_softpc_wow_page_domain_window_menu(0x98760002u, 0x45670003u) ||
            mvdm_softpc_wow_page_domain_window_menu(0x23450002u, 0x98760003u) ||
            c_sas_dw_at(root_client + 32u) != 2u ||
            c_sas_dw_at(root_client + 52u) != item_array + delta ||
            c_sas_dw_at(item_array + 12u) != child_menu) return stage;
    entries[0].submenu = 0x45670003u;
    if (mvdm_softpc_wow_page_domain_publish_menu(0x45670003u,
            0x4321u, 2u, entries) ||
            c_sas_dw_at(item_array + 12u) != child_menu) return stage;
    {
        mvdm_softpc_wow_menu_observation trees[2] = {
            {0x45670004u, 0x4321u, 0u, 1u}, {0x45670003u, 0x4321u, 1u, 1u}
        };
        mvdm_softpc_wow_menu_query_item batch[2] = {
            {0u, MF_DISABLED, 17u, 0u}, {0u, 0u, 4u, 0x98760004u}
        };
        ULONG child_items = c_sas_dw_at(child_menu - delta + 52u) - delta;
        stage = "guest-menu-whole-tree-rollback";
        if (mvdm_softpc_wow_page_domain_publish_menus(2, trees, 2, batch) ||
                c_sas_dw_at(child_items + 8u) != 7u ||
                c_sas_dw_at(root_client + 52u) != item_array + delta) return stage;
        batch[1].submenu = 0x45670004u;
        stage = "guest-menu-whole-tree-commit";
        if (!mvdm_softpc_wow_page_domain_publish_menus(2, trees, 2, batch)) return stage;
        child_items = c_sas_dw_at(child_menu - delta + 52u) - delta;
        item_array = c_sas_dw_at(root_client + 52u) - delta;
        if (c_sas_dw_at(child_items + 8u) != 17u ||
                c_sas_dw_at(item_array + 12u) != child_menu) return stage;
    }
    stage = "guest-menu-update-and-detach";
    /* Detached submenu remains independently published, as RemoveMenu
     * requires. This fixture checks carrier lifetime, not native policy. */
    if (mvdm_softpc_wow_page_domain_publish_menu(0x45670003u, 0x4321u, 0u, NULL)
                != root_menu || c_sas_dw_at(root_client + 32u) != 0u ||
            c_sas_dw_at(root_client + 52u) != 0u ||
            c_sas_dw_at(child_menu - delta) != 0x45670004u ||
            !mvdm_softpc_wow_page_domain_window_menu(0x23450002u, 0u) ||
            c_sas_dw_at(window_client + 120u) != 0u ||
            !mvdm_softpc_wow_page_domain_retire_menu(0x45670003u) ||
            !mvdm_softpc_wow_page_domain_retire_menu(0x45670004u)) return stage;
    stage = "guest-menu-slot-reuse";
    if (!mvdm_softpc_wow_page_domain_publish_menu(0x98760003u, 0x4321u, 0u, NULL) ||
            mvdm_softpc_wow_page_domain_retire_menu(0x45670003u) ||
            !mvdm_softpc_wow_page_domain_retire_menu(0x98760003u) ||
            c_sas_dw_at(handles + 56u) != 0x00010000u) return stage;
    return NULL;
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
    ULONG client_view = 0u;
    uint32_t shared = 0u;
    uint32_t wow_gdt;
    uint32_t low, high, teb, handles;
    uint32_t csr_flag;
    uint32_t server_info;
    uint32_t saved_cr3;
    uint32_t guest_class = 0u;
    char class_name[] = "S2 Class Name";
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
    {
        ULONG count = 0x4479u;
        if (mvdm_softpc_wow_page_domain_copy_window_menu_view(0, NULL, &count) ||
                GetLastError() != ERROR_INVALID_STATE || count != 0x4479u) goto done;
    }
    if (mvdm_softpc_wow_page_domain_enter() ||
        mvdm_softpc_wow_page_domain_active() ||
        mvdm_softpc_wow_page_domain_set_client_desktop(0x1000u, 0u) ||
        mvdm_softpc_wow_page_domain_clear_client_desktop() ||
        mvdm_softpc_wow_page_domain_guest_shared_info() != 0u) goto done;
    stage = "session";
    session_initialize(&owner, 41u);
    if (!session_activate(&owner) || !session_thread_bind(&owner)) goto done;
    /* The immutable USER16 profile addresses a 64K-entry, 16-byte shared
     * handle table.  Two MiB was sufficient for S41's header-only carrier,
     * but cannot hold that original table alongside CCPU page structures and
     * the test's physical mapping.  Eight MiB remains a small VDM while
     * exercising the actual source-shaped allocation path. */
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
    stage = "cold-window-copy";
    {
        mvdm_softpc_wow_window_observation cold;
        mvdm_softpc_wow_window_menu_observation menu;
        ULONG count = 0;
        SetLastError(0x55bbu);
        if (!mvdm_softpc_wow_page_domain_copy_window_view(1, &cold, &count) ||
                count != 1 || GetLastError() != 0x55bbu ||
                cold.links.window != (ULONG)(ULONG_PTR)GetDesktopWindow() ||
                cold.descriptor.atom != 0) goto done;
        SetLastError(0x55bbu);
        if (!mvdm_softpc_wow_page_domain_copy_window_menu_view(1, &menu, &count) ||
                count != 1 || GetLastError() != 0x55bbu ||
                menu.window != cold.links.window || menu.style != cold.style ||
                menu.process_id != cold.process_id) goto done;
    }
    stage = "client-view";
    shared = (uint32_t)mvdm_softpc_wow_page_domain_guest_shared_info();
    teb = (uint32_t)fixture_page_guest_teb();
    handles = c_sas_dw_at(shared + 4u);
    server_info = c_sas_dw_at(shared);
    if (shared == 0u || teb == 0u || shared >= c_sas_memory_size() ||
        server_info != shared + 4096u ||
        handles != shared + 8192u ||
        c_sas_dw_at(server_info + 4u) != 0x10000u ||
        c_sas_dw_at(server_info + 0x170u) !=
            (uint32_t)GetSystemMetrics(SM_CXSCREEN) ||
        c_sas_dw_at(server_info + 0x2a0u + COLOR_WINDOW * 4u) !=
            (uint32_t)GetSysColor(COLOR_WINDOW) ||
        c_sas_dw_at(handles) != 1u ||
        c_sas_dw_at(handles + 4u) != 0u ||
        c_sas_dw_at(handles + 8u) != 0x00010000u ||
        c_getGDT_BASE() != dosx_gdt) {
        fprintf(stderr, "WOW_PAGE_DOMAIN_CLIENT_VIEW shared=%08lx sas=%08lx dosx=%08lx psi=%08lx ahe=%08lx first=%08lx second=%08lx\n",
            (unsigned long)shared, (unsigned long)c_sas_memory_size(),
            (unsigned long)dosx_gdt,
            (unsigned long)c_sas_dw_at(shared),
            (unsigned long)c_sas_dw_at(shared + 4u),
            0ul, 0ul);
        goto done;
    }
    stage = "system-colour-publication";
    if (!mvdm_softpc_wow_page_domain_publish_system_color(COLOR_WINDOW,
            0x00112233u) ||
        c_sas_dw_at(server_info + 0x2a0u + COLOR_WINDOW * 4u) !=
            0x00112233u ||
        mvdm_softpc_wow_page_domain_publish_system_color(25u,
            0x00445566u) ||
        c_sas_dw_at(server_info + 0x2a0u + COLOR_WINDOW * 4u) !=
            0x00112233u) goto done;
    stage = "unselected-reentry";
    mvdm_softpc_wow_page_domain_leave_protected();
    if (!mvdm_softpc_wow_page_domain_reenter_protected() ||
        c_getGDT_BASE() != dosx_gdt ||
        shared != mvdm_softpc_wow_page_domain_guest_shared_info()) goto done;
    stage = "desktop-root-publication";
    {
        ULONG native_desktop = (ULONG)(ULONG_PTR)GetDesktopWindow();
        ULONG desktop_entry = handles + LOWORD(native_desktop) * 16u;
        uint32_t root;
        if (!mvdm_softpc_wow_page_domain_client_desktop_ready() ||
            c_sas_dw_at(teb + 0x5cu) == 0u || c_sas_dw_at(teb + 0x60u) == 0u ||
            c_sas_dw_at(desktop_entry + 8u) != ((native_desktop & 0xffff0000u) | 1u) ||
            c_sas_dw_at(c_sas_dw_at(desktop_entry) - c_sas_dw_at(teb + 0x60u)) !=
                native_desktop) goto done;
        root = c_sas_dw_at(desktop_entry) - c_sas_dw_at(teb + 0x60u);
        /* XP WND.fnid is a WORD at 42, following hMod16.
         * Original _IsWindowVisible stops at FNID_DESKTOP, not a NULL parent.
         * Verify actual CCPU backing and avoid a DWORD write corrupting its
         * neighbour. This checks the producer, not a full graph traversal. */
        stage = "desktop-root-fnid";
        if (c_sas_dw_at(root + 40u) != 0x029d0000u ||
                c_sas_dw_at(root + 44u) != 0u ||
                c_sas_dw_at(root + 52u) != 0u ||
                !(c_sas_dw_at(root + 32u) & WS_VISIBLE)) goto done;
        if (mvdm_softpc_wow_page_domain_publish_handle(LOWORD(native_desktop),
                HIWORD(native_desktop), 1u, 0u, native_desktop, 0u, NULL) ||
                mvdm_softpc_wow_page_domain_retire_handle(LOWORD(native_desktop), NULL))
            goto done;
        /* Index one is ordinary unless it really belongs to the desktop.
         * No hidden permanent reservation survives the identity repair. */
        if (LOWORD(native_desktop) != 1u) {
            if (!mvdm_softpc_wow_page_domain_publish_handle(1u, 0x4567u,
                    1u, 0u, 0u, 0u, NULL) ||
                    mvdm_softpc_wow_page_domain_window_handle(1u) != 0x45670001u ||
                    !mvdm_softpc_wow_page_domain_retire_handle(1u, NULL)) goto done;
        }
        fprintf(stderr, "WOW_DESKTOP_FNID_CCPU value=029d adjacent=0 root=1\n");
    }
    stage = "guest-window-publication";
    if (mvdm_softpc_wow_page_domain_publish_named_class(
            0xc123u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, NULL, 1u) ||
        mvdm_softpc_wow_page_domain_publish_named_class(
            0xc123u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, class_name, 0u) ||
        mvdm_softpc_wow_page_domain_publish_named_class(
            0xc123u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, class_name, 2u) ||
        mvdm_softpc_wow_page_domain_publish_named_class(
            0xc123u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, class_name, 0xffffffffu))
        goto done;
    guest_class = (uint32_t)mvdm_softpc_wow_page_domain_publish_named_class(
        0xc123u, 0x0042u, 0x00000002u, 0x11223344u, 0x55667788u,
        0x00004321u, 0x10000000u, 0x0000f00du, 8u, 0u,
        class_name, sizeof(class_name));
    class_name[0] = 'X'; /* Call-local source must no longer own guest bytes. */
    stage = "guest-class-fields";
    {
        ULONG client = guest_class - c_sas_dw_at(teb + 0x60u);
        /* Independent XP CLS ABI checks, including adjacent WORD fields and
         * the WC suffix after the zero-length class-extra region. */
        if (!guest_class || c_sas_dw_at(client + 4u) != 0xc123c123u ||
                (c_sas_dw_at(client + 8u) & 0xffffu) != 0x0042u ||
                c_sas_dw_at(client + 20u) != 0x00024321u ||
                c_sas_dw_at(client + 92u) != 0x11223344u ||
                c_sas_dw_at(client + 96u) != 0x55667788u ||
                c_sas_dw_at(client + 48u) != 0x10000000u ||
                c_sas_dw_at(client + 52u) != 0x0000f00du ||
                c_sas_dw_at(client + 56u) != 0u ||
                c_sas_dw_at(client + 60u) != 8u ||
                c_sas_dw_at(client + 64u) != 0u ||
                c_sas_dw_at(client + 84u) != guest_class + 100u)
            goto guest_window_failure;
    }
    stage = "guest-window-binding";
    if (!mvdm_softpc_wow_page_domain_publish_handle(2u, 0x2345u, 1u, 3u,
            0u, guest_class, NULL) ||
        c_sas_dw_at(handles + 32u + 8u) != 0x23450301u ||
        c_sas_dw_at(c_sas_dw_at(handles + 32u) - c_sas_dw_at(teb + 0x60u)) !=
            0x23450002u ||
        c_sas_dw_at(c_sas_dw_at(handles + 32u) - c_sas_dw_at(teb + 0x60u) +
            100u) != guest_class) {
        goto guest_window_failure;
    }
    /* Original HMValidateHandle rebases only pointers inside pDeskInfo's
     * server interval. Unconditionally subtracting delta above hid a broken
     * general (non-callback-cache) USER16 lookup. */
    stage = "guest-class-name-rebase";
    {
        uint32_t window = c_sas_dw_at(handles + 32u) - c_sas_dw_at(teb + 0x60u);
        uint32_t self = c_sas_dw_at(window + 16u);
        /* Original-layout pointer rebasing, not an assumed delta
         * subtraction: WND.pcls-self+WND, then CLS.name-self+WND.
         * This is a projection check, not execution of USER16 exports. */
        uint32_t cls = c_sas_dw_at(window + 100u) - self + window;
        uint32_t name = c_sas_dw_at(cls + 84u) - self + window;
        char copied[sizeof(class_name)];
        if (name != cls + 100u) goto guest_window_failure;
        c_sas_loads(name, (uint8_t *)copied, sizeof(copied));
        if (memcmp(copied, "S2 Class Name", sizeof(copied))) goto guest_window_failure;
        fprintf(stderr, "WOW_CLASS_NAME_CCPU copied=1 rebase=1 bytes=%u\n",
            (unsigned)sizeof(copied));
    }
    stage = "guest-window-desktop-membership";
    {
        uint32_t desktop = c_sas_dw_at(teb + 0x5cu);
        uint32_t server_window = c_sas_dw_at(handles + 32u);
        if (server_window < c_sas_dw_at(desktop) ||
                server_window + 160u > c_sas_dw_at(desktop + 4u) ||
                guest_class < c_sas_dw_at(desktop) ||
                guest_class + 100u > c_sas_dw_at(desktop + 4u))
            goto guest_window_failure;
        /* Execute the original range-conditioned rebase, with no callback
         * cache. The returned WND must be readable by the CCPU SAS path. */
        if (server_window >= c_sas_dw_at(desktop) &&
                server_window < c_sas_dw_at(desktop + 4u))
            server_window -= c_sas_dw_at(teb + 0x60u);
        if (c_sas_dw_at(server_window) != 0x23450002u)
            goto guest_window_failure;
    }
    stage = verify_menu_external_edge(teb, handles);
    if (stage) goto done;
    stage = verify_window_link_lifetime(teb, handles);
    if (stage) goto done;
    stage = verify_retained_window_class();
    if (stage) goto done;
    stage = verify_menu_graph_lifetime(teb, handles);
    if (stage) goto done;
    stage = "guest-window-retirement";
    if (!mvdm_softpc_wow_page_domain_retire_handle(2u, NULL) ||
        !mvdm_softpc_wow_page_domain_retire_class(guest_class) ||
        mvdm_softpc_wow_page_domain_retire_class(guest_class) ||
        c_sas_dw_at(handles + 32u) != 3u ||
        c_sas_dw_at(handles + 32u + 4u) != 0u ||
        c_sas_dw_at(handles + 32u + 8u) != 0x00010000u) {
guest_window_failure:
        uint32_t client_class = guest_class ?
            guest_class - c_sas_dw_at(teb + 0x60u) : 0u;
        uint32_t guest_window = c_sas_dw_at(handles + 32u) ?
            c_sas_dw_at(handles + 32u) - c_sas_dw_at(teb + 0x60u) : 0u;

        fprintf(stderr,
            "CLS_WND guest=%08lx client=%08lx atom=%08lx fnid=%08lx flags=%08lx wow0=%08lx wow1=%08lx task=%08lx style=%08lx proc=%08lx extra=%08lx module=%08lx wnd=%08lx pcls=%08lx entry=%08lx\n",
            (unsigned long)guest_class, (unsigned long)client_class,
            (unsigned long)LOWORD(c_sas_dw_at(client_class + 4u)),
            (unsigned long)LOWORD(c_sas_dw_at(client_class + 8u)),
            (unsigned long)HIWORD(c_sas_dw_at(client_class + 20u)),
            (unsigned long)c_sas_dw_at(client_class + 92u),
            (unsigned long)c_sas_dw_at(client_class + 96u),
            (unsigned long)LOWORD(c_sas_dw_at(client_class + 20u)),
            (unsigned long)c_sas_dw_at(client_class + 48u),
            (unsigned long)c_sas_dw_at(client_class + 52u),
            (unsigned long)c_sas_dw_at(client_class + 60u),
            (unsigned long)c_sas_dw_at(client_class + 64u),
            (unsigned long)guest_window,
            (unsigned long)c_sas_dw_at(guest_window + 100u),
            (unsigned long)c_sas_dw_at(handles + 32u + 8u));
        goto done;
    }
    stage = "native-menu-entry-publication";
    menu_process.objects = &object_table;
    if (!verify_native_menu_entry(&menu_process, handles,
            c_sas_dw_at(teb + 0x60u))) goto done;
    stage = "native-menu-graph-enrollment";
    native_root = CreateMenu();
    native_submenu = CreatePopupMenu();
    if (!native_root || !native_submenu ||
            !wow_menu_client_register_created(&menu_process, 0x4321u, native_root) ||
            !wow_menu_client_register_created(&menu_process, 0x4321u, native_submenu) ||
            !AppendMenuA(native_submenu, MF_STRING | MF_CHECKED, 71u, "Leaf") ||
            !AppendMenuA(native_root, MF_POPUP, (UINT_PTR)native_submenu, "Root") ||
            !wow_menu_client_publish_tree(&menu_process, native_root))
        goto done;
    {
        ULONG delta = c_sas_dw_at(teb + 0x60u);
        ULONG root_client = c_sas_dw_at(handles + LOWORD(native_root) * 16u) - delta;
        ULONG sub_client = c_sas_dw_at(handles + LOWORD(native_submenu) * 16u) - delta;
        ULONG sub_items = c_sas_dw_at(sub_client + 52u) - delta;
        if (object_table.entries[LOWORD(native_root)].bType != TYPE_MENU ||
                object_table.entries[LOWORD(native_root)].pOwner != &menu_process ||
                c_sas_dw_at(root_client + 32u) != 1u ||
                c_sas_dw_at(sub_client + 32u) != 1u ||
                c_sas_dw_at(sub_items + 8u) != 71u ||
                !(c_sas_dw_at(sub_items + 4u) & MF_CHECKED) ||
                wow_menu_client_full_handle(&object_table,
                    (HMENU)(LONG_PTR)(SHORT)LOWORD(native_submenu)) != native_submenu)
            goto done;
        stage = "native-menu-mutation";
        if (CheckMenuItem(native_submenu, 71u, MF_BYCOMMAND | MF_UNCHECKED) == (DWORD)-1 ||
                !wow_menu_client_publish_tree(&menu_process, native_root))
            goto done;
        sub_items = c_sas_dw_at(sub_client + 52u) - delta;
        if ((c_sas_dw_at(sub_items + 4u) & MF_CHECKED) ||
                c_sas_dw_at(sub_client + 8u) != 0x4321u) goto done;
        stage = "native-menu-remove-retains-submenu";
        if (!RemoveMenu(native_root, 0, MF_BYPOSITION) ||
                !wow_menu_client_publish_tree(&menu_process, native_root) ||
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
                !wow_menu_client_publish_tree(&menu_process, native_root) ||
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
        wow_cleanup_desktop_info deskinfo = {0};
        wow_cleanup_shared cleanup_shared = {0};
        wow_cleanup_context cleanup = {0};
        menu_process.classes = &classes;
        thread.ppi = &menu_process;
        thread.ptdb = &task;
        task.hTaskWow = 0x4321u;
        thread.rpdesk = &desktop;
        desktop.pDeskInfo = &deskinfo;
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
                !wow_menu_client_publish_tree(&menu_process, native_submenu) ||
                wow_menu_client_forget_borrowed(&menu_process) ||
                GetLastError() != ERROR_BUSY ||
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
                !wow_menu_client_publish_tree(&menu_process, native_root) ||
                object_table.entries[LOWORD(native_root)].pOwner ||
                object_table.entries[LOWORD(native_submenu)].pOwner ||
                wow_menu_client_register_created(&menu_process, 0x4321u, native_root) ||
                GetLastError() != ERROR_ALREADY_EXISTS ||
                !wow_user_cleanup_bound(NULL, 0x4321u, &cleanup) ||
                !IsMenu(native_root) || !IsMenu(native_submenu) ||
                !wow_menu_client_forget_borrowed(&menu_process) ||
                object_table.entries[LOWORD(native_root)].bType != TYPE_FREE ||
                object_table.entries[LOWORD(native_submenu)].bType != TYPE_FREE ||
                !IsMenu(native_root) || !IsMenu(native_submenu) ||
                !DestroyMenu(native_root)) goto done;
        native_root = native_submenu = NULL;
        fprintf(stderr, "WOW_MENU_OBSERVATION_CCPU unowned=1 cleanup_skips=1 native_survives=1 released=1\n");
        menu_process.classes = NULL;
    }
    stage = "live-window-geometry";
    geometry_window = CreateWindowExA(0, "STATIC", "S2 geometry fixture",
        WS_OVERLAPPEDWINDOW, 120, 140, 280, 190, NULL, NULL,
        GetModuleHandle(NULL), NULL);
    if (!geometry_window || !mvdm_softpc_wow_page_domain_publish_handle(
            LOWORD(geometry_window), HIWORD(geometry_window), 1u, 0u,
            (ULONG)(ULONG_PTR)geometry_window, 0u, NULL)) goto done;
    stage = "child-control-id-publication";
    id_window = CreateWindowExA(0, "STATIC", "S2 control ID fixture",
        WS_CHILD, 0, 0, 20, 20, geometry_window, (HMENU)(ULONG_PTR)0x8123u,
        GetModuleHandle(NULL), NULL);
    if (!id_window || !mvdm_softpc_wow_page_domain_publish_handle(
            LOWORD(id_window), HIWORD(id_window), 1u, 0u,
            (ULONG)(ULONG_PTR)id_window, 0u, NULL)) goto done;
    {
        ULONG projection = c_sas_dw_at(handles + LOWORD(id_window) * 16u)
            - c_sas_dw_at(teb + 0x60u);
        ULONG parent_projection = c_sas_dw_at(
            handles + LOWORD(geometry_window) * 16u) - c_sas_dw_at(teb + 0x60u);
        ULONG saved[2];
        if (c_sas_dw_at(projection + 120u) != 0x8123u ||
                mvdm_softpc_wow_page_domain_window_menu((ULONG)(ULONG_PTR)id_window, 0u) ||
                c_sas_dw_at(parent_projection + 120u) != 0u) goto done;
        /* Control IDs are DWORD data: neither server relocation nor handle
         * alias conversion applies, including zero and high-bit values. */
        SetWindowLongA(id_window, GWL_ID, (LONG)0xfedcba98u);
        if (!mvdm_softpc_wow_page_domain_callback_window(
                (ULONG)(ULONG_PTR)id_window, saved) ||
                c_sas_dw_at(projection + 120u) != 0xfedcba98u ||
                !mvdm_softpc_wow_page_domain_restore_callback(saved)) goto done;
        SetWindowLongA(id_window, GWL_ID, 0);
        if (!mvdm_softpc_wow_page_domain_refresh_window(
                (ULONG)(ULONG_PTR)id_window) ||
                c_sas_dw_at(projection + 120u) != 0u ||
                !mvdm_softpc_wow_page_domain_retire_handle(
                    LOWORD(id_window), NULL)) goto done;
    }
    if (!DestroyWindow(id_window)) goto done;
    id_window = NULL;
    stage = "live-window-geometry";
    {
        WINDOWINFO info = { sizeof(info) };
        ULONG projection = c_sas_dw_at(handles + LOWORD(geometry_window) * 16u)
            - c_sas_dw_at(teb + 0x60u);
        unsigned iteration, coordinate;
        for (iteration = 0; iteration < 2; ++iteration) {
            if (iteration && (!SetWindowPos(geometry_window, NULL,
                    230, 260, 330, 240, SWP_NOZORDER | SWP_NOACTIVATE) ||
                    !mvdm_softpc_wow_page_domain_refresh_window(
                        (ULONG)(ULONG_PTR)geometry_window))) goto done;
            if (!GetWindowInfo(geometry_window, &info)) goto done;
            for (coordinate = 0; coordinate < 4u; ++coordinate) {
                if (c_sas_dw_at(projection + 64u + coordinate * 4u) !=
                        (ULONG)(&info.rcWindow.left)[coordinate] ||
                    c_sas_dw_at(projection + 80u + coordinate * 4u) !=
                        (ULONG)(&info.rcClient.left)[coordinate]) goto done;
            }
            if (c_sas_dw_at(projection + 28u) != info.dwExStyle ||
                c_sas_dw_at(projection + 32u) != info.dwStyle) goto done;
        }
        if (mvdm_softpc_wow_page_domain_refresh_window(
                (ULONG)(ULONG_PTR)geometry_window ^ 0x10000u) ||
            !mvdm_softpc_wow_page_domain_retire_handle(LOWORD(geometry_window), NULL) ||
            mvdm_softpc_wow_page_domain_refresh_window(
                (ULONG)(ULONG_PTR)geometry_window)) goto done;
    }
    stage = "window-publication-lifecycle";
    {
    WORD index = LOWORD(geometry_window);
    ULONG expected_last = object_table.last_handle > index ? object_table.last_handle : index;
    ULONG entry = handles + index * 16u;
    ULONG retained_backing = 0u;
    ULONG outer_callback[2], inner_callback[2];
    ULONG desktop = c_sas_dw_at(teb + 0x5cu);
    ULONG desktop_base, desktop_limit;
    if (!wow_user_window_publish(&object_table,
            geometry_window,
            &object_storage,
            (struct wow_task_order_thread *)&thread_storage) ||
        object_table.entries[index].phead != &object_storage ||
        object_table.entries[index].pOwner != &thread_storage ||
        object_table.entries[index].bType != 1u ||
        object_table.entries[index].wUniq != HIWORD(geometry_window) ||
        wow_user_window_full_handle(&object_table, index) != geometry_window ||
        wow_user_window_guest_handle(&object_table, geometry_window) !=
            (HWND)(ULONG_PTR)index ||
        wow_user_window_guest_handle(&object_table,
            (HWND)((ULONG_PTR)geometry_window ^ 0x10000u)) != NULL ||
        object_table.last_handle != expected_last ||
        c_sas_dw_at(entry + 8u) != ((ULONG)HIWORD(geometry_window) << 16 | 1u) ||
        !mvdm_softpc_wow_page_domain_callback_window(
            (ULONG)(ULONG_PTR)geometry_window, outer_callback) ||
        !wow_user_window_retire(&object_table,
            geometry_window, &object_storage, &retained_backing) ||
        wow_user_window_full_handle(&object_table, index) != NULL ||
        wow_user_window_guest_handle(&object_table, geometry_window) != NULL ||
        c_sas_dw_at(entry) != (ULONG)index + 1u ||
        c_sas_dw_at(entry + 8u) != 0x00010000u) goto done;
    stage = "retired-window-borrow";
    if (!retained_backing || c_sas_dw_at(retained_backing) !=
            (ULONG)(ULONG_PTR)geometry_window ||
        !verify_callback_borrow(geometry_window, retained_backing) ||
        !verify_callback_borrow(NULL, 0) ||
        c_sas_dw_at(teb + 0x6cu) != (ULONG)(ULONG_PTR)geometry_window ||
        c_sas_dw_at(teb + 0x70u) != retained_backing ||
        !wow_user_window_publish(&object_table, geometry_window,
            &object_storage, (struct wow_task_order_thread *)&thread_storage) ||
        c_sas_dw_at(entry) - c_sas_dw_at(teb + 0x60u) == retained_backing ||
        !mvdm_softpc_wow_page_domain_callback_window(
            (ULONG)(ULONG_PTR)geometry_window, inner_callback) ||
        c_sas_dw_at(teb + 0x70u) == retained_backing ||
        !verify_callback_borrow(geometry_window, c_sas_dw_at(teb + 0x70u)) ||
        !mvdm_softpc_wow_page_domain_restore_callback(inner_callback) ||
        c_sas_dw_at(teb + 0x70u) != retained_backing ||
        !verify_client_context_projection(teb, geometry_window, retained_backing) ||
        !verify_callback_borrow(geometry_window, retained_backing) ||
        !wow_user_window_retire(&object_table, geometry_window,
            &object_storage, NULL) ||
        c_sas_dw_at(retained_backing) != (ULONG)(ULONG_PTR)geometry_window ||
        !mvdm_softpc_wow_page_domain_restore_callback(outer_callback) ||
        c_sas_dw_at(teb + 0x6cu) != 0u || c_sas_dw_at(teb + 0x70u) != 0u ||
        !verify_callback_borrow(geometry_window, 0) ||
        !mvdm_softpc_wow_page_domain_release_retained_window(retained_backing)) goto done;
    stage = "dead-window-publication-rejection";
    desktop_base = c_sas_dw_at(desktop);
    desktop_limit = c_sas_dw_at(desktop + 4u);
    if (c_sas_dw_at(teb + 0x5cu) != desktop ||
        c_sas_dw_at(entry) >= desktop_base) goto done;
    if (!DestroyWindow(geometry_window)) goto done;
    if (wow_user_window_publish(&object_table, geometry_window,
            &object_storage, (struct wow_task_order_thread *)&thread_storage) ||
        object_table.entries[index].bType != TYPE_FREE ||
        object_table.entries[index].phead != NULL ||
        object_table.windows[index] != NULL ||
        c_sas_dw_at(entry) != (ULONG)index + 1u ||
        c_sas_dw_at(entry + 8u) != 0x00010000u ||
        c_sas_dw_at(desktop) != desktop_base ||
        c_sas_dw_at(desktop + 4u) != desktop_limit) goto done;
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
    stage = "native-class-projection";
    if (!verify_native_class_projection(teb)) goto done;
    stage = "production-window-borrow";
    if (!verify_callback_scope(teb)) goto done;
#ifdef WOW_GRAPH_SNAPSHOT_FIXTURE
    stage = "whole-graph-snapshot";
    verify_graph_snapshot_commit(teb);
    verify_menu_refresh_dead_enrollment();
    verify_local_observation_commit();
    verify_native_slot_reuse();
    verify_external_observation_churn(FALSE);
    verify_external_observation_churn(TRUE);
    verify_terminal_failure("--post-native-failure", "WOW_POST_NATIVE_FAILURE_CCPU");
    verify_terminal_failure("--native-entry-failure", "WOW_NATIVE_ENTRY_FAILURE_CCPU");
    verify_terminal_failure("--callback-owner-failure", "WOW_CALLBACK_OWNER_FAILURE_CCPU");
    verify_terminal_failure("--callback-borrow-failure", "WOW_CALLBACK_BORROW_FAILURE_CCPU");
    verify_terminal_failure("--window-cache-failure", "WOW_WINDOW_CACHE_FAILURE_CCPU");
    verify_terminal_failure("--dialog-cache-failure", "WOW_DIALOG_CACHE_FAILURE_CCPU");
    verify_class_retirement_failure();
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
        teb <= handles || (low & 0xffffu) != 0x0fffu ||
        (high & 0x00ffff00u) != 0x0000f200u ||
        c_sas_dw_at(teb + 0x18u) != teb ||
        c_sas_dw_at(teb + 0x44u) != 0u || c_sas_dw_at(teb + 0x50u) != 0u ||
        c_sas_dw_at(teb + 0x5cu) == 0u || c_sas_dw_at(teb + 0x60u) == 0u ||
        c_sas_dw_at(teb + 0x6cu) != 0u || c_sas_dw_at(teb + 0x70u) != 0u) goto done;
    stage = "expected-windows-version";
    if (!mvdm_softpc_wow_page_domain_set_expected_windows_version(0x0000030au) ||
        c_sas_dw_at(teb + 0x50u) != 0x0000030au ||
        !mvdm_softpc_wow_page_domain_set_expected_windows_version(0u) ||
        c_sas_dw_at(teb + 0x50u) != 0u) goto done;
    stage = "shared-cursor-publication";
    if (!mvdm_softpc_wow_page_domain_publish_cursor(319, 199) ||
        c_sas_dw_at(server_info + 0x304u) != 319u ||
        c_sas_dw_at(server_info + 0x308u) != 199u) goto done;
    stage = "call-server-flag";
    csr_flag = (uint32_t)mvdm_softpc_wow_page_domain_guest_csr_flag();
    if (csr_flag != teb + 4096u || c_sas_dw_at(csr_flag) != 0u ||
        !xtrn2phy(csr_flag, PG_U | PG_W, &second_physical)) goto done;
    phy_w32(second_physical, 1u);
    if (c_sas_dw_at(csr_flag) != 1u) goto done;
    phy_w32(second_physical, 0u);
    if (c_sas_dw_at(csr_flag) != 0u) goto done;
    stage = "client-desktop-publication";
    if (VdmAllocateVirtualMemory(&client_view, 4096u, TRUE) < 0) goto done;
    c_sas_fills(client_view, 0u, 4096u);
    /* Serialized fixture data only: reproduce the original consumer's
     * relocation chain without inventing a production desktop owner. */
    phy_w32(client_view + 8u, client_view + 128u + 0x80000000u);
    phy_w32(client_view + 128u, 0x12340002u);
    phy_w32(teb + 0x6cu, 0x11112222u);
    phy_w32(teb + 0x70u, 0x33334444u);
    if (!mvdm_softpc_wow_page_domain_set_client_desktop(client_view, 0x80000000u) ||
        c_sas_dw_at(teb + 0x5cu) != client_view ||
        c_sas_dw_at(teb + 0x60u) != 0x80000000u ||
        c_sas_dw_at(teb + 0x6cu) || c_sas_dw_at(teb + 0x70u) ||
        c_sas_dw_at(c_sas_dw_at(c_sas_dw_at(teb + 0x5cu) + 8u) -
            c_sas_dw_at(teb + 0x60u)) != 0x12340002u) goto done;
    stage = "client-desktop-null-rejection";
    if (mvdm_softpc_wow_page_domain_set_client_desktop(0u, 0u) ||
        c_sas_dw_at(teb + 0x5cu) != client_view) goto done;
    stage = "client-desktop-zero-delta-rejection";
    if (mvdm_softpc_wow_page_domain_set_client_desktop(client_view, 0u) ||
        c_sas_dw_at(teb + 0x5cu) != client_view ||
        c_sas_dw_at(teb + 0x60u) != 0x80000000u) goto done;
    stage = "client-desktop-wrong-address-space";
    saved_cr3 = c_getCR3();
    c_setCR3(dosx_gdt);
    if (mvdm_softpc_wow_page_domain_set_client_desktop(client_view, 0u) ||
        mvdm_softpc_wow_page_domain_clear_client_desktop()) {
        c_setCR3(saved_cr3);
        goto done;
    }
    c_setCR3(saved_cr3);
    if (c_sas_dw_at(teb + 0x5cu) != client_view ||
        c_sas_dw_at(teb + 0x60u) != 0x80000000u) goto done;
    stage = "client-desktop-withdrawal";
    if (!mvdm_softpc_wow_page_domain_clear_client_desktop() ||
        !mvdm_softpc_wow_page_domain_clear_client_desktop() ||
        mvdm_softpc_wow_page_domain_client_desktop_ready() ||
        c_sas_dw_at(teb + 0x5cu) || c_sas_dw_at(teb + 0x60u) ||
        c_sas_dw_at(teb + 0x6cu) || c_sas_dw_at(teb + 0x70u)) goto done;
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
    if (mvdm_softpc_wow_page_domain_set_client_desktop(client_view, 0u) ||
        mvdm_softpc_wow_page_domain_publish_cursor(1, 1) ||
        mvdm_softpc_wow_page_domain_publish_system_color(COLOR_WINDOW,
            0x00778899u)) goto done;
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
        if (!fixture_user_window_project_graph(&shutdown_window, 1) ||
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
    if (client_view != 0u && VdmFreeVirtualMemory(client_view) < 0) passed = 0;
    if (guest_memory_started) mvdm_softpc_guest_memory_end(&owner);
    if (session_thread_current() == &owner) (void)session_thread_unbind(&owner);
    if (session_valid(&owner) && !session_dispose(&owner)) passed = 0;
#ifdef WOW_RECLAIM_FAILURE_FIXTURE
    if (!wow_fixture_class_storage_empty()) passed = 0;
    else fprintf(stderr, "CLASS_STORAGE_TEARDOWN empty=1\n");
#endif
#ifdef WOW_WINDOW_BORROW_FIXTURE
    if (shutdown_storage_armed && host_storage_disposals != shutdown_disposals + 1)
        passed = 0;
    if (shutdown_window && !DestroyWindow(shutdown_window)) passed = 0;
#endif
    if (mvdm_softpc_wow_page_domain_active() ||
        mvdm_softpc_wow_page_domain_guest_shared_info() != 0u ||
        mvdm_softpc_wow_page_domain_clear_client_desktop() ||
        mvdm_softpc_wow_page_domain_guest_csr_flag() != 0u) passed = 0;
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
            !wow_control_entry_bind(&fixture_control_entry_provider) ||
            !wow_edit_conversion_bind(&fixture_edit_conversion_provider) ||
            !wow_dialog_keyboard_bind(&fixture_dialog_keyboard_provider) ||
            !wow_dialog_finalization_bind(&fixture_dialog_finalization_provider) ||
            !wow_dialog_creation_bind(&fixture_dialog_creation_provider) ||
            !wow_default_messages_bind(&fixture_default_message_provider) ||
            !wow_control_state_bind(&fixture_control_state_provider) ||
            !wow_control_fnid_bind(wow_edit_set_window_fnid) ||
            !wow_control_extent_bind(wow_control_registered_extent)) return 13;
    if (!wow_profile_bind(FastGetProfileIntW) ||
            !wow_class_client_bind(&wow_fixture_class_client_provider) ||
            !wow_cleanup_bind(&wow_original_cleanup_provider) ||
            !wow_native_text_bind(wow_original_text_capture) ||
            !wow_default_window_bind(wow_original_default_window_proc) ||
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
    if (argc == 3 && !strcmp(argv[1], "--class-retirement-failure")) {
        class_failure_signal = argv[2];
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
