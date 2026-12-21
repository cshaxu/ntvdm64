#pragma once
#include <windows.h>
typedef ULONG_PTR KHANDLE;
typedef struct tagWW { DWORD style,ExStyle,state; KHANDLE hModule; WORD fnid,hMod16; } WW;
typedef struct wow_window_borrow {
    WW view;
    HWND window;
    struct wow_window_borrow *previous;
} wow_window_borrow;
PVOID WINAPI wow_window_words(HWND,wow_window_borrow *);
VOID WINAPI wow_window_words_release(wow_window_borrow *);
PVOID WINAPI wow_user_borrow_window(HWND);
PVOID WINAPI wow_borrow_mark(void);
VOID WINAPI wow_borrow_pop(PVOID);
