#pragma once
#include <windows.h>
typedef BOOL (WINAPI *lib_win32_process_hook_create_w)(LPCWSTR,LPWSTR,LPSECURITY_ATTRIBUTES,
    LPSECURITY_ATTRIBUTES,BOOL,DWORD,LPVOID,LPCWSTR,LPSTARTUPINFOW,LPPROCESS_INFORMATION);
typedef DWORD (*lib_win32_process_hook_helper_apply)(HANDLE,const void *,DWORD,PCWSTR,void *);
/* Payload is 1..65536 bytes and must have even length for the following WCHAR
 * path. Odd lengths fail before allocation or helper creation. Child is borrowed;
 * its creator must abort the uncommitted child on installation failure. */
DWORD lib_win32_process_hook_install_helper(HANDLE,PCWSTR,const void *,DWORD,lib_win32_process_hook_create_w);
/* Parse ordinal-1 arguments; a module also requests load-time admission. */
PCWSTR lib_win32_process_hook_helper_arguments(HINSTANCE);
DWORD lib_win32_process_hook_run_helper(lib_win32_process_hook_helper_apply,void *);
