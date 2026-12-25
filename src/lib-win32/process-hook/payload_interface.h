#pragma once
#include <windows.h>
/* A freshly-created suspended process is borrowed, and the caller must abort
 * it on failure. The receiver owns removal after successful delivery. A target
 * may hold at most one direct payload; creation and take occur before the
 * target is handed to application code and are not concurrent. The data is not
 * an authentication token; its consumer must validate the copied contents. */
typedef DWORD (*lib_win32_process_hook_payload_reader)(const void *,DWORD,void *);
DWORD lib_win32_process_hook_payload_write(HANDLE child,const void *payload,DWORD bytes);
DWORD lib_win32_process_hook_payload_take(lib_win32_process_hook_payload_reader consume,void *context,BOOL *out_found);
