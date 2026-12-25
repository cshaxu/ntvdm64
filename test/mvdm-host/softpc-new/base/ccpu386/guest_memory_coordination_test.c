#include "../../../../support/guest_memory_provider.h"
#include "ntvdm-exe/softpc/include/mvdm_softpc_guest_memory.h"
#include "compat/include/guest_memory_access.h"
#include "compat/include/host_context.h"
#include <stdio.h>
#include <string.h>

typedef struct mvdm_host_ccpu386_test_memory {
    uint8_t bytes[12288];
    unsigned reads, writes;
    int fail_read, fail_write;
    uint32_t fail_address;
    compat_host_context *switch_from, *switch_to;
} mvdm_host_ccpu386_test_memory;

static int mvdm_host_ccpu386_test_read_bytes(void *opaque, uint32_t address, uint8_t *bytes, uint32_t count)
{
    mvdm_host_ccpu386_test_memory *m = (mvdm_host_ccpu386_test_memory *)opaque;
    ++m->reads;
    if (m->fail_read || address > sizeof(m->bytes) || count > sizeof(m->bytes) - address) return 0;
    if (m->fail_address && address >= m->fail_address) return 0;
    memcpy(bytes, m->bytes + address, count);
    if (m->switch_to) {
        COMPAT_WORKER_HOST_CONTEXT_UNBIND(m->switch_from);
        COMPAT_WORKER_HOST_CONTEXT_BIND(m->switch_to);
        m->switch_to = NULL;
    }
    return 1;
}

static int mvdm_host_ccpu386_test_write_bytes(void *opaque, uint32_t address, const uint8_t *bytes, uint32_t count)
{
    mvdm_host_ccpu386_test_memory *m = (mvdm_host_ccpu386_test_memory *)opaque;
    ++m->writes;
    if (m->fail_write || address > sizeof(m->bytes) || count > sizeof(m->bytes) - address) return 0;
    memcpy(m->bytes + address, bytes, count);
    return 1;
}

#define MVDM_HOST_CCPU386_TEST_CHECK(condition) do { ++checks; if (!(condition)) { \
    fprintf(stderr, "LEASE_BOUNDARY_FAIL line=%d checks=%u\n", __LINE__, checks); \
    return 1; } } while (0)

