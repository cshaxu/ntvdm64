#include <windows.h>
#include <stdio.h>
#include "wowuserp.h"
#include "../../../src/compat/xp-abi/wow_menu_parser_bindings.h"
#include "compat/wow/wow_user_session_binding_interface.h"
#include "ntvdm-exe/session/session.h"
extern HMENU WINAPI compat_wow_class_menu(HINSTANCE,LPCSTR);
extern int __cdecl wow_original_menu_thunk_fixture(void);
static PFNWOWHANDLERSOUT out;
HMENU WINAPI fixture_load_menu(HINSTANCE h,LPSTR name,PVOID bytes,DWORD cb,BOOL ansi)
{
    return out.pfnServerLoadCreateMenu(h,name,bytes,cb,ansi);
}
static unsigned errors, step, fail_at;
static HINSTANCE module = (HINSTANCE)0x12341234;
static BOOL string_name;
static WORD resource[] = {0, 0, MF_END, 23, 'T', 'e', 's', 't', 0};
static WORD owner_resource[] = {0, 0, MF_END | MF_OWNERDRAW, 23, 0x5678, 0x1234, 0};
static BOOL owner_probe;

#define CHECK(x) do { if (!(x)) { ++errors; fprintf(stderr, "FAIL line=%d\n", __LINE__); } } while (0)
HANDLE APIENTRY fixture_FindResource(HANDLE mod, LPCSTR type, LPCSTR name, WORD lang)
{
    CHECK(++step == 1 && mod == module && (ULONG_PTR)type == 4 && lang == 0);
    if (string_name) CHECK(HIWORD(name) && !strcmp(name, "MENU"));
    else CHECK((ULONG_PTR)name == 7);
    return fail_at == 1 ? NULL : (HANDLE)11;
}
HANDLE APIENTRY fixture_LoadResource(HANDLE mod, HANDLE info)
{
    CHECK(++step == 2 && mod == module && info == (HANDLE)11);
    return fail_at == 2 ? NULL : (HANDLE)12;
}
LPSTR APIENTRY fixture_LockResource(HANDLE data, HANDLE mod)
{
    CHECK(++step == 3 && mod == module && data == (HANDLE)12);
    return fail_at == 3 ? NULL : (LPSTR)(owner_probe ? owner_resource : resource);
}
BOOL APIENTRY fixture_UnlockResource(HANDLE data, HANDLE mod)
{
    CHECK(++step == 4 && mod == module && data == (HANDLE)12);
    return TRUE;
}

static void parser_cases(void)
{
    WORD popup[] = {0,0, MF_POPUP | MF_END,'P',0, MF_END,31,'C',0};
    WORD empty_owner[] = {0,0,MF_OWNERDRAW | MF_END,41,0};
    DWORD invalid[] = {0x00040001,0,0x80000000,0,23,0x80,0};
    DWORD invalid_child[] = {0x00040001,0,0,0,23,0x00500081,0,
        0,0x80000000,0,24,0x80,0};
    WORD version[] = {2,0};
    /* MENUEX version 1: header skips the root help ID; fields aligned DWORD. */
    DWORD extended[] = {0x00040001,77,0,0,51,0x00580080,0};
    MENUITEMINFOW item = {0};
    HMENU menu, child;
    unsigned repeat;
    menu = wow_user_load_menu_indirect((LPBYTE)popup);
    CHECK(menu != NULL);
    if (menu) {
        child = GetSubMenu(menu, 0);
        CHECK(child && GetMenuItemID(child, 0) == 31);
        CHECK(DestroyMenu(menu));
    }
    menu = wow_user_load_menu_indirect((LPBYTE)empty_owner);
    CHECK(menu != NULL);
    item.cbSize = sizeof(item); item.fMask = MIIM_DATA | MIIM_FTYPE;
    if (menu) {
        CHECK(GetMenuItemInfoW(menu, 0, TRUE, &item));
        CHECK(item.dwItemData == 0 && (item.fType & MFT_OWNERDRAW));
        CHECK(DestroyMenu(menu));
    }
    menu = wow_user_load_menu_indirect((LPBYTE)extended);
    CHECK(menu != NULL);
    if (menu) {
        CHECK(GetMenuItemID(menu, 0) == 51);
        CHECK(DestroyMenu(menu));
    }
    extended[2] = MFT_RIGHTORDER;
    menu = wow_user_load_menu_indirect((LPBYTE)extended);
    CHECK(menu != NULL);
    if (menu) {
        item.cbSize = sizeof(item); item.fMask = MIIM_FTYPE;
        CHECK(GetMenuItemInfoW(menu, 0, TRUE, &item));
        CHECK((item.fType & MFT_RIGHTORDER) != 0);
        CHECK(DestroyMenu(menu));
    }
    CHECK(wow_user_load_menu_indirect((LPBYTE)version) == NULL);
    for (repeat = 0; repeat != 64; ++repeat) {
        SetLastError(0);
        CHECK(wow_user_load_menu_indirect((LPBYTE)invalid) == NULL);
        CHECK(GetLastError() == ERROR_INVALID_DATA);
        CHECK(wow_user_load_menu_indirect((LPBYTE)invalid_child) == NULL);
    }
}


