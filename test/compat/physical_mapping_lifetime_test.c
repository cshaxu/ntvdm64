#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "compat/include/host_context.h"
#include "compat/include/physical_mapping_host.h"

/* B-only mapping lifetime contract. No product session or guest execution. */
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); return 1; } } while (0)

static int translated(uint32_t input, uint32_t expected)
{
    uint32_t output;
    return mvdm_softpc_physical_mapping_translate(input, &output) && output == expected;
}

int main(void)
{
    compat_host_context owner = {0};
    uint32_t output;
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
    puts("MAPPING_LIFETIME overlap=1 update_priority=1 single_translation=1 release_twice=1 cleanup_dedup=1 owner_reuse=1");
    return 0;
}
