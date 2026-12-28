/* Only stateless utilities. Each invocation has its own argv, result and
 * watchdog. No two product calls run concurrently. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <wchar.h>

int wmain(int argc, wchar_t **argv);

static VOID CALLBACK timeout_case(void *unused, BOOLEAN fired)
{
    (void)unused;
    (void)fired;
    TerminateProcess(GetCurrentProcess(), ERROR_TIMEOUT);
}

int main(void)
{
    int argc;
    wchar_t **argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    LARGE_INTEGER frequency, start, end;
    if (!argv || argc < 3 || !QueryPerformanceFrequency(&frequency)) return 1;
    int width = !wcscmp(argv[1], L"1") ? 1 : 2;
    if ((argc - 2) % width) return 1;
    for (int i = 2; i < argc; i += width) {
        wchar_t *args[] = { argv[0], argv[i], width == 2 ? argv[i+1] : NULL, NULL };
        HANDLE timer;
        if (!CreateTimerQueueTimer(&timer, NULL, timeout_case, NULL, 10000, 0, WT_EXECUTEONLYONCE)) return 1;
        QueryPerformanceCounter(&start);
        int result = wmain(width + 1, args);
        QueryPerformanceCounter(&end);
        if (!DeleteTimerQueueTimer(NULL, timer, INVALID_HANDLE_VALUE)) return 1;
        double ms = (end.QuadPart - start.QuadPart) * 1000.0 / (double)frequency.QuadPart;
        if (wprintf(L"\t%d\t%d\t%.3f\n", (i - 2) / width, result, ms) < 0 || fflush(stdout)) return 1;
    }
    LocalFree(argv);
    return 0;
}
