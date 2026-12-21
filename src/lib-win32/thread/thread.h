#pragma once
#include <windows.h>
typedef struct {
    DWORD (__cdecl *cdecl_entry)(void *);
    LPTHREAD_START_ROUTINE winapi_entry;
    void (__cdecl *void_parameter_entry)(void *);
} win32_thread_entry;
typedef struct {
    win32_thread_entry entry;
    void *argument,*owner;
    const char *name;
    int (*enter)(void *,const char *);
    void (*finish)(void);
} win32_thread_start;
HANDLE win32_thread_create(LPSECURITY_ATTRIBUTES,SIZE_T,const win32_thread_start *,DWORD,PDWORD);
