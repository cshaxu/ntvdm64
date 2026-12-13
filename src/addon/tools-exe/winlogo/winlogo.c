/* DS decoder adapted from Jaroslav Hensl's MIT-licensed patcher9x
 * pe/ds_decompress.c, b6e30d4b5a396dcd453b6c8e6733fd5b5cbce59e,
 * via the repository's extract-win95-logo.mjs. See LICENSE.txt. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "../../common/file-helpers.h"

enum { MAX_BITMAP = 1048576, PIXEL_END = 1078 + 320 * 400 };
typedef struct { const BYTE *data; size_t bits, at; } bits;
static unsigned word(const BYTE *p) { return p[0] | ((unsigned)p[1] << 8); }
static DWORD dword(const BYTE *p) { return word(p) | ((DWORD)word(p + 2) << 16); }

static BOOL take(bits *s, unsigned count, unsigned *value)
{
    unsigned i;
    *value = 0;
    if (count > s->bits - s->at) return FALSE;
    for (i = 0; i < count; ++i, ++s->at)
        *value |= ((s->data[s->at / 8] >> (s->at % 8)) & 1u) << i;
    return TRUE;
}

static BOOL decode(const BYTE *data, size_t size, BYTE *output, unsigned length)
{
    bits s = {data, size * 8, 0};
    unsigned at = 0, tag, value, distance, zeros, count;
    while (at < length) {
        if (!take(&s, 2, &tag)) return FALSE;
        if (tag == 1 || tag == 2) {
            if (!take(&s, 7, &value)) return FALSE;
            output[at++] = (BYTE)(value | (tag == 1 ? 128 : 0));
            continue;
        }
        if (!tag) {
            if (!take(&s, 6, &distance)) return FALSE;
        } else {
            if (!take(&s, 1, &value)) return FALSE;
            if (!take(&s, value ? 12 : 8, &distance)) return FALSE;
            distance += value ? 320 : 64;
        }
        if (distance == 4415) continue;
        if (!distance || distance > at) return FALSE;
        zeros = 0;
        for (;;) {
            if (!take(&s, 1, &value)) return FALSE;
            if (value) break;
            if (++zeros > 8) return FALSE;
        }
        if (!take(&s, zeros, &value)) return FALSE;
        count = (1u << zeros) + value + 1;
        if (count > length - at) return FALSE;
        while (count--) { output[at] = output[at - distance]; ++at; }
    }
    return TRUE;
}

static BOOL bitmap_header(const BYTE *p)
{
    return word(p) == 0x4d42 && dword(p + 10) == 1078 &&
        dword(p + 14) == 40 && dword(p + 18) == 320 && dword(p + 22) == 400 &&
        word(p + 26) == 1 && word(p + 28) == 8 && !dword(p + 30) &&
        (!dword(p + 34) || dword(p + 34) == 128000) &&
        (!dword(p + 46) || dword(p + 46) == 256);
}

static BOOL complete_bitmap(const BYTE *p, DWORD size)
{
    return size >= PIXEL_END && size <= MAX_BITMAP && bitmap_header(p) &&
        dword(p + 2) >= PIXEL_END && dword(p + 2) <= size;
}

static unsigned extract(const BYTE *input, DWORD size, DWORD at, BYTE *output)
{
    unsigned total = 0;
    for (;;) {
        unsigned packed, plain;
        if (size - at < 8) return 0;
        packed = word(input + at); plain = word(input + at + 2);
        if (!(packed & 0x8000) || memcmp(input + at + 4, "DS\0\0", 4)) return 0;
        packed &= 0x7fff;
        if (packed < 4 || packed > size - at - 4 || !plain || plain > 8192 ||
            plain > MAX_BITMAP - total) return 0;
        if (!decode(input + at + 8, packed - 4, output + total, plain)) return 0;
        total += plain;
        if (total < 54 || !bitmap_header(output)) return 0;
        at += packed + 4;
        if (plain != 8192) break;
    }
    return complete_bitmap(output, total) ? total : 0;
}

/* A CM container compresses the whole boot image. Each record has a
 * flag and stored size. Compressed records also give the decoded size.
 * The bitmap can span records and need not start at a record boundary. */
