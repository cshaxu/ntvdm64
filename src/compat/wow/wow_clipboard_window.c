#include <windows.h>
#include "compat/wow/wow_page_domain_interface.h"
#include "../xp-abi/wow_user_object_bindings.h"
HWND WINAPI wow_user_window_public_guest_handle(HWND window) {
    if (window && mvdm_softpc_wow_page_domain_refresh_window((ULONG)window))
        return (HWND)(ULONG)LOWORD(window);
    return NULL;
}
HWND WINAPI wow_user_window_public_handle(HWND alias) {
    WORD id = LOWORD(alias);
    if (alias && ((ULONG)alias == id || (LONG)alias == (SHORT)id))
        return (HWND)mvdm_softpc_wow_page_domain_window_handle(id);
    if (alias) SetLastError(ERROR_INVALID_PARAMETER);
    return NULL;
}
