#include "wow_bitmap_bindings.h"
#include <stdio.h>
#include <string.h>

/* Exercise the current WU32LoadBitmap resource path with real GDI and the XP
 * resource provider. Only the extra-VM fixture pointer and handle are mapped. */
typedef struct { DWORD f4, f3, f2; WORD f1; } LOADBITMAP16, *PLOADBITMAP16;
typedef LOADBITMAP16 *PVDMFRAME;
typedef char *PSZ;
enum { width = 128, height = 255, resource_capacity = 96 * 1024,
       resource_alias = 0x12340000 };
static union {
    BITMAPINFOHEADER header;
    BYTE bytes[resource_capacity];
} resource;
static DWORD forwarded_size;

#define FASTCALL
#define GETARGPTR(frame,size,arg) do { (void)(size); (arg) = (frame); } while (0)
#define GETPSZIDPTR(vp,p) ((p) = (PSZ)(ULONG_PTR)(vp))
#define GETMISCPTR(vp,p) ((p) = ((vp) == resource_alias ? resource.bytes : NULL))
#define HINSTRES32(value) ((HINSTANCE)(ULONG_PTR)(value))
#define GETHBITMAP16(value) ((ULONG)(ULONG_PTR)(value))
#define FREEMISCPTR(p) ((void)(p))
#define FREEPSZIDPTR(p) ((void)(p))
#define FREEARGPTR(p) ((void)(p))
#define RETURN(value) return (value)

static HBITMAP WINAPI capture_size(HINSTANCE module, LPCSTR name, LPBYTE data, DWORD size)
{
    forwarded_size = size;
    return wow_bitmap_load(module, name, data, size);
}

static const struct {
    HBITMAP (WINAPI *pfnWOWLoadBitmapA)(HINSTANCE, LPCSTR, LPBYTE, DWORD);
} pfnOut = {capture_size};
#include "bitmap-call.inc"

#define CHECK(x) do { if (!(x)) { printf("FAIL thunk line %d\n", __LINE__); return 1; } } while (0)
int wow_bitmap_thunk_integration(void)
{
    LOADBITMAP16 frame = {sizeof(resource.bytes), resource_alias, 0, 0};
    BITMAPINFOHEADER *header = &resource.header;
    BITMAP object;
    HBITMAP bitmap, old;
    HDC dc;
    DWORD before;
    int pixels_match;

    GdiFlush();
    before = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    CHECK(!wow_bitmap_current);
    header->biSize = sizeof(*header);
    header->biWidth = width;
    header->biHeight = height;
    header->biPlanes = 1;
    header->biBitCount = 24;
    memset(resource.bytes + sizeof(*header), 255, width * 3 * height);
    /* The source is bottom-up: the first row contains the lower right pixel. */
    memset(resource.bytes + sizeof(*header) + (width - 1) * 3, 0, 3);

    bitmap = (HBITMAP)(ULONG_PTR)WU32LoadBitmap(&frame);
    CHECK(bitmap && !wow_bitmap_current && forwarded_size == sizeof(resource.bytes));
    CHECK(GetObject(bitmap, sizeof(object), &object) == sizeof(object));
    CHECK(object.bmWidth == width && object.bmHeight == height);
    dc = CreateCompatibleDC(NULL);
    CHECK(dc);
    old = (HBITMAP)SelectObject(dc, bitmap);
    CHECK(old);
    pixels_match = GetPixel(dc, 0, 0) == RGB(255,255,255) &&
        GetPixel(dc, width - 1, height - 1) == RGB(0,0,0);
    SelectObject(dc, old);
    CHECK(DeleteDC(dc) && DeleteObject(bitmap));
    CHECK(pixels_match);

    /* XP rejects an unsupported DIB format. The XP size parameter is
     * reserved, so an oversized count alone is not a rejection contract. */
    header->biSize = 0;
    CHECK(WU32LoadBitmap(&frame) == 0 && !wow_bitmap_current);
    GdiFlush();
    CHECK(GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) == before);
    puts("WOW_BITMAP_THUNK_NATIVE_CHAIN_OK bytes=98304 pixels=2 rejected=1 leaks=0");
    return 0;
}
