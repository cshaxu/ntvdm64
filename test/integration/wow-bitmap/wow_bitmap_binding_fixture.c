#include <windows.h>
#define compat_wow_bitmap wow_bitmap_load
#include "wow-bitmap.inc"
#undef compat_wow_bitmap
int wow_bitmap_thunk_integration(void);
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d\n", __LINE__); return 1; } } while (0)
static DWORD WINAPI parallel_convert(void *start)
{
    unsigned i;
    struct { BITMAPINFOHEADER header; DWORD colors[2]; DWORD bits; } resource;
    if (WaitForSingleObject((HANDLE)start, 10000) != WAIT_OBJECT_0) return 2;
    ZeroMemory(&resource, sizeof(resource));
    resource.header.biSize = sizeof(resource.header);
    resource.header.biWidth = 2; resource.header.biHeight = 1;
    resource.header.biPlanes = 1; resource.header.biBitCount = 1;
    resource.colors[1] = 0xffffff; resource.bits = 0x80;
    for (i = 0; i < 50; ++i) {
        HBITMAP bitmap;
        BITMAP object;
        resource.header.biWidth = 1 + (i + GetCurrentThreadId() / 4) % 31;
        bitmap = wow_bitmap_load(NULL, NULL, (LPBYTE)&resource, sizeof(resource));
        if (!bitmap || GetObject(bitmap, sizeof(object), &object) != sizeof(object) ||
            object.bmWidth != resource.header.biWidth || object.bmHeight != 1 ||
            object.bmBitsPixel != 1 || !DeleteObject(bitmap)) return 5;
    }
    GdiFlush();
    return 0;
}
static int padded_rows(void)
{
    /* Bottom-up BGR triplets. Each row ends in three non-pixel bytes. */
    struct { BITMAPINFOHEADER header; BYTE rows[2][12]; } source = {
        {sizeof(BITMAPINFOHEADER), 3, 2, 1, 24, BI_RGB},
        {{255,0,0, 0,255,0, 0,0,255, 0x11,0x22,0x33},
         {0,0,255, 255,0,0, 0,255,0, 0x44,0x55,0x66}}
    };
    const COLORREF colors[] = {RGB(255,0,0), RGB(0,0,255), RGB(0,255,0)};
    BITMAP object;
    HBITMAP bitmap = wow_bitmap_load(NULL, NULL, (LPBYTE)&source, sizeof(source));
    HDC dc;
    HGDIOBJ previous;
    int x;
    CHECK(bitmap && GetObject(bitmap, sizeof(object), &object) == sizeof(object));
    CHECK(object.bmWidth == 3 && object.bmHeight == 2);
    dc = CreateCompatibleDC(NULL);
    CHECK(dc);
    previous = SelectObject(dc, bitmap);
    CHECK(previous);
    for (x = 0; x < 3; ++x) {
        CHECK(GetPixel(dc, x, 0) == colors[x]);
        CHECK(GetPixel(dc, x, 1) == colors[(x + 1) % 3]);
    }
    CHECK(SelectObject(dc, previous) == bitmap);
    CHECK(DeleteDC(dc) && DeleteObject(bitmap));
    puts("WOW_BITMAP_PADDED_ROWS_OK width=3 height=2 stride=12 pixels=6");
    return 0;
}
/* Probe real native conversions instead of a separate header parser. */
static int xp_bitmap_header_forms(void)
{
    union {
        BITMAPINFOHEADER info;
        BITMAPCOREHEADER core;
        BYTE bytes[128];
        struct {
            BYTE type, format;
            WORD x_hot, y_hot, width, height, row_bytes, reserved;
            BYTE pixels[8];
        } old_cursor;
    } source = {0}, saved;
    static const struct {
        WORD bpp, colors;
        DWORD compression, palette[3];
        BOOL mono;
    } info_cases[] = {
        {1, 2, BI_RGB, {0, 0x00ffffff, 0}, TRUE},
        {1, 2, BI_RGB, {0x00ffffff, 0, 0}, TRUE},
        {1, 2, BI_RGB, {0x00ff0000, 0x0000ff00, 0}, FALSE},
        {24, 0, BI_RGB, {0, 0, 0}, FALSE},
        {16, 3, BI_BITFIELDS, {0xf800, 0x07e0, 0x001f}, FALSE},
        {8, 2, BI_RGB, {0, 0x00ffffff, 0}, TRUE},
    };
    unsigned i;
    DWORD before = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);

    for (i = 0; i < ARRAYSIZE(info_cases); ++i) {
        ZeroMemory(&source, sizeof(source));
        source.info.biSize = sizeof(source.info);
        source.info.biWidth = 2;
        source.info.biHeight = source.info.biPlanes = 1;
        source.info.biBitCount = info_cases[i].bpp;
        source.info.biCompression = info_cases[i].compression;
        if (i + 1 == ARRAYSIZE(info_cases)) source.info.biClrUsed = 2;
        CopyMemory(source.bytes + sizeof(source.info), info_cases[i].palette, sizeof(info_cases[i].palette));
        source.bytes[sizeof(source.info) + info_cases[i].colors * sizeof(DWORD)] = 0x80;
        saved = source;
        BITMAP object;
        HBITMAP image = wow_bitmap_load(NULL, NULL, source.bytes, sizeof(source));
        CHECK(image && GetObject(image, sizeof(object), &object) == sizeof(object));
        CHECK(object.bmWidth == 2 && object.bmHeight == 1);
        CHECK((object.bmBitsPixel == 1) == info_cases[i].mono);
        CHECK(DeleteObject(image) && !memcmp(&source, &saved, sizeof(source)));
        if (i == 2) {
            HDC dc = CreateCompatibleDC(NULL);
            HBITMAP bitmap = wow_bitmap_load(NULL, NULL, source.bytes, sizeof(source));
            HGDIOBJ previous;
            CHECK(dc && bitmap);
            previous = SelectObject(dc, bitmap);
            CHECK(previous && GetPixel(dc, 0, 0) == RGB(0, 255, 0) &&
                GetPixel(dc, 1, 0) == RGB(255, 0, 0));
            CHECK(SelectObject(dc, previous) == bitmap);
            CHECK(DeleteDC(dc) && DeleteObject(bitmap));
        }
    }
    ZeroMemory(&source, sizeof(source));
    source.core.bcSize = sizeof(source.core);
    source.core.bcWidth = 2;
    source.core.bcHeight = source.core.bcPlanes = source.core.bcBitCount = 1;
    memset(source.bytes + sizeof(source.core) + 3, 0xff, 3);
    source.bytes[sizeof(source.core) + 6] = 0x80;
    saved = source;
    CHECK(!wow_bitmap_load(NULL, NULL, source.bytes, sizeof(source.core) + 5));
    {
        HBITMAP bitmap = wow_bitmap_load(NULL, NULL, source.bytes, sizeof(source));
        BITMAP object;
        CHECK(bitmap && GetObject(bitmap, sizeof(object), &object) == sizeof(object));
        CHECK(object.bmWidth == 2 && object.bmHeight == 1 && object.bmBitsPixel == 1);
        CHECK(DeleteObject(bitmap));
    }

    /* Native clres.c OLDCURSOR input, retained for legacy resource forms 1 and 3. */
    for (i = 1; i <= 3; i += 2) {
        ZeroMemory(&source, sizeof(source));
        source.old_cursor.type = (BYTE)i;
        source.old_cursor.width = 2;
        source.old_cursor.height = 1;
        source.old_cursor.pixels[0] = 0x80;
        saved = source;
        BITMAP object;
        HBITMAP image = wow_bitmap_load(NULL, NULL, source.bytes, sizeof(source));
        CHECK(image && GetObject(image, sizeof(object), &object) == sizeof(object));
        CHECK(object.bmWidth == 2 && object.bmHeight == 2 && object.bmBitsPixel == 1);
        CHECK(DeleteObject(image) && !memcmp(&source, &saved, sizeof(source)));
    }
    ZeroMemory(&source, sizeof(source));
    CHECK(!wow_bitmap_load(NULL, NULL, source.bytes, sizeof(source)));
    GdiFlush();
    CHECK(GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) == before);
    puts("XP_BITMAP_HEADER_FORMS info=6 core=1 old=2 invalid=1 short-palette=1 native-gdi=9");
    return 0;
}

