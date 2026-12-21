
#include <windows.h>
#include "wow_user_object_bindings.h"
static HWND native_window(HWND h)
{
    if((DWORD)h!=LOWORD(h)&&(LONG)h!=(SHORT)LOWORD(h))return h;
    return wow_user_window_public_handle(h);
}
static DWORD WINAPI owner(HWND h,LPDWORD pid)
{
    return GetWindowThreadProcessId(native_window(h),pid);
}
#define GetWindowThreadProcessId owner

HWND WINAPI wow_user_find_window(LPCSTR,LPCSTR);
#undef FindWindow
#define FindWindow wow_user_find_window

/* Word and long writes require a full HWND. USER accepts short reads. */
#define SetWindowWord(w,i,v) SetWindowWord(native_window(w),i,v)
#define SetWindowLongA(w,i,v) SetWindowLongA(native_window(w),i,v)
