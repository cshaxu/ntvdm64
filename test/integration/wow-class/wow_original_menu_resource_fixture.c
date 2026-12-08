#ifdef WOW_RESOURCE_BOUND_FIXTURE
/* Controlled inputs may not replace real callbacks pulled from wres32.obj.
 * Only the original resource-client copies below consume these names. The
 * production parser/native-menu/runtime owners remain selected unchanged. */
#define W32FindResource menu_resource_FindResource
#define W32LoadResource menu_resource_LoadResource
#define W32LockResource menu_resource_LockResource
#define W32UnlockResource menu_resource_UnlockResource
#define WOWFindResourceExWCover menu_resource_FindResourceExWCover
#define wow_user_load_menuA menu_resource_LoadMenuA
#define wow_user_load_menuW menu_resource_LoadMenuW
#endif
#include "wow_menu_resource_bindings.h"
#include "wow_user_registration_state.h"
#include "wow_private_user_compat.h"
#include "wow_menu_native_bindings.h"
#include "compat/include/wow_user_runtime.h"
#include "wow_task_init_bindings.h"
#include <stdio.h>
#include <string.h>

#define DestroyMenu wow_menu_native_DestroyMenu

/* Controlled resource callbacks; real original USER client and native menu
 * construction. This is not a guest resource/CPU acceptance test. */
static unsigned errors, step, fail_at;
static HINSTANCE module = (HINSTANCE)0x12341234;
static BOOL string_name;
static WORD resource[] = {0, 0, MF_END, 23, 'T', 'e', 's', 't', 0};
static WORD owner_resource[] = {0, 0, MF_END | MF_OWNERDRAW, 23, 0x5678, 0x1234, 0};
static BOOL owner_probe;
#ifdef WOW_RESOURCE_BOUND_FIXTURE
static BOOL callbacks_active;
#define main wow_original_menu_resource_main
#endif

