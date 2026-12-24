#pragma once
#include <windows.h>
typedef BOOL (WINAPI *win32_handle_compare_fn)(HANDLE, HANDLE);
EXTERN_C win32_handle_compare_fn win32_handle_compare_provider(void);
/* The target owns the duplicate. Serialize remote release with its use. */
EXTERN_C DWORD win32_handle_duplicate(HANDLE from, HANDLE source, HANDLE to, HANDLE *output);
EXTERN_C void win32_handle_close_remote(HANDLE owner, HANDLE remote);
static __inline void win32_handle_discard(HANDLE *slot)
{
    if(slot && *slot){CloseHandle(*slot);*slot=NULL;}
}
