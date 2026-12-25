#include "../../../../support/guest_memory_provider.h"
#include "compat/include/guest_location.h"
#include "compat/include/host_context.h"

#include <string.h>

typedef struct mvdm_host_ccpu386_test_fixture_memory {
    uint8_t bytes[0x20000];
    int reject_write;
} mvdm_host_ccpu386_test_fixture_memory;

static int mvdm_host_ccpu386_test_read_memory(void *context, uint32_t address, uint8_t *bytes,
    uint32_t byte_count)
{
    mvdm_host_ccpu386_test_fixture_memory *memory = (mvdm_host_ccpu386_test_fixture_memory *)context;
    if (memory == NULL || bytes == NULL || address > sizeof(memory->bytes) ||
        byte_count > sizeof(memory->bytes) - address) return 0;
    memcpy(bytes, memory->bytes + address, byte_count);
    return 1;
}

static int mvdm_host_ccpu386_test_write_memory(void *context, uint32_t address, uint8_t const *bytes,
    uint32_t byte_count)
{
    mvdm_host_ccpu386_test_fixture_memory *memory = (mvdm_host_ccpu386_test_fixture_memory *)context;
    if (memory != NULL && memory->reject_write) return 0;
    if (memory == NULL || bytes == NULL || address > sizeof(memory->bytes) ||
        byte_count > sizeof(memory->bytes) - address) return 0;
    memcpy(memory->bytes + address, bytes, byte_count);
    return 1;
}