static int xp_resources(void)
{
    SYSTEM_INFO system_info;
    const SIZE_T size = sizeof(BITMAPINFOHEADER) + sizeof(DWORD);
    LPBYTE pages;
    BITMAPINFOHEADER *header;
    HBITMAP bitmap;
    /* Exactly one 32-bit pixel and no palette before the inaccessible page. */
    GetSystemInfo(&system_info);
    pages = VirtualAlloc(NULL, 2 * system_info.dwPageSize, MEM_RESERVE, PAGE_NOACCESS);
    CHECK(pages && VirtualAlloc(pages, system_info.dwPageSize, MEM_COMMIT, PAGE_READWRITE));
    header = (BITMAPINFOHEADER *)(pages + system_info.dwPageSize - size);
    header->biSize = sizeof(*header);
    header->biWidth = header->biHeight = 1;
    header->biPlanes = 1; header->biBitCount = 32;
    bitmap = wow_bitmap_load(NULL, NULL, (LPBYTE)header, (DWORD)size);
    CHECK(bitmap && DeleteObject(bitmap));
    header->biCompression = BI_BITFIELDS;
    CHECK(!wow_bitmap_load(NULL, NULL, (LPBYTE)header, (DWORD)size));
    header->biClrUsed = 7;
    CHECK(!wow_bitmap_load(NULL, NULL, (LPBYTE)header, (DWORD)size));
    CHECK(VirtualFree(pages, 0, MEM_RELEASE));
    puts("XP_RESOURCE_COLOR_OK rgb32=0 bitfields=3 explicit=7 minimum=1x1");
    return 0;
}
int __cdecl main(void)
{
    struct { BITMAPINFOHEADER header; DWORD colors[2]; DWORD bits; } resource;
    HBITMAP bitmap;
    BITMAP object;
    unsigned i;
    DWORD before, after;
    ZeroMemory(&resource, sizeof(resource));
    resource.header.biSize = sizeof(resource.header);
    resource.header.biWidth = 2; resource.header.biHeight = 1;
    resource.header.biPlanes = 1; resource.header.biBitCount = 1;
    resource.colors[1] = 0xffffff; resource.bits = 0x80;
    before = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    CHECK(padded_rows() == 0);
    for (i = 0; i < 30; ++i) {
        bitmap = wow_bitmap_load(NULL, NULL, (LPBYTE)&resource, sizeof(resource));
        CHECK(bitmap && GetObject(bitmap, sizeof(object), &object) == sizeof(object));
        CHECK(object.bmWidth == 2 && object.bmHeight == 1 && object.bmBitsPixel == 1);
        CHECK(DeleteObject(bitmap));
    }
    {
        HANDLE workers[4], start = CreateEvent(NULL, TRUE, FALSE, NULL);
        DWORD result;
        CHECK(start);
        for (i = 0; i < 4; ++i) {
            workers[i] = CreateThread(NULL, 0, parallel_convert, start, 0, NULL);
            CHECK(workers[i]);
        }
        CHECK(SetEvent(start));
        CHECK(WaitForMultipleObjects(4, workers, TRUE, 10000) == WAIT_OBJECT_0);
        for (i = 0; i < 4; ++i) {
            CHECK(GetExitCodeThread(workers[i], &result) && result == 0);
            CHECK(CloseHandle(workers[i]));
        }
        CHECK(CloseHandle(start));
    }
    GdiFlush();
    after = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    CHECK(after == before);
    CHECK(wow_bitmap_load(NULL, "MISSING-S40-BITMAP", NULL, 0) == NULL);
    CHECK(wow_bitmap_load(NULL, MAKEINTRESOURCEA(0xffff), NULL, 0) == NULL);
    for (i = 0; i < 2; ++i) {
        HDC dc;
        HBITMAP previous;
        bitmap = wow_bitmap_load(GetModuleHandle(NULL),
            i ? "S40BITMAP" : MAKEINTRESOURCEA(101), NULL, 0);
        CHECK(bitmap && GetObject(bitmap, sizeof(object), &object) == sizeof(object));
        CHECK(object.bmWidth == 2 && object.bmHeight == 1);
        dc = CreateCompatibleDC(NULL);
        CHECK(dc);
        previous = (HBITMAP)SelectObject(dc, bitmap);
        CHECK(previous);
        CHECK(GetPixel(dc, 0, 0) == RGB(255,255,255) && GetPixel(dc, 1, 0) == RGB(0,0,0));
        SelectObject(dc, previous);
        CHECK(DeleteDC(dc) && DeleteObject(bitmap));
    }
    /* USER32 supplies the ANSI image entry selected by the WOW thunk table. */
    CHECK(!LoadImageA(GetModuleHandle(NULL), "MISSING-S40-BITMAP", IMAGE_BITMAP, 0, 0, 0));
    for (i = 0; i < 2; ++i) {
        bitmap = LoadImageA(GetModuleHandle(NULL), i ? "S40BITMAP" : MAKEINTRESOURCEA(101),
            IMAGE_BITMAP, 4, 2, LR_CREATEDIBSECTION);
        CHECK(bitmap && GetObject(bitmap, sizeof(object), &object) == sizeof(object));
        CHECK(object.bmWidth == 4 && object.bmHeight == 2 && object.bmBits);
        CHECK(DeleteObject(bitmap));
    }
    CHECK(xp_resources() == 0);
    CHECK(xp_bitmap_header_forms() == 0);
    CHECK(wow_bitmap_thunk_integration() == 0);
    printf("WOW_BITMAP_BINDING_OK sequential=30 parallel=4x50 named=2 missing=2 gdi-before=%lu gdi-after=%lu\n", before, after);
    return 0;
}
