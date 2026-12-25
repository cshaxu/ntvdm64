#pragma once
#include <stdint.h>

enum { GUEST_MEMORY_ACCESS_READ = 1, GUEST_MEMORY_ACCESS_WRITE = 2,
       COMPAT_GUEST_MEMORY_LEASE_MAXIMUM = 8 };
typedef struct guest_memory_lease {
    uint32_t epoch, address, byte_count, access;
    uint8_t *bounce;
} guest_memory_lease;

typedef struct guest_memory_lease_context {
    uint32_t epoch, active;
    guest_memory_lease leases[COMPAT_GUEST_MEMORY_LEASE_MAXIMUM];
} guest_memory_lease_context;

int compat_guest_memory_lease_begin(guest_memory_lease_context *);
void compat_guest_memory_lease_end(guest_memory_lease_context *);
guest_memory_lease *guest_memory_lease_prepare(guest_memory_lease_context *,
    uint32_t address, uint32_t count, uint32_t access);
void guest_memory_lease_publish(guest_memory_lease_context *, guest_memory_lease *,
    uint32_t address, uint32_t count, uint32_t access);
int guest_memory_lease_validate(guest_memory_lease_context *, guest_memory_lease *);
void guest_memory_lease_discard(guest_memory_lease *);

int compat_guest_memory_lease_context_valid(const guest_memory_lease_context *);
