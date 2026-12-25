#include <windows.h>
#include "wow_task_entry_interface.h"
#include "../include/wow_user_thunk_scope.h"
#include "wow_common_dialog_callback_interface.h"
#include "wow_registry_binding_interface.h"
#include "compat/wow/native_return_interface.h"

union _PARM16;
BOOL WINAPI wow_original_callback_guarded(INT,union _PARM16 *,DWORD,PDWORD);
BOOL WINAPI wow_original_kernel_resource_return(INT);
VOID WINAPI wow_original_WOWYield16(void);
VOID WINAPI wow_original_WOWDirectedYield16(WORD);
DWORD WINAPI wow_original_WK32ICallProc32(struct _VDMFRAME *);
ULONG WINAPI wow_original_WMM32CallProc32(struct _VDMFRAME *);

static compat_wow_user_runtime_thread *compat_wow_running(BOOL resource) {
    compat_wow_user_runtime_thread *t = wow_user_runtime_current();
    if (!t || t->terminal_exit || !t->thread || (t->resource_cleanup_live && !resource)) {
        SetLastError(ERROR_INVALID_STATE);
        return NULL;
    }
    return t;
}
enum compat_wow_route_kind { COMPAT_WOW_CALLBACK, COMPAT_WOW_YIELD_ANY, COMPAT_WOW_YIELD_ONE };
static BOOL compat_wow_dispatch16(enum compat_wow_route_kind action,INT id,union _PARM16 *params,DWORD target,PDWORD out) {
    compat_wow_user_runtime_thread *t = compat_wow_running(action == COMPAT_WOW_CALLBACK && wow_original_kernel_resource_return(id));
    if (!t) return FALSE;
    BOOL acquired = !t->exclusive_held;
    if (acquired && !compat_wow_user_enter_task(t)) return FALSE;
    __try {
        if (action == COMPAT_WOW_CALLBACK) return wow_original_callback_guarded(id,params,target,out);
        if (action == COMPAT_WOW_YIELD_ANY) wow_original_WOWYield16();
        else wow_original_WOWDirectedYield16(LOWORD(target));
        return TRUE;
    } __finally {
        if (acquired && !wow_user_runtime_leave(t)) compat_wow_user_native_call_failed("extension return",GetLastError());
    }
}
BOOL WINAPI CallBack16(INT id,union _PARM16 *params,DWORD target,PDWORD out) {
    return compat_wow_dispatch16(COMPAT_WOW_CALLBACK,id,params,target,out);
}
VOID WINAPI WOWDirectedYield16(WORD task) { compat_wow_dispatch16(COMPAT_WOW_YIELD_ONE,0,NULL,task,NULL); }
VOID WINAPI WOWYield16(void) { compat_wow_dispatch16(COMPAT_WOW_YIELD_ANY,0,NULL,0,NULL); }

DWORD WINAPI WK32ICallProc32(struct _VDMFRAME *args) {
    if (!compat_wow_running(FALSE)) return 0;
    COMPAT_WOW_NATIVE_RETURN(wow_original_WK32ICallProc32(args),return 0,"extension")
}
ULONG WINAPI WMM32CallProc32(struct _VDMFRAME *args) {
    if (!compat_wow_running(FALSE)) return 0;
    COMPAT_WOW_NATIVE_RETURN(wow_original_WMM32CallProc32(args),return 0,"extension")
}
VOID WINAPI wow_original_thunk_capture(wow_thunk_mode *);
VOID WINAPI wow_original_thunk_restore(const wow_thunk_mode *);
VOID WINAPI wow_original_thunk_frame(struct _VDMFRAME *,wow_thunk_frame *);
UINT WINAPI WowOriginalDialogProc(HWND,UINT,WPARAM,LPARAM);
UINT WINAPI WowOriginalPrintSetupDialogProc(HWND,UINT,WPARAM,LPARAM);
UINT WINAPI WowOriginalFindReplaceDialogProc(HWND,UINT,WPARAM,LPARAM);
BOOLEAN WINAPI W32DllInitialize(PVOID,ULONG,PCONTEXT);
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        static const compat_wow_common_dialog_callbacks hooks = {
            WowOriginalDialogProc,WowOriginalPrintSetupDialogProc,WowOriginalFindReplaceDialogProc};
        static const compat_wow_thunk_provider api = {
            wow_original_thunk_capture,wow_original_thunk_restore,wow_original_thunk_frame};
        if (!compat_wow_thunk_bind(&api) || !compat_wow_common_dialog_bind(&hooks)) return FALSE;
    }
    BOOL ok=W32DllInitialize(h,reason,reserved);
    if (!reserved && reason == DLL_PROCESS_DETACH) compat_wow_registry_binding_shutdown();
    return ok;
}
