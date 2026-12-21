#include <windows.h>
#include <stdlib.h>
#include "compat/include/guest_location.h"

int mvdm_guest_location_set_real_mode(mvdm_guest_location *p, uint16_t seg, uint16_t off)
{
    if (!p) return 0;
    p->segment = seg;
    p->offset = off;
    p->valid = 1;
    return 1;
}

int mvdm_guest_location_from_far_value(mvdm_guest_location *p, uint32_t far_ptr)
{
    return mvdm_guest_location_set_real_mode(p, (uint16_t)(far_ptr >> 16), (uint16_t)far_ptr);
}

int guest_memory_lease_begin(guest_memory_lease_context *c)
{
    if (!c) return 0;
    AcquireSRWLockExclusive((PSRWLOCK)&c->copy_lock);
    int ready = !c->active;
    if (ready) {
        c->epoch = c->epoch == UINT32_MAX ? 1 : c->epoch + 1;
        c->active = 1;
    }
    ReleaseSRWLockExclusive((PSRWLOCK)&c->copy_lock);
    return ready;
}

void guest_memory_lease_discard(guest_memory_lease *p)
{
    free(p->bounce);
    ZeroMemory(p, sizeof(*p));
}

void guest_memory_lease_end(guest_memory_lease_context *c)
{
    if (!c) return;
    AcquireSRWLockExclusive((PSRWLOCK)&c->copy_lock);
    if (c->active == 1) {
        c->active = 0;
        for (unsigned i = 0; i < GUEST_MEMORY_LEASE_MAXIMUM; ++i)
            guest_memory_lease_discard(&c->leases[i]);
    }
    ReleaseSRWLockExclusive((PSRWLOCK)&c->copy_lock);
}

int guest_memory_lease_copy_enter(guest_memory_lease_context *c, uint32_t epoch)
{
    if (!c) return 0;
    AcquireSRWLockShared((PSRWLOCK)&c->copy_lock);
    if (c->active == 1 && epoch == c->epoch) return 1;
    ReleaseSRWLockShared((PSRWLOCK)&c->copy_lock);
    return 0;
}

void guest_memory_lease_copy_leave(guest_memory_lease_context *c)
{
    ReleaseSRWLockShared((PSRWLOCK)&c->copy_lock);
}

guest_memory_lease *guest_memory_lease_prepare(guest_memory_lease_context *c,
    uint32_t address, uint32_t count, uint32_t access)
{
    if (!c || c->active != 1 || access == 0 || access > 3 || count > UINT32_MAX - address)
        return NULL;
    for (unsigned i = 0; i < GUEST_MEMORY_LEASE_MAXIMUM; ++i) {
        guest_memory_lease *slot = &c->leases[i];
        if (slot->bounce) continue;
        slot->bounce = malloc(count ? count : 1);
        return slot->bounce ? slot : NULL;
    }
    return NULL;
}

void guest_memory_lease_publish(guest_memory_lease_context *c, guest_memory_lease *p,
    uint32_t address, uint32_t count, uint32_t access)
{
    p->address = address;
    p->byte_count = count;
    p->access = access;
    p->epoch = c->epoch;
}

int guest_memory_lease_validate(guest_memory_lease_context *c, guest_memory_lease *p)
{
    if (!c || c->active != 1) return 0;
    for (unsigned i = 0; i < GUEST_MEMORY_LEASE_MAXIMUM; ++i)
        if (&c->leases[i] == p) return p->epoch && p->epoch == c->epoch;
    return 0;
}

int guest_memory_lease_context_valid(const guest_memory_lease_context *m) {return m && m->active<=1 && (!m->active||m->epoch);}
