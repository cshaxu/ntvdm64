#include <windows.h>
#include "wow_user_object_bindings.h"
#include "compat/include/wow_page_domain.h"

HWND WINAPI wow_user_window_public_handle(HWND guest)
{
    if (!guest) return NULL;
    if ((ULONG)guest != LOWORD(guest) && (LONG)guest != (SHORT)LOWORD(guest)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return NULL;
    }
    HWND native = (HWND)mvdm_softpc_wow_page_domain_window_handle(LOWORD(guest));
    return native && IsWindow(native) ? native : NULL;
}
HWND WINAPI wow_user_window_public_guest_handle(HWND native)
{
    if (!native || !mvdm_softpc_wow_page_domain_refresh_window((ULONG)native)) return NULL;
    return (HWND)(ULONG)LOWORD(native);
}
