#include <stdio.h>
#include "nthook-dll/hook.h"

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "Hook classification failed at line %d: %s\n", __LINE__, #condition); \
    return 1; \
} } while (0)

int main(void)
{
    const WCHAR path[] = L"fixture.exe";
    const DWORD supported[] = { SCS_DOS_BINARY, SCS_WOW_BINARY, SCS_PIF_BINARY };
    DWORD type = MAXDWORD;
    unsigned i;
    CHECK(nthook_legacy_type_flags(NULL, 0, &type) == ERROR_INVALID_PARAMETER);
    CHECK(nthook_legacy_type_flags(path, 0, NULL) == ERROR_INVALID_PARAMETER);
    CHECK(nthook_legacy_type(SCS_32BIT_BINARY, NATIVE_HOOK_FORCE_DOS, &type) == ERROR_NOT_SUPPORTED);
    CHECK(nthook_legacy_type(SCS_64BIT_BINARY, NATIVE_HOOK_FORCE_DOS, &type) == ERROR_NOT_SUPPORTED);
    CHECK(type == MAXDWORD);
    CHECK(nthook_legacy_type(SCS_OS216_BINARY, 0, &type) == ERROR_NOT_SUPPORTED && type == MAXDWORD);
    CHECK(nthook_legacy_type(SCS_OS216_BINARY, NATIVE_HOOK_FORCE_DOS, &type) == ERROR_SUCCESS);
    CHECK(type == SCS_OS216_BINARY);
    for (i = 0; i < sizeof(supported) / sizeof(*supported); ++i) {
        CHECK(nthook_legacy_type(supported[i], 0, &type) == ERROR_SUCCESS && type == supported[i]);
    }
    puts("NTHOOK_CLASSIFICATION_PASS");
    return 0;
}
