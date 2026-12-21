#pragma once
#include <windows.h>
typedef UINT (WINAPI *wow_common_hook)(HWND,UINT,WPARAM,LPARAM);
typedef struct {wow_common_hook dialog,setup,find;} wow_common_dialog_callbacks;
BOOL WINAPI wow_common_dialog_bind(const wow_common_dialog_callbacks *);
UINT WINAPI WCD32DialogProc(HWND,UINT,WPARAM,LPARAM);
UINT WINAPI WCD32PrintSetupDialogProc(HWND,UINT,WPARAM,LPARAM);
UINT WINAPI WCD32FindReplaceDialogProc(HWND,UINT,WPARAM,LPARAM);
