#include <windows.h>
#include "wow_task_entry.h"
#include "wow_user_thunk_scope.h"
#include "wow_registry_binding.h"
#include "wow_common_dialog_callback.h"
#include "wow_hook_callback.h"

union _PARM16;
BOOL WINAPI wow_original_callback_guarded(INT,union _PARM16*,DWORD,DWORD*);
BOOL WINAPI wow_original_kernel_resource_return(INT);
DWORD WINAPI wow_original_WK32ICallProc32(struct _VDMFRAME *);
ULONG WINAPI wow_original_WMM32CallProc32(struct _VDMFRAME *);
VOID WINAPI wow_original_WOWYield16(void);
VOID WINAPI wow_original_WOWDirectedYield16(WORD);
static BOOL task_live(BOOL resource)
{
    wow_user_runtime_thread *b=wow_user_runtime_current();
    if(b&&b->thread&&!b->terminal_exit&&(!b->resource_cleanup_live||resource))return TRUE;
    SetLastError(ERROR_INVALID_STATE);
    return FALSE;
}
/* A native extension runs without the execution lock. Re-enter before
   executing a Win16 callback or yield, including the task's FLATFS view. */
static BOOL run_guest(INT id,union _PARM16 *args,DWORD procedure,DWORD *result,BOOL yield,BOOL directed)
{
    if(!task_live(!yield&&wow_original_kernel_resource_return(id)))return FALSE;
    wow_user_runtime_thread *t=wow_user_runtime_current();
    BOOL enter=!t->exclusive_held,ok=TRUE;
    if(enter&&!wow_user_enter_task(t))return FALSE;
    __try{
        if(!yield)ok=wow_original_callback_guarded(id,args,procedure,result);
        else if(directed)wow_original_WOWDirectedYield16(LOWORD(procedure));
        else wow_original_WOWYield16();
    }__finally{
        if(enter&&!wow_user_runtime_leave(t))wow_user_native_call_failed("extension return",GetLastError());
    }
    return ok;
}
BOOL WINAPI CallBack16(INT id,union _PARM16 *args,DWORD procedure,DWORD *result)
{return run_guest(id,args,procedure,result,FALSE,FALSE);}
VOID WINAPI WOWYield16(void){run_guest(0,NULL,0,NULL,TRUE,FALSE);}
VOID WINAPI WOWDirectedYield16(WORD t){run_guest(0,NULL,t,NULL,TRUE,TRUE);}
static DWORD invoke(DWORD(WINAPI *body)(struct _VDMFRAME *),struct _VDMFRAME *frame)
{
    DWORD value,error=GetLastError();
    wow_user_native_call call;
    if(!task_live(FALSE)||!wow_user_native_call_begin(&call,NULL))return 0;
    __try{SetLastError(error);value=body(frame);}
    __finally{
        error=GetLastError();
        if(!wow_user_native_call_end(&call))wow_user_native_call_failed("extension",GetLastError());
        SetLastError(error);
    }
    return value;
}
DWORD WINAPI WK32ICallProc32(struct _VDMFRAME *f){return invoke(wow_original_WK32ICallProc32,f);}
ULONG WINAPI WMM32CallProc32(struct _VDMFRAME *f){return invoke(wow_original_WMM32CallProc32,f);}
LONG WINAPI WowOriginalStdHookProc(INT,LONG,LONG,INT);
void WINAPI wow_hook_capture_context(wow_hook_context *);
void WINAPI wow_hook_restore_context(const wow_hook_context *);
LONG WINAPI WU32StdHookProc(INT code,LONG p,LONG l,INT slot)
{
    wow_hook_context ctx;
    wow_hook_capture_context(&ctx);
    __try{return WowOriginalStdHookProc(code,p,l,slot);}
    __finally{wow_hook_restore_context(&ctx);}
}
LRESULT CALLBACK WK32ForegroundIdleHook(int, WPARAM, LPARAM);
HHOOK WINAPI wow_user_idle_hook_for_current(void)
{
    return SetWindowsHookExW(WH_FOREGROUNDIDLE,WK32ForegroundIdleHook,NULL,GetCurrentThreadId());
}
VOID WINAPI wow_original_thunk_capture(wow_thunk_mode *);
VOID WINAPI wow_original_thunk_restore(const wow_thunk_mode *);
VOID WINAPI wow_original_thunk_frame(struct _VDMFRAME *,wow_thunk_frame *);
UINT WINAPI WowOriginalDialogProc(HWND,UINT,WPARAM,LPARAM);
UINT WINAPI WowOriginalPrintSetupDialogProc(HWND,UINT,WPARAM,LPARAM);
UINT WINAPI WowOriginalFindReplaceDialogProc(HWND,UINT,WPARAM,LPARAM);
BOOLEAN WINAPI W32DllInitialize(PVOID,ULONG,PCONTEXT);
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID reserved)
{
    static const wow_thunk_provider thunks={wow_original_thunk_capture,wow_original_thunk_restore,wow_original_thunk_frame};
    static const wow_common_dialog_callbacks dialogs={WowOriginalDialogProc,WowOriginalPrintSetupDialogProc,WowOriginalFindReplaceDialogProc};
    if(reason==DLL_PROCESS_ATTACH&&(!wow_thunk_bind(&thunks)||!wow_common_dialog_bind(&dialogs)))return FALSE;
    BOOL ok=W32DllInitialize(h,reason,reserved);
    if(reason==DLL_PROCESS_DETACH&&!reserved)wow_registry_binding_shutdown();
    return ok;
}
