#include <windows.h>
#include <winternl.h>
#include "wow_menu_native_bindings.h"
#include "wow_menu_client_bindings.h"
#include "compat/include/wow_user_runtime.h"
#include "wow_user_task_lifecycle.h"

/* Original XP NtUserSetMenuFlagRtoL has the same one-HMENU native ABI.
 * The native menu owner sets MFRTL; no private MENU layout is re-created. */
BOOL WINAPI wow_menu_native_SetMenuFlagRtoL(HMENU menu)
{
    typedef BOOL (WINAPI *set_rtl_fn)(HMENU);
    HMODULE module = GetModuleHandleW(L"win32u.dll");
    set_rtl_fn set_rtl = module ? (set_rtl_fn)GetProcAddress(module,
        "NtUserSetMenuFlagRtoL") : NULL;
    if (!set_rtl) { SetLastError(ERROR_CALL_NOT_IMPLEMENTED); return FALSE; }
    return set_rtl(menu);
}

static wow_user_runtime_thread *menu_context(void)
{
    wow_user_runtime_thread *binding = wow_user_runtime_current();
    if (!binding || !binding->thread || !binding->thread->ptdb ||
            !binding->thread->ppi || !binding->thread->ppi->objects) {
        SetLastError(ERROR_INVALID_STATE); return NULL;
    }
    return binding;
}

/* Only a successful creation confers task ownership. Native destruction
 * can also release descendants or a window's attached menu. */
static BOOL menu_ownership(wow_user_runtime_thread *binding, HMENU created)
{
    BOOL entered = !binding->exclusive_held, result;
    DWORD error;
    if (entered && !wow_user_runtime_enter(binding)) return FALSE;
    __try {
        result = created ? wow_menu_client_register_created(binding->thread->ppi,
            binding->thread->ptdb->hTaskWow, created) :
            wow_menu_client_retire_destroyed(binding->thread->ppi);
    } __finally {
        error = GetLastError();
        if (entered) (void)wow_user_runtime_leave(binding);
        SetLastError(error);
    }
    return result;
}

BOOL WINAPI wow_menu_native_retire_destroyed(void)
{
    wow_user_runtime_thread *binding = menu_context();
    return binding && menu_ownership(binding, NULL);
}

static HMENU menu_resolve(HMENU menu)
{
    wow_user_runtime_thread *binding = menu_context();
    HMENU owned;
    BOOL entered;
    if (!binding) return NULL;
    entered = !binding->exclusive_held;
    if (entered && !wow_user_runtime_enter(binding)) return NULL;
    owned = wow_menu_client_full_handle(binding->thread->ppi->objects, menu);
    if (entered) (void)wow_user_runtime_leave(binding);
    if (owned) return owned;
    /* System and callback menus use the original HMENU32 short alias,
     * as in GetMenuItemCount. They never acquire a WOW creator. */
    if (IsMenu(menu)) return menu;
    SetLastError(ERROR_INVALID_MENU_HANDLE);
    return NULL;
}

static HMENU menu_create(BOOL popup)
{
    wow_user_runtime_thread *binding = menu_context();
    HMENU menu;
    DWORD error;
    if (!binding) return NULL;
    menu = popup ? CreatePopupMenu() : CreateMenu();
    if (!menu) return NULL;
    error = GetLastError();
    if (!menu_ownership(binding, menu)) {
        DWORD failure = GetLastError();
        DestroyMenu(menu);
        SetLastError(failure);
        return NULL;
    }
    SetLastError(error);
    return menu;
}

HMENU WINAPI wow_menu_native_CreateMenu(void) { return menu_create(FALSE); }
HMENU WINAPI wow_menu_native_CreatePopupMenu(void) { return menu_create(TRUE); }

/* USER32 may synchronously call back into the owner. Restore the original
 * task even on unwind, and preserve the exact numeric result (including
 * TPM_RETURNCMD and the distinct Check/EnableMenuItem failures). */
#define MENU_CALL(type, name, args, native_args, failed, prepare, target, retire) \
type WINAPI wow_menu_native_##name args \
{ \
    wow_user_native_call call; \
    type result = failed; \
    BOOL restored; DWORD error; \
    if (!(prepare) || !wow_user_native_call_begin(&call, target)) return failed; \
    __try { result = name native_args; } \
    __finally { \
        error = GetLastError(); \
        restored = wow_user_native_call_end(&call); \
        if (restored) SetLastError(error); \
    } \
    if (!restored) return failed; \
    if ((retire) && !wow_menu_native_retire_destroyed()) \
        wow_user_native_call_failed("retire-destroyed-menus", GetLastError()); \
    SetLastError(error); \
    return result; \
}