static unsigned unpack_cm(const BYTE *p, unsigned left, BYTE *out)
{
    unsigned total = 0;
    while (left >= 3) {
        unsigned type = *p, stored = word(p + 1), plain = stored;
        p += 3;
        left -= 3;
        if (!type && !stored) return total;
        if (type == 1) {
            if (left < 2) return 0;
            plain = word(p);
            p += 2;
            left -= 2;
        } else if (type) return 0;
        if (!plain || plain > MAX_BITMAP - total || stored > left) return 0;
        if (type) {
            if (stored < 4 || memcmp(p, "DS\0\1", 4) ||
                !decode(p + 4, stored - 4, out + total, plain)) return 0;
        } else {
            memcpy(out + total, p, plain);
        }
        total += plain;
        p += stored;
        left -= stored;
    }
    return 0;
}

int wmain(int argc, wchar_t **argv)
{
    BYTE *input = NULL, *scratch = NULL, *selected = NULL;
    DWORD size, at, length = 0, written;
    unsigned matches = 0;
    HANDLE file = INVALID_HANDLE_VALUE;
    int result = 1;
    if (argc == 3 && !wcscmp(argv[1], L"--bitmap")) {
        if (!read_all(argv[2], &input, &size)) goto done;
        result = complete_bitmap(input, size) ? 0 : 2;
        goto done;
    }
    if (argc != 3) { fwprintf(stderr, L"Usage: winlogo WINBOOT.SYS NEW-LOGO.SYS or winlogo --bitmap FILE\n"); return 64; }
    if (!read_all(argv[1], &input, &size)) { fputs("Cannot read input (maximum 16 MiB).\n", stderr); goto done; }
    scratch = HeapAlloc(GetProcessHeap(), 0, MAX_BITMAP);
    selected = HeapAlloc(GetProcessHeap(), 0, MAX_BITMAP);
    if (!scratch || !selected) goto done;
    for (at = 0; size >= 8 && at <= size - 8; ++at) {
        if (!memcmp(input + at, "CM", 2)) {
            unsigned total = unpack_cm(input + at + 2, size - at - 2, scratch);
            for (unsigned i = 0; i + PIXEL_END <= total; ++i) {
                const BYTE *image = scratch + i;
                if (!bitmap_header(image)) continue;
                unsigned bytes = dword(image + 2);
                if (bytes < PIXEL_END || bytes > total - i) continue;
                if (++matches > 1) break;
                length = bytes;
                memcpy(selected, image, length);
            }
        } else if (!memcmp(input + at + 4, "DS\0\0", 4)) {
            unsigned found = extract(input, size, at, scratch);
            if (!found) continue;
            if (++matches > 1) break;
            length = found;
            memcpy(selected, scratch, length);
        }
        if (matches > 1) break;
    }
    if (!matches) { result = 2; goto done; }
    if (matches != 1) { fputs("Expected exactly one complete DS-compressed 320x400x8 bitmap.\n", stderr); goto done; }
    file = CreateFileW(argv[2], GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) { fputs("Cannot create new output; existing files are preserved.\n", stderr); goto done; }
    if (!WriteFile(file, selected, length, &written, NULL) || written != length) {
        CloseHandle(file); file = INVALID_HANDLE_VALUE; DeleteFileW(argv[2]); goto done;
    }
    if (!CloseHandle(file)) { file = INVALID_HANDLE_VALUE; DeleteFileW(argv[2]); goto done; }
    file = INVALID_HANDLE_VALUE;
    printf("Extracted %lu bytes; 320x400, 8-bit BMP.\n", length);
    result = 0;
done:
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    if (selected) HeapFree(GetProcessHeap(), 0, selected);
    if (scratch) HeapFree(GetProcessHeap(), 0, scratch);
    if (input) HeapFree(GetProcessHeap(), 0, input);
    return result;
}
