#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "compat/wow/wow_native_environment_interface.h"

static unsigned compat_wow_test_mode, compat_wow_test_calls, compat_wow_test_errors;
static DWORD compat_wow_test_observed_timeout, compat_wow_test_entry_error;
#define COMPAT_WOW_TEST_CHECK(x) do { if (!(x)) { ++compat_wow_test_errors; printf("FAIL %u\n", __LINE__); } } while (0)
static void WINAPI compat_wow_test_observed_show(DWORD timeout)
{
    ++compat_wow_test_calls; compat_wow_test_observed_timeout = timeout; compat_wow_test_entry_error = GetLastError();
    SetLastError(0x48517);
}
static HMODULE WINAPI compat_wow_test_observed_module(LPCWSTR name)
{
    COMPAT_WOW_TEST_CHECK(!wcscmp(name, L"user32.dll"));
    SetLastError(ERROR_MOD_NOT_FOUND);
    return compat_wow_test_mode == 1 ? NULL : (HMODULE)(ULONG_PTR)1;
}
static FARPROC WINAPI compat_wow_test_observed_export(HMODULE module, LPCSTR name)
{
    COMPAT_WOW_TEST_CHECK(module == (HMODULE)(ULONG_PTR)1 && !strcmp(name, "ShowStartGlass"));
    SetLastError(ERROR_PROC_NOT_FOUND);
    return compat_wow_test_mode == 2 ? NULL : (FARPROC)compat_wow_test_observed_show;
}
static void WINAPI compat_wow_test_observed_failfast(PEXCEPTION_RECORD record, PCONTEXT context, DWORD flags)
{
    COMPAT_WOW_TEST_CHECK(!record && !context && !flags);
    RaiseException(0xe0485017, 0, 0, NULL);
}
#define GetModuleHandleW compat_wow_test_observed_module
#define GetProcAddress compat_wow_test_observed_export
#define RaiseFailFastException compat_wow_test_observed_failfast
#define ShowStartGlass observed_start_glass
#include "compat/wow/wow_start_glass.c"
#undef ShowStartGlass
#undef RaiseFailFastException
#undef GetProcAddress
#undef GetModuleHandleW

int main(void)
{
    static const DWORD timeouts[] = {0, 10000, MAXDWORD};
    unsigned i;
    for (i = 0; i < ARRAYSIZE(timeouts); ++i) {
        SetLastError(0x123456);
        observed_start_glass(timeouts[i]);
        COMPAT_WOW_TEST_CHECK(compat_wow_test_observed_timeout == timeouts[i] && compat_wow_test_calls == i + 1);
        COMPAT_WOW_TEST_CHECK(compat_wow_test_entry_error == 0x123456 && GetLastError() == 0x48517);
    }
    for (compat_wow_test_mode = 1; compat_wow_test_mode <= 2; ++compat_wow_test_mode) {
        BOOL rejected = FALSE;
        __try { observed_start_glass(10000); }
        __except (GetExceptionCode() == 0xe0485017 ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
            rejected = TRUE;
        }
        COMPAT_WOW_TEST_CHECK(rejected && compat_wow_test_calls == ARRAYSIZE(timeouts));
    }
    printf("WOW_START_GLASS errors=%u forwards=%u missing=2\n", compat_wow_test_errors, compat_wow_test_calls);
    return compat_wow_test_errors ? 1 : 0;
}
