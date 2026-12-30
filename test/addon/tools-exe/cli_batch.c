/* Only stateless utilities. Each invocation has its own argv, result and
 * watchdog. No two product calls run concurrently. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include "memory_files.h"

/* Resolve only sibling tool modules. INI owns process-wide parser state
 * and needs a fresh instance for every vector, even in a single request. */
static HMODULE module;
static wchar_t loaded[48];
static union { FARPROC address; int (*run)(int, wchar_t **); } entry;

static int select_tool(const wchar_t *name)
{
    if (module && !wcscmp(name, loaded)) return 1;
    if (module && !FreeLibrary(module)) return 0;
    wchar_t dll[64];
    if (!*name || wcsspn(name, L"abcdefghijklmnopqrstuvwxyz") != wcslen(name) ||
        wcscpy_s(loaded, _countof(loaded), name) ||
        swprintf_s(dll, _countof(dll), L"%ls-vector.dll", loaded) < 0) return 0;
    module = LoadLibraryExW(dll, NULL, LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!module) return 0;
    entry.address = GetProcAddress(module, "run_vector");
    return entry.address != NULL;
}

static VOID CALLBACK timeout_case(void *unused, BOOLEAN fired)
{
    (void)unused;
    (void)fired;
    TerminateProcess(GetCurrentProcess(), ERROR_TIMEOUT);
}

static int execute(int argc, wchar_t **argv)
{
    LARGE_INTEGER frequency, start, end;
    if (argc < 4 || !QueryPerformanceFrequency(&frequency)) return 1;
    DWORD limit = wcstoul(argv[2], NULL, 10);
    if (!limit) return 1;
    for (int i = 3, index = 0; i < argc; ++index) {
        int width = _wtoi(argv[i]);
        wchar_t *args[32] = { argv[0] };
        if (width <= 0 || width >= argc - i || width > 30) return 1;
        for (int j = 1; j <= width; ++j) args[j] = argv[i + j];
        i += width + 1;
        HANDLE timer;
        if (!CreateTimerQueueTimer(&timer, NULL, timeout_case, NULL, limit, 0, WT_EXECUTEONLYONCE)) return 1;
        QueryPerformanceCounter(&start);
        if (!select_tool(argv[1])) return 1;
        int result = entry.run(width + 1, args);
        if (!wcscmp(loaded, L"ini")) {
            if (!FreeLibrary(module)) return 1;
            module = NULL;
        }
        QueryPerformanceCounter(&end);
        if (!DeleteTimerQueueTimer(NULL, timer, INVALID_HANDLE_VALUE)) return 1;
        double ms = (end.QuadPart - start.QuadPart) * 1000.0 / (double)frequency.QuadPart;
        if (wprintf(L"\t%d\t%d\t%.3f\n", index, result, ms) < 0 || fflush(stdout)) return 1;
    }
    return 0;
}

int main(void)
{
    int argc;
    wchar_t **argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv || argc < 2) return 1;
    int status = 0;
    if (wcscmp(argv[1], L"--files")) status = execute(argc, argv);
    else {
        unsigned count;
        wchar_t *block;
        while ((block = files_begin(&count)) != NULL) {
            wchar_t **request = calloc((size_t)count + 2, sizeof(*request));
            if (!request) return 1;
            request[0] = argv[1];
            wchar_t *arg = block;
            for (unsigned i = 1; i <= count; ++i) {
                request[i] = arg;
                arg += wcslen(arg) + 1;
            }
            status = execute((int)count + 1, request);
            free(request);
            if (status) break;
            files_end();
        }
    }
    if (module && !FreeLibrary(module)) return 1;
    LocalFree(argv);
    return status;
}
