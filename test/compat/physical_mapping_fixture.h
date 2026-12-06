/* Adapter-only tests: native views are real; guest allocator/error services are stubs. */
#ifndef PHYSICAL_MAPPING_FIXTURE_H
#define PHYSICAL_MAPPING_FIXTURE_H
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "compat/include/host_context.h"
#include "compat/include/physical_mapping_host.h"
#include "compat/include/mvdm_cpu_access.h"
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); return 1; } } while (0)
static LONG fixture_allocate(ULONG *guest, ULONG bytes, BOOL commit)
{
    if (!guest || bytes != 0x8000 || commit) return (LONG)0xc000000d;
    *guest = 0x180000;
    return 0;
}
static LONG fixture_free(ULONG guest)
{
    return guest == 0x180000 ? 0 : (LONG)0xc000000d;
}
__declspec(noreturn) static void fixture_error(DWORD error)
{
    fprintf(stderr, "unexpected mapping error %lu\n", error);
    abort();
}
const mvdm_cpu_access *mvdm_cpu_access_current(void)
{
    static mvdm_cpu_access provider;
    provider.allocate_virtual_memory = fixture_allocate;
    provider.free_virtual_memory = fixture_free;
    provider.fatal_mapping_error = fixture_error;
    return &provider;
}
#endif
