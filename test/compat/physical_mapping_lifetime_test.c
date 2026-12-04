/* Allocation substitution is confined to this fixture target. */
#undef calloc
#undef free
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "compat/include/host_context.h"
#include "compat/include/physical_mapping_host.h"

/* B-only mapping lifetime contract. No product session or guest execution. */
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); return 1; } } while (0)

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

static int initialization_failures(void)
{
    compat_host_context owner = {0};
    unsigned failure, i;
    uint8_t normal[8192], *resolved;
    owner.state = COMPAT_HOST_CONTEXT_ACTIVE;
    CHECK(compat_host_context_bind(&owner));
    for (failure = 1; failure <= 2; ++failure) {
        allocation_calls = 0; fail_at = failure;
        CHECK(!mvdm_softpc_physical_mapping_initialize(normal, sizeof(normal)));
        CHECK(allocation_calls == failure && live_allocations == 0);
        CHECK(owner.cleanup_count == 0);
        CHECK(!mvdm_softpc_physical_mapping_resolve(0, &resolved));
    }
    fail_at = 0;
    /* Resource-registration failure must roll back both allocated blocks. */
    for (i = 0; i < COMPAT_HOST_CLEANUP_LIMIT; ++i)
        CHECK(compat_host_context_register(&owner, unused_cleanup, &normal[i]));
    allocation_calls = 0;
    CHECK(!mvdm_softpc_physical_mapping_initialize(normal, sizeof(normal)));
    CHECK(allocation_calls == 2 && live_allocations == 0);
    CHECK(VdmMapDosMemory(0x100, 0x200, 1) == (int32_t)0xc0000001u);
    CHECK(live_allocations == 0);
    compat_host_context_release_resources(&owner);
    CHECK(mvdm_softpc_physical_mapping_initialize(normal, sizeof(normal)));
    CHECK(live_allocations == 2 && owner.cleanup_count == 1);
    VdmSetPhysRecStructs((uint32_t)(uintptr_t)normal, 4096, 4096);
    CHECK(mvdm_softpc_physical_mapping_resolve(4097, &resolved));
    CHECK(resolved == normal + 1);
    VdmSetPhysRecStructs((uint32_t)(uintptr_t)(normal + 4096), 4096, 4096);
    CHECK(!mvdm_softpc_physical_mapping_resolve(4097, &resolved));
    mvdm_softpc_physical_mapping_release();
    CHECK(live_allocations == 0);
    CHECK(compat_host_context_unbind(&owner));
    compat_host_context_dispose(&owner);
    CHECK(live_allocations == 0);
    puts("MAPPING_FAILURE allocation_points=2 registration_paths=2 leaked_blocks=0 retry=1 source_remap=1");
    return 0;
}

static int translated(uint32_t input, uint32_t expected)
{
    uint32_t output;
    return mvdm_softpc_physical_mapping_translate(input, &output) && output == expected;
}

static int owner_isolation(void)
{
    compat_host_context first = {0}, second = {0};
    uint8_t *out;
    uint32_t translated_address;
    first.state = second.state = COMPAT_HOST_CONTEXT_ACTIVE;
    CHECK(compat_host_context_bind(&first));
    CHECK(mvdm_softpc_physical_mapping_initialize((void *)0x10000000, 8192));
    VdmSetPhysRecStructs(0x20000000, 0, 4096);
    CHECK(VdmMapDosMemory(0x100, 0, 1) == 0);
    CHECK(compat_host_context_unbind(&first));
    CHECK(compat_host_context_bind(&second));
    CHECK(mvdm_softpc_physical_mapping_initialize((void *)0x30000000, 8192));
    VdmSetPhysRecStructs(0x40000000, 0, 4096);
    CHECK(mvdm_softpc_physical_mapping_resolve(7, &out) && out == (void *)0x40000007);
    CHECK(!mvdm_softpc_physical_mapping_translate(0x100007, &translated_address));
    CHECK(compat_host_context_unbind(&second));
    CHECK(compat_host_context_bind(&first));
    CHECK(mvdm_softpc_physical_mapping_translate(0x100007, &translated_address));
    CHECK(translated_address == 7);
    CHECK(mvdm_softpc_physical_mapping_resolve(translated_address, &out) && out == (void *)0x20000007);
    mvdm_softpc_physical_mapping_release();
    CHECK(!mvdm_softpc_physical_mapping_resolve(7, &out));
    CHECK(compat_host_context_unbind(&first));
    compat_host_context_dispose(&first);
    CHECK(compat_host_context_bind(&second));
    CHECK(mvdm_softpc_physical_mapping_resolve(7, &out) && out == (void *)0x40000007);
    CHECK(compat_host_context_unbind(&second));
    compat_host_context_dispose(&second);
    CHECK(!mvdm_softpc_physical_mapping_resolve(7, &out) && out == NULL);
    CHECK(live_allocations == 0);
    return 0;
}

