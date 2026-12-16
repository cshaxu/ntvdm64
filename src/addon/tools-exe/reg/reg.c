/* Offline Windows 3.x SHCC and Windows 9x CREG registration data editor.
 * CREG layout informed by libyal/libcreg documentation; implemented here.
 * SHCC layout informed by the read-only OpenNT win31io.h data contract.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <string.h>
#include <ctype.h>
#define FILE_HELPERS_MAX_BYTES 268435456u
#include "../../common/file-helpers.h"

static UINT registry_codepage;
typedef struct { BYTE *p; DWORD n, capacity; } Buffer;
static WORD u16(const BYTE *p) { return (WORD)(p[0] | p[1] << 8); }
static DWORD u32(const BYTE *p) { return (DWORD)p[0] | (DWORD)p[1] << 8 | (DWORD)p[2] << 16 | (DWORD)p[3] << 24; }
static void p16(BYTE *p, DWORD n) { p[0] = (BYTE)n; p[1] = (BYTE)(n >> 8); }
static void p32(BYTE *p, DWORD n) { unsigned i; for (i = 0; i < 4; ++i) { p[i] = (BYTE)n; n >>= 8; } }
static BOOL append(Buffer *b, const void *p, DWORD n)
{
    BYTE *q; DWORD size;
    if (n > FILE_HELPERS_MAX_BYTES - b->n) return FALSE;
    if (b->n + n > b->capacity) {
        size = b->capacity ? b->capacity : 65536;
        while (size < b->n + n) {
            if (size >= FILE_HELPERS_MAX_BYTES / 2) { size = FILE_HELPERS_MAX_BYTES; break; }
            size *= 2;
        }
        q = HeapAlloc(GetProcessHeap(), 0, size);
        if (!q) return FALSE;
        if (b->p) { memcpy(q, b->p, b->n); HeapFree(GetProcessHeap(), 0, b->p); }
        b->p = q; b->capacity = size;
    }
    if (n) memcpy(b->p + b->n, p, n);
    b->n += n; return TRUE;
}
static void drop(Buffer *b)
{
    if (b->p) HeapFree(GetProcessHeap(), 0, b->p);
    b->p = NULL; b->n = b->capacity = 0;
}
static BOOL check(const BYTE *p, DWORD n, DWORD flags)
{
    DWORD sum = 0, i;
    if (!(u32(p + flags) & 4)) return TRUE;
    if (n % 4) return FALSE;
    for (i = 0; i < n; i += 4) sum += u32(p + i);
    return sum == 0;
}
static void checksum(BYTE *p, DWORD n, DWORD flags, DWORD field)
{
    DWORD sum = 0, i;
    if (!(u32(p + flags) & 4)) return;
    p32(p + field, 0);
    for (i = 0; i < n; i += 4) sum += u32(p + i);
    p32(p + field, 0 - sum);
}

static BOOL write_new(const wchar_t *path, const BYTE *data, DWORD size)
{
    DWORD written;
    BOOL ok;
    HANDLE file = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return FALSE;
    ok = WriteFile(file, data, size, &written, NULL) && written == size && FlushFileBuffers(file);
    if (!CloseHandle(file)) ok = FALSE;
    if (!ok) DeleteFileW(path);
    return ok;
}

#include "catalog.h"
#include "list.h"
#include "batch.h"

static int flags_command(int argc, wchar_t **argv)
{
    BYTE *data = NULL;
    DWORD size;
    WORD flags, mask = 0;
    Catalog c = {0};
    int result = 1;
    BOOL set = FALSE;
    if (argc == 6) {
        const wchar_t *arg = argv[5];
        size_t digits;
        set = !wcscmp(argv[4], L"--set");
        if (!set && wcscmp(argv[4], L"--clear")) return 64;
        if (_wcsnicmp(arg, L"0x", 2)) return 64;
        digits = wcsspn(arg + 2, L"0123456789abcdefABCDEF");
        if (!digits || digits > 4 || arg[2 + digits]) return 64;
        mask = (WORD)wcstoul(arg + 2, NULL, 16);
        if (mask & 4) return 64;  /* Never change the header checksum mode. */
    } else if (argc != 3) return 64;

    if (!read_all(argv[2], &data, &size) || !catalog_read(&c, data, size) || c.shcc) goto done;
    flags = u16(data + 18);
    if (argc == 6) {
        flags = (WORD)(set ? flags | mask : flags & ~mask);
        p16(data + 18, flags);
        checksum(data, 32, 18, 12);
        if (!check(data, 32, 18) || !write_new(argv[3], data, size)) goto done;
    }
    printf("CREG flags: 0x%04X\n", (unsigned)flags);
    result = 0;
done:
    catalog_drop(&c);
    if (data) HeapFree(GetProcessHeap(), 0, data);
    if (result) fwprintf(stderr, L"REG: flags rejected; input preserved\n");
    return result;
}

int wmain(int argc, wchar_t **argv)
{
    registry_codepage = GetACP();
    if (argc >= 2 && !wcscmp(argv[1], L"flags")) return flags_command(argc, argv);
    if (argc == 7 && !wcscmp(argv[5], L"--codepage")) {
        DWORD codepage;
        if (!unsigned_argument(argv[6], &codepage) || codepage > 65535 ||
            !IsValidCodePage((UINT)codepage)) return 64;
        registry_codepage = (UINT)codepage; argc = 5;
    }
    if (argc >= 2 && !wcscmp(argv[1], L"list")) return list_command(argc, argv);
    if (argc >= 2 && !wcscmp(argv[1], L"batch")) return batch_command(argc, argv);
    fwprintf(stderr, L"REG.EXE list INPUT CURSOR LIMIT [--codepage N]\n"
                     L"REG.EXE batch INPUT OUTPUT CHANGES [--codepage N]\n"
                     L"REG.EXE flags INPUT [OUTPUT (--set|--clear) 0xMASK]\n");
    return 64;
}
