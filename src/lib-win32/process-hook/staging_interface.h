#pragma once
#include <windows.h>
/* Only a newly created, suspended, uncommitted child is accepted by policy;
 * its creator owns rollback on failure. The payload is an opaque byte span. */
typedef DWORD (*lib_win32_process_hook_payload_consumer)(const void *,DWORD,DWORD,void *);
DWORD lib_win32_process_hook_stage_process(HANDLE child,const char *dll,const void *payload,DWORD bytes);
DWORD lib_win32_process_hook_stage_read(lib_win32_process_hook_payload_consumer consume,void *context,BOOL *out_found);
DWORD lib_win32_process_hook_stage_restore(void);
