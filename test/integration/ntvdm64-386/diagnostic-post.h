/* Only diagnostic VxDs can request publication without real worker work.
 * Both observation links call this after encoding and privilege checks. */
#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include "compat/vm/mvdm_vm_notification_interface.h"
#include "compat/vm/mvdm_vm_wake_interface.h"

static int diagnostic_post(uint32_t operation, uint32_t vm, uint64_t generation,
    compat_vm_bridge_result *result)
{
    uint64_t serial = 0;
    ZeroMemory(result, sizeof(*result));
    result->value = 0xffff;
    compat_guest_memory_cpu_access_current()->ica_lock();
    result->status = operation == 248 ? compat_vm_notification_post() :
        compat_vm_wake_publish(vm, generation);
    if (!result->status) result->status = compat_vm_notification_snapshot(&serial);
    compat_guest_memory_cpu_access_current()->ica_unlock();
    if (!result->status) {
        result->serial_low = (uint32_t)serial;
        result->serial_high = (uint32_t)(serial >> 32);
    }
    return 1;
}
