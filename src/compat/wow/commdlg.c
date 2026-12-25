#include "wow_task_entry_interface.h"
#include "native_return_interface.h"
#include "wow_common_dialog_callback_interface.h"
#include "wow_common_dialog_calls_interface.h"
#include "wow_user_borrow_scope_interface.h"
#include <commctrl.h>

#define COMPAT_WOW_DIALOG(result,wrapper,type,api) \
    result WINAPI wrapper(type args) { COMPAT_WOW_NATIVE_RETURN(api(args),return 0,"common-dialog-return") }
COMPAT_WOW_DIALOG(BOOL,compat_wow_native_open_file,LPOPENFILENAMEA,GetOpenFileNameA)
COMPAT_WOW_DIALOG(BOOL,compat_wow_native_save_file,LPOPENFILENAMEA,GetSaveFileNameA)
COMPAT_WOW_DIALOG(BOOL,compat_wow_native_choose_color,LPCHOOSECOLORA,ChooseColorA)
COMPAT_WOW_DIALOG(BOOL,compat_wow_native_choose_font,LPCHOOSEFONTA,ChooseFontA)
COMPAT_WOW_DIALOG(BOOL,compat_wow_native_print_dialog,LPPRINTDLGA,PrintDlgA)
COMPAT_WOW_DIALOG(HWND,compat_wow_native_find_text,LPFINDREPLACEA,FindTextA)
COMPAT_WOW_DIALOG(HWND,compat_wow_native_replace_text,LPFINDREPLACEA,ReplaceTextA)
#undef COMPAT_WOW_DIALOG

/* x86 COMDLG32 provides this conversion through a private export. */
VOID WINAPI Ssync_ANSI_UNICODE_Struct_For_WOW(HWND hwnd,BOOL direction,DWORD type) {
    HMODULE dll = GetModuleHandleW(L"comdlg32.dll");
    FARPROC sync = GetProcAddress(dll,"Ssync_ANSI_UNICODE_Struct_For_WOW");
    if (!sync) compat_wow_user_native_call_failed("comdlg-sync",GetLastError());
    ((VOID (WINAPI *)(HWND,BOOL,DWORD))sync)(hwnd,direction,type);
}
static const compat_wow_common_dialog_callbacks *compat_wow_callbacks;
BOOL WINAPI compat_wow_common_dialog_bind(const compat_wow_common_dialog_callbacks *api) {
    if (api && api->setup && api->find && api->dialog) {
        PVOID old = InterlockedCompareExchangePointer((PVOID volatile *)&compat_wow_callbacks,(PVOID)api,NULL);
        if (!old || old == api) return TRUE;
        SetLastError(ERROR_ALREADY_INITIALIZED);
    } else SetLastError(ERROR_INVALID_PARAMETER);
    return FALSE;
}
static LRESULT CALLBACK compat_wow_final_message(HWND w,UINT m,WPARAM p,LPARAM l,UINT_PTR id,DWORD_PTR ref) {
    (void)id; (void)ref;
    if (m == WM_NCDESTROY) WCD32FindReplaceDialogProc(w,WM_DESTROY,0,0);
    return DefSubclassProc(w,m,p,l);
}
static UINT compat_wow_invoke_hook(HWND w,UINT msg,WPARAM wp,LPARAM lp,compat_wow_common_hook proc,BOOL modeless) {
    DWORD saved = GetLastError();
    compat_wow_user_runtime_thread *owner = wow_user_runtime_current();
    BOOL release = owner && !owner->exclusive_held;
    BOOL closing = modeless && msg == WM_DESTROY;
    if (!owner || (owner->terminal_exit && !closing) || (release && !compat_wow_user_enter_task(owner))) {
        if (closing) compat_wow_user_native_call_failed("find-destroy",ERROR_INVALID_STATE);
        return 0;
    }
    compat_wow_window_borrow frame = {0};
    __try {
        if (!compat_wow_window_words(w,&frame)) {
            if (closing) compat_wow_user_native_call_failed("find-owner",GetLastError());
            return 0;
        }
        if (closing && !RemoveWindowSubclass(w,compat_wow_final_message,0)) compat_wow_user_native_call_failed("find-unbind",GetLastError());
        if (modeless && msg == WM_INITDIALOG && !SetWindowSubclass(w,compat_wow_final_message,0,0))
            compat_wow_user_native_call_failed("find-init",GetLastError());
        SetLastError(saved);
        return proc(w,msg,wp,lp);
    } __finally {
        saved = GetLastError();
        if (frame.window) compat_wow_window_words_release(&frame);
        if (release && !wow_user_runtime_leave(owner)) compat_wow_user_native_call_failed("hook-exit",GetLastError());
        SetLastError(saved);
    }
}
UINT WINAPI WCD32DialogProc(HWND w,UINT m,WPARAM p,LPARAM l) {
    return compat_wow_callbacks ? compat_wow_invoke_hook(w,m,p,l,compat_wow_callbacks->dialog,FALSE) : 0;
}
UINT WINAPI WCD32PrintSetupDialogProc(HWND w,UINT m,WPARAM p,LPARAM l) {
    return compat_wow_callbacks ? compat_wow_invoke_hook(w,m,p,l,compat_wow_callbacks->setup,FALSE) : 0;
}
UINT WINAPI WCD32FindReplaceDialogProc(HWND w,UINT m,WPARAM p,LPARAM l) {
    return compat_wow_callbacks ? compat_wow_invoke_hook(w,m,p,l,compat_wow_callbacks->find,TRUE) : 0;
}
