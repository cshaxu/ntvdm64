/* Guest shell witness for the independent Win95 boot-logo integration test. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

__declspec(noreturn) void entry(void)
{
    static char path[MAX_PATH];
    static const char leaf[] = "OBS95.LOG";
    static const char ready[] = "class=Shell_TrayWnd\r\nclass=Progman\r\nOBSERVE_COMPLETE\r\n";
    DWORD length = GetModuleFileNameA(NULL, path, sizeof(path));
    DWORD start = GetTickCount();
    DWORD written;
    HANDLE log;

    if (!length || length >= sizeof(path))
        ExitProcess(1);
    while (length && path[length - 1] != '\\')
        --length;
    if (!length || length + sizeof(leaf) > sizeof(path))
        ExitProcess(1);
    lstrcpyA(path + length, leaf);

    while (!FindWindowA("Shell_TrayWnd", NULL) || !FindWindowA("Progman", NULL)) {
        if (GetTickCount() - start >= 20000)
            ExitProcess(2);
        Sleep(100);
    }
    log = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_NEW,
                      FILE_ATTRIBUTE_NORMAL, NULL);
    if (log == INVALID_HANDLE_VALUE)
        ExitProcess(3);
    if (!WriteFile(log, ready, sizeof(ready) - 1, &written, NULL) ||
        written != sizeof(ready) - 1) {
        CloseHandle(log);
        ExitProcess(3);
    }
    CloseHandle(log);

    /* Keep the desktop available for several independent post-handoff samples. */
    Sleep(8000);
    ExitProcess(ExitWindowsEx(EWX_SHUTDOWN, 0) ? 0 : 4);
}
