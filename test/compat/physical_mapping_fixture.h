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
static LONG fixture_add(ULONG host, ULONG bytes, ULONG *guest)
{
    (void)host; (void)bytes; *guest = 0x180000; return 0;
}
static LONG fixture_remove(ULONG guest)
{
    return guest == 0x180000 ? 0 : (LONG)0xc000000d;
}
static int fixture_error(int number, DWORD error, char *file, int line)
{
    fprintf(stderr, "unexpected mapping error %d/%lu %s:%d\n", number, error, file, line);
    abort();
}
const mvdm_cpu_access *mvdm_cpu_access_current(void)
{
    static mvdm_cpu_access provider;
    provider.add_virtual_memory = fixture_add;
    provider.remove_virtual_memory = fixture_remove;
    provider.display_error_term = fixture_error;
    return &provider;
}
#endif
