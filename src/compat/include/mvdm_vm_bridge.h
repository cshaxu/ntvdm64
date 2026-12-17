#ifndef MVDM_VM_BRIDGE_H
#define MVDM_VM_BRIDGE_H
#include <stdint.h>
#include <windows.h>

typedef struct {
    uint32_t status, value, serial_low, serial_high;
} mvdm_vm_bridge_result;

enum { MVDM_VM_DEVICE_BOP = 0xb2 };
/* Startup-only borrowed slot; B retains no pointer into the original vector.
 * Caller selects the product extension slot before guest execution. */
BOOL ntvdm_vm_services_initialize(void (**slot)(void));

void mvdm_vm_bridge_bop(uint32_t operation,
    uint32_t serial_low, uint32_t serial_high, uint32_t vm, int protected_ring0,
    mvdm_vm_bridge_result *result);
#endif
