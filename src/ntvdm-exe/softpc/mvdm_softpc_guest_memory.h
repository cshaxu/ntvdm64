#pragma once
#include "ntvdm-exe/session/session.h"
#include "compat/include/guest_memory_access.h"
#ifdef __cplusplus
extern "C" {
#endif
int ccpu_guest_memory_acquire(const compat_host_context *, uint32_t address,
    uint32_t count, uint32_t access, guest_memory_lease **, uint8_t **);
int ccpu_guest_memory_release(const compat_host_context *, guest_memory_lease *, int commit);
#ifdef __cplusplus
}
#endif
