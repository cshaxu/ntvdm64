#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../../src/compat/wow/wow_common_dialog_callback_interface.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"failed %d\n",__LINE__);exit(1);}}while(0)
typedef struct {BOOL exclusive_held,terminal_exit;} compat_wow_user_runtime_thread;
static compat_wow_user_runtime_thread state;
static BOOL absent,deny,badwords,throwing;
static unsigned borrowed,entered,left,destroys;
static compat_wow_user_runtime_thread *wow_user_runtime_current(void){return absent?NULL:&state;}
static BOOL compat_wow_user_enter_task(compat_wow_user_runtime_thread *t)
{
    CHECK(!t->exclusive_held);
    if(deny)return FALSE;
    ++entered;t->exclusive_held=TRUE;return TRUE;
}
static BOOL wow_user_runtime_leave(compat_wow_user_runtime_thread *t)
{
    CHECK(t->exclusive_held&&!borrowed);
    ++left;t->exclusive_held=FALSE;return TRUE;
}
static void compat_wow_user_native_call_failed(LPCSTR why,DWORD error)
{
    fprintf(stderr,"caught %s %lu\n",why,error);
    RaiseException(0xe0003457,0,0,NULL);
}
#include "../../../src/compat/wow/wow_user_borrow_scope_interface.h"
PVOID WINAPI compat_wow_window_words(HWND w,compat_wow_window_borrow *b)
{if(badwords)return NULL;++borrowed;b->window=w;return &b->view;}
VOID WINAPI compat_wow_window_words_release(compat_wow_window_borrow *b){CHECK(b->window&&borrowed);--borrowed;}
#include "common.inc"
static UINT WINAPI common(HWND w,UINT m,WPARAM p,LPARAM l)
{
    CHECK(state.exclusive_held&&borrowed);
    if(throwing)RaiseException(0xe0003456,0,0,NULL);
    if(m==WM_DESTROY)++destroys;
    if(p==9)CHECK(WCD32PrintSetupDialogProc(w,m,0,l)==47&&borrowed==1);
    SetLastError(0x447335);
    return 47;
}
static BOOL trap(HWND w,UINT m,DWORD expected)
{
    __try{WCD32FindReplaceDialogProc(w,m,0,0);}
    __except(GetExceptionCode()==expected?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){return TRUE;}
    return FALSE;
}
int __cdecl main(void)
{
    compat_wow_common_dialog_callbacks hooks={common,common,common},other=hooks;
    CHECK(!compat_wow_common_dialog_bind(NULL)&&GetLastError()==ERROR_INVALID_PARAMETER);
    CHECK(compat_wow_common_dialog_bind(&hooks)&&compat_wow_common_dialog_bind(&hooks));
    CHECK(!compat_wow_common_dialog_bind(&other)&&GetLastError()==ERROR_ALREADY_INITIALIZED);
    HWND w=CreateWindowA("STATIC","",WS_POPUP,0,0,40,40,NULL,NULL,NULL,NULL);
    CHECK(w&&WCD32DialogProc(w,WM_INITDIALOG,9,0)==47&&GetLastError()==0x447335);
    CHECK(!borrowed&&entered==1&&left==1);
    throwing=TRUE;CHECK(trap(w,WM_COMMAND,0xe0003456)&&!borrowed&&entered==left);throwing=FALSE;
    absent=TRUE;CHECK(!WCD32DialogProc(w,WM_COMMAND,0,0));absent=FALSE;
    state.terminal_exit=TRUE;CHECK(!WCD32PrintSetupDialogProc(w,WM_COMMAND,0,0));state.terminal_exit=FALSE;
    deny=TRUE;CHECK(!WCD32DialogProc(w,WM_COMMAND,0,0)&&trap(w,WM_DESTROY,0xe0003457));deny=FALSE;
    badwords=TRUE;CHECK(!WCD32DialogProc(w,WM_COMMAND,0,0)&&trap(w,WM_DESTROY,0xe0003457));badwords=FALSE;
    CHECK(trap(w,WM_DESTROY,0xe0003457));
    CHECK(WCD32FindReplaceDialogProc(w,WM_INITDIALOG,0,0)==47);
    CHECK(WCD32FindReplaceDialogProc(w,WM_DESTROY,0,0)==47&&destroys==1);
    CHECK(DestroyWindow(w)&&destroys==1);
    w=CreateWindowA("STATIC","",WS_POPUP,0,0,40,40,NULL,NULL,NULL,NULL);
    CHECK(w&&WCD32FindReplaceDialogProc(w,WM_INITDIALOG,0,0)==47);
    state.terminal_exit=TRUE;
    CHECK(DestroyWindow(w)&&destroys==2&&!borrowed&&entered==left&&!state.exclusive_held);
    puts("WOW_COMMDLG_EXIT_GUARD errors=0 nested=1 exception=1 denied=3 fatal_edges=3 destruction_paths=2");
    return 0;
}
