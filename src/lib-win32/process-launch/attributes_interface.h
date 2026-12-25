#pragma once
#include <windows.h>
/* Zero initially. Destroy even after failure. Values stay borrowed until then. */
typedef struct {
    LPPROC_THREAD_ATTRIBUTE_LIST list;
    BOOL initialized;
} lib_win32_process_launch_attributes;
DWORD lib_win32_process_launch_attributes_init(lib_win32_process_launch_attributes *,DWORD_PTR,void *,SIZE_T);
void lib_win32_process_launch_attributes_destroy(lib_win32_process_launch_attributes *);
