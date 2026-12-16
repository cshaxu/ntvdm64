#include "compat/include/guest_location.h"
#include "compat/include/guest_memory_lease.h"
#include "compat/include/mvdm_cpu_access.h"
#include "compat/include/host_context.h"
#define MVDM_REDIRECTOR_WORKER_EXPORTS
#include "compat/include/mvdm_redirector_async.h"
#include <stdio.h>
#include <string.h>
#include "compat/include/thread_start_compat.h"
#include "compat/include/thread_lifecycle.h"

/* Exercise staging and publication against a bounded fixture address space. */
typedef struct memory_fixture {
    uint8_t bytes[1024];
    uint32_t writes[8];
    unsigned write_count;
    uint32_t fail_address;
    uint32_t request_limit;
} memory_fixture;
static memory_fixture memory;
static guest_memory_lease_context leases;

typedef struct fixture_request {
    void *state;
    DWORD guest_buffer, anr, semaphore;
    BOOL type2;
} fixture_request;
static unsigned assertions, failures;
static void check(int ok, char const *name)
{
    ++assertions;
    if (!ok) ++failures;
    printf("%s %s\n", ok ? "PASS" : "FAIL", name);
}
static guest_memory_lease_context *current_memory(void)
{
    compat_host_context *owner = compat_host_context_current();
    return owner != NULL ? owner->guest_memory : NULL;
}

static int write_memory(uint32_t address, const uint8_t *bytes,
    uint32_t count)
{
    memory_fixture *m = &memory;
    if (m->write_count < 8) m->writes[m->write_count] = address;
    ++m->write_count;
    if (address == m->fail_address || address > sizeof(m->bytes) ||
        count > sizeof(m->bytes) - address) return 0;
    memcpy(m->bytes + address, bytes, count);
    return 1;
}
static int acquire_location(const mvdm_guest_location *location, uint32_t count,
    uint32_t access, mvdm_guest_location_lease *out)
{
    guest_memory_lease_context *context = current_memory();
    uint32_t address = (uint32_t)location->segment * 16u + location->offset;
    if (!location->valid || address > sizeof(memory.bytes) ||
            count > sizeof(memory.bytes) - address ||
            (address == 0x100 && count > memory.request_limit)) return 0;
    out->lease = guest_memory_lease_prepare(context, address, count, access);
    if (!out->lease) return 0;
    out->bytes = out->lease->bounce;
    memcpy(out->bytes, memory.bytes + address, count);
    guest_memory_lease_publish(context, out->lease, address, count, access);
    return 1;
}

static int release_location(mvdm_guest_location_lease *borrow, int commit)
{
    guest_memory_lease *lease = borrow->lease;
    int success;
    if (!guest_memory_lease_validate(current_memory(), lease)) return 0;
    success = !commit || write_memory(lease->address, borrow->bytes, lease->byte_count);
    guest_memory_lease_discard(lease);
    return success;
}

static int copy_to_guest(const mvdm_guest_location *location, const uint8_t *bytes, uint32_t count)
{
    mvdm_guest_location_lease borrow;
    if (!acquire_location(location, count, GUEST_MEMORY_ACCESS_WRITE, &borrow)) return 0;
    memcpy(borrow.bytes, bytes, count);
    return release_location(&borrow, 1);
}

const mvdm_cpu_access *mvdm_cpu_access_current(void)
{
    static const mvdm_cpu_access provider = {
        .acquire_location = acquire_location,
        .release_location = release_location,
        .copy_to_guest = copy_to_guest
    };
    return &provider;
}
static void put32(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)value; p[1] = (uint8_t)(value >> 8);
    p[2] = (uint8_t)(value >> 16); p[3] = (uint8_t)(value >> 24);
}
static int prepare_request(fixture_request *request, int is_read, int type2,
    LPBYTE *staging, WORD *length)
{
    return mvdm_redirector_async_prepare(&request->state, &request->guest_buffer,
        &request->anr, &request->type2, &request->semaphore, 0, 0x100,
        is_read, type2, staging, length);
}

