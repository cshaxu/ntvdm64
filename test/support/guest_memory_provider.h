#ifndef TEST_GUEST_MEMORY_PROVIDER_H
#define TEST_GUEST_MEMORY_PROVIDER_H

#include "compat/include/guest_memory_lease.h"

/* Caller unit tests substitute only the address-space provider. Production B
 * has no provider registry. Real translation is checked by the CCPU fixture. */
typedef int (*fixture_read_memory_fn)(void *, uint32_t, uint8_t *, uint32_t);
typedef int (*fixture_write_memory_fn)(void *, uint32_t, const uint8_t *, uint32_t);
static struct fixture_memory_binding {
    guest_memory_lease_context *owner;
    void *memory;
    fixture_read_memory_fn read;
    fixture_write_memory_fn write;
} fixture_memory_bindings[2];

static __inline int fixture_memory_bind(guest_memory_lease_context *owner, void *memory,
    fixture_read_memory_fn read, fixture_write_memory_fn write)
{
    unsigned i;
    for (i = 0; i < 2; ++i) {
        if (!fixture_memory_bindings[i].owner || fixture_memory_bindings[i].owner == owner) {
            fixture_memory_bindings[i].owner = owner;
            fixture_memory_bindings[i].memory = memory;
            fixture_memory_bindings[i].read = read;
            fixture_memory_bindings[i].write = write;
            return 1;
        }
    }
    return 0;
}
static __inline int fixture_lease_memory_begin(guest_memory_lease_context *owner, void *memory,
    fixture_read_memory_fn read, fixture_write_memory_fn write)
{
    return read && write && guest_memory_lease_begin(owner) &&
        fixture_memory_bind(owner, memory, read, write);
}
int ccpu_guest_memory_transfer(guest_memory_lease_context *owner,
    uint32_t address, uint8_t *bytes, uint32_t count, int write)
{
    unsigned i;
    for (i = 0; i < 2; ++i) {
        struct fixture_memory_binding *binding = &fixture_memory_bindings[i];
        if (binding->owner == owner)
            return write ? binding->write(binding->memory, address, bytes, count)
                         : binding->read(binding->memory, address, bytes, count);
    }
    return 0;
}
#endif