/* Retiring one owner must unlink head/middle/tail without disturbing peers. */
static int interleaved_alias_release(void)
{
    compat_host_context owners[3] = {0};
    unsigned i, owner;
    uint32_t output;
    for (owner = 0; owner < 3; ++owner)
        owners[owner].state = COMPAT_HOST_CONTEXT_ACTIVE;
    for (i = 0; i < 16; ++i) {
        for (owner = 0; owner < 3; ++owner) {
            CHECK(compat_host_context_bind(&owners[owner]));
            CHECK(VdmMapDosMemory(0x100 + i, 0x200 + owner * 0x100 + i, 1) == 0);
            CHECK(compat_host_context_unbind(&owners[owner]));
        }
    }
    CHECK(live_allocations == 48);
    /* Middle nodes first, then head nodes, then the remaining complete list. */
    for (owner = 1; owner <= 3; ++owner) {
        unsigned retired = owner % 3, peer;
        CHECK(compat_host_context_bind(&owners[retired]));
        mvdm_softpc_physical_mapping_release();
        mvdm_softpc_physical_mapping_release();
        CHECK(live_allocations == (3 - owner) * 16);
        for (i = 0; i < 16; ++i)
            CHECK(!mvdm_softpc_physical_mapping_translate((0x100 + i) * 4096, &output));
        CHECK(compat_host_context_unbind(&owners[retired]));
        compat_host_context_dispose(&owners[retired]);
        for (peer = owner + 1; peer <= 3; ++peer) {
            unsigned remaining = peer % 3;
            CHECK(compat_host_context_bind(&owners[remaining]));
            for (i = 0; i < 16; ++i)
                CHECK(translated((0x100 + i) * 4096 + 7,
                    (0x200 + remaining * 0x100 + i) * 4096 + 7));
            CHECK(compat_host_context_unbind(&owners[remaining]));
        }
    }
    CHECK(live_allocations == 0);
    puts("MAPPING_INTERLEAVED owners=3 aliases=48 retired_isolated=1 leaked_blocks=0");
    return 0;
}

static int alias_maintenance_contract(void)
{
    compat_host_context peer = {0}, owner = {0};
    unsigned i;
    peer.state = owner.state = COMPAT_HOST_CONTEXT_ACTIVE;
    CHECK(compat_host_context_bind(&peer));
    CHECK(VdmMapDosMemory(0x100, 0x200, 1) == 0);
    CHECK(VdmMapDosMemory(0x101, 0x201, 1) == 0);
    CHECK(compat_host_context_unbind(&peer));
    CHECK(compat_host_context_bind(&owner));
    for (i = 0; i < COMPAT_HOST_CLEANUP_LIMIT; ++i)
        CHECK(compat_host_context_register(&owner, unused_cleanup, &owner.cleanups[i]));
    /* Registration failure unlinks only the newly published head. */
    CHECK(VdmMapDosMemory(0x100, 0x300, 1) == (int32_t)0xc0000001u);
    CHECK(live_allocations == 2);
    compat_host_context_release_resources(&owner);
    for (i = 0; i < 3; ++i) CHECK(VdmMapDosMemory(0x100 + i, 0x300 + i, 1) == 0);
    CHECK(owner.cleanup_count == 1 && live_allocations == 5);
    /* Middle, tail and head deletion; peers have overlapping addresses. */
    CHECK(VdmUnmapDosMemory(0x101, 1) == 0);
    CHECK(translated(0x100007, 0x300007) && translated(0x102007, 0x302007));
    CHECK(VdmUnmapDosMemory(0x100, 1) == 0);
    CHECK(VdmUnmapDosMemory(0x102, 1) == 0);
    CHECK(VdmUnmapDosMemory(0x100, 1) == (int32_t)0xc0000225u);
    CHECK(VdmUnmapDosMemory(0x100, 0) == (int32_t)0xc000000du);
    CHECK(live_allocations == 2);
    CHECK(compat_host_context_unbind(&owner));
    compat_host_context_dispose(&owner);
    CHECK(compat_host_context_bind(&peer));
    CHECK(translated(0x100007, 0x200007) && translated(0x101007, 0x201007));
    CHECK(compat_host_context_unbind(&peer));
    compat_host_context_dispose(&peer);
    CHECK(live_allocations == 0);
    puts("MAPPING_MAINTENANCE registration_rollback_peer=1 unlink_positions=3 not_found=1 leaked_blocks=0");
    return 0;
}

