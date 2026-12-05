#include "physical_mapping_fixture.h"
int main(void)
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
        CHECK(mvdm_softpc_physical_commit(base[i] + pool[i], 16384) == base[i] + pool[i]);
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
