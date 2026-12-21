#pragma once
#include <windows.h>
LPVOID WINAPI mvdm_nt_memory_virtual_alloc(LPVOID,SIZE_T,DWORD,DWORD);
BOOL WINAPI mvdm_nt_memory_virtual_free(LPVOID,SIZE_T,DWORD);
#ifdef CCPU_HOST_ALLOCATOR
#define VirtualAlloc mvdm_nt_memory_virtual_alloc
#define VirtualFree mvdm_nt_memory_virtual_free
#endif
