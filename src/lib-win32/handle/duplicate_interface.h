#pragma once
#include <windows.h>
typedef BOOL (WINAPI *lib_win32_handle_compare_fn)(HANDLE, HANDLE);
EXTERN_C lib_win32_handle_compare_fn lib_win32_handle_compare_provider(void);
/* The target owns the duplicate. Serialize remote release with its use. */
EXTERN_C DWORD lib_win32_handle_duplicate(HANDLE from, HANDLE source, HANDLE to, HANDLE *out_handle);
EXTERN_C void lib_win32_handle_close_remote(HANDLE owner, HANDLE remote);
static __inline void lib_win32_handle_discard(HANDLE *slot)
{
    if(slot && *slot){CloseHandle(*slot);*slot=NULL;}
}
