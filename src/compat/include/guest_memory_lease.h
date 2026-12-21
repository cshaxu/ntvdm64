#pragma once
#include <stdint.h>

enum { GUEST_MEMORY_ACCESS_READ = 1, GUEST_MEMORY_ACCESS_WRITE = 2,
       GUEST_MEMORY_LEASE_MAXIMUM = 8 };
typedef struct guest_memory_lease {
    uint32_t epoch, address, byte_count, access;
    uint8_t *bounce;
} guest_memory_lease;

typedef struct guest_memory_lease_context {
    void *copy_lock;
    uint32_t epoch, active;
    guest_memory_lease leases[GUEST_MEMORY_LEASE_MAXIMUM];
} guest_memory_lease_context;

int guest_memory_lease_begin(guest_memory_lease_context *);
void guest_memory_lease_end(guest_memory_lease_context *);
guest_memory_lease *guest_memory_lease_prepare(guest_memory_lease_context *,
    uint32_t address, uint32_t count, uint32_t access);
void guest_memory_lease_publish(guest_memory_lease_context *, guest_memory_lease *,
    uint32_t address, uint32_t count, uint32_t access);
int guest_memory_lease_validate(guest_memory_lease_context *, guest_memory_lease *);
void guest_memory_lease_discard(guest_memory_lease *);
int guest_memory_lease_copy_enter(guest_memory_lease_context *, uint32_t epoch);
void guest_memory_lease_copy_leave(guest_memory_lease_context *);

int guest_memory_lease_context_valid(const guest_memory_lease_context *);
