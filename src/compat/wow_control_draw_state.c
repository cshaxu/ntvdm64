#include "wow_control_draw_state.h"
#include "wow_control_resource_abi.h"
#include "wow_edit_drawing_bindings.h"
#include "wow_edit_entry_bindings.h"

__declspec(thread) wow_control_draw_context *wow_control_draw_current;

void WINAPI wow_control_draw_release(wow_control_draw_context *context)
{
    DWORD error = GetLastError();
    if (context->gray_dc) {
        /* The original body may replace/delete its first scratch bitmap. */
        if (context->original_gray_bitmap) {
            SelectObject(context->gray_dc, context->original_gray_bitmap);
            DeleteDC(context->gray_dc);
        } else DeleteDC(context->gray_dc);
        if (context->owned_gray_bitmap) DeleteObject(context->owned_gray_bitmap);
    }
    /* Any bitmap left selected here by an exceptional callback is borrowed. */
    if (context->bits_dc) DeleteDC(context->bits_dc);
    wow_button_resources_release(&context->atlas);
    SetLastError(error);
}

BOOL WINAPI wow_control_draw_create(wow_control_draw_context *context, UINT flags)
{
    HBITMAP bitmap;
    BOOL mono = (flags & (DSS_MONO | DSS_DISABLED | DSS_DEFAULT | DSS_UNION)) != 0;
    BOOL bits = (flags & 7) == DST_BITMAP;
    if (!wow_edit_current || !wow_edit_current->screen.BitCount) {
        SetLastError(ERROR_INVALID_STATE); return FALSE;
    }
    if (!wow_edit_drawing_ready() || !wow_button_resources_initialize(&context->atlas))
        return FALSE;
    context->atlas.BitCount = wow_edit_current->screen.BitCount;
    context->oembmi = context->atlas.bm;
    context->BitCount = context->atlas.BitCount;
    context->hbrGray = wow_edit_gray_brush;
    /* The original entry requires a gray DC even for direct drawing, but
     * only its MONO branch uses a scratch bitmap. Only DST_BITMAP uses bits.
     * PatBlt initializes every used scratch pixel before the first read. */
    context->gray_dc = CreateCompatibleDC(NULL);
    if (bits) context->bits_dc = CreateCompatibleDC(NULL);
    if (!context->gray_dc || (bits && !context->bits_dc)) return FALSE;
    if (bits) {
        SetTextColor(context->bits_dc, RGB(0, 0, 0));
        SetBkColor(context->bits_dc, RGB(255, 255, 255));
    }
    if (!mono) return TRUE;
    context->gray_width = 8;
    context->gray_height = 8;
    bitmap = CreateBitmap(context->gray_width, context->gray_height, 1, 1, NULL);
    if (!bitmap) return FALSE;
    context->original_gray_bitmap = SelectObject(context->gray_dc, bitmap);
    if (!context->original_gray_bitmap || context->original_gray_bitmap == HGDI_ERROR) {
        context->original_gray_bitmap = NULL;
        DeleteObject(bitmap);
        return FALSE;
    }
    context->owned_gray_bitmap = bitmap;
    SelectObject(context->gray_dc, GetStockObject(SYSTEM_FONT));
    SelectObject(context->gray_dc, wow_edit_gray_brush);
    SetBkMode(context->gray_dc, OPAQUE);
    SetTextColor(context->gray_dc, RGB(0, 0, 0));
    SetBkColor(context->gray_dc, RGB(255, 255, 255));
    return TRUE;
}

BOOL WINAPI wow_control_atlas_blit(HDC dc, int x, int y, int width, int height,
    int source_x, int source_y, DWORD operation)
{
    if (!wow_control_draw_current) { SetLastError(ERROR_INVALID_STATE); return FALSE; }
    return wow_button_resources_blit(&wow_control_draw_current->atlas,
        dc, x, y, width, height, source_x, source_y, operation);
}

HGDIOBJ WINAPI wow_control_draw_select(HDC dc, HGDIOBJ object)
{
    HGDIOBJ previous = SelectObject(dc, object);
    DWORD error = GetLastError();
    /* Only original DrawStateW's scratch growth uses this binding.
     * Arbitrary callback selections do not transfer object ownership. */
    if (previous && previous != HGDI_ERROR && wow_control_draw_current &&
            dc == wow_control_draw_current->gray_dc && GetObjectType(object) == OBJ_BITMAP)
        wow_control_draw_current->owned_gray_bitmap = (HBITMAP)object;
    SetLastError(error);
    return previous;
}
