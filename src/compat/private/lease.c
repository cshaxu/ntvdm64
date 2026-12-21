#include <string.h>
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

int guest_memory_lease_begin(guest_memory_lease_context *c)
{
    if (!c || c->active) return 0;
    c->epoch = c->epoch == UINT32_MAX ? 1 : c->epoch + 1;
    c->active = 1;
    return 1;
}

void guest_memory_lease_discard(guest_memory_lease *p)
{
    free(p->bounce);
    memset(p, 0, sizeof(*p));
}

void guest_memory_lease_end(guest_memory_lease_context *c)
{
    if (!c || c->active != 1) return;
    c->active = 0;
    for (unsigned i = 0; i < GUEST_MEMORY_LEASE_MAXIMUM; ++i)
        guest_memory_lease_discard(&c->leases[i]);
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