static int remap_transitions(void)
{
    compat_host_context owner = {0};
    uint32_t model[64] = {0}, random = 491, step, first, count, i, base;
    uint8_t *out;
    owner.state = COMPAT_HOST_CONTEXT_ACTIVE;
    CHECK(compat_host_context_bind(&owner));
    CHECK(mvdm_softpc_physical_mapping_initialize((void *)0x10000000, 64 * 4096));
    for (step = 0; step < 1000; ++step) {
        random = random * 1664525u + 1013904223u;
        first = (random >> 8) % 64;
        count = 1 + ((random >> 16) % (64 - first));
        base = (step % 3) ? 0x20000000 : 0x10000000 + first * 4096;
        VdmSetPhysRecStructs(base, first * 4096, count * 4096);
        if (step % 5 == 0) VdmSetPhysRecStructs(base, first * 4096, count * 4096);
        for (i = 0; i < count; ++i) model[first + i] = (step % 3) ? base + i * 4096 : 0;
        for (i = 0; i < 64; ++i) {
            CHECK(mvdm_softpc_physical_mapping_resolve(i * 4096 + 7, &out) == (model[i] != 0));
            CHECK(out == (model[i] ? (uint8_t *)(uintptr_t)(model[i] + 7) : NULL));
        }
    }
    VdmSetPhysRecStructs(0x10000000, 0, 64 * 4096);
    for (i = 0; i < 64; ++i) CHECK(!mvdm_softpc_physical_mapping_resolve(i * 4096, &out) && out == NULL);
    CHECK(!mvdm_softpc_physical_mapping_resolve(0, NULL));
    CHECK(!mvdm_softpc_physical_mapping_resolve(64 * 4096, &out));
    CHECK(compat_host_context_unbind(&owner));
    compat_host_context_dispose(&owner);
    CHECK(live_allocations == 0);
    puts("MAPPING_REMAP_TRANSITIONS steps=1000 repeated=200 full_restore=1 leaked_blocks=0");
    return 0;
}

int main(void)
{
    compat_host_context owner = {0};
    uint32_t output;
    CHECK(initialization_failures() == 0);
    CHECK(owner_isolation() == 0);
    CHECK(interleaved_alias_release() == 0);
    CHECK(alias_maintenance_contract() == 0);
    CHECK(remap_transitions() == 0);
    owner.state = COMPAT_HOST_CONTEXT_ACTIVE;
    CHECK(compat_host_context_bind(&owner));
    CHECK(VdmMapDosMemory(0x100, 0x200, 2) == 0);
    CHECK(VdmMapDosMemory(0x101, 0x300, 1) == 0);
    CHECK(translated(0x101007, 0x300007));
    /* Updating the older range must not change overlap precedence. */
    CHECK(VdmMapDosMemory(0x100, 0x400, 2) == 0);
    CHECK(translated(0x101007, 0x300007));
    CHECK(VdmUnmapDosMemory(0x101, 1) == 0);
    CHECK(translated(0x101007, 0x401007));
    CHECK(VdmMapDosMemory(0x400, 0x500, 2) == 0);
    CHECK(translated(0x100007, 0x400007)); /* Exactly one translation. */
    CHECK(owner.cleanup_count == 1);
    mvdm_softpc_physical_mapping_release();
    mvdm_softpc_physical_mapping_release();
    CHECK(!mvdm_softpc_physical_mapping_translate(0x100007, &output));
    CHECK(output == 0x100007 && owner.cleanup_count == 1);
    CHECK(VdmMapDosMemory(0x100, 0x600, 1) == 0);
    CHECK(owner.cleanup_count == 1 && translated(0x100007, 0x600007));
    CHECK(compat_host_context_unbind(&owner));
    compat_host_context_dispose(&owner);
    owner.state = COMPAT_HOST_CONTEXT_ACTIVE;
    CHECK(compat_host_context_bind(&owner));
    CHECK(!mvdm_softpc_physical_mapping_translate(0x100007, &output));
    CHECK(output == 0x100007 && owner.cleanup_count == 0);
    CHECK(compat_host_context_unbind(&owner));
    compat_host_context_dispose(&owner);
    CHECK(live_allocations == 0);
    puts("MAPPING_LIFETIME overlap=1 update_priority=1 single_translation=1 release_twice=1 cleanup_dedup=1 owner_reuse=1");
    return 0;
}
