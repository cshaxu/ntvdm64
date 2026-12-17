#include "include/mvdm_vm_bridge.h"

#include "include/mvdm_cpu_access.h"

static void vm_device_bop(void)
{
    const mvdm_cpu_access *cpu = mvdm_cpu_access_current();
    mvdm_vm_bridge_result result;
    int ring0 = cpu->protected_mode() && !cpu->virtual_mode() && cpu->privilege() == 0;
    mvdm_vm_bridge_bop(ring0 ? cpu->bop_operation() : 0, cpu->edx(), cpu->esi(),
                       cpu->ebx(), ring0, &result);
    cpu->set_eax(result.status);
    cpu->set_ebx(result.value);
    cpu->set_edx(result.serial_low);
    cpu->set_esi(result.serial_high);
    cpu->set_carry(result.status != 0);
}

BOOL ntvdm_vm_services_initialize(void (**slot)(void))
{
    const mvdm_cpu_access *cpu = mvdm_cpu_access_current();
    if (!slot) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    if (*slot == vm_device_bop) return TRUE;
    if (*slot != cpu->illegal_bop) {
        SetLastError(ERROR_INVALID_STATE);
        return FALSE;
    }
    *slot = vm_device_bop;
    return TRUE;
}
