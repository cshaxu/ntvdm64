#pragma once
#include "guest_memory_lease.h"
int mvdm_softpc_guest_memory_range_valid(uint32_t, uint32_t, int);
int mvdm_softpc_guest_memory_acquire(uint32_t, uint32_t, uint32_t, guest_memory_lease **, uint8_t **);
int mvdm_softpc_guest_memory_release(guest_memory_lease *, int);
int mvdm_softpc_guest_memory_copy_from(uint32_t, uint8_t *, uint32_t);
int mvdm_softpc_guest_memory_copy_to(uint32_t, const uint8_t *, uint32_t);
