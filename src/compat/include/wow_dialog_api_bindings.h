#ifndef WOW_DIALOG_API_BINDINGS_H
#define WOW_DIALOG_API_BINDINGS_H
#include <windows.h>
BOOL WINAPI wow_original_MapDialogRect(HWND, LPRECT);
BOOL WINAPI wow_user_map_dialog_rect(HWND, LPRECT);
int WINAPI wow_native_DlgDirListA(HWND, LPSTR, int, int, UINT);
int WINAPI wow_native_DlgDirListComboBoxA(HWND, LPSTR, int, int, UINT);
BOOL WINAPI wow_native_DlgDirSelectExA(HWND, LPSTR, int, int);
BOOL WINAPI wow_native_DlgDirSelectComboBoxExA(HWND, LPSTR, int, int);
#endif
