#undef calloc
#undef free
#include "physical_mapping_fixture.h"
static unsigned allocation_calls, live_allocations, fail_at;
void *__cdecl mapping_test_calloc(size_t count, size_t size)
{
    void *result;
    ++allocation_calls;
    if (fail_at && allocation_calls == fail_at) return NULL;
    result = calloc(count, size);
    if (result) ++live_allocations;
    return result;
}
void __cdecl mapping_test_free(void *memory)
{
    if (memory) --live_allocations;
    free(memory);
}
static void unused_cleanup(void *context) { (void)context; }

int main(void)
{
    compat_host_context owner = {0};
    unsigned failure, i;
    int tokens[COMPAT_HOST_CLEANUP_LIMIT];
    uint8_t *base;
    MEMORY_BASIC_INFORMATION info;
    DWORD before, after;
    CHECK(GetProcessHandleCount(GetCurrentProcess(), &before));
    owner.state = COMPAT_HOST_CONTEXT_ACTIVE;
    CHECK(compat_host_context_bind(&owner));
    for (failure = 1; failure <= 2; ++failure) {
        allocation_calls = 0; fail_at = failure;
        CHECK(mvdm_softpc_physical_arena_allocate(0x200000) == NULL);
        CHECK(allocation_calls == failure && live_allocations == 0);
        CHECK(owner.physical_mapping == NULL && owner.cleanup_count == 0);
    }
    fail_at = 0;
    for (i = 0; i < COMPAT_HOST_CLEANUP_LIMIT; ++i)
        CHECK(compat_host_context_register(&owner, unused_cleanup, &tokens[i]));
    CHECK(mvdm_softpc_physical_arena_allocate(0x200000) == NULL);
    CHECK(live_allocations == 0 && owner.physical_mapping == NULL);
    CHECK(compat_host_context_unbind(&owner));
    compat_host_context_dispose(&owner);
    for (i = 0; i < 3; ++i) {
        owner.state = COMPAT_HOST_CONTEXT_ACTIVE;
        CHECK(compat_host_context_bind(&owner));
        base = mvdm_softpc_physical_arena_allocate(0x200000);
        CHECK(base && live_allocations == 2 && owner.cleanup_count == 1);
        CHECK(mvdm_softpc_physical_arena_initial_commit(base,0x110000)==base);
        base[0x1fffff]=0x71;
        CHECK(mvdm_softpc_physical_arena_allocate(0x200000) == NULL);
        mvdm_softpc_physical_mapping_release();
        mvdm_softpc_physical_mapping_release();
        CHECK(live_allocations == 0 && owner.physical_mapping == NULL);
        CHECK(VirtualQuery(base, &info, sizeof info) && info.State == MEM_FREE);
        CHECK(compat_host_context_unbind(&owner));
        compat_host_context_dispose(&owner);
        CHECK(owner.cleanup_count == 0);
    }
    CHECK(GetProcessHandleCount(GetCurrentProcess(), &after));
    CHECK(before == after);
    puts("NATIVE_MAPPING_LIFETIME allocation_failures=2 registry_full=1 reuse=3 release_twice=1 leaked_blocks=0 handles_balanced=1 PASS");
    return 0;
}
