#include "lib-win32/process-hook/staging.h"
/* The receiver must link this library and call stage_read/restore itself after
 * the Windows loader has finished. Restore releases the payload allocation.
 * No DLL is added to the target's imports. Same-width suspended targets only. */
DWORD process_hook_stage_payload(HANDLE child,const void *payload,DWORD bytes);
