#include <windows.h>
#include <stdio.h>
#include "wowuserp.h"
#include "compat/wow/wow_user_native_call_interface.h"
#include "compat/wow/wow_user_session_binding_interface.h"
#include "../../../src/compat/xp-abi/wow_menu_parser_bindings.h"
static int errors;
#define CHECK(x) do { if (!(x)) { ++errors; fprintf(stderr, "FAIL %s:%d error=%lu\n", __FILE__, __LINE__, GetLastError()); } } while (0)
static int tracked;
static LRESULT CALLBACK menu_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp)
{
    if(msg==WM_INITMENUPOPUP){
        HMENU popup=(HMENU)wp;
        compat_wow_user_runtime_thread *t=wow_user_runtime_current();
        CHECK(t && t->call && !t->exclusive_held);
        CHECK(wow_user_runtime_enter(t));
        CHECK(AppendMenuW(popup,MF_STRING,19,L"Added"));
        CHECK(RemoveMenu(popup,0,MF_BYPOSITION));
        CHECK(wow_user_runtime_leave(t));
        ++tracked;
        EndMenu();
        return 0;
    }
    if(msg==WM_NCCREATE && ((CREATESTRUCTW*)lp)->lpCreateParams)return FALSE;
    return DefWindowProcW(w,msg,wp,lp);
}
int __cdecl wow_menu_tree_tests(void)
{
    compat_wow_user_runtime_thread *t=wow_user_runtime_current();
    WNDCLASSW cls={0};
    cls.hInstance=GetModuleHandleW(NULL);cls.lpfnWndProc=menu_proc;cls.lpszClassName=L"WoWMenuLife";
    CHECK(RegisterClassW(&cls));
    WORD tree[]={0,0,MF_POPUP|MF_END,'P',0,MF_END,31,'C',0};
    BOOL held=t->exclusive_held;
    for(int lock=0;lock<2;lock++){
        if(t->exclusive_held!=lock)CHECK(lock?wow_user_runtime_enter(t):wow_user_runtime_leave(t));
        compat_wow_user_native_call call;
        CHECK(compat_wow_user_native_call_begin(&call));
        CHECK(!t->exclusive_held);
        HMENU m=wow_user_load_menu_indirect(tree),child=GetSubMenu(m,0);
        CHECK(IsMenu((HMENU)(UINT_PTR)LOWORD(m)) && GetMenuItemID((HMENU)(UINT_PTR)LOWORD(child),0)==31);
        HWND w=CreateWindowW(cls.lpszClassName,L"",WS_OVERLAPPEDWINDOW,0,0,120,80,NULL,m,cls.hInstance,NULL);
        CHECK(w && GetMenu(w)==m);
        HMENU sys=GetSystemMenu(w,FALSE);
        CHECK(IsMenu(sys));
        GetSystemMenu(w,TRUE);
        CHECK(!IsMenu(sys) && IsWindow(w));
        if(lock){
            HMENU menu=CreatePopupMenu();
            CHECK(AppendMenuW(menu,MF_STRING,13,L"First"));
            CHECK(!TrackPopupMenuEx(menu,TPM_RETURNCMD,0,0,w,NULL));
            CHECK(tracked==1 && GetMenuItemCount(menu)==1 && GetMenuItemID(menu,0)==19);
            CHECK(DestroyMenu(menu));
            MSG close={w,WM_CLOSE};
            DispatchMessageW(&close);
        }else DefWindowProcW(w,WM_CLOSE,0,0);
        CHECK(!IsWindow(w) && !IsMenu(m) && !IsMenu(child));
        m=CreateMenu();
        CHECK(!CreateWindowW(cls.lpszClassName,L"",WS_OVERLAPPEDWINDOW,0,0,120,80,NULL,m,cls.hInstance,&cls));
        if(IsMenu(m))CHECK(DestroyMenu(m));
        CHECK(compat_wow_user_native_call_end(&call));
        CHECK(t->exclusive_held==lock);
    }
    if(!held)CHECK(wow_user_runtime_leave(t));
    CHECK(UnregisterClassW(cls.lpszClassName,cls.hInstance));
    fprintf(stderr,"WOW_MENU_TREE errors=%d tracking=%d modes=2\n",errors,tracked);
    return errors;
}
