#include "include/mvdm_cpu_access.h"
#include "compat/include/mvdm_vm_notification.h"
#include "include/mvdm_vm_bridge.h"
#include "compat/include/mvdm_vm_wake.h"
#include "compat/include/mvdm_vm_continuation_store.h"
#include "compat/include/mvdm_vm_guest_io.h"
#include "include/mvdm_vm_ingress.h"
#include "compat/include/mvdm_vm_command_entry.h"
#include "compat/include/mvdm_vm_input.h"
#include "compat/include/mvdm_softpc_worker_exit.h"

void mvdm_vm_bridge_bop(uint32_t operation,
    uint32_t low, uint32_t high, uint32_t vm, int protected_ring0,
    mvdm_vm_bridge_result *result)
{
    uint64_t serial = ((uint64_t)high << 32) | low;
    WORD irq = 0xffff;
    mvdm_vm_wake_identity wake;
    result->value = 0xffff;
    result->serial_low = result->serial_high = 0;
    result->status = ERROR_ACCESS_DENIED;
    if (!protected_ring0) return;
    switch (operation) {
    case 0: result->status = mvdm_vm_notification_open(&irq); break;
    case 1: result->status = high ? ERROR_INVALID_PARAMETER : mvdm_vm_ingress_register(low); break;
    case 2:
        mvdm_cpu_access_current()->ica_lock();
        result->status = mvdm_vm_notification_snapshot(&serial);
        mvdm_cpu_access_current()->ica_unlock();
        break;
    case 3:
        mvdm_vm_ingress_reset();
        mvdm_cpu_access_current()->ica_lock();
        result->status = mvdm_vm_notification_close();
        if (!result->status) {
            mvdm_vm_continuation_reset();
            mvdm_vm_wake_reset();
        }
        mvdm_cpu_access_current()->ica_unlock();
        break;
    case 4: result->status = mvdm_vm_wake_register(vm, serial); break;
    case 5:
        mvdm_cpu_access_current()->ica_lock();
        result->status = mvdm_vm_wake_retire(vm, serial);
        if (!result->status) mvdm_vm_continuation_retire(vm, serial);
        mvdm_cpu_access_current()->ica_unlock();
        break;
    case 6:
        /* Acknowledge only the observed serial, never a later post. */
        mvdm_cpu_access_current()->ica_lock();
        result->status = mvdm_vm_wake_take(&wake);
        if (result->status == ERROR_NO_MORE_ITEMS) {
            DWORD error = mvdm_vm_notification_acknowledge(serial);
            if (error) result->status = error;
        }
        mvdm_cpu_access_current()->ica_unlock();
        if (!result->status) {
            result->value = wake.vm;
            result->serial_low = (uint32_t)wake.generation;
            result->serial_high = (uint32_t)(wake.generation >> 32);
        }
        return;
    case 7:
        result->status = mvdm_vm_command_admit(vm, low, high, &serial);
        result->value = (uint32_t)serial;
        result->serial_low = (uint32_t)(serial >> 32);
        return;
    case 8: {
        mvdm_vm_completion completion;
        result->value = 0;
        result->status = mvdm_vm_continuation_consume(serial, vm, &completion);
        if (!result->status) {
            result->status = completion.error;
            result->value = completion.exit_code;
            result->serial_low = completion.reentry;
        }
        return;
    }
    case 9: case 10:
        result->status = mvdm_vm_application_bop(operation == 10, vm, low, high);
        break;
    case 11:
        result->status = mvdm_vm_input_bios_key_bop(mvdm_softpc_exit_rundown,
            vm, low, high);
        break;
    case 13:
        result->status = mvdm_vm_input_mouse_bop(mvdm_softpc_exit_rundown,
            vm, low, high);
        break;
    case 12:
        result->status = mvdm_vm_executor_return_key_bop(vm, low, high,
            &result->value, &result->serial_low);
        return;
    default: result->status = ERROR_INVALID_FUNCTION; break;
    }
    if (!result->status) {
        result->value = irq;
        if (operation == 2) {
            result->serial_low = (uint32_t)serial;
            result->serial_high = (uint32_t)(serial >> 32);
        }
    }
}