int main(void)
{
    guest_memory_lease_context a = {0}, b = {0};
    compat_host_context ca = {0}, cb = {0};
    uint8_t reference[12288], copied[8192];
    mvdm_host_ccpu386_test_memory ma = {0}, mb = {0};
    guest_memory_lease *lease;
    uint8_t *bytes, *saved;
    unsigned checks = 0, i;

    ca.guest_memory = &a; cb.guest_memory = &b;
    ca.state = cb.state = COMPAT_WORKER_HOST_CONTEXT_ACTIVE;
    MVDM_HOST_CCPU386_TEST_CHECK(fixture_lease_memory_begin(&a, &ma, mvdm_host_ccpu386_test_read_bytes, mvdm_host_ccpu386_test_write_bytes));
    MVDM_HOST_CCPU386_TEST_CHECK(fixture_lease_memory_begin(&b, &mb, mvdm_host_ccpu386_test_read_bytes, mvdm_host_ccpu386_test_write_bytes));
    MVDM_HOST_CCPU386_TEST_CHECK(a.epoch == b.epoch);
    MVDM_HOST_CCPU386_TEST_CHECK(ccpu_guest_memory_acquire(&cb, 8u, 2u, GUEST_MEMORY_ACCESS_WRITE, &lease, &bytes));
    bytes[0] = 0x42u;
    saved = bytes;
    /* This must fail before accessing or releasing another session's resource. */
    MVDM_HOST_CCPU386_TEST_CHECK(!ccpu_guest_memory_release(&ca, lease, 1));
    MVDM_HOST_CCPU386_TEST_CHECK(ma.writes == 0u && mb.writes == 0u && ma.bytes[8] == 0u && mb.bytes[8] == 0u);
    MVDM_HOST_CCPU386_TEST_CHECK(lease->epoch && lease->bounce == saved && bytes[0] == 0x42u);
    MVDM_HOST_CCPU386_TEST_CHECK(ccpu_guest_memory_release(&cb, lease, 1));
    MVDM_HOST_CCPU386_TEST_CHECK(mb.bytes[8] == 0x42u && mb.writes == 1u);
    fixture_memory_bind(&ma, mvdm_host_ccpu386_test_read_bytes, mvdm_host_ccpu386_test_write_bytes);
    MVDM_HOST_CCPU386_TEST_CHECK(!ccpu_guest_memory_acquire(&ca, UINT32_MAX, 1, GUEST_MEMORY_ACCESS_READ, &lease, &bytes));
    MVDM_HOST_CCPU386_TEST_CHECK(!lease && !bytes);
    MVDM_HOST_CCPU386_TEST_CHECK(ccpu_guest_memory_acquire(&ca, UINT32_MAX, 0, GUEST_MEMORY_ACCESS_WRITE, &lease, &bytes));
    MVDM_HOST_CCPU386_TEST_CHECK(lease->epoch && bytes && bytes == lease->bounce);
    MVDM_HOST_CCPU386_TEST_CHECK(ccpu_guest_memory_release(&ca, lease, 1));
    ma.fail_read = 1;
    MVDM_HOST_CCPU386_TEST_CHECK(!ccpu_guest_memory_acquire(&ca, 0u, 1u, GUEST_MEMORY_ACCESS_READ, &lease, &bytes));
    MVDM_HOST_CCPU386_TEST_CHECK(a.leases[0].epoch == 0u && a.leases[0].bounce == NULL);
    MVDM_HOST_CCPU386_TEST_CHECK(lease == NULL && bytes == NULL);
    ma.fail_read = 0;
    MVDM_HOST_CCPU386_TEST_CHECK(ccpu_guest_memory_acquire(&ca, 0u, 1u, GUEST_MEMORY_ACCESS_WRITE, &lease, &bytes));
    bytes[0] = 0x99u;
    ma.fail_write = 1;
    MVDM_HOST_CCPU386_TEST_CHECK(!ccpu_guest_memory_release(&ca, lease, 1));
    MVDM_HOST_CCPU386_TEST_CHECK(ma.bytes[0] == 0u && lease->epoch == 0u && lease->bounce == NULL);
    ma.fail_write = 0;
    MVDM_HOST_CCPU386_TEST_CHECK(ccpu_guest_memory_acquire(&ca, 0u, 1u, GUEST_MEMORY_ACCESS_READ, &lease, &bytes));
    bytes[0] = 0x99u;
    MVDM_HOST_CCPU386_TEST_CHECK(ccpu_guest_memory_release(&ca, lease, 1));
    MVDM_HOST_CCPU386_TEST_CHECK(ma.writes == 1u && ma.bytes[0] == 0u);
    MVDM_HOST_CCPU386_TEST_CHECK(ccpu_guest_memory_acquire(&ca, 0u, 1u, GUEST_MEMORY_ACCESS_WRITE, &lease, &bytes));
    compat_guest_memory_lease_end(&a);
    for (i = 0; i < COMPAT_GUEST_MEMORY_LEASE_MAXIMUM; ++i)
        MVDM_HOST_CCPU386_TEST_CHECK(a.leases[i].epoch == 0u && a.leases[i].bounce == NULL && ma.bytes[i] == 0u);
    MVDM_HOST_CCPU386_TEST_CHECK(ma.writes == 1u && !ccpu_guest_memory_release(&ca, lease, 1));
    MVDM_HOST_CCPU386_TEST_CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&ca));
    copied[0] = 0x51;
    {
        unsigned reads = ma.reads;
        MVDM_HOST_CCPU386_TEST_CHECK(!mvdm_softpc_guest_memory_copy_from(8, copied, 1));
        MVDM_HOST_CCPU386_TEST_CHECK(!mvdm_softpc_guest_memory_copy_to(8, copied, 1));
        MVDM_HOST_CCPU386_TEST_CHECK(ma.reads == reads && copied[0] == 0x51 && ma.bytes[8] == 0);
    }
    MVDM_HOST_CCPU386_TEST_CHECK(fixture_lease_memory_begin(&a, &ma, mvdm_host_ccpu386_test_read_bytes, mvdm_host_ccpu386_test_write_bytes));
    MVDM_HOST_CCPU386_TEST_CHECK(mvdm_softpc_guest_memory_acquire(8, 1, GUEST_MEMORY_ACCESS_WRITE, &lease, &bytes));
    bytes[0] = 0x51;
    --lease->epoch;
    MVDM_HOST_CCPU386_TEST_CHECK(!mvdm_softpc_guest_memory_release(lease, 1));
    MVDM_HOST_CCPU386_TEST_CHECK(ma.bytes[8] == 0 && ma.writes == 1);
    ++lease->epoch;
    MVDM_HOST_CCPU386_TEST_CHECK(mvdm_softpc_guest_memory_release(lease, 0));
    MVDM_HOST_CCPU386_TEST_CHECK(mvdm_softpc_guest_memory_copy_to(8, copied, 1));
    MVDM_HOST_CCPU386_TEST_CHECK(ma.bytes[8] == 0x51 && mb.bytes[8] == 0x42);
    MVDM_HOST_CCPU386_TEST_CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&ca));
    MVDM_HOST_CCPU386_TEST_CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&cb));
    fixture_memory_bind(&mb, mvdm_host_ccpu386_test_read_bytes, mvdm_host_ccpu386_test_write_bytes);
    MVDM_HOST_CCPU386_TEST_CHECK(mvdm_softpc_guest_memory_copy_from(8, copied, 1));
    MVDM_HOST_CCPU386_TEST_CHECK(copied[0] == 0x42 && ma.bytes[8] == 0x51);
    MVDM_HOST_CCPU386_TEST_CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&cb));
    MVDM_HOST_CCPU386_TEST_CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&ca));
    fixture_memory_bind(&ma, mvdm_host_ccpu386_test_read_bytes, mvdm_host_ccpu386_test_write_bytes);
    for (i = 0; i < sizeof(ma.bytes); ++i) ma.bytes[i] = (uint8_t)(i * 13u);
    memcpy(reference, ma.bytes, sizeof(reference));
    memmove(reference + 123, reference, 8192);
    MVDM_HOST_CCPU386_TEST_CHECK(mvdm_softpc_guest_memory_copy_from(0, copied, sizeof(copied)));
    MVDM_HOST_CCPU386_TEST_CHECK(mvdm_softpc_guest_memory_copy_to(123, copied, sizeof(copied)));
    MVDM_HOST_CCPU386_TEST_CHECK(!memcmp(reference, ma.bytes, sizeof(reference)));
    memmove(reference, reference + 123, 8192);
    MVDM_HOST_CCPU386_TEST_CHECK(mvdm_softpc_guest_memory_copy_from(123, copied, sizeof(copied)));
    MVDM_HOST_CCPU386_TEST_CHECK(mvdm_softpc_guest_memory_copy_to(0, copied, sizeof(copied)));
    MVDM_HOST_CCPU386_TEST_CHECK(!memcmp(reference, ma.bytes, sizeof(reference)));
    memset(copied, 0xab, sizeof(copied));
    ma.fail_address = 4096;
    MVDM_HOST_CCPU386_TEST_CHECK(!mvdm_softpc_guest_memory_copy_to(0, copied, sizeof(copied)));
    MVDM_HOST_CCPU386_TEST_CHECK(!memcmp(ma.bytes, copied, 4096));
    MVDM_HOST_CCPU386_TEST_CHECK(!memcmp(ma.bytes + 4096, reference + 4096, 4096));
    ma.fail_address = 0;
    ma.fail_write = 1;
    MVDM_HOST_CCPU386_TEST_CHECK(!mvdm_softpc_guest_memory_copy_to(4096, copied, 4096));
    MVDM_HOST_CCPU386_TEST_CHECK(!memcmp(ma.bytes + 4096, reference + 4096, 4096));
    MVDM_HOST_CCPU386_TEST_CHECK(!a.leases[0].epoch && !a.leases[0].bounce);
    ma.fail_write = 0;
    ma.fail_read = 1;
    memset(copied, 0xcd, sizeof(copied));
    MVDM_HOST_CCPU386_TEST_CHECK(!mvdm_softpc_guest_memory_copy_from(0, copied, sizeof(copied)));
    MVDM_HOST_CCPU386_TEST_CHECK(copied[0] == 0xcd && copied[sizeof(copied)-1] == 0xcd);
    ma.fail_read = 0;
    /* A wrong owner on the second chunk must reject the inactive lease pool. */
    compat_guest_memory_lease_end(&b);
    ma.switch_from = &ca; ma.switch_to = &cb;
    MVDM_HOST_CCPU386_TEST_CHECK(mvdm_softpc_guest_memory_copy_from(0, copied, sizeof(copied)));
    MVDM_HOST_CCPU386_TEST_CHECK(!memcmp(copied, ma.bytes, sizeof(copied)));
    MVDM_HOST_CCPU386_TEST_CHECK(compat_host_context_current() == &cb);
    for (i = 0; i < COMPAT_GUEST_MEMORY_LEASE_MAXIMUM; ++i) MVDM_HOST_CCPU386_TEST_CHECK(!a.leases[i].epoch);
    MVDM_HOST_CCPU386_TEST_CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&cb));
    MVDM_HOST_CCPU386_TEST_CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&ca));
    MVDM_HOST_CCPU386_TEST_CHECK(mvdm_softpc_guest_memory_acquire(0, 1, GUEST_MEMORY_ACCESS_READ, &lease, &bytes));
    ca.state = COMPAT_WORKER_HOST_CONTEXT_COMPLETED;
    MVDM_HOST_CCPU386_TEST_CHECK(!mvdm_softpc_guest_memory_release(lease, 0));
    MVDM_HOST_CCPU386_TEST_CHECK(!mvdm_softpc_guest_memory_copy_from(0, copied, 1));
    MVDM_HOST_CCPU386_TEST_CHECK(mvdm_softpc_guest_memory_copy_from(UINT32_MAX, NULL, 0));
    guest_memory_lease *failed = lease;
    uint8_t *sentinel = copied;
    MVDM_HOST_CCPU386_TEST_CHECK(!mvdm_softpc_guest_memory_acquire(0, 1, GUEST_MEMORY_ACCESS_READ, &failed, &sentinel));
    MVDM_HOST_CCPU386_TEST_CHECK(failed == lease && sentinel == copied);
    ca.state = COMPAT_WORKER_HOST_CONTEXT_ACTIVE;
    ca.cleanup_count = COMPAT_WORKER_HOST_CLEANUP_LIMIT + 1;
    MVDM_HOST_CCPU386_TEST_CHECK(!mvdm_softpc_guest_memory_acquire(0, 1, GUEST_MEMORY_ACCESS_READ, &failed, &sentinel));
    MVDM_HOST_CCPU386_TEST_CHECK(failed == lease && sentinel == copied);
    ca.cleanup_count = 0;
    ca.guest_memory = NULL;
    MVDM_HOST_CCPU386_TEST_CHECK(!mvdm_softpc_guest_memory_acquire(0, 1, GUEST_MEMORY_ACCESS_READ, &failed, &sentinel));
    MVDM_HOST_CCPU386_TEST_CHECK(!failed && !sentinel);
    ca.guest_memory = &a;

    MVDM_HOST_CCPU386_TEST_CHECK(mvdm_softpc_guest_memory_release(lease, 0));
    MVDM_HOST_CCPU386_TEST_CHECK(!mvdm_softpc_guest_memory_copy_to(UINT32_MAX, copied, 1));
    MVDM_HOST_CCPU386_TEST_CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&ca));
    MVDM_HOST_CCPU386_TEST_CHECK(!mvdm_softpc_guest_memory_copy_from(0, NULL, 0));
    MVDM_HOST_CCPU386_TEST_CHECK(!mvdm_softpc_guest_memory_copy_to(0, NULL, 0));
    compat_guest_memory_lease_end(&a);
    printf("LEASE_BOUNDARY_PASS checks=%u\n", checks);
    return 0;
}
