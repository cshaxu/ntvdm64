/* Independent external-page model; native EMS aliases need no address translation. */
#include "physical_mapping_fixture.h"
#include <errno.h>
static unsigned queries;
static int verify(const uint32_t *pages, uint32_t address)
{
    uint32_t translated = 0;
    uint8_t *out = (void *)1;
    uintptr_t expected = 0;
    if ((address >> 12) < 64 && pages[address >> 12])
        expected = pages[address >> 12] + (address & 4095u);
    SetLastError(12345); errno = EDOM;
    CHECK(mvdm_softpc_physical_mapping_query(address, &translated, &out) == (expected != 0));
    CHECK(translated == address && (uintptr_t)out == expected);
    CHECK(GetLastError() == 12345 && errno == EDOM);
    ++queries;
    return 0;
}
int main(void)
{
    compat_host_context owners[2] = {{0}};
    uint32_t pages[2][64] = {{0}}, random = 37, translated;
    uint8_t *base[2], *out;
    unsigned i, step, owner;
    CHECK(!mvdm_softpc_physical_mapping_query(UINT32_MAX, &translated, &out));
    CHECK(translated == UINT32_MAX && out == NULL);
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
        CHECK(!mvdm_softpc_physical_mapping_query(0, &translated, &out));
        CHECK(translated == 0 && out == NULL);
        CHECK(compat_host_context_unbind(&owners[owner]));
        compat_host_context_dispose(&owners[owner]);
    }
    printf("NATIVE_MAPPING_MODEL owners=2 steps=1000 queries=%u PASS\n", queries);
    return 0;
}
