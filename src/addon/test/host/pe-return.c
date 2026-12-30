#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>

/* Give each architecture its own receipt beside the launched image. */
#ifdef _WIN64
static const WCHAR receipt[] = L"\\YHOST.OK";
static const char marker[] = "PE32+\r\n";
#else
static const WCHAR receipt[] = L"\\HOST.OK";
static const char marker[] = "PE32\r\n";
#endif

int main(void)
{
    WCHAR file[MAX_PATH];
    DWORD n = GetModuleFileNameW(NULL, file, MAX_PATH), written;
    if (!n || n >= MAX_PATH) return 80;
    {
        WCHAR *slash = wcsrchr(file, L'\\');
        if (!slash) return 81;
        *slash = 0;
    }
    if (wcscat_s(file, MAX_PATH, receipt)) return 82;
    HANDLE log = CreateFileW(file, FILE_APPEND_DATA, FILE_SHARE_READ, NULL,
                             OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (log == INVALID_HANDLE_VALUE) return 83;
    BOOL ok = WriteFile(log, marker, sizeof(marker) - 1, &written, NULL);
    CloseHandle(log);
    return ok && written == sizeof(marker) - 1 ? 42 : 84;
}
