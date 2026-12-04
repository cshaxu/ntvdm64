#ifndef WOW_ORIGINAL_ENTRY_POINTS_H
#define WOW_ORIGINAL_ENTRY_POINTS_H
/* Original implementation entries consumed by outer DLL/test composition.
 * No registration state or provider initialization belongs in this header. */
#include "wow_original_window_access.h"
#include "wow_original_thunk.h"
#include "compat/include/wow_hook_callback.h"
#include "compat/include/wow_button_lifetime.h"
#include "compat/include/wow_native_text_descriptor.h"
#include "compat/include/wow_cleanup_bindings.h"
#include "compat/include/wow_bitmap_bindings.h"
#include "compat/include/wow_registry_binding.h"
#include "compat/include/wow_class_query_bindings.h"
#include "compat/include/wow_edit_state_bindings.h"
#include "compat/include/wow_menu_resource_bindings.h"

union _PARM16;
struct _DLG;

DWORD WINAPI xxxSetWindowLong(struct tagWND *, int, DWORD, BOOL);
DWORD WINAPI _GetWindowLong(struct tagWND *, int, BOOL);
LONG WINAPI _SetWindowLong(HWND, int, LONG, BOOL);
VOID WINAPI FreeDDEData(HANDLE, BOOL, BOOL);
BOOL WINAPI wow_original_kernel_resource_return(INT);
BOOL WINAPI wow_original_callback_guarded(INT, union _PARM16 *, DWORD, DWORD *);
DWORD WINAPI wow_original_WK32ICallProc32(struct _VDMFRAME *);
ULONG WINAPI wow_original_WMM32CallProc32(struct _VDMFRAME *);
VOID WINAPI wow_original_WOWYield16(void);
VOID WINAPI wow_original_WOWDirectedYield16(WORD);
BOOL WINAPI wow_original_task_cleanup_uninitialized(DWORD);
VOID WINAPI wow_original_task_retire_async(void);
VOID WINAPI WowOriginalFreeTask(PVOID);
ATOM WINAPI wow_original_register_class(WNDCLASSA *, DWORD *);
BOOL WINAPI wow_original_unregister_class(LPCSTR, HINSTANCE);
BOOL WINAPI wow_original_get_class_info(HINSTANCE, LPCSTR, WNDCLASSA *);
PVOID WINAPI wow_original_button_data(struct tagWND *);
const wow_button_resource_provider *WINAPI wow_original_button_resources(void);
VOID WINAPI FreeLookasideEntry(PLOOKASIDE, PVOID);
UINT WINAPI wow_original_task_profile(UINT, LPCWSTR, LPCWSTR, LPWSTR, DWORD);
LONG WINAPI wow_original_default_window_proc(struct tagWND *, UINT, WPARAM, LPARAM, DWORD);
HBITMAP WINAPI WOWLoadBitmapA(HINSTANCE, LPCSTR, LPBYTE, DWORD);
void WINAPI wow_original_text_capture(wow_native_text_descriptor *, const struct _LARGE_STRING *);
INT WINAPI GetStdClassNumber(LPSTR);
LPCSTR WINAPI wow_original_class_name(UINT);
ATOM WINAPI wow_original_class_atom(UINT);
BOOL WINAPI wow_original_class_capture(LPCSTR, struct _UNICODE_STRING *);
BOOL WINAPI wow_original_idle_registered(DWORD);
BOOL WINAPI wow_original_separate_launch(void);
LRESULT CALLBACK WowOriginalForegroundIdleHook(int, WPARAM, LPARAM);
void WINAPI wow_hook_capture_context(wow_hook_context *);
void WINAPI wow_hook_restore_context(const wow_hook_context *);
BOOL WINAPI wow_hook_query_type(INT, INT *);
LONG WINAPI WowOriginalStdHookProc(INT, LONG, LONG, INT);
UINT WINAPI WowOriginalDialogProc(HWND, UINT, WPARAM, LPARAM);
UINT WINAPI WowOriginalPrintSetupDialogProc(HWND, UINT, WPARAM, LPARAM);
UINT WINAPI WowOriginalFindReplaceDialogProc(HWND, UINT, WPARAM, LPARAM);
extern unsigned char __stdcall W32DllInitialize(void *, unsigned long, void *);
HBRUSH WINAPI xxxGetControlBrush(struct tagWND *, HDC, UINT);
HGLOBAL WINAPI ConvertObjDescriptor(HANDLE, UINT);
LONG WINAPI ComboBoxWndProcA(HWND, UINT, WPARAM, LPARAM);
LONG WINAPI ComboBoxWndProcW(HWND, UINT, WPARAM, LPARAM);
LONG WINAPI ListBoxWndProcA(HWND, UINT, WPARAM, LPARAM);
LONG WINAPI ListBoxWndProcW(HWND, UINT, WPARAM, LPARAM);
LONG WINAPI ComboListBoxWndProcA(HWND, UINT, WPARAM, LPARAM);
LONG WINAPI ComboListBoxWndProcW(HWND, UINT, WPARAM, LPARAM);
LONG WINAPI ButtonWndProcA(HWND, UINT, WPARAM, LPARAM);
LONG WINAPI ButtonWndProcW(HWND, UINT, WPARAM, LPARAM);
VOID WINAPI xxxLBoxCaretBlinker(HWND, UINT, UINT_PTR, DWORD);
LONG WINAPI EditWndProcA(HWND, UINT, WPARAM, LONG);
LONG WINAPI EditWndProcW(HWND, UINT, WPARAM, LONG);
BOOL WINAPI wow_original_list_caret_ready(struct tagWND *);
BOOL WINAPI wow_original_combo_info(HWND, struct tagWND *, PCOMBOBOXINFO, BOOL *);
BOOL WINAPI wow_original_finalize_control(HWND);
BOOL WINAPI wow_original_IsDialogMessageA(HWND, LPMSG);
BOOL WINAPI wow_original_IsDialogMessageW(HWND, LPMSG);
LONG WINAPI DefDlgProcWorker(struct tagWND *, UINT, WPARAM, LPARAM, DWORD);
BOOL WINAPI wow_original_EndDialog(HWND, int);
BOOL WINAPI wow_original_dialog_owned(struct tagWND *);
BOOL WINAPI wow_original_dialog_finalize(struct tagWND *, LONG (WINAPI *)(struct tagWND *, UINT, WPARAM, LPARAM, DWORD));
BOOL WINAPI wow_original_dialog_set_pointer(struct tagWND *, struct _DLG *);
HWND WINAPI InternalCreateDialog(HANDLE, LPDLGTEMPLATE, DWORD, HWND, DLGPROC, LONG, UINT);
int WINAPI wow_original_DialogBoxIndirectParamAorW(HINSTANCE, LPCDLGTEMPLATEW, HWND, DLGPROC, LPARAM, UINT);
void WINAPI SetWindowState(struct tagWND *, UINT);
void WINAPI ClearWindowState(struct tagWND *, UINT);
void WINAPI wow_original_change_compat_state(struct tagWND *, BOOL);
BOOL WINAPI wow_original_DrawStateW(HDC, HBRUSH, DRAWSTATEPROC, LPARAM, WPARAM, int, int, int, int, UINT);
extern const wow_cleanup_provider wow_original_cleanup_provider;
extern CRITICAL_SECTION gcsLookaside;
#endif
