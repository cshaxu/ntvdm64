#pragma once
#include "guest_memory_lease.h"
typedef struct mvdm_guest_location {
    uint16_t segment, offset;
    uint32_t valid;
} mvdm_guest_location;
typedef struct mvdm_guest_location_lease {
    guest_memory_lease *lease;
    uint8_t *bytes;
} mvdm_guest_location_lease;

int mvdm_guest_location_set_real_mode(mvdm_guest_location *, uint16_t, uint16_t);
int mvdm_guest_location_from_far_value(mvdm_guest_location *, uint32_t);
int mvdm_guest_location_acquire(mvdm_guest_location const *, uint32_t, uint32_t,
    mvdm_guest_location_lease *);
int mvdm_guest_location_acquire_vm(mvdm_guest_location const *, uint32_t, uint32_t,
    uint32_t, mvdm_guest_location_lease *);
int mvdm_guest_location_release(mvdm_guest_location_lease *, int);
int mvdm_guest_location_copy_to_guest(mvdm_guest_location const *,uint8_t const *,uint32_t);
