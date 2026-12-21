#include <windows.h>
#include <stdio.h>
static unsigned fail_at, screen_acquired, screen_released, conversions;
static HBITMAP WINAPI convert(HDC dc, const BITMAPINFOHEADER *header, DWORD mode,
    const void *data, const BITMAPINFO *info, UINT colors)
{
    ++conversions;
    if (fail_at == 4) RaiseException(0xe0447001u, 0, 0, NULL);
    if (fail_at == 1) return NULL;
    return CreateDIBitmap(dc, header, mode, data, info, colors);
}
static HDC WINAPI test_get_dc(HWND window)
{
    HDC dc;
    if (fail_at == 2) return NULL;
    dc = GetDC(window);
    if (dc) ++screen_acquired;
    return dc;
}
static int WINAPI test_release_dc(HWND window, HDC dc)
{
    int result = ReleaseDC(window, dc);
    if (result) ++screen_released;
    return result;
}
static HDC WINAPI test_compatible_dc(HDC dc)
{
    return fail_at == 3 ? NULL : CreateCompatibleDC(dc);
}
#define GetDC test_get_dc
#define ReleaseDC test_release_dc
#define CreateCompatibleDC test_compatible_dc
#define CreateDIBitmap convert
#include "wow-bitmap.inc"
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d\n", __LINE__); return 1; } } while (0)
int __cdecl main(void)
{
    struct {BITMAPINFOHEADER h; DWORD pixels[3];} resource={0};
    resource.h.biSize=sizeof(resource.h);
    resource.h.biWidth=resource.h.biHeight=resource.h.biPlanes=1;
    for(fail_at=1; fail_at<=4; ++fail_at){
        BOOL caught=FALSE;
        resource.h.biBitCount=fail_at==3?1:24;
        resource.pixels[1]=0xffffff;
        __try {
            CHECK(!bitmap(NULL,NULL,&resource,sizeof(resource)));
        } __except(GetExceptionCode()==0xe0447001u?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH) {
            caught=TRUE;
        }
        CHECK(caught==(fail_at==4) && screen_acquired==screen_released);
    }
    CHECK(conversions==2 && screen_acquired==2);
    fail_at=0;
    CHECK(DeleteObject(bitmap(NULL,NULL,&resource,sizeof(resource))));
    CHECK(conversions==3 && screen_acquired==screen_released);
    printf("WOW_BITMAP_BINDING_FAILURE_OK screen=%u/%u\n",screen_acquired,screen_released);
    return 0;
}
