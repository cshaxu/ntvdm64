#include "compat/include/nt_memory_win32.h"
#include "physical_mapping_fixture.h"
#include <errno.h>

static int mapping_owner_isolation(void)
{
    compat_host_context owners[2] = {{0}};
    uint8_t *base[2], *out;
    unsigned long pool[2];
    DWORD handles_before, handles_after;
    unsigned i;
    CHECK(GetProcessHandleCount(GetCurrentProcess(), &handles_before));
    CHECK(VdmMapDosMemory(0, 0, 4) < 0);
    for (i = 0; i < 2; ++i) {
        owners[i].state = COMPAT_HOST_CONTEXT_ACTIVE;
        CHECK(compat_host_context_bind(&owners[i]));
        base[i] = mvdm_softpc_physical_arena_allocate(0x200000);
        CHECK(base[i] && mvdm_softpc_physical_arena_initial_commit(base[i], 0x110000));
        base[i][0x40011] = 0x69;
        CHECK(mvdm_softpc_ems_pool_create(&pool[i], 0x8000) == 0);
        CHECK(mvdm_nt_memory_virtual_alloc(base[i] + pool[i], 16384,MEM_COMMIT,PAGE_READWRITE) == base[i] + pool[i]);
        CHECK(VdmMapDosMemory(64, pool[i] >> 12, 4) == 0);
        CHECK(VdmMapDosMemory(224, pool[i] >> 12, 4) == 0);
        base[i][0x40011] = (uint8_t)(0x75 + i);
        CHECK(((volatile uint8_t *)base[i])[0xe0011] == 0x75 + i);
        CHECK(!mvdm_softpc_physical_mapping_resolve(0x40011, &out));
        CHECK(out == NULL);
        CHECK(VdmMapDosMemory(65, pool[i] >> 12, 4) < 0);
        CHECK(VdmMapDosMemory(256, pool[i] >> 12, 4) < 0);
        CHECK(VdmMapDosMemory(64, pool[i] >> 12, 1) < 0);
        CHECK(compat_host_context_unbind(&owners[i]));
    }
    for (i = 0; i < 2; ++i) {
        CHECK(compat_host_context_bind(&owners[i]));
        CHECK(base[i][0x40011] == 0x75 + i);
        CHECK(VdmUnmapDosMemory(64, 4) == 0 && base[i][0x40011] == 0x69);
        CHECK(VdmUnmapDosMemory(224, 4) == 0 && base[i][0xe0011] == 0);
        CHECK(VdmMapDosMemory(224, pool[i] >> 12, 4) == 0);
        mvdm_softpc_ems_pool_destroy(pool[i]);
        mvdm_softpc_ems_pool_destroy(pool[i]);
        CHECK(base[i][0xe0011] == 0x75 + i); /* A view retains its backing. */
        CHECK(compat_host_context_unbind(&owners[i]));
        compat_host_context_dispose(&owners[i]);
        CHECK(owners[i].physical_mapping == NULL);
    }
    CHECK(GetProcessHandleCount(GetCurrentProcess(), &handles_after));
    CHECK(handles_before == handles_after);
    puts("NATIVE_EMS aliases=2 owners=2 lower_restore=1 holder=1 backing_retained=1 handle_balance=1 PASS");
    return 0;
}

/* Independent external-page model; native EMS aliases need no address translation. */
static unsigned queries;
static int verify(const uint32_t *pages, uint32_t address)
{
    uint8_t *out = (void *)1;
    uintptr_t expected = 0;
    if ((address >> 12) < 64 && pages[address >> 12])
        expected = pages[address >> 12] + (address & 4095u);
    SetLastError(12345); errno = EDOM;
    CHECK(mvdm_softpc_physical_mapping_resolve(address, &out) == (expected != 0));
    CHECK((uintptr_t)out == expected);
    CHECK(GetLastError() == 12345 && errno == EDOM);
    ++queries;
    return 0;
}
static int mapping_query_model(void)
{
    compat_host_context owners[2] = {{0}};
    uint32_t pages[2][64] = {{0}}, random = 37;
    uint8_t *base[2], *out;
    unsigned i, step, owner;
    CHECK(!mvdm_softpc_physical_mapping_resolve(UINT32_MAX, &out));
    CHECK(out == NULL);
    for (i = 0; i < 2; ++i) {
        owners[i].state = COMPAT_HOST_CONTEXT_ACTIVE;
        CHECK(compat_host_context_bind(&owners[i]));
        base[i] = mvdm_softpc_physical_arena_allocate(0x200000);
        CHECK(base[i] != NULL);
        CHECK(compat_host_context_unbind(&owners[i]));
    }
    for (step = 0; step < 1000; ++step) {
        unsigned first, count, j;
        uint32_t host;
        random = random * 1664525u + 1013904223u;
        owner = random >> 31; first = (random >> 4) % 62; count = 1 + ((random >> 20) & 1);
        CHECK(compat_host_context_bind(&owners[owner]));
        host = 0x30000000 + owner * 0x1000000 + first * 4096;
        /* Clearing the external record uses the original x86 HostAddress ABI. */
        if (step % 3 == 0 && (uintptr_t)base[owner] <= UINT32_MAX - 0x200000u)
            host = (uint32_t)(uintptr_t)base[owner] + first * 4096;
        VdmSetPhysRecStructs(host, first * 4096, count * 4096);
        for (j = 0; j < count; ++j)
            pages[owner][first + j] = (uintptr_t)host == (uintptr_t)base[owner] + first * 4096 ? 0 : host + j * 4096;
        for (i = 0; i < 65; ++i) {
            CHECK(verify(pages[owner], i * 4096) == 0);
            CHECK(verify(pages[owner], i * 4096 + 4095) == 0);
        }
        CHECK(verify(pages[owner], UINT32_MAX) == 0);
        CHECK(compat_host_context_unbind(&owners[owner]));
    }
    for (owner = 0; owner < 2; ++owner) {
        CHECK(compat_host_context_bind(&owners[owner]));
        mvdm_softpc_physical_mapping_release();
        mvdm_softpc_physical_mapping_release();
        CHECK(!mvdm_softpc_physical_mapping_resolve(0, &out));
        CHECK(out == NULL);
        CHECK(compat_host_context_unbind(&owners[owner]));
        compat_host_context_dispose(&owners[owner]);
    }
    printf("NATIVE_MAPPING_MODEL owners=2 steps=1000 queries=%u PASS\n", queries);
    return 0;
}

