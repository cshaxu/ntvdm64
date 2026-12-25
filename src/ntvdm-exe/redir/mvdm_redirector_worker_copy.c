#include "common/guest-memory/redirector_interface.h"
#include "compat/guest-memory/mvdm_softpc_effective_address_interface.h"
#include "compat/include/guest_memory_access.h"

int mvdm_redirector_worker_copy_from(uint16_t seg, uint16_t off, uint8_t *out, uint32_t n)
{
    ULONG linear;
    return mvdm_softpc_effective_address(seg, off, &linear) ?
        mvdm_softpc_guest_memory_copy_from(linear, out, n) : 0;
}
int mvdm_redirector_worker_copy_to(uint16_t seg, uint16_t off, const uint8_t *in, uint32_t n)
{
    ULONG linear;
    return mvdm_softpc_effective_address(seg, off, &linear) ?
        mvdm_softpc_guest_memory_copy_to(linear, in, n) : 0;
}
