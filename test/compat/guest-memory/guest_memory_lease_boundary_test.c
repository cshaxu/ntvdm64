#include "compat/include/guest_memory_lease.h"
#include "compat/include/guest_location.h"
#include <stdio.h>
#include <string.h>

#define COMPAT_GUEST_MEMORY_TEST_CHECK(condition) do { ++checks; if (!(condition)) { \
    fprintf(stderr, "LEASE_RESOURCE_FAIL line=%d checks=%u\n", __LINE__, checks); \
    return 1; } } while (0)

int main(void)
{
    guest_memory_lease_context a = {0}, b = {0};
    guest_memory_lease *lease, *slots[COMPAT_GUEST_MEMORY_LEASE_MAXIMUM];
    guest_memory_lease foreign = {0};
    mvdm_guest_location location = {0};
    unsigned checks = 0, i;

    COMPAT_GUEST_MEMORY_TEST_CHECK(!mvdm_guest_location_set_real_mode(NULL, 0x89abu, 0x0123u));
    COMPAT_GUEST_MEMORY_TEST_CHECK(mvdm_guest_location_set_real_mode(&location, 0x89abu, 0x0123u));
    COMPAT_GUEST_MEMORY_TEST_CHECK(location.valid && location.segment == 0x89abu && location.offset == 0x0123u);
    COMPAT_GUEST_MEMORY_TEST_CHECK(mvdm_guest_location_set_real_mode(&location, 0u, UINT16_MAX));
    COMPAT_GUEST_MEMORY_TEST_CHECK(location.valid && location.segment == 0u && location.offset == UINT16_MAX);

    COMPAT_GUEST_MEMORY_TEST_CHECK(!guest_memory_lease_prepare(NULL, 0, 1, GUEST_MEMORY_ACCESS_READ));
    COMPAT_GUEST_MEMORY_TEST_CHECK(!guest_memory_lease_prepare(&a, 0, 1, GUEST_MEMORY_ACCESS_READ));
    COMPAT_GUEST_MEMORY_TEST_CHECK(!compat_guest_memory_lease_context_valid(NULL));
    COMPAT_GUEST_MEMORY_TEST_CHECK(compat_guest_memory_lease_context_valid(&a));
    a.active = 1;
    COMPAT_GUEST_MEMORY_TEST_CHECK(!compat_guest_memory_lease_context_valid(&a));
    a.active = 0;
    COMPAT_GUEST_MEMORY_TEST_CHECK(!compat_guest_memory_lease_begin(NULL));
    COMPAT_GUEST_MEMORY_TEST_CHECK(compat_guest_memory_lease_begin(&a));
    COMPAT_GUEST_MEMORY_TEST_CHECK(!compat_guest_memory_lease_begin(&a));
    COMPAT_GUEST_MEMORY_TEST_CHECK(compat_guest_memory_lease_begin(&b));
    COMPAT_GUEST_MEMORY_TEST_CHECK(a.epoch == b.epoch && compat_guest_memory_lease_context_valid(&a));
    COMPAT_GUEST_MEMORY_TEST_CHECK(!guest_memory_lease_prepare(&a, 0, 1, GUEST_MEMORY_ACCESS_READ | 4));
    COMPAT_GUEST_MEMORY_TEST_CHECK(!guest_memory_lease_prepare(&a, UINT32_MAX, 1, GUEST_MEMORY_ACCESS_READ));
    COMPAT_GUEST_MEMORY_TEST_CHECK(!guest_memory_lease_prepare(&a, 0, 1, 0));
    lease = guest_memory_lease_prepare(&a, 8, 2, GUEST_MEMORY_ACCESS_WRITE);
    COMPAT_GUEST_MEMORY_TEST_CHECK(lease);
    /* Preparing storage must not publish a live lease before C hydration. */
    COMPAT_GUEST_MEMORY_TEST_CHECK(!lease->epoch && lease->bounce);
    COMPAT_GUEST_MEMORY_TEST_CHECK(!guest_memory_lease_validate(&a, lease));
    /* A reserved, unpublished slot cannot be acquired a second time. */
    slots[0] = guest_memory_lease_prepare(&a, 3, 1, GUEST_MEMORY_ACCESS_READ);
    COMPAT_GUEST_MEMORY_TEST_CHECK(slots[0] && slots[0] != lease);
    guest_memory_lease_discard(slots[0]);
    guest_memory_lease_discard(lease);
    COMPAT_GUEST_MEMORY_TEST_CHECK(!lease->epoch && !lease->bounce);
    lease = guest_memory_lease_prepare(&a, 8, 2, GUEST_MEMORY_ACCESS_WRITE);
    COMPAT_GUEST_MEMORY_TEST_CHECK(lease);
    lease->bounce[0] = 0x42;
    guest_memory_lease_publish(&a, lease, 8, 2, GUEST_MEMORY_ACCESS_WRITE);
    COMPAT_GUEST_MEMORY_TEST_CHECK(guest_memory_lease_validate(&a, lease));
    COMPAT_GUEST_MEMORY_TEST_CHECK(!guest_memory_lease_validate(&b, lease));
    COMPAT_GUEST_MEMORY_TEST_CHECK(!guest_memory_lease_validate(&a, &foreign));
    COMPAT_GUEST_MEMORY_TEST_CHECK(!guest_memory_lease_validate(&a, (guest_memory_lease *)1));
    COMPAT_GUEST_MEMORY_TEST_CHECK(lease->bounce[0] == 0x42);
    guest_memory_lease_discard(lease);
    COMPAT_GUEST_MEMORY_TEST_CHECK(!guest_memory_lease_validate(&a, lease));
    for (i = 0; i < COMPAT_GUEST_MEMORY_LEASE_MAXIMUM; ++i) {
        slots[i] = guest_memory_lease_prepare(&a, i, 1, GUEST_MEMORY_ACCESS_WRITE);
        COMPAT_GUEST_MEMORY_TEST_CHECK(slots[i]);
        guest_memory_lease_publish(&a, slots[i], i, 1, GUEST_MEMORY_ACCESS_WRITE);
    }
    COMPAT_GUEST_MEMORY_TEST_CHECK(!guest_memory_lease_prepare(&a, 0, 1, GUEST_MEMORY_ACCESS_READ));
    guest_memory_lease_discard(slots[3]);
    lease = guest_memory_lease_prepare(&a, UINT32_MAX, 0, GUEST_MEMORY_ACCESS_READ);
    COMPAT_GUEST_MEMORY_TEST_CHECK(lease);
    COMPAT_GUEST_MEMORY_TEST_CHECK(lease == slots[3] && lease->bounce);
    guest_memory_lease_publish(&a, lease, UINT32_MAX, 0, GUEST_MEMORY_ACCESS_READ);
    lease->epoch = a.epoch + 1;
    COMPAT_GUEST_MEMORY_TEST_CHECK(!guest_memory_lease_validate(&a, lease));
    lease->epoch = a.epoch;
    COMPAT_GUEST_MEMORY_TEST_CHECK(guest_memory_lease_validate(&a, lease));
    compat_guest_memory_lease_end(&a);
    COMPAT_GUEST_MEMORY_TEST_CHECK(!guest_memory_lease_validate(&a, lease));
    COMPAT_GUEST_MEMORY_TEST_CHECK(!guest_memory_lease_prepare(&a, 0, 1, GUEST_MEMORY_ACCESS_READ));
    for (i = 0; i < COMPAT_GUEST_MEMORY_LEASE_MAXIMUM; ++i)
        COMPAT_GUEST_MEMORY_TEST_CHECK(!a.leases[i].epoch && !a.leases[i].bounce);
    compat_guest_memory_lease_end(&a);
    a.epoch = UINT32_MAX;
    COMPAT_GUEST_MEMORY_TEST_CHECK(compat_guest_memory_lease_begin(&a) && a.epoch == 1);
    compat_guest_memory_lease_end(&a);
    compat_guest_memory_lease_end(&b);
    printf("LEASE_RESOURCE_PASS checks=%u\n", checks);
    return 0;
}