static int ems_lifecycle(void)
{
    compat_host_context owner = {0};
    uint8_t *base;
    ULONG pool;
    unsigned cycle, byte;
    DWORD before, after;
    MEMORY_BASIC_INFORMATION info;

    CHECK(GetProcessHandleCount(GetCurrentProcess(), &before));
    owner.state = COMPAT_HOST_CONTEXT_ACTIVE;
    CHECK(compat_host_context_bind(&owner));
    base = mvdm_softpc_physical_arena_allocate(0x200000);
    CHECK(base && mvdm_softpc_physical_arena_initial_commit(base, 0x110000));
    CHECK(mvdm_softpc_ems_pool_create(&pool, 0x8000) == 0);
    CHECK(!mvdm_nt_memory_virtual_free(base+pool-4096,8192,MEM_DECOMMIT));
    CHECK(GetLastError()==ERROR_INVALID_PARAMETER);
    CHECK(mvdm_nt_memory_virtual_alloc(base + 0x120000, 4096,MEM_COMMIT,PAGE_READWRITE) == base + 0x120000);
    base[0x120000] = 0x35;
    CHECK(mvdm_nt_memory_virtual_free(base + 0x120000, 4096,MEM_DECOMMIT));
    CHECK(VirtualQuery(base+0x120000,&info,sizeof info) && info.State==MEM_COMMIT);
    CHECK(base[0x120000]==0x35);base[0x120001]=0x42;
    CHECK(base[0x170000]==0);base[0x170000]=0x61;

    for (cycle = 0; cycle < 32; ++cycle) {
        CHECK(mvdm_nt_memory_virtual_alloc(base + pool, 16384,MEM_COMMIT,PAGE_READWRITE) == base + pool);
        CHECK(mvdm_nt_memory_virtual_alloc(base + pool + 16384, 16384,MEM_COMMIT,PAGE_READWRITE) == base + pool + 16384);
        CHECK(VdmMapDosMemory(224, pool / 4096, 4) == 0);
        CHECK(VdmMapDosMemory(228, pool / 4096, 4) == 0);
        ((volatile uint8_t *)base)[0xe0000] = 0x5a;
        CHECK(((volatile uint8_t *)base)[0xe4000] == 0x5a);
        CHECK(mvdm_nt_memory_virtual_free(base + pool, 16384,MEM_DECOMMIT));
        CHECK(VirtualQuery(base + 0xe4000, &info, sizeof(info)) && info.State == MEM_RESERVE);
        CHECK(VdmUnmapDosMemory(224, 4) == 0);
        CHECK(VdmMapDosMemory(224, pool / 4096 + 4, 4) == 0);
        ((volatile uint8_t *)base)[0xe0000] = 0xa5;
        CHECK(mvdm_nt_memory_virtual_alloc(base + pool, 16384,MEM_COMMIT,PAGE_READWRITE) == base + pool);
        for (byte = 0; byte < 16384; ++byte)
            CHECK(((volatile uint8_t *)base)[0xe4000 + byte] == 0);
        CHECK(((volatile uint8_t *)base)[0xe0000] == 0xa5);
        CHECK(mvdm_nt_memory_virtual_free(base + pool, 16384,MEM_DECOMMIT));
        CHECK(mvdm_nt_memory_virtual_free(base + pool + 16384, 16384,MEM_DECOMMIT));
        CHECK(VdmUnmapDosMemory(224, 4) == 0);
        CHECK(VdmUnmapDosMemory(228, 4) == 0);
    }

    mvdm_softpc_ems_pool_destroy(pool);
    CHECK(VirtualQuery(base+pool,&info,sizeof info) && info.State==MEM_COMMIT);
    CHECK(base[pool]==0);base[pool]=0x73;
    CHECK(compat_host_context_unbind(&owner));
    compat_host_context_dispose(&owner);
    CHECK(GetProcessHandleCount(GetCurrentProcess(), &after) && before == after);
    puts("EMS lifecycle: cycles=32 zero_bytes=524288 retained_alias=1 redirect=1 handle_balance=1 PASS");
    return 0;
}

int main(void)
{
    return mapping_owner_isolation() || mapping_query_model() || ems_lifecycle();
}