int main(void)
{
    mvdm_host_ccpu386_test_fixture_memory memory;
    guest_memory_lease_context leases = {0};
    compat_host_context instance = {0};
    mvdm_guest_location location;
    mvdm_guest_location_lease lease;
    uint8_t replacement[] = { 0xa1u, 0xb2u, 0xc3u };
    uint32_t address = 0x12396u;

    memset(&memory, 0, sizeof(memory));
    instance.state = COMPAT_WORKER_HOST_CONTEXT_ACTIVE;
    instance.guest_memory = &leases;
    if (!fixture_lease_memory_begin(&leases, &memory, mvdm_host_ccpu386_test_read_memory,
            mvdm_host_ccpu386_test_write_memory) || !COMPAT_WORKER_HOST_CONTEXT_BIND(&instance) ||
        !mvdm_guest_location_set_real_mode(&location, 0x1234u, 0x0056u) ||
        !mvdm_guest_location_acquire(&location, 9u,
            GUEST_MEMORY_ACCESS_READ | GUEST_MEMORY_ACCESS_WRITE, &lease))
        return 1;
    if (lease.bytes == NULL || lease.lease == NULL || lease.lease->address != address)
        return 2;
    memset(lease.bytes, 0xa5, 9u);
    if (!mvdm_guest_location_release(&lease, 1) ||
        memory.bytes[address] != 0xa5 || memory.bytes[address + 8u] != 0xa5)
        return 3;
    if (!mvdm_guest_location_set_real_mode(&location, 0x1234u, 0x0056u) ||
        !mvdm_guest_location_acquire(&location, 1u, GUEST_MEMORY_ACCESS_READ,
            &lease) || !mvdm_guest_location_release(&lease, 0)) return 4;
    if (!mvdm_guest_location_acquire(&location, 0u, GUEST_MEMORY_ACCESS_WRITE,
            &lease) || lease.bytes == NULL || lease.lease == NULL ||
        !mvdm_guest_location_release(&lease, 1) ||
        !mvdm_guest_location_acquire_vm(&location, 0u, 0u,
            GUEST_MEMORY_ACCESS_WRITE, &lease) ||
        !mvdm_guest_location_release(&lease, 1) ||
        !mvdm_guest_location_copy_to_guest(&location, replacement, 0u)) return 13;
    if (!mvdm_guest_location_acquire_vm(&location, UINT32_MAX - address, 0u,
            GUEST_MEMORY_ACCESS_READ, &lease) ||
        !mvdm_guest_location_release(&lease, 0) ||
        mvdm_guest_location_acquire_vm(&location, UINT32_MAX - address, 1u,
            GUEST_MEMORY_ACCESS_READ, &lease) ||
        mvdm_guest_location_acquire_vm(&location, UINT32_MAX - address + 1u, 0u,
            GUEST_MEMORY_ACCESS_READ, &lease)) return 14;
    memory.bytes[0x90u] = 'A';
    memory.bytes[0x91u] = 'B';
    memory.bytes[0x92u] = 0u;
    if (!mvdm_guest_location_set_real_mode(&location, 0u, 0x90u) ||
        !mvdm_guest_location_acquire(&location, 3u, GUEST_MEMORY_ACCESS_READ,
            &lease)) return 7;
    if (memcmp(lease.bytes, "AB", 3u) != 0 ||
        !mvdm_guest_location_release(&lease, 0)) return 7;
    if (!mvdm_guest_location_copy_to_guest(&location, replacement,
        (uint32_t)sizeof(replacement)) ||
        memcmp(memory.bytes + 0x90u, replacement, sizeof(replacement)) != 0)
        return 8;
    if (!mvdm_guest_location_set_real_mode(&location, 0xffffu, 0xffffu) ||
        mvdm_guest_location_acquire(&location, 1u, GUEST_MEMORY_ACCESS_READ,
            &lease)) return 10;
    /* Failed acquisition and failed commit both leave an empty wrapper.
     * DEM's common failure exit may discard it without a second active flag. */
    if (lease.lease != NULL || lease.bytes != NULL ||
        mvdm_guest_location_release(&lease, 0)) return 15;
    if (!mvdm_guest_location_set_real_mode(&location, 0u, 0x90u) ||
        !mvdm_guest_location_acquire(&location, 1u,
            GUEST_MEMORY_ACCESS_WRITE, &lease)) return 16;
    memory.reject_write = 1;
    if (mvdm_guest_location_release(&lease, 1) || lease.lease != NULL ||
        lease.bytes != NULL || mvdm_guest_location_release(&lease, 0)) return 17;
    {
        guest_memory_lease_context other_leases = {0};
        compat_host_context other = {0};
        mvdm_guest_location_lease saved;
        if (!mvdm_guest_location_acquire(&location, 1u,
                GUEST_MEMORY_ACCESS_READ, &lease)) return 18;
        saved = lease;
        if (!COMPAT_WORKER_HOST_CONTEXT_UNBIND(&instance)) return 19;
        if (mvdm_guest_location_release(&lease, 0) || lease.lease != saved.lease ||
                lease.bytes != saved.bytes || !saved.lease->epoch) return 27;
        other.state = COMPAT_WORKER_HOST_CONTEXT_ACTIVE;
        other.guest_memory = &other_leases;
        if (!fixture_lease_memory_begin(&other_leases, &memory, mvdm_host_ccpu386_test_read_memory, mvdm_host_ccpu386_test_write_memory) ||
                !COMPAT_WORKER_HOST_CONTEXT_BIND(&other)) return 20;
        if (mvdm_guest_location_release(&lease, 0) || lease.lease || lease.bytes ||
                !saved.lease->epoch) return 21;
        if (!COMPAT_WORKER_HOST_CONTEXT_UNBIND(&other) || !COMPAT_WORKER_HOST_CONTEXT_BIND(&instance))
            return 22;
        compat_guest_memory_lease_end(&other_leases);
        compat_worker_host_context_dispose(&other);
        lease = saved;
        if (!mvdm_guest_location_release(&lease, 0)) return 23;
        /* Seed an inactive owner to test lease admission, not cancellation policy. */
        instance.state = COMPAT_WORKER_HOST_CONTEXT_CANCELLED;
        if (mvdm_guest_location_acquire(&location, 1u, GUEST_MEMORY_ACCESS_READ,
                    &lease) || lease.lease || lease.bytes) return 24;
    }
    if (!COMPAT_WORKER_HOST_CONTEXT_UNBIND(&instance)) return 11;
    memset(&lease, 0xa5, sizeof(lease));
    if (mvdm_guest_location_acquire(&location, 1u, GUEST_MEMORY_ACCESS_READ,
            &lease) || lease.lease || lease.bytes) return 25;
    memset(&lease, 0xa5, sizeof(lease));
    if (mvdm_guest_location_acquire_vm(&location, 0u, 0u,
            GUEST_MEMORY_ACCESS_READ, &lease) || lease.lease || lease.bytes) return 26;
    compat_guest_memory_lease_end(&leases);
    compat_worker_host_context_dispose(&instance);
    return 0;
}
