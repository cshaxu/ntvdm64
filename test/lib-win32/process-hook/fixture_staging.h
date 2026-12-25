#include "lib-win32/process-hook/staging_interface.h"
/* The receiver must link this library and read and restore staging itself after
 * the Windows loader has finished. Restore releases the payload allocation.
 * No DLL is added to the target's imports. Same-width suspended targets only. */
DWORD lib_win32_process_hook_test_stage_payload(HANDLE child,const void *payload,DWORD bytes);
