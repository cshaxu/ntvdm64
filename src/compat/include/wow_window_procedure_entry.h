#pragma once
#include <windows.h>
typedef DWORD (WINAPI *wow_window_callback)(HWND,UINT,UINT,LONG,DWORD,PVOID);
typedef struct wow_window_dispatch_target {
    DWORD procedure;
    wow_window_callback callback;
    BOOL wow_encoded;
} wow_window_dispatch_target;
WNDPROC WINAPI wow_window_entry_for_guest(const wow_window_dispatch_target *);
BOOL WINAPI compat_wow_window_entry_guest_target(WNDPROC,wow_window_dispatch_target *);
LRESULT CALLBACK compat_wow_window_class_creation_proc(HWND,UINT,WPARAM,LPARAM);
#define SCDLG_CLIENT 1
#define SCDLG_ANSI 2
#define SCDLG_NOREVALIDATE 4
#define COMPAT_WOW_SCDLG_16_BIT 8
#define DDL_VALID (DDL_READONLY | DDL_HIDDEN | DDL_SYSTEM | DDL_DIRECTORY | DDL_ARCHIVE | DDL_POSTMSGS | DDL_DRIVES | DDL_EXCLUSIVE)
int WINAPI DialogBoxIndirectParamAorW(HINSTANCE,LPCDLGTEMPLATEW,HWND,WNDPROC,LPARAM,DWORD);