#if defined(WOW_RESOURCE_BOUND_FIXTURE) && !defined(WOW_RESOURCE_CALLBACKS_ONLY)
int __cdecl wow_original_menu_resource_fixture(void);
#endif
#define CHECK(x) do { if (!(x)) { ++errors; fprintf(stderr, "FAIL line=%d\n", __LINE__); } } while (0)
HANDLE APIENTRY W32FindResource(HANDLE mod, LPCSTR type, LPCSTR name, WORD lang)
{
#ifdef WOW_RESOURCE_BOUND_FIXTURE
    if (!callbacks_active) RaiseException(0xe0420036, EXCEPTION_NONCONTINUABLE, 0, NULL);
#endif
#ifdef WOW_RESOURCE_CALLBACKS_ONLY
    RaiseException(0xe0420036, EXCEPTION_NONCONTINUABLE, 0, NULL);
#endif
    CHECK(++step == 1 && mod == module && (ULONG_PTR)type == 4 && lang == 0);
    if (string_name) CHECK(HIWORD(name) && !strcmp(name, "MENU"));
    else CHECK((ULONG_PTR)name == 7);
    return fail_at == 1 ? NULL : (HANDLE)11;
}
HANDLE APIENTRY W32LoadResource(HANDLE mod, HANDLE info)
{
#ifdef WOW_RESOURCE_CALLBACKS_ONLY
    RaiseException(0xe0420036, EXCEPTION_NONCONTINUABLE, 0, NULL);
#endif
    CHECK(++step == 2 && mod == module && info == (HANDLE)11);
    return fail_at == 2 ? NULL : (HANDLE)12;
}
LPSTR APIENTRY W32LockResource(HANDLE data, HANDLE mod)
{
#ifdef WOW_RESOURCE_CALLBACKS_ONLY
    RaiseException(0xe0420036, EXCEPTION_NONCONTINUABLE, 0, NULL);
#endif
    CHECK(++step == 3 && mod == module && data == (HANDLE)12);
    return fail_at == 3 ? NULL : (LPSTR)(owner_probe ? owner_resource : resource);
}
BOOL APIENTRY W32UnlockResource(HANDLE data, HANDLE mod)
{
#ifdef WOW_RESOURCE_CALLBACKS_ONLY
    RaiseException(0xe0420036, EXCEPTION_NONCONTINUABLE, 0, NULL);
#endif
    CHECK(++step == 4 && mod == module && data == (HANDLE)12);
    return TRUE;
}
#ifndef WOW_RESOURCE_CALLBACKS_ONLY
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
    wow_task_order_thread *thread = wow_user_runtime_current()->thread;
    DWORD client_flags = thread->pClientInfo->dwTIFlags;
    menu = CreateMenuFromResource((LPBYTE)popup);
    CHECK(menu != NULL);
    if (menu) {
        child = GetSubMenu(menu, 0);
        CHECK(child && GetMenuItemID(child, 0) == 31);
        CHECK(DestroyMenu(menu));
    }
    menu = CreateMenuFromResource((LPBYTE)empty_owner);
    CHECK(menu != NULL);
    item.cbSize = sizeof(item); item.fMask = MIIM_DATA | MIIM_FTYPE;
    if (menu) {
        CHECK(GetMenuItemInfoW(menu, 0, TRUE, &item));
        CHECK(item.dwItemData == 0 && (item.fType & MFT_OWNERDRAW));
        CHECK(DestroyMenu(menu));
    }
    /* Exercise the original native-format predicate through its actual state. */
    thread->pClientInfo->dwTIFlags &= ~WOW_TASK_TIF_16BIT;
    menu = CreateMenuFromResource((LPBYTE)owner_resource);
    CHECK(menu != NULL);
    if (menu) {
        CHECK(GetMenuItemInfoW(menu, 0, TRUE, &item));
        CHECK(item.dwItemData == (ULONG_PTR)&owner_resource[4]);
        CHECK(DestroyMenu(menu));
    }
    menu = CreateMenuFromResource((LPBYTE)extended);
    CHECK(menu != NULL);
    if (menu) {
        CHECK(GetMenuItemID(menu, 0) == 51);
        CHECK(DestroyMenu(menu));
    }
    extended[2] = MFT_RIGHTORDER;
    menu = CreateMenuFromResource((LPBYTE)extended);
    CHECK(menu != NULL);
    if (menu) {
        item.cbSize = sizeof(item); item.fMask = MIIM_FTYPE;
        CHECK(GetMenuItemInfoW(menu, 0, TRUE, &item));
        CHECK((item.fType & MFT_RIGHTORDER) != 0);
        CHECK(wow_menu_native_SetMenuFlagRtoL(menu));
        CHECK(DestroyMenu(menu));
    }
    thread->pClientInfo->dwTIFlags = client_flags;
    CHECK(CreateMenuFromResource((LPBYTE)version) == NULL);
    for (repeat = 0; repeat != 64; ++repeat) {
        SetLastError(0);
        CHECK(CreateMenuFromResource((LPBYTE)invalid) == NULL);
        CHECK(GetLastError() == ERROR_INVALID_DATA);
        CHECK(CreateMenuFromResource((LPBYTE)invalid_child) == NULL);
    }
}

