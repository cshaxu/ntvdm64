#ifndef TEST_GUEST_MEMORY_FIXTURE_H
#define TEST_GUEST_MEMORY_FIXTURE_H

#include "../../src/ntvdm-exe/softpc/mvdm_softpc_guest_memory.h"
#include "guest_memory_provider.h"

static __inline int fixture_session_memory_begin(ntvdm_exe_session *owner, void *memory,
    fixture_read_memory_fn read, fixture_write_memory_fn write)
{
    return read && write && ntvdm_exe_session_guest_memory_begin(owner) &&
        fixture_memory_bind(memory, read, write);
}

#endif
