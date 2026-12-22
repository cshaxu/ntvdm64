#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>

/* Inspect bytes only: package validation must never load executable code. */
static DWORD check_machine(const wchar_t *path, WORD expected)
{
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    IMAGE_DOS_HEADER dos;
    IMAGE_FILE_HEADER coff;
    LARGE_INTEGER size, offset;
    DWORD read, signature, error = ERROR_BAD_EXE_FORMAT;
    WORD magic;
    if (file == INVALID_HANDLE_VALUE) return GetLastError();
    if (!GetFileSizeEx(file, &size) ||
        !ReadFile(file, &dos, sizeof(dos), &read, NULL) || read != sizeof(dos) ||
        dos.e_magic != IMAGE_DOS_SIGNATURE || dos.e_lfanew < (LONG)sizeof(dos) ||
        (LONGLONG)dos.e_lfanew + (LONGLONG)(sizeof(signature) + sizeof(coff) + sizeof(magic)) > size.QuadPart)
        goto done;
    offset.QuadPart = dos.e_lfanew;
    if (!SetFilePointerEx(file, offset, NULL, FILE_BEGIN) ||
        !ReadFile(file, &signature, sizeof(signature), &read, NULL) || read != sizeof(signature) ||
        signature != IMAGE_NT_SIGNATURE ||
        !ReadFile(file, &coff, sizeof(coff), &read, NULL) || read != sizeof(coff) ||
        coff.Machine != expected || coff.SizeOfOptionalHeader < sizeof(magic) ||
        (LONGLONG)dos.e_lfanew + (LONGLONG)(sizeof(signature) + sizeof(coff)) + coff.SizeOfOptionalHeader > size.QuadPart ||
        !ReadFile(file, &magic, sizeof(magic), &read, NULL) || read != sizeof(magic) ||
        magic != (expected == IMAGE_FILE_MACHINE_I386 ? IMAGE_NT_OPTIONAL_HDR32_MAGIC : IMAGE_NT_OPTIONAL_HDR64_MAGIC))
        goto done;
    error = ERROR_SUCCESS;
done:
    CloseHandle(file);
    return error;
}
/* Only the fixed ownership-marker header; callers append validated binaries. */
static DWORD stage_header(const wchar_t *source)
{
    char path[32768];
    SYSTEMTIME now;
    int count, i;
    count = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, source, -1,
        path, sizeof(path), NULL, NULL);
    if (!count) return GetLastError();
    fputs("{\"schema\":1,\"source\":\"", stdout);
    for (i = 0; i < count - 1; ++i) {
        unsigned char c = (unsigned char)path[i];
        if (c < 32) printf("\\u%04x", (unsigned int)c);
        else {
            if (c == '\\' || c == '"') putchar('\\');
            putchar(c);
        }
    }
    GetSystemTime(&now);
    printf("\",\"createdUtc\":\"%04u-%02u-%02uT%02u:%02u:%02u.%03uZ\",\"binaries\":[\n",
        now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond,
        now.wMilliseconds);
    return ferror(stdout) ? ERROR_WRITE_FAULT : ERROR_SUCCESS;
}
int wmain(int argc, wchar_t **argv)
{
    if (argc > 2 && !wcscmp(argv[1], L"--occupied")) {
        const wchar_t *occupied=NULL;
        for (int i=2; i<argc; ++i) {
            HANDLE file=CreateFileW(argv[i], GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
            if (file==INVALID_HANDLE_VALUE) {
                DWORD error=GetLastError();
                if (error!=ERROR_SHARING_VIOLATION) return (int)error;
                occupied=argv[i];
            } else CloseHandle(file);
        }
        return occupied && wprintf(L"%ls\n",occupied)<0 ? ERROR_WRITE_FAULT : 0;
    }
    if (argc == 3 && !wcscmp(argv[1], L"--stage-header")) return (int)stage_header(argv[2]);
    if (argc == 4 && !wcscmp(argv[1], L"--machine")) {
        WORD machine = !wcscmp(argv[2], L"x86") ? IMAGE_FILE_MACHINE_I386 :
            !wcscmp(argv[2], L"x64") ? IMAGE_FILE_MACHINE_AMD64 : 0;
        return machine ? (int)check_machine(argv[3], machine) : ERROR_INVALID_PARAMETER;
    }
    return ERROR_INVALID_PARAMETER;
}
