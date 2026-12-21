#pragma once
#include <windows.h>
/* Zero initially. Destroy even after failure. Values stay borrowed until then. */
typedef struct {
    LPPROC_THREAD_ATTRIBUTE_LIST list;
    BOOL initialized;
} win32_process_attributes;
DWORD win32_process_attributes_init(win32_process_attributes *,DWORD_PTR,void *,SIZE_T);
void win32_process_attributes_destroy(win32_process_attributes *);