static BOOL WINAPI release_resource(HANDLE data,HANDLE mod)
{
    CHECK(mod==module && data==(HANDLE)12 && step==(fail_at==3?3:4));
    ++step;
    return TRUE;
}
int __cdecl main(void)
{
    ntvdm_exe_session owner;
    compat_wow_user_runtime runtime={0};
    compat_wow_user_session_binding reg={0};
    ntvdm_exe_session_initialize(&owner,44701u);
    CHECK(ntvdm_exe_session_activate(&owner));
    CHECK(ntvdm_exe_session_thread_bind_owned(&owner,NTVDM_EXE_SESSION_THREAD_BINDING_SOFTPC_ENTRY));
    CHECK(compat_wow_user_session_attach(&reg,&owner.host_context,&runtime));
    PFNWOWHANDLERSIN in={0};
    in.pfnFindResourceEx=fixture_FindResource;in.pfnLoadResource=fixture_LoadResource;
    in.pfnLockResource=fixture_LockResource;in.pfnUnlockResource=fixture_UnlockResource;
    in.pfnFreeResource=release_resource;
    UserRegisterWowHandlers(&in,&out);
    for(string_name=0;string_name<2;string_name++)for(fail_at=0;fail_at<4;fail_at++){
        step=0;
        HMENU m=compat_wow_class_menu(module,string_name?"MENU":MAKEINTRESOURCEA(7));
        CHECK(step==(fail_at==3?4:fail_at?fail_at:5));
        if(!fail_at){
            WCHAR label[12];
            CHECK(m && GetMenuItemID(m,0)==23 && GetMenuStringW(m,0,label,12,MF_BYPOSITION)==4);
            CHECK(!lstrcmpW(label,L"Test"));
            CHECK(DestroyMenu(m));
        }else CHECK(!m);
    }
    step=fail_at=string_name=0;owner_probe=TRUE;
    HMENU m=compat_wow_class_menu(module,MAKEINTRESOURCEA(7));
    MENUITEMINFOW item={sizeof(item),MIIM_DATA|MIIM_FTYPE|MIIM_ID};
    CHECK(step==5 && GetMenuItemInfoW(m,0,TRUE,&item) && (item.fType&MF_OWNERDRAW));
    CHECK(item.wID==23 && item.dwItemData==0x12345678);
    CHECK(DestroyMenu(m));
    WORD nested[]={0,0,MF_POPUP|MF_END,'P',0,MF_OWNERDRAW,43,0x5678,0x1234,MF_END,44,'Y',0};
    m=wow_user_load_menu_indirect(nested);
    HMENU sub=GetSubMenu(m,0);
    CHECK(sub && out.pfnGetMenuIndex(m,sub)==0 && GetMenuItemID(sub,1)==44);
    CHECK(GetMenuItemInfoW(sub,0,TRUE,&item) && item.dwItemData==0x12345678);
    CHECK(DestroyMenu(m));
    parser_cases();
    CHECK(!wow_original_menu_thunk_fixture());
    CHECK(compat_wow_user_session_detach(&reg));
    CHECK(session_thread_unbind(&owner));
    CHECK(ntvdm_exe_session_dispose_with_reason(&owner,NULL,NULL));
    fprintf(stderr,"WOW_ORIGINAL_MENU_RESOURCE errors=%u resource_cases=8 parser_cases=8 invalid_repeats=64\n",errors);
    return !!errors;
}
