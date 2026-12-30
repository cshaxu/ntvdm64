/* Fresh private module per case. A failed load, missing receipt, early exit
 * or unload failure invalidates the batch, even after an earlier success. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

typedef union {
    FARPROC address;
    int (__cdecl *plain)(void);
    int (__cdecl *wide)(int, wchar_t **);
    int (__cdecl *narrow)(int, char **);
} unit_entry;

static int invoke(HMODULE module, int count, wchar_t **args)
{
    unit_entry entry;
    if ((entry.address = GetProcAddress(module, "ctest_void")) != NULL) {
        if (count != 1) return 124;
        SetLastError(0);
        return entry.plain();
    }
    if ((entry.address = GetProcAddress(module, "ctest_wmain")) != NULL) {
        SetLastError(0);
        return entry.wide(count, args);
    }
    if ((entry.address = GetProcAddress(module, "ctest_main")) != NULL) {
        char storage[32768], *argv[513];
        size_t used = 0;
        for (int i = 0; i < count; ++i) {
            argv[i] = storage + used;
            int bytes = WideCharToMultiByte(CP_ACP, 0, args[i], -1, argv[i],
                (int)(sizeof storage - used), NULL, NULL);
            if (!bytes) return 124;
            used += bytes;
        }
        argv[count] = NULL;
        SetLastError(0);
        return entry.narrow(count, argv);
    }
    return 125;
}

int wmain(int argc, wchar_t **argv)
{
    wchar_t path[MAX_PATH];
    DWORD n = GetModuleFileNameW(NULL, path, MAX_PATH);
    if (!n || n >= MAX_PATH || argc < 4) return 126;
    size_t prefix = (size_t)(wcsrchr(path, L'\\') + 1 - path);
    BOOL streams = !wcscmp(argv[1], L"--streams");
    for (int i = streams ? 2 : 1, index = 0; i < argc; ++index) {
        wchar_t *name = argv[i++], *end;
        if (i >= argc || wcsncmp(name, L"ctest-", 6) ||
            wcscspn(name,L".\\/:") + 4 != wcslen(name) ||
            wcscmp(wcsrchr(name,L'.'), L".dll") ||
            wcscpy_s(path + prefix, MAX_PATH - prefix, name)) return 126;
        long extra = wcstol(argv[i++], &end, 10);
        if (*end || extra < 0 || extra >= 512 || extra >= argc - i) return 126;
        int next = i + 1 + (int)extra;
        wchar_t *saved = argv[next];
        argv[next] = NULL;
        ULONGLONG start = GetTickCount64();
        HMODULE module = LoadLibraryExW(path, NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!module) {
            fwprintf(stderr, L"Load %ls failed: %lu\n", path, GetLastError());
            return 125;
        }
        int result = invoke(module, next - i, argv + i);
        if (!FreeLibrary(module) || GetModuleHandleW(name) != NULL) return 125;
        ULONGLONG elapsed = GetTickCount64() - start;
        if (streams) {
            fprintf(stderr, "\nCTEST_RESULT %d %d %llu\n", index, result, elapsed);
            fflush(stderr);
        }
        printf("\nCTEST_RESULT %d %d %llu\n", index, result, elapsed);
        fflush(stdout);
        if (result) return result;
        argv[next] = saved;
        i = next;
    }
    return 0;
}
