#pragma once
#include <windows.h>
typedef UINT (WINAPI *compat_wow_common_hook)(HWND,UINT,WPARAM,LPARAM);
typedef struct {compat_wow_common_hook dialog,setup,find;} compat_wow_common_dialog_callbacks;
BOOL WINAPI compat_wow_common_dialog_bind(const compat_wow_common_dialog_callbacks *);
UINT WINAPI WCD32DialogProc(HWND,UINT,WPARAM,LPARAM);
UINT WINAPI WCD32PrintSetupDialogProc(HWND,UINT,WPARAM,LPARAM);
UINT WINAPI WCD32FindReplaceDialogProc(HWND,UINT,WPARAM,LPARAM);