#define MENU_WINDOW ((window = wow_user_window_owned_handle(window, FALSE)) != NULL)
#define MENU_HANDLE ((menu = menu_resolve(menu)) != NULL)
MENU_CALL(HMENU, GetMenu, (HWND window), (window), NULL, MENU_WINDOW, window, FALSE)
MENU_CALL(HMENU, GetSystemMenu, (HWND window, BOOL revert),
    (window, revert), NULL, MENU_WINDOW, window, revert)
MENU_CALL(BOOL, DrawMenuBar, (HWND window), (window), FALSE, MENU_WINDOW, window, FALSE)
MENU_CALL(BOOL, SetMenu, (HWND window, HMENU menu),
    (window, menu), FALSE, MENU_WINDOW && (!menu || MENU_HANDLE), window, FALSE)
MENU_CALL(BOOL, HiliteMenuItem, (HWND window, HMENU menu, UINT item, UINT flags),
    (window, menu, item, flags), FALSE, MENU_WINDOW && MENU_HANDLE, window, TRUE)
MENU_CALL(BOOL, TrackPopupMenu,
    (HMENU menu, UINT flags, int x, int y, int reserved, HWND window, const RECT *exclude),
    (menu, flags, x, y, reserved, window, exclude), FALSE,
    MENU_HANDLE && (!window || MENU_WINDOW), window, TRUE)
MENU_CALL(BOOL, TrackPopupMenuEx,
    (HMENU menu, UINT flags, int x, int y, HWND window, LPTPMPARAMS parameters),
    (menu, flags, x, y, window, parameters), FALSE,
    MENU_HANDLE && (!window || MENU_WINDOW), window, TRUE)

MENU_CALL(BOOL, DestroyMenu, (HMENU menu), (menu), FALSE, MENU_HANDLE, NULL, TRUE)
MENU_CALL(BOOL, AppendMenuA, (HMENU menu, UINT flags, UINT_PTR id, LPCSTR text),
    (menu, flags, id, text), FALSE, MENU_HANDLE, NULL, FALSE)
MENU_CALL(BOOL, InsertMenuA, (HMENU menu, UINT item, UINT flags, UINT_PTR id, LPCSTR text),
    (menu, item, flags, id, text), FALSE, MENU_HANDLE, NULL, FALSE)
MENU_CALL(BOOL, ModifyMenuA, (HMENU menu, UINT item, UINT flags, UINT_PTR id, LPCSTR text),
    (menu, item, flags, id, text), FALSE, MENU_HANDLE, NULL, TRUE)
MENU_CALL(BOOL, ChangeMenuA, (HMENU menu, UINT item, LPCSTR text, UINT id, UINT flags),
    (menu, item, text, id, flags), FALSE, MENU_HANDLE, NULL, TRUE)
MENU_CALL(BOOL, InsertMenuItemW, (HMENU menu, UINT item, BOOL position, LPCMENUITEMINFOW info),
    (menu, item, position, info), FALSE, MENU_HANDLE, NULL, FALSE)
MENU_CALL(BOOL, DeleteMenu, (HMENU menu, UINT item, UINT flags),
    (menu, item, flags), FALSE, MENU_HANDLE, NULL, TRUE)
MENU_CALL(BOOL, RemoveMenu, (HMENU menu, UINT item, UINT flags),
    (menu, item, flags), FALSE, MENU_HANDLE, NULL, FALSE)
MENU_CALL(DWORD, CheckMenuItem, (HMENU menu, UINT item, UINT flags),
    (menu, item, flags), (DWORD)-1, MENU_HANDLE, NULL, FALSE)
MENU_CALL(BOOL, EnableMenuItem, (HMENU menu, UINT item, UINT flags),
    (menu, item, flags), (BOOL)-1, MENU_HANDLE, NULL, FALSE)
MENU_CALL(BOOL, SetMenuItemBitmaps, (HMENU menu, UINT item, UINT flags, HBITMAP off, HBITMAP on),
    (menu, item, flags, off, on), FALSE, MENU_HANDLE, NULL, FALSE)
#undef MENU_HANDLE
#undef MENU_WINDOW
#undef MENU_CALL