int __cdecl main(int argc, char **argv)
{
    unsigned wide, named, failure;
    if (!wow_user_runtime_current()) {
        fprintf(stderr, "Resource menu fixture requires the bound CCPU harness\n");
        return 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--owner-draw")) {
        MENUITEMINFOW item = {0};
        HMENU menu;
        /* Original ConvertMenuItems16 writes a packed guest pointer, not a
         * Unicode string. Trailing zero bounds a native-parser mismatch. */
        owner_probe = TRUE;
        menu = wow_user_load_menuW(module, MAKEINTRESOURCEW(7));
        CHECK(menu != NULL && step == 4);
        item.cbSize = sizeof(item);
        item.fMask = MIIM_DATA | MIIM_FTYPE | MIIM_ID;
        if (menu) {
            CHECK(GetMenuItemInfoW(menu, 0, TRUE, &item));
            fprintf(stderr, "OWNER_DRAW expected=12345678 actual=%08lX type=%08X id=%u\n",
                (DWORD)item.dwItemData, item.fType, item.wID);
            CHECK(item.dwItemData == 0x12345678 &&
                (item.fType & MFT_OWNERDRAW) && item.wID == 23);
            CHECK(DestroyMenu(menu));
        }
        menu = wow_user_load_menu_indirect((const MENUTEMPLATEW *)owner_resource);
        CHECK(menu != NULL);
        if (menu) {
            CHECK(GetMenuItemInfoW(menu, 0, TRUE, &item));
            CHECK(item.dwItemData == 0x12345678);
            CHECK(DestroyMenu(menu));
        }
        menu = wow_private_user_load_create_menu(module, MAKEINTRESOURCE(7),
            (LPMENUTEMPLATE)owner_resource, sizeof(owner_resource), FALSE);
        CHECK(menu != NULL);
        if (menu) {
            CHECK(GetMenuItemInfoW(menu, 0, TRUE, &item));
            CHECK(item.dwItemData == 0x12345678);
            CHECK(DestroyMenu(menu));
        }
        fprintf(stderr, "WOW_OWNER_DRAW_RESOURCE errors=%u\n", errors);
        return errors != 0;
    }
    for (wide = 0; wide != 2; ++wide) {
        for (named = 0; named != 2; ++named) {
            for (failure = 0; failure != 4; ++failure) {
                HMENU menu;
                WCHAR text[16];
                step = 0; fail_at = failure; string_name = named != 0;
                menu = wide ? wow_user_load_menuW(module, named ? L"MENU" : MAKEINTRESOURCEW(7)) :
                    wow_user_load_menuA(module, named ? "MENU" : MAKEINTRESOURCEA(7));
                CHECK(step == (failure ? failure : 4));
                if (failure) CHECK(menu == NULL);
                else {
                    CHECK(menu != NULL);
                    if (menu) {
                        CHECK(GetMenuItemCount(menu) == 1 && GetMenuItemID(menu, 0) == 23);
                        CHECK(GetMenuStringW(menu, 0, text, 16, MF_BYPOSITION) == 4);
                        CHECK(!lstrcmpW(text, L"Test"));
                        CHECK(DestroyMenu(menu));
                    }
                }
            }
        }
    }
    parser_cases();
    fprintf(stderr, "WOW_ORIGINAL_MENU_RESOURCE errors=%u resource_cases=16 parser_cases=8 invalid_repeats=64\n", errors);
    return errors != 0;
}
#ifdef WOW_RESOURCE_BOUND_FIXTURE
#undef main
BOOL WINAPI ValidateMENUITEMINFO(LPMENUITEMINFOW, LPMENUITEMINFOW, DWORD);
BOOL WINAPI ValidateMENUINFO(LPCMENUINFO, DWORD);

/* These menus are native USER objects with no WOW owner. */
#pragma push_macro("DestroyMenu")
#undef DestroyMenu
static void menu_index_cases(void)
{
    HMENU root = CreateMenu(), child = CreatePopupMenu();
    HMENU grandchild = CreatePopupMenu(), unrelated = CreatePopupMenu();
    BOOL child_owned = FALSE, grandchild_owned = FALSE;

    CHECK(root && child && grandchild && unrelated);
    if (root && child && grandchild && unrelated) {
        CHECK(AppendMenuA(root, MF_STRING, 1, "item"));
        child_owned = AppendMenuA(root, MF_POPUP, (UINT_PTR)child, "child");
        grandchild_owned = AppendMenuA(child, MF_POPUP, (UINT_PTR)grandchild, "nested");
        CHECK(child_owned && grandchild_owned);
        CHECK(wow_private_user_get_menu_index(root, child) == 1);
        CHECK(wow_private_user_get_menu_index(root, grandchild) == MAXDWORD);
        CHECK(wow_private_user_get_menu_index(root, unrelated) == MAXDWORD);
        CHECK(wow_private_user_get_menu_index(root, root) == MAXDWORD);
        CHECK(wow_private_user_get_menu_index(root, (HMENU)(INT_PTR)(SHORT)LOWORD(child)) == 1);
        CHECK(wow_private_user_get_menu_index((HMENU)(INT_PTR)(SHORT)LOWORD(root), child) == 1);
        SetLastError(ERROR_SUCCESS);
        CHECK(wow_private_user_get_menu_index(NULL, child) == 0 && GetLastError() == ERROR_INVALID_MENU_HANDLE);
        SetLastError(ERROR_SUCCESS);
        CHECK(wow_private_user_get_menu_index(root, NULL) == 0 && GetLastError() == ERROR_INVALID_MENU_HANDLE);
        if (child_owned && RemoveMenu(root, 1, MF_BYPOSITION)) {
            child_owned = FALSE;
            CHECK(wow_private_user_get_menu_index(root, child) == MAXDWORD);
            if (DestroyMenu(child)) {
                HMENU retired = child;
                child = NULL;
                if (grandchild_owned) grandchild = NULL;
                SetLastError(ERROR_SUCCESS);
                CHECK(wow_private_user_get_menu_index(root, retired) == 0 &&
                    GetLastError() == ERROR_INVALID_MENU_HANDLE);
            } else CHECK(FALSE);
        } else CHECK(FALSE);
    }
    if (grandchild && !grandchild_owned) CHECK(DestroyMenu(grandchild));
    if (child && !child_owned) CHECK(DestroyMenu(child));
    if (root) CHECK(DestroyMenu(root));
    if (unrelated) CHECK(DestroyMenu(unrelated));
    fprintf(stderr, "WOW_MENU_INDEX_BOUNDARY errors=%u\n", errors);
}
#pragma pop_macro("DestroyMenu")

