#ifndef FILE_HELPERS_MAX_BYTES
#define FILE_HELPERS_MAX_BYTES 16777216u
#endif
static BOOL read_all(const wchar_t *path, BYTE **output, DWORD *length)
{
    HANDLE file; LARGE_INTEGER size; DWORD read = 0; *output = NULL;
    file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (file == INVALID_HANDLE_VALUE) return FALSE;
    if (!GetFileSizeEx(file, &size) || size.QuadPart < 0 || size.QuadPart > FILE_HELPERS_MAX_BYTES) { CloseHandle(file); return FALSE; }
    *length = (DWORD)size.QuadPart;
    if (!(*output = (BYTE *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (SIZE_T)*length + 1)) ||
        !ReadFile(file, *output, *length, &read, NULL) || read != *length) { if (*output) HeapFree(GetProcessHeap(), 0, *output); *output = NULL; CloseHandle(file); return FALSE; }
    CloseHandle(file); return TRUE;
}
