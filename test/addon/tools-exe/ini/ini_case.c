/* Reload the product object for each vector. INI owns process-wide parser
 * state, so a second call must start with fresh static storage. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

int wmain(int argc, wchar_t **argv)
{
    HMODULE module = LoadLibraryExW(L"ini-vector.dll", NULL, LOAD_LIBRARY_SEARCH_APPLICATION_DIR);
    if (!module) return 125;
    union { FARPROC address; int (*invoke)(int, wchar_t **); } entry;
    entry.address = GetProcAddress(module, "wmain");
    int status = entry.address ? entry.invoke(argc, argv) : 125;
    return FreeLibrary(module) ? status : 125;
}
