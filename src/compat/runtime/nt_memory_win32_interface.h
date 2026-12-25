#pragma once
#include <windows.h>
LPVOID WINAPI compat_runtime_nt_memory_virtual_alloc(LPVOID,SIZE_T,DWORD,DWORD);
BOOL WINAPI compat_runtime_nt_memory_virtual_free(LPVOID,SIZE_T,DWORD);
#ifdef CCPU_HOST_ALLOCATOR
#define VirtualAlloc compat_runtime_nt_memory_virtual_alloc
#define VirtualFree compat_runtime_nt_memory_virtual_free
#endif
