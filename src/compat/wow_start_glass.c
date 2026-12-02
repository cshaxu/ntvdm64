/* XP client/client.c:3749-3754 delegates this request to native USER.
 * Resolve the named USER32 export, never a historical SFI/syscall ordinal.
 * USER owns startup presentation and foreground permission. */
#include "include/wow_native_environment.h"

void ShowStartGlass(DWORD timeout)
{
    typedef void (WINAPI *show_start_glass_fn)(DWORD);
    DWORD error = GetLastError();
    HMODULE user = GetModuleHandleW(L"user32.dll");
    show_start_glass_fn show = user ?
        (show_start_glass_fn)GetProcAddress(user, "ShowStartGlass") : NULL;
    if (!show) RaiseFailFastException(NULL, NULL, 0);
    SetLastError(error);
    show(timeout);
}
