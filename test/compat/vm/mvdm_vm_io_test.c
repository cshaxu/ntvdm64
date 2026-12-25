/* Compile the real provider with one failure seam, confined to this fixture. */
#include "compat/vm/mvdm_vm_io_interface.h"
extern HANDLE vm_io_reset_failure;
static BOOL compat_vm_test_reset_ready(HANDLE ready)
{
    if (ready == vm_io_reset_failure) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    return ResetEvent(ready);
}
#define ResetEvent compat_vm_test_reset_ready
#include "compat/vm/vm_input.c"
#include "compat/vm/vm_io.c"
#undef ResetEvent
