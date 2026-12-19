#include "wow_bitmap_bindings.h"
HBITMAP WINAPI WOWLoadBitmapA(HINSTANCE, LPCSTR, LPBYTE, DWORD);
#include <stdio.h>
static unsigned fail_at, screen_acquired, screen_released;
static unsigned conversions, conversion_errors;
HBITMAP WINAPI WOWLoadBitmapA(HINSTANCE module, LPCSTR name, LPBYTE bytes, DWORD count)
{
    (void)module; (void)name; (void)count;
    ++conversions;
    if (bytes && !wow_bitmap_current) ++conversion_errors;
    if (fail_at == 4) RaiseException(0xe0447001u, 0, 0, NULL);
    return (HBITMAP)7;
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
#include "../../src/compat/wow_bitmap_bindings.c"
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d\n", __LINE__); return 1; } } while (0)
int __cdecl main(void)
{
    wow_bitmap_context outer, failed;
    unsigned i;
    CHECK(!wow_bitmap_bind_provider(NULL));
    CHECK(wow_bitmap_bind_provider(WOWLoadBitmapA));
    CHECK(wow_bitmap_bind_provider(WOWLoadBitmapA));
    CHECK(!wow_bitmap_bindings_enter(NULL));
    CHECK(wow_bitmap_bindings_enter(&outer));
    for (i = 2; i <= 3; ++i) {
        BYTE resource = 0;
        unsigned calls = conversions;
        fail_at = i;
        CHECK(!wow_bitmap_bindings_enter(&failed));
        CHECK(wow_bitmap_current == &outer && !failed.dc);
        CHECK(!wow_bitmap_load(NULL, NULL, &resource, 1));
        CHECK(conversions == calls && wow_bitmap_current == &outer);
        fail_at = 0;
        CHECK(wow_bitmap_load(NULL, NULL, &resource, 1) == (HBITMAP)7);
        CHECK(conversions == calls + 1 && wow_bitmap_current == &outer);
        CHECK(wow_bitmap_bindings_enter(&failed));
        CHECK(wow_bitmap_current == &failed && failed.previous == &outer);
        wow_bitmap_bindings_leave(&failed);
        CHECK(wow_bitmap_current == &outer && failed.dc == NULL);
    }
    wow_bitmap_bindings_leave(&outer);
    CHECK(!wow_bitmap_current && screen_acquired == screen_released);
    CHECK(!conversion_errors && conversions == 2);
    /* The original converter can unwind. Its caller must restore TLS and
     * release the DC even when no HBITMAP is returned. */
    {
        BYTE resource = 0;
        BOOL caught = FALSE;
        CHECK(wow_bitmap_bindings_enter(&outer));
        fail_at = 4;
        __try {
            (void)wow_bitmap_load(NULL, NULL, &resource, 1);
        } __except (GetExceptionCode() == 0xe0447001u ?
                EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
            caught = TRUE;
        }
        CHECK(caught && wow_bitmap_current == &outer);
        fail_at = 0;
        CHECK(wow_bitmap_load(NULL, NULL, &resource, 1) == (HBITMAP)7);
        wow_bitmap_bindings_leave(&outer);
        CHECK(!wow_bitmap_current && screen_acquired == screen_released);
        CHECK(!conversion_errors && conversions == 4);
    }
    printf("WOW_BITMAP_BINDING_FAILURE_OK screen=%u/%u\n",
        screen_acquired, screen_released);
    return 0;
}
