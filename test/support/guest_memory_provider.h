#ifndef TEST_GUEST_MEMORY_PROVIDER_H
#define TEST_GUEST_MEMORY_PROVIDER_H

#include "compat/include/guest_memory_lease.h"

/* Caller unit tests substitute only the address-space provider. Production B
 * has no provider registry. Real translation is checked by the CCPU fixture. */
typedef int (*fixture_read_memory_fn)(void *, uint32_t, uint8_t *, uint32_t);
typedef int (*fixture_write_memory_fn)(void *, uint32_t, const uint8_t *, uint32_t);
/* Select one address space independently of the lease owner, as CCPU does. */
static struct {
    void *memory;
    fixture_read_memory_fn read;
    fixture_write_memory_fn write;
} fixture_provider;

static __inline int fixture_memory_bind(void *memory,
    fixture_read_memory_fn read, fixture_write_memory_fn write)
{
    fixture_provider.memory = memory;
    fixture_provider.read = read;
    fixture_provider.write = write;
    return 1;
}
static __inline int fixture_lease_memory_begin(guest_memory_lease_context *owner, void *memory,
    fixture_read_memory_fn read, fixture_write_memory_fn write)
{
    return read && write && compat_guest_memory_lease_begin(owner) &&
        fixture_memory_bind(memory, read, write);
}
int ccpu_guest_memory_transfer(uint32_t address, uint8_t *bytes, uint32_t count, int write)
{
    if (write) return fixture_provider.write(fixture_provider.memory, address, bytes, count);
    return fixture_provider.read(fixture_provider.memory, address, bytes, count);
}
#endif
