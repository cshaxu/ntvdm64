#ifndef MVDM_NT_MEMORY_WIN32_H
#define MVDM_NT_MEMORY_WIN32_H
#include <windows.h>

/* Preserve nt_mem's original Win32 calls. Only its compilation unit enables
 * the aliases; ordinary host allocations retain native API behavior. */
LPVOID WINAPI mvdm_nt_memory_virtual_alloc(LPVOID address, SIZE_T size,
    DWORD type, DWORD protection);
BOOL WINAPI mvdm_nt_memory_virtual_free(LPVOID address, SIZE_T size, DWORD type);

#ifdef MVDM_NT_MEMORY_BINDING
#define VirtualAlloc mvdm_nt_memory_virtual_alloc
#define VirtualFree mvdm_nt_memory_virtual_free
#endif
#endif
