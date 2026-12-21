#pragma once
#include <windows.h>
PVOID WINAPI wow_window_words(HWND);
VOID WINAPI wow_window_words_release(PVOID);
PVOID WINAPI wow_user_borrow_window(HWND);
PVOID WINAPI wow_borrow_mark(void);
VOID WINAPI wow_borrow_pop(PVOID);
