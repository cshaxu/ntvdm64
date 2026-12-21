#include "compat/include/guest_memory_lease.h"
#include "compat/include/guest_location.h"
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { ++checks; if (!(condition)) { \
    fprintf(stderr, "LEASE_RESOURCE_FAIL line=%d checks=%u\n", __LINE__, checks); \
    return 1; } } while (0)

int main(void)
{
    guest_memory_lease_context a = {0}, b = {0};
    guest_memory_lease *lease, *slots[GUEST_MEMORY_LEASE_MAXIMUM];
    guest_memory_lease foreign = {0};
    mvdm_guest_location location = {0};
    unsigned checks = 0, i;

    CHECK(!mvdm_guest_location_set_real_mode(NULL, 0x89abu, 0x0123u));
    CHECK(mvdm_guest_location_set_real_mode(&location, 0x89abu, 0x0123u));
    CHECK(location.valid && location.segment == 0x89abu && location.offset == 0x0123u);
    CHECK(mvdm_guest_location_set_real_mode(&location, 0u, UINT16_MAX));
    CHECK(location.valid && location.segment == 0u && location.offset == UINT16_MAX);

    CHECK(!guest_memory_lease_prepare(NULL, 0, 1, GUEST_MEMORY_ACCESS_READ));
    CHECK(!guest_memory_lease_prepare(&a, 0, 1, GUEST_MEMORY_ACCESS_READ));
    CHECK(!guest_memory_lease_begin(NULL));
    CHECK(guest_memory_lease_begin(&a));
    CHECK(!guest_memory_lease_begin(&a));
    CHECK(guest_memory_lease_begin(&b));
    CHECK(a.epoch == b.epoch);
    CHECK(!guest_memory_lease_prepare(&a, UINT32_MAX, 1, GUEST_MEMORY_ACCESS_READ));
    CHECK(!guest_memory_lease_prepare(&a, 0, 1, 0));
    lease = guest_memory_lease_prepare(&a, 8, 2, GUEST_MEMORY_ACCESS_WRITE);
    CHECK(lease);
    /* Preparing storage must not publish a live lease before C hydration. */
    CHECK(!lease->epoch && lease->bounce);
    CHECK(!guest_memory_lease_validate(&a, lease));
    /* A reserved, unpublished slot cannot be acquired a second time. */
    slots[0] = guest_memory_lease_prepare(&a, 3, 1, GUEST_MEMORY_ACCESS_READ);
    CHECK(slots[0] && slots[0] != lease);
    guest_memory_lease_discard(slots[0]);
    guest_memory_lease_discard(lease);
    CHECK(!lease->epoch && !lease->bounce);
    lease = guest_memory_lease_prepare(&a, 8, 2, GUEST_MEMORY_ACCESS_WRITE);
    CHECK(lease);
    lease->bounce[0] = 0x42;
    guest_memory_lease_publish(&a, lease, 8, 2, GUEST_MEMORY_ACCESS_WRITE);
    CHECK(guest_memory_lease_validate(&a, lease));
    CHECK(!guest_memory_lease_validate(&b, lease));
    CHECK(!guest_memory_lease_validate(&a, &foreign));
    CHECK(!guest_memory_lease_validate(&a, (guest_memory_lease *)1));
    CHECK(lease->bounce[0] == 0x42);
    guest_memory_lease_discard(lease);
    CHECK(!guest_memory_lease_validate(&a, lease));
    for (i = 0; i < GUEST_MEMORY_LEASE_MAXIMUM; ++i) {
        slots[i] = guest_memory_lease_prepare(&a, i, 1, GUEST_MEMORY_ACCESS_WRITE);
        CHECK(slots[i]);
        guest_memory_lease_publish(&a, slots[i], i, 1, GUEST_MEMORY_ACCESS_WRITE);
    }
    CHECK(!guest_memory_lease_prepare(&a, 0, 1, GUEST_MEMORY_ACCESS_READ));
    guest_memory_lease_discard(slots[3]);
    lease = guest_memory_lease_prepare(&a, UINT32_MAX, 0, GUEST_MEMORY_ACCESS_READ);
    CHECK(lease);
    CHECK(lease == slots[3] && lease->bounce);
    guest_memory_lease_publish(&a, lease, UINT32_MAX, 0, GUEST_MEMORY_ACCESS_READ);
    lease->epoch = a.epoch + 1;
    CHECK(!guest_memory_lease_validate(&a, lease));
    lease->epoch = a.epoch;
    CHECK(guest_memory_lease_validate(&a, lease));
    guest_memory_lease_end(&a);
    CHECK(!guest_memory_lease_validate(&a, lease));
    CHECK(!guest_memory_lease_prepare(&a, 0, 1, GUEST_MEMORY_ACCESS_READ));
    for (i = 0; i < GUEST_MEMORY_LEASE_MAXIMUM; ++i)
        CHECK(!a.leases[i].epoch && !a.leases[i].bounce);
    guest_memory_lease_end(&a);
    a.epoch = UINT32_MAX;
    CHECK(guest_memory_lease_begin(&a) && a.epoch == 1);
    guest_memory_lease_end(&a);
    guest_memory_lease_end(&b);
    printf("LEASE_RESOURCE_PASS checks=%u\n", checks);
    return 0;
}
