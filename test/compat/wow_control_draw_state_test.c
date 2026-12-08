#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "compat/include/wow_control_draw_state.h"
#include "compat/include/wow_edit_entry_bindings.h"

__declspec(thread) wow_edit_context *wow_edit_current;
HBRUSH wow_edit_gray_brush;
static unsigned fail_dc, dc_calls;
static BOOL fail_bitmap;

BOOL WINAPI wow_edit_drawing_ready(void) { return TRUE; }
BOOL WINAPI wow_button_resources_initialize(wow_button_resources *resources)
{ (void)resources; return TRUE; }
void WINAPI wow_button_resources_release(wow_button_resources *resources)
{ (void)resources; }
BOOL WINAPI wow_button_resources_blit(wow_button_resources *resources, HDC dc,
    int x, int y, int width, int height, int source_x, int source_y, DWORD op)
{
    (void)resources; (void)dc; (void)x; (void)y; (void)width; (void)height;
    (void)source_x; (void)source_y; (void)op;
    abort();
}

static HDC WINAPI test_create_dc(HDC dc)
{
    if (++dc_calls == fail_dc) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    return CreateCompatibleDC(dc);
}
static HBITMAP WINAPI test_create_bitmap(int w, int h, UINT planes, UINT bits, const void *data)
{
    if (fail_bitmap) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    return CreateBitmap(w, h, planes, bits, data);
}

#define CreateCompatibleDC test_create_dc
#define CreateBitmap test_create_bitmap
#include "../../src/compat/wow_control_draw_state.c"
#undef CreateBitmap
#undef CreateCompatibleDC

int main(void)
{
    wow_edit_context edit = {0};
    HDC dc = CreateCompatibleDC(NULL);
    DWORD baseline;
    unsigned i;
    if (!dc) return 1;
    edit.screen.BitCount = 32;
    wow_edit_current = &edit;
    baseline = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    for (i = 0; i != 3; ++i) {
        /* The drawing provider must remain unreachable on setup failure. */
        dc_calls = 0;
        fail_dc = i < 2 ? i + 1 : 0;
        fail_bitmap = i == 2;
        if (wow_control_draw_state(dc, NULL, NULL, 0, 0, 0, 0, 8, 8,
                i < 2 ? DST_BITMAP : DST_TEXT | DSS_DISABLED) ||
            GetLastError() != ERROR_NOT_ENOUGH_MEMORY || wow_control_draw_current)
            return 2;
        GdiFlush();
        if (GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) != baseline) return 3;
    }
    wow_edit_current = NULL;
    if (!DeleteDC(dc)) return 4;
    puts("WOW_CONTROL_DRAW_SETUP dc_failures=2 bitmap_failure=1 handles_balanced=1");
    return 0;
}
