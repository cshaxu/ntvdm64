#ifndef WOW_BITMAP_BINDINGS_H
#define WOW_BITMAP_BINDINGS_H
#include <windows.h>
#include <assert.h>

#define UserLocalAlloc(flags, bytes) LocalAlloc(flags, bytes)
#define UserLocalFree(p) LocalFree((HLOCAL)(p))
#ifndef UserAssert
#define UserAssert(condition) assert(condition)
#endif
#define BitmapWidth(cx, bpp) (((((cx)*(bpp)) + 31) & ~31) >> 3)

/* Finite USER client environment for the original bitmap owners.
 * No resource parser, palette algorithm or guest pointer policy lives here. */
typedef BITMAPINFOHEADER UNALIGNED *UPBITMAPINFOHEADER;
typedef BITMAPCOREHEADER UNALIGNED *UPBITMAPCOREHEADER;
typedef struct wow_bitmap_context {
    HDC dc;
    struct { BYTE Planes, BitsPixel; } server;
    struct wow_bitmap_context *previous;
} wow_bitmap_context;
extern __declspec(thread) wow_bitmap_context *wow_bitmap_current;
BOOL WINAPI wow_bitmap_bindings_enter(wow_bitmap_context *context);
void WINAPI wow_bitmap_bindings_leave(wow_bitmap_context *context);

#define ghdcBits2 (wow_bitmap_current->dc)
#define gpsi (&wow_bitmap_current->server)
#define SelectBitmap(hdc, bitmap) ((HBITMAP)SelectObject(hdc, bitmap))
#define RIPMSG0(level, message) ((void)0)
#define RIPMSG1(flags, format, value)
#define CBM_CREATEDIB 0x02L
#define ID(string) (((DWORD)(string) & 0xffff0000) == 0)
/* The only selected LoadBmp caller supplies zero dimensions/flags. */
#define LoadBmp(module, name, cx, cy, flags) LoadBitmapW(module, name)
#include "compat/include/wow_multibyte.h"

typedef HBITMAP (WINAPI *wow_bitmap_load_provider)(HINSTANCE, LPCSTR, LPBYTE, DWORD);
/* Bound before DLL initialization; borrowed provider remains loaded until teardown. */
BOOL WINAPI wow_bitmap_bind_provider(wow_bitmap_load_provider);
/* Same output-slot ABI; owns only the native conversion environment. */
HBITMAP WINAPI wow_bitmap_load(HINSTANCE, LPCSTR, LPBYTE, DWORD);
#endif
