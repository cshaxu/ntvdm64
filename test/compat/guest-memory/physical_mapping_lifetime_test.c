#undef calloc
#undef free
#include "physical_mapping_fixture.h"
static unsigned compat_guest_memory_test_allocation_calls, compat_guest_memory_test_live_allocations, compat_guest_memory_test_fail_at;
void *__cdecl compat_guest_memory_test_mapping_test_calloc(size_t count, size_t size)
{
    void *result;
    ++compat_guest_memory_test_allocation_calls;
    if (compat_guest_memory_test_fail_at && compat_guest_memory_test_allocation_calls == compat_guest_memory_test_fail_at) return NULL;
    result = calloc(count, size);
    if (result) ++compat_guest_memory_test_live_allocations;
    return result;
}
void __cdecl compat_guest_memory_test_mapping_test_free(void *memory)
{
    if (memory) --compat_guest_memory_test_live_allocations;
    free(memory);
}
static void compat_guest_memory_test_unused_cleanup(void *context) { (void)context; }

int main(void)
{
    compat_host_context owner = {0};
    unsigned failure, i;
    int tokens[COMPAT_WORKER_HOST_CLEANUP_LIMIT];
    uint8_t *base;
    MEMORY_BASIC_INFORMATION info;
    DWORD before, after;
    COMPAT_GUEST_MEMORY_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(), &before));
    owner.state = COMPAT_WORKER_HOST_CONTEXT_ACTIVE;
    COMPAT_GUEST_MEMORY_TEST_CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&owner));
    for (failure = 1; failure <= 2; ++failure) {
        compat_guest_memory_test_allocation_calls = 0; compat_guest_memory_test_fail_at = failure;
        COMPAT_GUEST_MEMORY_TEST_CHECK(mvdm_softpc_physical_arena_allocate(0x200000) == NULL);
        COMPAT_GUEST_MEMORY_TEST_CHECK(compat_guest_memory_test_allocation_calls == failure && compat_guest_memory_test_live_allocations == 0);
        COMPAT_GUEST_MEMORY_TEST_CHECK(owner.physical_mapping == NULL && owner.cleanup_count == 0);
    }
    compat_guest_memory_test_fail_at = 0;
    for (i = 0; i < COMPAT_WORKER_HOST_CLEANUP_LIMIT; ++i)
        COMPAT_GUEST_MEMORY_TEST_CHECK(compat_worker_host_context_register(&owner, compat_guest_memory_test_unused_cleanup, &tokens[i]));
    COMPAT_GUEST_MEMORY_TEST_CHECK(mvdm_softpc_physical_arena_allocate(0x200000) == NULL);
    COMPAT_GUEST_MEMORY_TEST_CHECK(compat_guest_memory_test_live_allocations == 0 && owner.physical_mapping == NULL);
    COMPAT_GUEST_MEMORY_TEST_CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&owner));
    compat_worker_host_context_dispose(&owner);
    for (i = 0; i < 3; ++i) {
        owner.state = COMPAT_WORKER_HOST_CONTEXT_ACTIVE;
        COMPAT_GUEST_MEMORY_TEST_CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&owner));
        base = mvdm_softpc_physical_arena_allocate(0x200000);
        COMPAT_GUEST_MEMORY_TEST_CHECK(base && compat_guest_memory_test_live_allocations == 2 && owner.cleanup_count == 1);
        COMPAT_GUEST_MEMORY_TEST_CHECK(mvdm_softpc_physical_arena_initial_commit(base,0x110000)==base);
        base[0x1fffff]=0x71;
        COMPAT_GUEST_MEMORY_TEST_CHECK(mvdm_softpc_physical_arena_allocate(0x200000) == NULL);
        mvdm_softpc_physical_mapping_release();
        mvdm_softpc_physical_mapping_release();
        COMPAT_GUEST_MEMORY_TEST_CHECK(compat_guest_memory_test_live_allocations == 0 && owner.physical_mapping == NULL);
        COMPAT_GUEST_MEMORY_TEST_CHECK(VirtualQuery(base, &info, sizeof info) && info.State == MEM_FREE);
        COMPAT_GUEST_MEMORY_TEST_CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&owner));
        compat_worker_host_context_dispose(&owner);
        COMPAT_GUEST_MEMORY_TEST_CHECK(owner.cleanup_count == 0);
    }
    COMPAT_GUEST_MEMORY_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(), &after));
    COMPAT_GUEST_MEMORY_TEST_CHECK(before == after);
    puts("NATIVE_MAPPING_LIFETIME allocation_failures=2 registry_full=1 reuse=3 release_twice=1 leaked_blocks=0 handles_balanced=1 PASS");
    return 0;
}
