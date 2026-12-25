#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>

/* BOOT\\C\\WINDOWS\\XPROOF.EXE. Write outside the mounted FAT tree. */
int main(void)
{
    WCHAR file[MAX_PATH];
    DWORD n = GetModuleFileNameW(NULL, file, MAX_PATH), written;
    if (!n || n >= MAX_PATH) return 80;
    for (int i = 0; i < 3; ++i) {
        WCHAR *slash = wcsrchr(file, L'\\');
        if (!slash) return 81;
        *slash = 0;
    }
    if (wcscat_s(file, MAX_PATH, L"\\HOST.OK")) return 82;
    HANDLE log = CreateFileW(file, FILE_APPEND_DATA, FILE_SHARE_READ, NULL,
                             OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (log == INVALID_HANDLE_VALUE) return 83;
    BOOL ok = WriteFile(log, "PE32\r\n", 6, &written, NULL);
    CloseHandle(log);
    return ok && written == 6 ? 42 : 84;
}
