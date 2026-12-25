
#include <windows.h>
#include "../xp-abi/wow_user_object_bindings.h"
static HWND compat_wow_native_window(HWND w) {
    ULONG_PTR id=(ULONG_PTR)w;
    return id==LOWORD(id) || (LONG_PTR)w==(SHORT)id ? wow_user_window_public_handle(w):w;
}
static DWORD WINAPI owner(HWND w,LPDWORD process) {
    return GetWindowThreadProcessId(compat_wow_native_window(w),process);
}
#define GetWindowThreadProcessId owner

HWND WINAPI compat_wow_user_find_window(LPCSTR,LPCSTR);
#undef FindWindow
#define FindWindow compat_wow_user_find_window

/* Word and long writes require a full HWND. USER accepts short reads. */
#define SetWindowWord(w,i,v) SetWindowWord(compat_wow_native_window(w),i,v)
#define SetWindowLongA(w,i,v) SetWindowLongA(compat_wow_native_window(w),i,v)
