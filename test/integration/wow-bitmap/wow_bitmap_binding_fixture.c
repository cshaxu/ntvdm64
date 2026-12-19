#include "wow_bitmap_bindings.h"
HBITMAP WINAPI WOWLoadBitmapA(HINSTANCE, LPCSTR, LPBYTE, DWORD);
/* Exercise both original USER initialization states in this isolated fixture. */
BOOL gfSystemInitialized;
HBITMAP CreateScreenBitmap(int, int, UINT, UINT, LPSTR, LPBOOL);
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
        wow_bitmap_context context;
        HBITMAP bitmap;
        BITMAP object;
        resource.header.biWidth = 1 + (i + GetCurrentThreadId() / 4) % 31;
        if (wow_bitmap_current || !wow_bitmap_bindings_enter(&context)) return 3;
        if (wow_bitmap_current != &context) return 4;
        bitmap = wow_bitmap_load(NULL, NULL, (LPBYTE)&resource, sizeof(resource));
        if (!bitmap || GetObject(bitmap, sizeof(object), &object) != sizeof(object) ||
            object.bmWidth != resource.header.biWidth || object.bmHeight != 1 ||
            object.bmBitsPixel != 1 || !DeleteObject(bitmap)) return 5;
        wow_bitmap_bindings_leave(&context);
        if (wow_bitmap_current) return 6;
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
/* Exercise XP color-table/monochrome changes through the original bodies. */
DWORD HowManyColors(UPBITMAPINFOHEADER, BOOL, LPBYTE *);
LPBITMAPINFOHEADER CopyDibHdr(UPBITMAPINFOHEADER, LPSTR *, LPBOOL);
static BOOL reject_bitmap_header_allocation;

HLOCAL WINAPI wow_fixture_bitmap_header_allocate(UINT flags, SIZE_T bytes)
{
    return reject_bitmap_header_allocation ? NULL : LocalAlloc(flags, bytes);
}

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
    LPBITMAPINFOHEADER copy;
    LPSTR bits;
    BOOL mono;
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
        copy = CopyDibHdr(&source.info, &bits, &mono);
        CHECK(copy && mono == info_cases[i].mono);
        CHECK(bits == (LPSTR)source.bytes + sizeof(source.info) + info_cases[i].colors * sizeof(DWORD));
        CHECK(!memcmp(copy, &source.info,
            sizeof(source.info) + info_cases[i].colors * sizeof(DWORD)));
        CHECK(!memcmp(&source, &saved, sizeof(source)) && LocalFree(copy) == NULL);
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
    reject_bitmap_header_allocation = TRUE;
    copy = CopyDibHdr(&source.info, &bits, &mono);
    CHECK(!wow_bitmap_load(NULL, NULL, source.bytes, sizeof(source)));
    reject_bitmap_header_allocation = FALSE;
    CHECK(!copy && !memcmp(&source, &saved, sizeof(source)));

    ZeroMemory(&source, sizeof(source));
    source.core.bcSize = sizeof(source.core);
    source.core.bcWidth = 2;
    source.core.bcHeight = source.core.bcPlanes = source.core.bcBitCount = 1;
    FillMemory(source.bytes + sizeof(source.core) + 3, 3, 0xff);
    source.bytes[sizeof(source.core) + 6] = 0x80;
    saved = source;
    copy = CopyDibHdr(&source.info, &bits, &mono);
    CHECK(copy && mono && bits == (LPSTR)source.bytes + sizeof(source.core) + 6);
    CHECK(copy->biWidth == 2 && copy->biHeight == 1 && copy->biSizeImage == 4);
    CHECK(((DWORD *)(copy + 1))[1] == 0x00ffffff && (BYTE)*bits == 0x80);
    CHECK(!memcmp(&source, &saved, sizeof(source)) && LocalFree(copy) == NULL);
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
        copy = CopyDibHdr(&source.info, &bits, &mono);
        CHECK(copy && mono && bits == (LPSTR)source.old_cursor.pixels);
        CHECK(copy->biWidth == 2 && copy->biHeight == 2 && copy->biClrUsed == 2);
        CHECK(((DWORD *)(copy + 1))[0] == 0 && ((DWORD *)(copy + 1))[1] == 0xffffff);
        CHECK((BYTE)*bits == 0x80);
        CHECK(!memcmp(&source, &saved, sizeof(source)) && LocalFree(copy) == NULL);
    }
    ZeroMemory(&source, sizeof(source));
    CHECK(!CopyDibHdr(&source.info, &bits, &mono));
    CHECK(!wow_bitmap_load(NULL, NULL, source.bytes, sizeof(source)) && !wow_bitmap_current);
    GdiFlush();
    CHECK(GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) == before);
    puts("XP_BITMAP_HEADER_FORMS info=6 core=1 old=2 invalid=1 allocation-failure=1 native-gdi=2");
    return 0;
}

