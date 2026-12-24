/* HASH.EXE: SHA-256 or CRC32 printer for one file. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include "../../common/sha256.h"

int wmain(int argc, wchar_t **argv)
{
    HANDLE file = INVALID_HANDLE_VALUE;
    DWORD i;
    int result = 1;

    BOOL crc32 = argc == 3 && !wcscmp(argv[1], L"--crc32");
    if (!crc32 && argc != 2) {
        fwprintf(stderr, L"Usage: HASH.EXE [--crc32] <file>\n");
        return 64;
    }
    file = CreateFileW(argv[argc - 1], GENERIC_READ, FILE_SHARE_READ, NULL,
                       OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) goto done;
    if (crc32) {
        DWORD table[256], crc = 0xffffffff, read;
        BYTE buffer[65536];
        for (i = 0; i < 256; ++i) {
            DWORD x = i;
            for (unsigned bit = 0; bit < 8; ++bit)
                x = (x >> 1) ^ ((x & 1) ? 0xedb88320u : 0);
            table[i] = x;
        }
        for (;;) {
            if (!ReadFile(file, buffer, sizeof(buffer), &read, NULL)) goto done;
            if (!read) break;
            for (i = 0; i < read; ++i)
                crc = table[(crc ^ buffer[i]) & 255] ^ (crc >> 8);
        }
        wprintf(L"%08lX", ~crc);
    } else {
        BYTE digest[LIB_BASE_SHA256_BYTES];
        if (!sha256_file(file, digest)) goto done;
        for (i = 0; i < sizeof(digest); ++i) wprintf(L"%02X", digest[i]);
    }
    wprintf(L"\n");
    result = 0;
done:
    if (result != 0) fwprintf(stderr, L"HASH.EXE: could not hash %ls (error %lu)\n", argv[argc - 1], GetLastError());
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    return result;
}
