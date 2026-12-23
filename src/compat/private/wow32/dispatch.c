#include <windows.h>
#include "wow_task_entry.h"
#include "wow_user_thunk_scope.h"
#include "wow_common_dialog_callback.h"
#include "wow_registry_binding.h"
#include "compat/wow32/native_return.h"

union _PARM16;
BOOL WINAPI wow_original_callback_guarded(INT,union _PARM16 *,DWORD,PDWORD);
BOOL WINAPI wow_original_kernel_resource_return(INT);
VOID WINAPI wow_original_WOWYield16(void);
VOID WINAPI wow_original_WOWDirectedYield16(WORD);
DWORD WINAPI wow_original_WK32ICallProc32(struct _VDMFRAME *);
ULONG WINAPI wow_original_WMM32CallProc32(struct _VDMFRAME *);

static wow_user_runtime_thread *running(BOOL resource) {
    wow_user_runtime_thread *t = wow_user_runtime_current();
    if (!t || t->terminal_exit || !t->thread || (t->resource_cleanup_live && !resource)) {
        SetLastError(ERROR_INVALID_STATE);
        return NULL;
    }
    return t;
}
enum route { Callback, YieldAny, YieldOne };
static BOOL dispatch16(enum route action,INT id,union _PARM16 *params,DWORD target,PDWORD out) {
    wow_user_runtime_thread *t = running(action == Callback && wow_original_kernel_resource_return(id));
    if (!t) return FALSE;
    BOOL acquired = !t->exclusive_held;
    if (acquired && !wow_user_enter_task(t)) return FALSE;
    __try {
        if (action == Callback) return wow_original_callback_guarded(id,params,target,out);
        if (action == YieldAny) wow_original_WOWYield16();
        else wow_original_WOWDirectedYield16(LOWORD(target));
        return TRUE;
    } __finally {
        if (acquired && !wow_user_runtime_leave(t)) wow_user_native_call_failed("extension return",GetLastError());
    }
}
BOOL WINAPI CallBack16(INT id,union _PARM16 *params,DWORD target,PDWORD out) {
    return dispatch16(Callback,id,params,target,out);
}
VOID WINAPI WOWDirectedYield16(WORD task) { dispatch16(YieldOne,0,NULL,task,NULL); }
VOID WINAPI WOWYield16(void) { dispatch16(YieldAny,0,NULL,0,NULL); }

DWORD WINAPI WK32ICallProc32(struct _VDMFRAME *args) {
    if (!running(FALSE)) return 0;
    WOW_NATIVE_RETURN(wow_original_WK32ICallProc32(args),return 0,"extension")
}
ULONG WINAPI WMM32CallProc32(struct _VDMFRAME *args) {
    if (!running(FALSE)) return 0;
    WOW_NATIVE_RETURN(wow_original_WMM32CallProc32(args),return 0,"extension")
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
        static const wow_common_dialog_callbacks hooks = {
            WowOriginalDialogProc,WowOriginalPrintSetupDialogProc,WowOriginalFindReplaceDialogProc};
        static const wow_thunk_provider api = {
            wow_original_thunk_capture,wow_original_thunk_restore,wow_original_thunk_frame};
        if (!wow_thunk_bind(&api) || !wow_common_dialog_bind(&hooks)) return FALSE;
    }
    BOOL ok=W32DllInitialize(h,reason,reserved);
    if (!reserved && reason == DLL_PROCESS_DETACH) wow_registry_binding_shutdown();
    return ok;
}