static int xp_resources(void)
{
    SYSTEM_INFO system_info;
    const SIZE_T size = sizeof(BITMAPINFOHEADER) + sizeof(DWORD);
    LPBYTE pages;
    BITMAPINFOHEADER *header, *copy;
    HBITMAP bitmap;
    LPBYTE palette;
    LPSTR bits;
    BOOL mono;
    /* Exactly one 32-bit pixel and no palette before the inaccessible page. */
    GetSystemInfo(&system_info);
    pages = VirtualAlloc(NULL, 2 * system_info.dwPageSize, MEM_RESERVE, PAGE_NOACCESS);
    CHECK(pages && VirtualAlloc(pages, system_info.dwPageSize, MEM_COMMIT, PAGE_READWRITE));
    header = (BITMAPINFOHEADER *)(pages + system_info.dwPageSize - size);
    header->biSize = sizeof(*header);
    header->biWidth = header->biHeight = 1;
    header->biPlanes = 1; header->biBitCount = 32;
    CHECK(HowManyColors(header, FALSE, &palette) == 0);
    CHECK(palette == (LPBYTE)(header + 1));
    copy = CopyDibHdr(header, &bits, &mono);
    CHECK(copy && !mono && bits == (LPSTR)(header + 1));
    CHECK(copy->biBitCount == 32 && copy->biPlanes == 1 && copy->biCompression == BI_RGB);
    CHECK(LocalFree(copy) == NULL);
    bitmap = wow_bitmap_load(NULL, NULL, (LPBYTE)header, (DWORD)size);
    CHECK(bitmap && DeleteObject(bitmap) && !wow_bitmap_current);
    /* Old OLDCURSOR/OLDICON header: CopyDibHdr must retain the input bits
     * before redirecting its header variable to the local conversion header. */
    {
        union { DWORD align; BYTE bytes[78]; } old = {0};
        WORD dimension = 16, stride = 2;
        old.bytes[0] = 1;
        memcpy(old.bytes + 6, &dimension, sizeof(dimension));
        memcpy(old.bytes + 8, &dimension, sizeof(dimension));
        memcpy(old.bytes + 10, &stride, sizeof(stride));
        copy = CopyDibHdr((UPBITMAPINFOHEADER)old.bytes, &bits, &mono);
        CHECK(copy && mono && bits == (LPSTR)(old.bytes + 14));
        CHECK(copy->biWidth == 16 && copy->biHeight == 32);
        CHECK(copy->biBitCount == 1 && LocalFree(copy) == NULL);
    }
    header->biCompression = BI_BITFIELDS;
    CHECK(HowManyColors(header, FALSE, &palette) == 3);
    header->biClrUsed = 7;
    CHECK(HowManyColors(header, FALSE, &palette) == 7);
    CHECK(VirtualFree(pages, 0, MEM_RELEASE));
    puts("XP_RESOURCE_COLOR_OK rgb32=0 bitfields=3 explicit=7 minimum=1x1");
    return 0;
}
int __cdecl main(void)
{
    struct { BITMAPINFOHEADER header; DWORD colors[2]; DWORD bits; } resource;
    wow_bitmap_context outer, inner;
    HBITMAP bitmap;
    BITMAP object;
    unsigned i;
    DWORD before, after;
    ZeroMemory(&resource, sizeof(resource));
    resource.header.biSize = sizeof(resource.header);
    resource.header.biWidth = 2; resource.header.biHeight = 1;
    resource.header.biPlanes = 1; resource.header.biBitCount = 1;
    resource.colors[1] = 0xffffff; resource.bits = 0x80;
    CHECK(wow_bitmap_bind_provider(WOWLoadBitmapA));
    before = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    CHECK(padded_rows() == 0);
    CHECK(wow_bitmap_bindings_enter(&outer));
    for (i = 0; i < 2; ++i) {
        BOOL monochrome = FALSE;
        gfSystemInitialized = i != 0;
        bitmap = CreateScreenBitmap(2, 2, 1, 1, NULL, &monochrome);
        CHECK(bitmap && monochrome);
        CHECK(GetObject(bitmap, sizeof(object), &object) == sizeof(object));
        CHECK(object.bmWidth == 2 && object.bmHeight == 2);
        CHECK(DeleteObject(bitmap));
    }
    gfSystemInitialized = FALSE;
    wow_bitmap_bindings_leave(&outer);
    for (i = 0; i < 30; ++i) {
        CHECK(wow_bitmap_bindings_enter(&outer));
        CHECK(wow_bitmap_bindings_enter(&inner));
        bitmap = wow_bitmap_load(NULL, NULL, (LPBYTE)&resource, sizeof(resource));
        CHECK(bitmap && GetObject(bitmap, sizeof(object), &object) == sizeof(object));
        CHECK(object.bmWidth == 2 && object.bmHeight == 1 && object.bmBitsPixel == 1);
        CHECK(DeleteObject(bitmap));
        wow_bitmap_bindings_leave(&inner);
        wow_bitmap_bindings_leave(&outer);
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
    printf("WOW_BITMAP_BINDING_OK nested=30 parallel=4x50 named=2 missing=2 gdi-before=%lu gdi-after=%lu\n", before, after);
    return 0;
}
