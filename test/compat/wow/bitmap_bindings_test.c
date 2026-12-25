#include <windows.h>
#include <stdio.h>
static unsigned compat_wow_test_fail_at, compat_wow_test_screen_acquired, compat_wow_test_screen_released, compat_wow_test_conversions;
static HBITMAP WINAPI compat_wow_test_convert(HDC dc, const BITMAPINFOHEADER *header, DWORD mode,
    const void *data, const BITMAPINFO *info, UINT colors)
{
    ++compat_wow_test_conversions;
    if (compat_wow_test_fail_at == 4) RaiseException(0xe0447001u, 0, 0, NULL);
    if (compat_wow_test_fail_at == 1) return NULL;
    return CreateDIBitmap(dc, header, mode, data, info, colors);
}
static HDC WINAPI compat_wow_test_get_dc(HWND window)
{
    HDC dc;
    if (compat_wow_test_fail_at == 2) return NULL;
    dc = GetDC(window);
    if (dc) ++compat_wow_test_screen_acquired;
    return dc;
}
static int WINAPI compat_wow_test_release_dc(HWND window, HDC dc)
{
    int result = ReleaseDC(window, dc);
    if (result) ++compat_wow_test_screen_released;
    return result;
}
static HDC WINAPI compat_wow_test_compatible_dc(HDC dc)
{
    return compat_wow_test_fail_at == 3 ? NULL : CreateCompatibleDC(dc);
}
#define GetDC compat_wow_test_get_dc
#define ReleaseDC compat_wow_test_release_dc
#define CreateCompatibleDC compat_wow_test_compatible_dc
#define CreateDIBitmap compat_wow_test_convert
#include "wow-bitmap.inc"
#define COMPAT_WOW_TEST_CHECK(x) do { if (!(x)) { printf("FAIL line %d\n", __LINE__); return 1; } } while (0)
int __cdecl main(void)
{
    struct {BITMAPINFOHEADER h; DWORD pixels[3];} resource={0};
    resource.h.biSize=sizeof(resource.h);
    resource.h.biWidth=resource.h.biHeight=resource.h.biPlanes=1;
    for(compat_wow_test_fail_at=1; compat_wow_test_fail_at<=4; ++compat_wow_test_fail_at){
        BOOL caught=FALSE;
        resource.h.biBitCount=compat_wow_test_fail_at==3?1:24;
        resource.pixels[1]=0xffffff;
        __try {
            COMPAT_WOW_TEST_CHECK(!compat_wow_bitmap(NULL,NULL,&resource,sizeof(resource)));
        } __except(GetExceptionCode()==0xe0447001u?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH) {
            caught=TRUE;
        }
        COMPAT_WOW_TEST_CHECK(caught==(compat_wow_test_fail_at==4) && compat_wow_test_screen_acquired==compat_wow_test_screen_released);
    }
    COMPAT_WOW_TEST_CHECK(compat_wow_test_conversions==2 && compat_wow_test_screen_acquired==2);
    compat_wow_test_fail_at=0;
    COMPAT_WOW_TEST_CHECK(DeleteObject(compat_wow_bitmap(NULL,NULL,&resource,sizeof(resource))));
    COMPAT_WOW_TEST_CHECK(compat_wow_test_conversions==3 && compat_wow_test_screen_acquired==compat_wow_test_screen_released);
    printf("WOW_BITMAP_BINDING_FAILURE_OK screen=%u/%u\n",compat_wow_test_screen_acquired,compat_wow_test_screen_released);
    return 0;
}
