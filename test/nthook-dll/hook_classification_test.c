#include <base_classifier.h>
#include <stdio.h>
#include "nthook-dll/hook.h"
#include "lib-win32/process-image/native_image.h"

static DWORD provider_type, provider_error;
static PCWSTR received_path;

BOOL WINAPI OpenNtBaseGetBinaryTypeW(LPCWSTR path, LPDWORD type)
{
    received_path = path;
    if (provider_error) {
        SetLastError(provider_error);
        return FALSE;
    }
    *type = provider_type;
    return TRUE;
}

DWORD win32_native_process_image(HANDLE process, DWORD *machine, DWORD *subsystem)
{
    if (process != GetCurrentProcess()) return ERROR_INVALID_HANDLE;
    *machine = IMAGE_FILE_MACHINE_I386;
    *subsystem = IMAGE_SUBSYSTEM_WINDOWS_CUI;
    return ERROR_SUCCESS;
}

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
    CHECK(nthook_legacy_type_flags(NULL, 0, &type) == ERROR_INVALID_PARAMETER && !received_path);
    CHECK(nthook_legacy_type_flags(path, 0, NULL) == ERROR_INVALID_PARAMETER && !received_path);
    provider_error = ERROR_ACCESS_DENIED;
    CHECK(nthook_legacy_type_flags(path, 0, &type) == ERROR_ACCESS_DENIED && type == MAXDWORD);
    CHECK(received_path == path);
    provider_error = ERROR_SUCCESS;
    provider_type = SCS_32BIT_BINARY;
    CHECK(nthook_legacy_type_flags(path, NATIVE_HOOK_FORCE_DOS, &type) == ERROR_NOT_SUPPORTED);
    CHECK(type == MAXDWORD);
    provider_type = SCS_OS216_BINARY;
    CHECK(nthook_legacy_type_flags(path, 0, &type) == ERROR_NOT_SUPPORTED && type == MAXDWORD);
    CHECK(nthook_legacy_type_flags(path, NATIVE_HOOK_FORCE_DOS, &type) == ERROR_SUCCESS);
    CHECK(type == SCS_OS216_BINARY);
    for (i = 0; i < sizeof(supported) / sizeof(*supported); ++i) {
        provider_type = supported[i];
        CHECK(nthook_legacy_type_flags(path, 0, &type) == ERROR_SUCCESS && type == provider_type);
    }
    CHECK(nthook_native_subsystem(NULL, &type) == ERROR_INVALID_HANDLE);
    CHECK(nthook_native_subsystem(GetCurrentProcess(), &type) == ERROR_SUCCESS);
    CHECK(type == IMAGE_SUBSYSTEM_WINDOWS_CUI);
    puts("NTHOOK_CLASSIFICATION_PASS");
    return 0;
}
