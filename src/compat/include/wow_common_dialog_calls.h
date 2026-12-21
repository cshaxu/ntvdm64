#pragma once
#include <windows.h>
#include <commdlg.h>
BOOL WINAPI wow_native_choose_color(LPCHOOSECOLORA);
BOOL WINAPI wow_native_choose_font(LPCHOOSEFONTA);
BOOL WINAPI wow_native_open_file(LPOPENFILENAMEA);
BOOL WINAPI wow_native_save_file(LPOPENFILENAMEA);
BOOL WINAPI wow_native_print_dialog(LPPRINTDLGA);
HWND WINAPI wow_native_find_text(LPFINDREPLACEA);
HWND WINAPI wow_native_replace_text(LPFINDREPLACEA);
#ifdef WOW_COMMON_DIALOG_BINDING
#define ChooseColorA wow_native_choose_color
#define ChooseFontA wow_native_choose_font
#define GetOpenFileNameA wow_native_open_file
#define GetSaveFileNameA wow_native_save_file
#define PrintDlgA wow_native_print_dialog
#define FindTextA wow_native_find_text
#define ReplaceTextA wow_native_replace_text
#endif