static void xp_menu_validation_cases(void)
{
    MENUITEMINFOW input = {0}, output = {0};
    MENUINFO menu = {0};
    input.cbSize = sizeof(input);
    input.fMask = MIIM_TYPE;
    input.fType = MFT_STRING;
    input.dwTypeData = L"XP";
    CHECK(ValidateMENUITEMINFO(&input, &output, 0));
    CHECK((output.fMask & (MIIM_FTYPE | MIIM_STRING | MIIM_BITMAP)) ==
        (MIIM_FTYPE | MIIM_STRING | MIIM_BITMAP));
    CHECK(input.fMask == MIIM_TYPE);
    input.cbSize = FIELD_OFFSET(MENUITEMINFOW, hbmpItem);
    CHECK(ValidateMENUITEMINFO(&input, &output, 1));
    CHECK(output.cbSize == sizeof(output) && output.hbmpItem == NULL);
    input.cbSize = sizeof(input);
    input.fMask = MIIM_TYPE | MIIM_STRING;
    SetLastError(0);
    CHECK(!ValidateMENUITEMINFO(&input, &output, 0));
    CHECK(GetLastError() == ERROR_INVALID_PARAMETER);
    input.fMask = MIIM_STATE; input.fState = 0x80000000;
    CHECK(!ValidateMENUITEMINFO(&input, &output, 0));
    menu.cbSize = sizeof(menu); menu.fMask = MIM_STYLE;
    menu.dwStyle = MNS_CHECKORBMP;
    CHECK(ValidateMENUINFO(&menu, 0));
    menu.dwStyle = 1;
    CHECK(!ValidateMENUINFO(&menu, 0));
    CHECK(ValidateMENUINFO(&menu, 1));
    CHECK(!ValidateMENUINFO(NULL, 0));
}
int __cdecl wow_original_menu_resource_fixture(void)
{
    char *ordinary[] = {"resource-menu", NULL};
    char *ownerdraw[] = {"resource-menu", "--owner-draw", NULL};
    int result;
    PFNWOWHANDLERSIN saved = *wow_user_registered_callbacks();
    PFNWOWHANDLERSIN input = saved;
    input.pfnFindResourceEx = W32FindResource;
    input.pfnLoadResource = W32LoadResource;
    input.pfnLockResource = W32LockResource;
    input.pfnUnlockResource = W32UnlockResource;
    wow_user_set_registered_callbacks(&input);
    errors = step = fail_at = 0;
    owner_probe = string_name = FALSE;
    callbacks_active = TRUE;
    xp_menu_validation_cases();
    menu_index_cases();
    __try {
        result = wow_original_menu_resource_main(1, ordinary);
        step = fail_at = 0;
        string_name = FALSE;
        if (wow_original_menu_resource_main(2, ownerdraw)) result = 1;
    } __finally {
        wow_user_set_registered_callbacks(&saved);
        callbacks_active = FALSE;
    }
    return result;
}
#endif
#endif

#ifdef WOW_RESOURCE_BOUND_FIXTURE
/* Exact source-selected clients/Unicode cover, generated with provenance by
 * the native lifecycle source projections; no test-defined resource-loading algorithm. */
#include "wow_bitmap_bindings.h"
#define LoadMenuA wow_user_load_menuA
#define LoadMenuW wow_user_load_menuW
#define CommonLoadMenu menu_resource_CommonLoadMenu
#define FINDRESOURCEA(module, name, type) W32FindResource(module, type, name, 0)
#define FINDRESOURCEW(module, name, type) WOWFindResourceExWCover(module, (LPCWSTR)(type), name, 0)
#define LOADRESOURCE W32LoadResource
#define LOCKRESOURCE W32LockResource
#define UNLOCKRESOURCE W32UnlockResource
#define WCSToMB(text, count, output, capacity, allocate) WCSToMBEx(0, text, count, output, capacity, allocate)
#include "original-menu-resource-inputs.inc"
#endif
