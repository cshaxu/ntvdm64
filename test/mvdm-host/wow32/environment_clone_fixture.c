#include <windows.h>
#include <winternl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define STATUS_SUCCESS ((NTSTATUS)0)
#define UNICODE_NULL ((WCHAR)0)
typedef ANSI_STRING OEM_STRING;
typedef NTSTATUS (NTAPI *mvdm_host_wow32_test_create)(BOOLEAN,PVOID*);
typedef NTSTATUS (NTAPI *mvdm_host_wow32_test_destroy_type)(PVOID);
typedef NTSTATUS (NTAPI *mvdm_host_wow32_test_convert_type)(PWSTR,ULONG,PULONG,PCSTR,ULONG);
static mvdm_host_wow32_test_create mvdm_host_wow32_test_create_env;static mvdm_host_wow32_test_destroy_type mvdm_host_wow32_test_destroy_env;static mvdm_host_wow32_test_convert_type mvdm_host_wow32_test_convert_env;
static int mvdm_host_wow32_test_conversions,mvdm_host_wow32_test_fail_alloc,mvdm_host_wow32_test_fail_convert,mvdm_host_wow32_test_allocated,mvdm_host_wow32_test_destroyed,mvdm_host_wow32_test_checks,mvdm_host_wow32_test_errors;
static void mvdm_host_wow32_test_check(int ok, const char *name)
{
    ++mvdm_host_wow32_test_checks;
    if (!ok) {
        ++mvdm_host_wow32_test_errors;
        printf("FAIL %s\n", name);
    }
}
static void *mvdm_host_wow32_test_allocate(HANDLE heap, DWORD flags, SIZE_T size)
{
    void *result;
    if (mvdm_host_wow32_test_fail_alloc) return NULL;
    result = HeapAlloc(heap, flags, size);
    if (result) ++mvdm_host_wow32_test_allocated;
    return result;
}
static NTSTATUS mvdm_host_wow32_test_destroy(PVOID environment)
{
    ++mvdm_host_wow32_test_destroyed;
    return mvdm_host_wow32_test_destroy_env(environment);
}
static NTSTATUS mvdm_host_wow32_test_convert(PWSTR buffer, ULONG size, PULONG written, PCSTR text, ULONG bytes)
{
    ++mvdm_host_wow32_test_conversions;
    if (!buffer) return STATUS_INVALID_PARAMETER;
    return mvdm_host_wow32_test_fail_convert ? STATUS_INVALID_PARAMETER :
        mvdm_host_wow32_test_convert_env(buffer, size, written, text, bytes);
}
#define HeapAlloc mvdm_host_wow32_test_allocate
#define RtlCreateEnvironment mvdm_host_wow32_test_create_env
#define RtlDestroyEnvironment mvdm_host_wow32_test_destroy
#define RtlOemToUnicodeN mvdm_host_wow32_test_convert
#include "environment_clone_exact.h"
#undef HeapAlloc
static void mvdm_host_wow32_test_sample(char *block, const char *label)
{
    void *environment = NULL;
    DWORD size = WOWGetEnvironmentSize(block, NULL), i;
    NTSTATUS status = WOWCloneEnvironment(&environment, block);
    mvdm_host_wow32_test_check(status == 0 && environment != NULL, label);
    if (!environment) return;
    for (i = 0; i < size; ++i) {
        if (((WCHAR *)environment)[i] != (unsigned char)block[i]) break;
    }
    mvdm_host_wow32_test_check(i == size, "complete order/duplicate/raw-entry preservation");
    mvdm_host_wow32_test_check(((WCHAR *)environment)[size] == 0, "double termination including empty block");
    mvdm_host_wow32_test_check(mvdm_host_wow32_test_destroy_env(environment) == 0, "native destroy accepts allocation");
}

int main(void)
{
    HMODULE native = GetModuleHandleA("ntdll.dll");
    void *environment;
    NTSTATUS status;
    char ordinary[] = "=C:=C:\\work\0A=one\0A=two\0Z=last\0RAW\0";
    char empty[] = {0, 0};
    char *large;
    int allocated_before, destroyed_before;
    mvdm_host_wow32_test_create_env = (mvdm_host_wow32_test_create)GetProcAddress(native, "RtlCreateEnvironment");
    mvdm_host_wow32_test_destroy_env = (mvdm_host_wow32_test_destroy_type)GetProcAddress(native, "RtlDestroyEnvironment");
    mvdm_host_wow32_test_convert_env = (mvdm_host_wow32_test_convert_type)GetProcAddress(native, "RtlOemToUnicodeN");
    if (!mvdm_host_wow32_test_create_env || !mvdm_host_wow32_test_destroy_env || !mvdm_host_wow32_test_convert_env) return 2;
    mvdm_host_wow32_test_sample(ordinary, "ordinary");
    mvdm_host_wow32_test_sample(empty, "empty");
    large = malloc(40002);
    if (!large) return 2;
    memset(large, 'X', 40000);
    large[0] = 'A'; large[1] = '=';
    large[40000] = large[40001] = 0;
    mvdm_host_wow32_test_sample(large, "long block exceeds USHORT unicode length");
    free(large);
    environment = NULL;
    status = WOWCloneEnvironment(&environment, NULL);
    mvdm_host_wow32_test_check(status == 0 && environment != NULL, "inherit native environment");
    if (environment) mvdm_host_wow32_test_check(mvdm_host_wow32_test_destroy_env(environment) == 0, "destroy inherited");
    mvdm_host_wow32_test_conversions = 0;
    mvdm_host_wow32_test_fail_alloc = 1;
    environment = (void *)1;
    destroyed_before = mvdm_host_wow32_test_destroyed;
    status = WOWCloneEnvironment(&environment, ordinary);
    mvdm_host_wow32_test_check(status == STATUS_NO_MEMORY && environment == (void *)1 &&
          mvdm_host_wow32_test_destroyed == destroyed_before, "allocation failure leaves output untouched");
    mvdm_host_wow32_test_check(!mvdm_host_wow32_test_conversions, "no conversion after allocation failure");
    mvdm_host_wow32_test_fail_alloc = 0;
    mvdm_host_wow32_test_fail_convert = 1;
    environment = (void *)1;
    allocated_before = mvdm_host_wow32_test_allocated;
    destroyed_before = mvdm_host_wow32_test_destroyed;
    status = WOWCloneEnvironment(&environment, ordinary);
    mvdm_host_wow32_test_check(status == STATUS_INVALID_PARAMETER && environment == (void *)1 &&
          mvdm_host_wow32_test_allocated == allocated_before + 1 && mvdm_host_wow32_test_destroyed == destroyed_before + 1,
          "conversion failure destroys exactly once");
    printf("WOW_ENVIRONMENT checks=%d failures=%d\n", mvdm_host_wow32_test_checks, mvdm_host_wow32_test_errors);
    return mvdm_host_wow32_test_errors ? 1 : 0;
}
