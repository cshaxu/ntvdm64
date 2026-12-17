/* Only diagnostic VxDs can request publication without real worker work.
 * Both observation links call this after signature and privilege checks. */
#include "compat/include/mvdm_vm_notification.h"
#include "compat/include/mvdm_vm_wake.h"

static int diagnostic_post(uint32_t operation, uint32_t vm, uint64_t generation,
    mvdm_vm_bridge_result *result)
{
    uint64_t serial = 0;
    ZeroMemory(result, sizeof(*result));
    result->value = 0xffff;
    result->status = operation == 248 ? mvdm_vm_notification_post(&serial) :
        mvdm_vm_wake_publish(vm, generation, &serial);
    if (!result->status) {
        result->serial_low = (uint32_t)serial;
        result->serial_high = (uint32_t)(serial >> 32);
    }
    return 1;
}
