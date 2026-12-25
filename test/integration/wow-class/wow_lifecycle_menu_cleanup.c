#include <windows.h>
#include <stdio.h>
#include "wowuserp.h"
#include "compat/wow/wow_user_session_binding_interface.h"
static int errors;
#define CHECK(x) do { if (!(x)) { ++errors; fprintf(stderr,"FAIL line=%d error=%lu\n",__LINE__,GetLastError()); } } while (0)
int __cdecl main(void)
{
    compat_wow_user_runtime runtime={0};
    compat_wow_user_runtime_thread slot;
    PFNWOWHANDLERSIN in={0};
    PFNWOWHANDLERSOUT out;
    CHECK(compat_wow_user_runtime_bind(&slot,&runtime,NULL,NULL));
    UserRegisterWowHandlers(&in,&out);
    WORD tree[]={0,0,MF_POPUP|MF_END,'P',0,MF_END,31,'C',0};
    HMENU attached=out.pfnServerLoadCreateMenu(NULL,NULL,tree,sizeof(tree),FALSE);
    HMENU child=GetSubMenu(attached,0);
    HMENU detached=CreatePopupMenu(),external=CreateMenu();
    CHECK(attached && child && detached && external);
    CHECK(AppendMenuW(external,MF_POPUP,(UINT_PTR)detached,L"Other"));
    CHECK(out.pfnGetMenuIndex(external,detached)==0 && out.pfnGetMenuIndex(external,child)==-1);
    CHECK(RemoveMenu(external,0,MF_BYPOSITION));
    CHECK(out.pfnGetMenuIndex(external,detached)==-1);
    HWND w=CreateWindowW(L"STATIC",L"",WS_OVERLAPPEDWINDOW,0,0,80,60,NULL,attached,GetModuleHandleW(NULL),NULL);
    CHECK(w && GetMenu(w)==attached);
    CHECK(DestroyWindow(w));
    CHECK(!IsMenu(attached) && !IsMenu(child));
    CHECK(wow_user_runtime_unbind(&slot));
    CHECK(runtime.lifecycle_ops->dispose(runtime.lifecycle));
    CHECK(IsMenu(external) && IsMenu(detached));
    CHECK(DestroyMenu(external) && DestroyMenu(detached));
    fprintf(stderr,"WOW_MENU_CLEANUP errors=%d\n",errors);
    return !!errors;
}
