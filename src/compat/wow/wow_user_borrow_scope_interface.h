#pragma once
#include <windows.h>
typedef ULONG_PTR KHANDLE;
typedef struct tagWW { DWORD style,ExStyle,state; KHANDLE hModule; WORD fnid,hMod16; } WW;
typedef struct compat_wow_window_borrow {
    WW view;
    HWND window;
    struct compat_wow_window_borrow *previous;
} compat_wow_window_borrow;
PVOID WINAPI compat_wow_window_words(HWND,compat_wow_window_borrow *);
VOID WINAPI compat_wow_window_words_release(compat_wow_window_borrow *);
PVOID WINAPI compat_wow_user_borrow_window(HWND);
PVOID WINAPI compat_wow_borrow_mark(void);
VOID WINAPI compat_wow_borrow_pop(PVOID);