static int prepare(fixture_request *request, int is_read, int type2)
{
    memory_fixture *m = &memory;
    LPBYTE staging;
    WORD length;
    memset(m, 0xa5, sizeof(*m));
    m->write_count = 0; m->fail_address = UINT32_MAX;
    m->request_limit = type2 ? 24u : 18u;
    memset(request, 0, sizeof(*request));
    memset(m->bytes + 0x100, 0, 24);
    put32(m->bytes + 0x100, 0x180);
    m->bytes[0x104] = 3;
    put32(m->bytes + 0x106, 0x140);
    put32(m->bytes + 0x10a, 0x182);
    put32(m->bytes + 0x10e, 0x150);
    put32(m->bytes + 0x114, 0x190);
    if (!is_read) memcpy(m->bytes + 0x140, "abc", 3);
    if (!prepare_request(request, is_read, type2,
        &staging, &length) || length != 3 || staging == NULL) return 0;
    if (is_read) memcpy(staging, "xyz", 3);
    else {
        memcpy(m->bytes + 0x140, "def", 3);
        check(!memcmp(staging, "abc", 3), "staged write is independent of guest payload changes");
    }
    return 1;
}
static DWORD __cdecl complete_on_bound_thread(LPVOID opaque)
{
    fixture_request *request = opaque;
    return mvdm_redirector_async_complete(request->state, 3, 0) ? 0u : 1u;
}
static int no_live_leases(void)
{
    unsigned i;
    for (i = 0; i < GUEST_MEMORY_LEASE_MAXIMUM; ++i)
        if (leases.leases[i].bounce != NULL || leases.leases[i].epoch) return 0;
    return 1;
}
int main(void)
{
    compat_host_context owner = {0};
    fixture_request request = {0};
    unsigned i;
    static uint32_t const destinations[] = {0x140, 0x182, 0x180};
    if (!opennt_thread_initialize()) return 90;
    owner.state = COMPAT_HOST_CONTEXT_ACTIVE;
    owner.epoch = 1;
    owner.guest_memory = &leases;
    if (!guest_memory_lease_begin(&leases) ||
            !compat_host_thread_bind(&owner, COMPAT_HOST_THREAD_UNSPECIFIED, NULL)) return 2;

    {
        LPBYTE staging;
        WORD length;
        memory.request_limit = 18;
        memory.fail_address = UINT32_MAX;
        put32(memory.bytes + 0x100, 0x180);
        put32(memory.bytes + 0x10a, 0x182);
        check(prepare_request(&request, 1, 0, &staging, &length) &&
            !length && !staging && !request.guest_buffer, "zero request needs no staging");
        mvdm_redirector_async_release(&request.state);
        mvdm_redirector_async_release(&request.state);
        put32(memory.bytes + 0x106, 0x140);
        memory.bytes[0x104] = memory.bytes[0x105] = 0xff;
        if (!prepare_request(&request, 1, 0, &staging, &length) || !staging || length != 65535) return 2;
        staging[length - 1] = 0x55;
        mvdm_redirector_async_release(&request.state);
        check(!prepare_request(&request, 0, 0, &staging, &length) &&
            !request.state && !staging && !length && no_live_leases(), "oversized source leaves no staging or lease");
    }
    if (!prepare(&request, 1, 0)) return 2;
    check(!request.type2 && request.guest_buffer == 0x140 &&
        request.anr == 0x150 && request.semaphore == 0,
        "original request uses its shorter layout and returns its fields");
    check(mvdm_redirector_async_complete(request.state, 3, ERROR_MORE_DATA),
        "partial read completion succeeds");
    check(memory.write_count == 3 && memory.writes[0] == 0x140 &&
        memory.writes[1] == 0x182 && memory.writes[2] == 0x180,
        "payload precedes error then count publication");
    check(!memcmp(memory.bytes + 0x140, "xyz", 3) && memory.bytes[0x180] == 3 &&
        memory.bytes[0x182] == (uint8_t)ERROR_MORE_DATA,
        "partial read preserves actual bytes and error");
    mvdm_redirector_async_release(&request.state);
    mvdm_redirector_async_release(&request.state);
    check(request.state == NULL && no_live_leases(),
        "release is idempotent and leases are closed");

    {
        LPBYTE staging;
        WORD length;
        request.state = (void *)1;
        if (!prepare_request(&request, 1, 0, &staging, &length) ||
                request.state == (void *)1) return 2;
        mvdm_redirector_async_release(&request.state);
    }

    for (i = 0; i < 3; ++i) {
        if (!prepare(&request, 1, 1)) return 2;
        memory.fail_address = destinations[i];
        check(!mvdm_redirector_async_complete(request.state, 3, 5),
            "destination failure rejects completion");
        check(memory.write_count == i + 1 &&
            memory.bytes[0x180] == 0xa5 &&
            (i != 0 || memory.bytes[0x182] == 0xa5),
            "failure does not publish later completion words");
        check(no_live_leases(), "failed commit closes lease");
        mvdm_redirector_async_release(&request.state);
    }
    {
        LPBYTE staging;
        WORD length;
        memory.request_limit = 18u;
        check(!prepare_request(&request, 1, 1,
            &staging, &length) && request.state == NULL,
            "Type2 rejects unreadable semaphore extension");
    }
    if (!prepare(&request, 1, 0)) return 2;
    check(!mvdm_redirector_async_complete(request.state, 4, 0) && memory.write_count == 0,
        "oversized read publishes nothing");
    mvdm_redirector_async_release(&request.state);

    if (!prepare(&request, 0, 1)) return 2;
    check(request.type2 && request.semaphore == 0x190, "Type2 returns the semaphore field");
    check(mvdm_redirector_async_complete(request.state, 2, 5) &&
        memory.write_count == 2 && memory.writes[0] == 0x182 && memory.writes[1] == 0x180 &&
        !memcmp(memory.bytes + 0x140, "def", 3), "write completion does not copy staging back");
    mvdm_redirector_async_release(&request.state);

    if (!prepare(&request, 1, 0)) return 2;
    check(mvdm_redirector_async_complete(request.state, 0, 0) &&
        memory.write_count == 2 && memory.bytes[0x140] == 0xa5,
        "zero read publishes only completion words");
    mvdm_redirector_async_release(&request.state);

    if (!prepare(&request, 1, 0)) return 2;
    {
        DWORD result = 1;
        HANDLE worker = opennt_create_cdecl_thread_named(NULL, 0,
            complete_on_bound_thread, &request, 0, NULL, "redirector-owner-witness");
        if (worker == NULL) return 2;
        DWORD wait = WaitForSingleObject(worker, 5000);
        if (wait != WAIT_OBJECT_0) {
            CloseHandle(worker);
            return 2;
        }
        check(GetExitCodeThread(worker, &result) && result == 0,
            "bound completion thread can publish");
        CloseHandle(worker);
    }
    memory.write_count = 0;
    if (!compat_host_thread_unbind(&owner)) return 2;
    check(!mvdm_redirector_async_complete(request.state, 3, 0) && memory.write_count == 0,
        "unbound thread cannot publish");
    mvdm_redirector_async_release(&request.state);
    if (!compat_host_thread_bind(&owner, COMPAT_HOST_THREAD_UNSPECIFIED, NULL)) return 2;

    if (!prepare(&request, 1, 0)) return 2;
    ++owner.epoch;
    check(!mvdm_redirector_async_complete(request.state, 3, 0) && memory.write_count == 0,
        "stale owner epoch rejected before publication");
    --owner.epoch;
    /* Seed the rejected owner state; no product cancellation is simulated. */
    owner.state = COMPAT_HOST_CONTEXT_CANCELLED;
    check(!mvdm_redirector_async_complete(request.state, 3, 0) && memory.write_count == 0,
        "cancelled owner rejects original completion entry");
    owner.state = COMPAT_HOST_CONTEXT_ACTIVE;
    guest_memory_lease_end(&leases);
    check(!mvdm_redirector_async_complete(request.state, 3, 0) && memory.write_count == 0,
        "ended guest memory cannot publish");
    mvdm_redirector_async_release(&request.state);
    check(no_live_leases() && compat_host_thread_unbind(&owner),
        "final lease and thread cleanup succeeds");
    printf("assertions=%u failures=%u\n", assertions, failures);
    return failures ? 1 : 0;
}
