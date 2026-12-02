#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "compat/include/wow_native_environment.h"

static unsigned mode, calls, errors;
static DWORD observed_timeout, entry_error;
#define CHECK(x) do { if (!(x)) { ++errors; printf("FAIL %u\n", __LINE__); } } while (0)
static void WINAPI observed_show(DWORD timeout)
{
    ++calls; observed_timeout = timeout; entry_error = GetLastError();
    SetLastError(0x48517);
}
static HMODULE WINAPI observed_module(LPCWSTR name)
{
    CHECK(!wcscmp(name, L"user32.dll"));
    SetLastError(ERROR_MOD_NOT_FOUND);
    return mode == 1 ? NULL : (HMODULE)(ULONG_PTR)1;
}
static FARPROC WINAPI observed_export(HMODULE module, LPCSTR name)
{
    CHECK(module == (HMODULE)(ULONG_PTR)1 && !strcmp(name, "ShowStartGlass"));
    SetLastError(ERROR_PROC_NOT_FOUND);
    return mode == 2 ? NULL : (FARPROC)observed_show;
}
static void WINAPI observed_failfast(PEXCEPTION_RECORD record, PCONTEXT context, DWORD flags)
{
    CHECK(!record && !context && !flags);
    RaiseException(0xe0485017, 0, 0, NULL);
}
#define GetModuleHandleW observed_module
#define GetProcAddress observed_export
#define RaiseFailFastException observed_failfast
#define ShowStartGlass observed_start_glass
#include "compat/wow_start_glass.c"
#undef ShowStartGlass
#undef RaiseFailFastException
#undef GetProcAddress
#undef GetModuleHandleW

int main(void)
{
    static const DWORD timeouts[] = {0, 10000, MAXDWORD};
    unsigned i;
    HDESK original, desktop;
    BOOL bound;
    WCHAR name[64];
    for (i = 0; i < ARRAYSIZE(timeouts); ++i) {
        SetLastError(0x123456);
        observed_start_glass(timeouts[i]);
        CHECK(observed_timeout == timeouts[i] && calls == i + 1);
        CHECK(entry_error == 0x123456 && GetLastError() == 0x48517);
    }
    for (mode = 1; mode <= 2; ++mode) {
        BOOL rejected = FALSE;
        __try { observed_start_glass(10000); }
        __except (GetExceptionCode() == 0xe0485017 ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
            rejected = TRUE;
        }
        CHECK(rejected && calls == ARRAYSIZE(timeouts));
    }
    original = GetThreadDesktop(GetCurrentThreadId());
    swprintf_s(name, ARRAYSIZE(name), L"ntvdm-start-glass-%lu", GetCurrentProcessId());
    desktop = CreateDesktopW(name, NULL, NULL, 0, GENERIC_ALL, NULL);
    bound = desktop && SetThreadDesktop(desktop);
    CHECK(bound);
    if (bound) {
        ShowStartGlass(1);
        ShowStartGlass(0);
        CHECK(SetThreadDesktop(original));
    }
    if (desktop) CHECK(CloseDesktop(desktop));
    printf("WOW_START_GLASS errors=%u forwards=%u missing=2 native-private-desktop=1\n", errors, calls);
    return errors ? 1 : 0;
}
