#ifndef TEST_GUEST_MEMORY_FIXTURE_H
#define TEST_GUEST_MEMORY_FIXTURE_H

#include "../../src/ntvdm-exe/softpc/include/mvdm_softpc_guest_memory.h"
#include "../support/guest_memory_provider.h"

static __inline int fixture_session_memory_begin(session *owner, void *memory,
    fixture_read_memory_fn read, fixture_write_memory_fn write)
{
    return read && write && session_guest_memory_begin(owner) &&
        fixture_memory_bind(&owner->guest_memory_lease, memory, read, write);
}

#endif
