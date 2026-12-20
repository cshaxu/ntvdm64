#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Exercise the real resolver with one deliberately missing export. System
 * loader, InitOnce and all other symbol resolutions remain native. */
static const char *missing;
static BOOL missing_module;
static unsigned module_queries, symbol_queries;
static HMODULE WINAPI test_module(LPCWSTR name)
{
    ++module_queries;
    if (missing_module) return NULL;
    return GetModuleHandleW(name);
}
static FARPROC WINAPI test_symbol(HMODULE module, LPCSTR name)
{
    ++symbol_queries;
    if (missing && !strcmp(missing, name)) return NULL;
    return GetProcAddress(module, name);
}
#define GetModuleHandleW test_module
#define GetProcAddress test_symbol
#ifndef CONTROLS_SOURCE
#define CONTROLS_SOURCE "../../src/compat/wow_native_controls.c"
#endif
#include CONTROLS_SOURCE
#undef GetModuleHandleW
#undef GetProcAddress
int main(int argc, char **argv)
{
    unsigned i, sample, errors=0, calls=10000;
    LARGE_INTEGER frequency, start, end;
    unsigned expected;
    BOOL expected_result;
    if (argc!=3 || strcmp(argv[1],"controls")) return 2;
    /* Product imports USER/GDI. This standalone resolver fixture otherwise
     * has no GDI import; establish the same loaded system dependency set. */
    if (!LoadLibraryExW(L"gdi32.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32) ||
        !LoadLibraryExW(L"user32.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32) ||
        !LoadLibraryExW(L"win32u.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32)) return 3;
    expected=1;
    missing=strcmp(argv[2],"present") ? argv[2] : NULL;
    if (missing && !strcmp(missing,"module")) { missing=NULL; missing_module=TRUE; }
    if (missing_module) {
        SetLastError(1234);
        if (fill_window_ready() || GetLastError()!=ERROR_MOD_NOT_FOUND || symbol_queries) ++errors;
        missing_module=FALSE;
    }
    expected_result=!missing || strcmp(missing,"NtUserFillWindow")!=0;
    QueryPerformanceFrequency(&frequency);
    for(sample=0;sample<9;sample++) {
        unsigned before=symbol_queries;
        QueryPerformanceCounter(&start);
        for(i=0;i<calls;i++) {
            BOOL result;
            SetLastError(1234); result=fill_window_ready();
            if (result!=expected_result || GetLastError()!=(expected_result ? 1234 : ERROR_PROC_NOT_FOUND)) ++errors;
        }
        QueryPerformanceCounter(&end);
        printf("resolver family=%s missing=%s sample=%u calls=%u symbols=%u us=%.3f errors=%u\n",argv[1],argv[2],sample,calls,symbol_queries-before,1e6*(end.QuadPart-start.QuadPart)/frequency.QuadPart,errors);
    }
    if(symbol_queries!=expected) ++errors;
    if(missing && (wow_edit_native_NtUserFillWindow(NULL,NULL,NULL,NULL) ||
                    GetLastError()!=ERROR_PROC_NOT_FOUND)) ++errors;
    printf("resolver_done symbols=%u modules=%u errors=%u\n",symbol_queries,module_queries,errors);
    return errors ? 1 : 0;
}
