/* Actual product DLL in a host without the required worker exports. */
#include <windows.h>
#include <stdio.h>
int wmain(int argc, WCHAR **argv)
{
    unsigned i;
    if (argc != 2) return 2;
    for (i = 0; i < 32; ++i) {
        HMODULE module;
        DWORD error;
        SetLastError(0);
        module = LoadLibraryW(argv[1]);
        error = GetLastError();
        if (module) {
            FreeLibrary(module);
            fprintf(stderr, "Unexpected successful load at attempt %u\n", i);
            return 1;
        }
        if (error != ERROR_DLL_INIT_FAILED || GetModuleHandleW(argv[1])) {
            fprintf(stderr, "Failed load not rejected/unloaded: %lu\n", error);
            return 1;
        }
    }
    puts("PASS 32 actual-DLL missing-interface loads rejected and module absent");
    return 0;
}
