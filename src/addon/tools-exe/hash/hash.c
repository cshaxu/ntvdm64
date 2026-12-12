/* HASH.EXE: SHA-256 or CRC32 printer for one file. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <stdio.h>

#pragma comment(lib, "bcrypt.lib")

int wmain(int argc, wchar_t **argv)
{
    HANDLE file = INVALID_HANDLE_VALUE;
    BCRYPT_ALG_HANDLE algorithm = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    BYTE object[4096], buffer[65536], digest[32];
    DWORD read = 0, property_bytes = 0, object_bytes = 0, digest_bytes = 0, i;
    NTSTATUS status;
    int result = 1;

    BOOL crc32 = argc == 3 && !wcscmp(argv[1], L"--crc32");
    DWORD table[256], crc = 0xffffffff;
    if (!crc32 && argc != 2) {
        fwprintf(stderr, L"Usage: HASH.EXE [--crc32] <file>\n");
        return 64;
    }
    file = CreateFileW(argv[argc - 1], GENERIC_READ, FILE_SHARE_READ, NULL,
                       OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) goto done;
    if (crc32) {
        for (i = 0; i < 256; ++i) {
            DWORD x = i;
            for (unsigned bit = 0; bit < 8; ++bit)
                x = (x >> 1) ^ ((x & 1) ? 0xedb88320u : 0);
            table[i] = x;
        }
    } else {
        status = BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, NULL, 0);
        if (!BCRYPT_SUCCESS(status) ||
            !BCRYPT_SUCCESS(BCryptGetProperty(algorithm, BCRYPT_OBJECT_LENGTH,
                                              (BYTE *)&object_bytes, sizeof(object_bytes), &property_bytes, 0)) ||
            !BCRYPT_SUCCESS(BCryptGetProperty(algorithm, BCRYPT_HASH_LENGTH,
                                              (BYTE *)&digest_bytes, sizeof(digest_bytes), &property_bytes, 0)) ||
            object_bytes > sizeof(object) || digest_bytes != sizeof(digest) ||
            !BCRYPT_SUCCESS(BCryptCreateHash(algorithm, &hash, object, object_bytes,
                                             NULL, 0, 0))) goto done;
    }
    for (;;) {
        if (!ReadFile(file, buffer, sizeof(buffer), &read, NULL)) goto done;
        if (read == 0) break;
        if (crc32) {
            for (i = 0; i < read; ++i)
                crc = table[(crc ^ buffer[i]) & 255] ^ (crc >> 8);
        } else if (!BCRYPT_SUCCESS(BCryptHashData(hash, buffer, read, 0))) goto done;
    }
    if (crc32) wprintf(L"%08lX", ~crc);
    else {
        if (!BCRYPT_SUCCESS(BCryptFinishHash(hash, digest, sizeof(digest), 0))) goto done;
        for (i = 0; i < sizeof(digest); ++i) wprintf(L"%02X", digest[i]);
    }
    wprintf(L"\n");
    result = 0;
done:
    if (result != 0) fwprintf(stderr, L"HASH.EXE: could not hash %ls (error %lu)\n", argv[argc - 1], GetLastError());
    if (hash) BCryptDestroyHash(hash);
    if (algorithm) BCryptCloseAlgorithmProvider(algorithm, 0);
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    return result;
}
