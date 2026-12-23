
#include <windows.h>
#include "wow_user_object_bindings.h"
static HWND native_window(HWND w) {
    ULONG_PTR id=(ULONG_PTR)w;
    return id==LOWORD(id) || (LONG_PTR)w==(SHORT)id ? wow_user_window_public_handle(w):w;
}
static DWORD WINAPI owner(HWND w,LPDWORD process) {
    return GetWindowThreadProcessId(native_window(w),process);
}
#define GetWindowThreadProcessId owner

HWND WINAPI wow_user_find_window(LPCSTR,LPCSTR);
#undef FindWindow
#define FindWindow wow_user_find_window

/* Word and long writes require a full HWND. USER accepts short reads. */
#define SetWindowWord(w,i,v) SetWindowWord(native_window(w),i,v)
#define SetWindowLongA(w,i,v) SetWindowLongA(native_window(w),i,v)
