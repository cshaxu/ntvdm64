#include "compat/include/guest_memory_lease.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <string.h>

static int access_valid(uint32_t access)
{
    return access != 0u && (access & ~(GUEST_MEMORY_ACCESS_READ |
        GUEST_MEMORY_ACCESS_WRITE)) == 0u;
}

int guest_memory_lease_context_valid(const guest_memory_lease_context *context)
{
    return context != NULL && context->active <= 1u;
}

guest_memory_lease *guest_memory_lease_prepare(guest_memory_lease_context *context,
    uint32_t address, uint32_t byte_count, uint32_t access)
{
    uint32_t index;
    if (!context || context->active != 1u ||
        !access_valid(access) || byte_count > UINT32_MAX - address) return NULL;
    for (index = 0u; index < GUEST_MEMORY_LEASE_MAXIMUM; ++index) {
        guest_memory_lease *lease = &context->leases[index];
        if (lease->bounce) continue;
        lease->bounce = (uint8_t *)malloc(byte_count == 0u ? 1u : byte_count);
        return lease->bounce ? lease : NULL;
    }
    return NULL;
}

void guest_memory_lease_publish(guest_memory_lease_context *context,
    guest_memory_lease *lease, uint32_t address, uint32_t byte_count, uint32_t access)
{
    lease->epoch = context->epoch;
    lease->address = address;
    lease->byte_count = byte_count;
    lease->access = access;
}
int guest_memory_lease_validate(guest_memory_lease_context *context, guest_memory_lease *lease)
{
    uint32_t index;
    if (!context || context->active != 1u ||
        lease == NULL)
        return 0;
    /* Validate slot ownership before dereferencing an untrusted lease pointer. */
    for (index = 0u; index < GUEST_MEMORY_LEASE_MAXIMUM; ++index)
        if (lease == &context->leases[index])
            return lease->epoch && lease->epoch == context->epoch;
    return 0;
}
void guest_memory_lease_discard(guest_memory_lease *lease)
{
    free(lease->bounce);
    memset(lease, 0, sizeof(*lease));
}

/* Copy-only clients (including original FDC helper threads) never contend for
 * the CPU thread's borrowed slots. Retirement waits only for this bounded
 * provider call, not for hardware work or a new device cancellation protocol. */
int guest_memory_lease_begin(guest_memory_lease_context *context)
{
    int result;
    if (context == NULL) return 0;
    AcquireSRWLockExclusive((PSRWLOCK)&context->copy_lock);
    result = context->active == 0u;
    if (result) {
        if (++context->epoch == 0u) ++context->epoch;
        context->active = 1u;
    }
    ReleaseSRWLockExclusive((PSRWLOCK)&context->copy_lock);
    return result;
}

void guest_memory_lease_end(guest_memory_lease_context *context)
{
    if (context == NULL) return;
    AcquireSRWLockExclusive((PSRWLOCK)&context->copy_lock);
    if (context->active <= 1u) {
        for (uint32_t index = 0; index < GUEST_MEMORY_LEASE_MAXIMUM; ++index)
            if (context->leases[index].bounce) guest_memory_lease_discard(&context->leases[index]);
        context->active = 0u;
    }
    ReleaseSRWLockExclusive((PSRWLOCK)&context->copy_lock);
}

int guest_memory_lease_copy_enter(guest_memory_lease_context *context, uint32_t epoch)
{
    if (context == NULL) return 0;
    AcquireSRWLockShared((PSRWLOCK)&context->copy_lock);
    if (context->active == 1u && context->epoch == epoch) return 1;
    ReleaseSRWLockShared((PSRWLOCK)&context->copy_lock);
    return 0;
}
void guest_memory_lease_copy_leave(guest_memory_lease_context *context)
{
    ReleaseSRWLockShared((PSRWLOCK)&context->copy_lock);
}
