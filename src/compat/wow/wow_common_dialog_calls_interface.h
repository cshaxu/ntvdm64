#pragma once
#include <windows.h>
#include <commdlg.h>
BOOL WINAPI compat_wow_native_choose_color(LPCHOOSECOLORA);
BOOL WINAPI compat_wow_native_choose_font(LPCHOOSEFONTA);
BOOL WINAPI compat_wow_native_open_file(LPOPENFILENAMEA);
BOOL WINAPI compat_wow_native_save_file(LPOPENFILENAMEA);
BOOL WINAPI compat_wow_native_print_dialog(LPPRINTDLGA);
HWND WINAPI compat_wow_native_find_text(LPFINDREPLACEA);
HWND WINAPI compat_wow_native_replace_text(LPFINDREPLACEA);
#ifdef WOW_COMMON_DIALOG_BINDING
#define ChooseColorA compat_wow_native_choose_color
#define ChooseFontA compat_wow_native_choose_font
#define GetOpenFileNameA compat_wow_native_open_file
#define GetSaveFileNameA compat_wow_native_save_file
#define PrintDlgA compat_wow_native_print_dialog
#define FindTextA compat_wow_native_find_text
#define ReplaceTextA compat_wow_native_replace_text
#endif
