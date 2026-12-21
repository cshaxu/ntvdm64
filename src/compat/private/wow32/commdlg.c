#include "wow_common_dialog_calls.h"
#include "wow_common_dialog_callback.h"
#include "wow_task_entry.h"
#include <commctrl.h>

#define DIALOG(name,fn,request,ret,save,end) \
ret WINAPI name(request p) \
{ \
    wow_user_native_call call; ret value=0; DWORD error=GetLastError(); \
    if(!wow_user_native_call_begin(&call,p?p->hwndOwner:NULL))return 0; \
    __try {SetLastError(error);value=fn(p);save;} \
    __finally { \
        error=GetLastError(); \
        if(!end(&call))wow_user_native_call_failed("common-dialog-return",GetLastError()); \
        SetLastError(error); \
    } \
    return value; \
}
#define MODAL(name,fn,type) DIALOG(name,fn,type,BOOL,(void)0,wow_user_native_call_end)
#define FIND(name,fn) DIALOG(name,fn,LPFINDREPLACEA,HWND,call.returned_window=value,wow_user_native_call_end_no_publication)
MODAL(wow_native_choose_color,ChooseColorA,LPCHOOSECOLORA)
MODAL(wow_native_choose_font,ChooseFontA,LPCHOOSEFONTA)
MODAL(wow_native_open_file,GetOpenFileNameA,LPOPENFILENAMEA)
MODAL(wow_native_save_file,GetSaveFileNameA,LPOPENFILENAMEA)
MODAL(wow_native_print_dialog,PrintDlgA,LPPRINTDLGA)
FIND(wow_native_find_text,FindTextA)
FIND(wow_native_replace_text,ReplaceTextA)
#undef DIALOG
#undef MODAL
#undef FIND

/* x86 COMDLG32 still exports this WOW conversion, absent from the SDK .lib. */
VOID WINAPI Ssync_ANSI_UNICODE_Struct_For_WOW(HWND w,BOOL direction,DWORD kind)
{
    typedef VOID (WINAPI *sync_fn)(HWND,BOOL,DWORD);
    sync_fn fn=(sync_fn)GetProcAddress(GetModuleHandleW(L"comdlg32.dll"),"Ssync_ANSI_UNICODE_Struct_For_WOW");
    if(!fn)wow_user_native_call_failed("comdlg-sync",GetLastError());
    fn(w,direction,kind);
}

PVOID WINAPI wow_window_words(HWND);
VOID WINAPI wow_window_words_release(PVOID);
static const wow_common_dialog_callbacks *callbacks;
BOOL WINAPI wow_common_dialog_bind(const wow_common_dialog_callbacks *p)
{
    if(!p || !p->dialog || !p->setup || !p->find){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    PVOID old=InterlockedCompareExchangePointer((PVOID volatile *)&callbacks,(PVOID)p,NULL);
    if(old && old!=p){SetLastError(ERROR_ALREADY_INITIALIZED);return FALSE;}
    return TRUE;
}

/* Keep the modeless 16-bit allocations tied to native HWND destruction even
   if the application replaces the common dialog hook. */
static LRESULT CALLBACK teardown(HWND w,UINT m,WPARAM p,LPARAM l,UINT_PTR id,DWORD_PTR data)
{
    if(m==WM_NCDESTROY)WCD32FindReplaceDialogProc(w,WM_DESTROY,0,0);
    return DefSubclassProc(w,m,p,l);
}
static UINT dispatch(wow_common_hook hook,HWND w,UINT m,WPARAM p,LPARAM l,BOOL find)
{
    DWORD error=GetLastError();
    wow_user_runtime_thread *t=wow_user_runtime_current();
    BOOL cleanup=find&&m==WM_DESTROY,entered=t&&!t->exclusive_held;
    UINT result=0;
    if(!t || (!cleanup && t->terminal_exit) || (entered&&!wow_user_enter_task(t))){
        if(cleanup)wow_user_native_call_failed("find-destroy",ERROR_INVALID_STATE);
        return 0;
    }
    PVOID words=NULL;
    __try {
        words=wow_window_words(w);
        if(!words){
            if(cleanup)wow_user_native_call_failed("find-owner",GetLastError());
            __leave;
        }
        if(find && m==WM_INITDIALOG && !SetWindowSubclass(w,teardown,0,0))
            wow_user_native_call_failed("find-init",GetLastError());
        if(cleanup && !RemoveWindowSubclass(w,teardown,0))
            wow_user_native_call_failed("find-unbind",GetLastError());
        SetLastError(error);
        result=hook(w,m,p,l);
    } __finally {
        error=GetLastError();
        if(words)wow_window_words_release(words);
        if(entered&&!wow_user_runtime_leave(t))wow_user_native_call_failed("hook-exit",GetLastError());
        SetLastError(error);
    }
    return result;
}
#define HOOK(fn,field,modeless) UINT WINAPI fn(HWND w,UINT m,WPARAM p,LPARAM l) \
{return callbacks?dispatch(callbacks->field,w,m,p,l,modeless):0;}
HOOK(WCD32DialogProc,dialog,FALSE)
HOOK(WCD32PrintSetupDialogProc,setup,FALSE)
HOOK(WCD32FindReplaceDialogProc,find,TRUE)
