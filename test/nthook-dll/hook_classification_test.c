#include <stdio.h>
#include "nthook-dll/hook.h"

#define NTHOOK_DLL_TEST_CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "Hook classification failed at line %d: %s\n", __LINE__, #condition); \
    return 1; \
} } while (0)

int main(void)
{
    const DWORD supported[] = { SCS_DOS_BINARY, SCS_WOW_BINARY, SCS_PIF_BINARY };
    NTHOOK_DLL_TEST_CHECK(!nthook_dll_legacy_image(NULL, 0));
    NTHOOK_DLL_TEST_CHECK(!nthook_dll_legacy_type(SCS_32BIT_BINARY, COMMON_PROTOCOL_NATIVE_HOOK_FORCE_DOS));
    NTHOOK_DLL_TEST_CHECK(!nthook_dll_legacy_type(SCS_64BIT_BINARY, COMMON_PROTOCOL_NATIVE_HOOK_FORCE_DOS));
    NTHOOK_DLL_TEST_CHECK(!nthook_dll_legacy_type(SCS_OS216_BINARY, 0));
    NTHOOK_DLL_TEST_CHECK(nthook_dll_legacy_type(SCS_OS216_BINARY, COMMON_PROTOCOL_NATIVE_HOOK_FORCE_DOS));
    for (unsigned i = 0; i < ARRAYSIZE(supported); ++i)
        NTHOOK_DLL_TEST_CHECK(nthook_dll_legacy_type(supported[i], 0));
    puts("NTHOOK_CLASSIFICATION_PASS");
    return 0;
}
