#include "wow_button_resources.h"

wow_button_atlas wow_button_glyphs;
#define ATLAS_WIDTH wow_button_glyphs.size
#define ATLAS_HEIGHT (ATLAS_WIDTH * (int)ARRAYSIZE(wow_button_glyphs.rows))

static BOOL render(HDC dc, const RECT *region)
{
    int i;
    for (i = 0; i < (int)ARRAYSIZE(wow_button_glyphs.rows); ++i) {
        RECT rect = {0, i * ATLAS_WIDTH, ATLAS_WIDTH, (i + 1) * ATLAS_WIDTH};
        if (!wow_button_glyphs.rows[i].type) continue;
        if (region && (rect.bottom <= region->top || rect.top >= region->bottom))
            continue;
        if (!DrawFrameControl(dc, &rect, wow_button_glyphs.rows[i].type,
                wow_button_glyphs.rows[i].state)) return FALSE;
    }
    return TRUE;
}

BOOL WINAPI wow_button_resources_initialize(wow_button_resources *resources)
{
    if (!resources) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    if (!wow_button_glyphs.images) { SetLastError(ERROR_INVALID_STATE); return FALSE; }
    if (resources->dc || resources->bitmap || resources->previous_bitmap) {
        SetLastError(ERROR_ALREADY_EXISTS); return FALSE;
    }
    resources->bm = wow_button_glyphs.images;
    return TRUE;
}

void WINAPI wow_button_resources_release(wow_button_resources *resources)
{
    DWORD error = GetLastError();
    if (resources) {
        if (resources->dc) {
            if (resources->previous_bitmap)
                SelectObject(resources->dc, resources->previous_bitmap);
            DeleteDC(resources->dc);
        }
        if (resources->bitmap) DeleteObject(resources->bitmap);
        resources->dc = NULL;
        resources->bitmap = NULL;
        resources->previous_bitmap = NULL;
        resources->complete = FALSE;
    }
    SetLastError(error);
}

static BOOL prepare_resources(wow_button_resources *resources, const RECT *region)
{
    wow_button_resources pending = {0};
    DWORD error = GetLastError();
    HDC screen = NULL;
    if (!wow_button_glyphs.images || !resources || resources->bm != wow_button_glyphs.images) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    if (resources->dc && resources->bitmap && resources->previous_bitmap) {
        if (resources->complete) return TRUE;
        if (!render(resources->dc, region)) return FALSE;
        resources->complete = region == NULL;
        SetLastError(error);
        return TRUE;
    }
    if (resources->dc || resources->bitmap || resources->previous_bitmap) {
        SetLastError(ERROR_INVALID_STATE); return FALSE;
    }
    __try {
        screen = GetDC(NULL);
        if (!screen) return FALSE;
        pending.dc = CreateCompatibleDC(screen);
        if (pending.dc)
            pending.bitmap = CreateCompatibleBitmap(screen, ATLAS_WIDTH,
                ATLAS_HEIGHT);
        ReleaseDC(NULL, screen);
        screen = NULL;
        if (!pending.dc || !pending.bitmap) goto failed;
        pending.previous_bitmap = SelectObject(pending.dc, pending.bitmap);
        if (!pending.previous_bitmap || pending.previous_bitmap == HGDI_ERROR) {
            pending.previous_bitmap = NULL;
            goto failed;
        }
        if (!render(pending.dc, region)) goto failed;
        resources->complete = region == NULL;
        resources->dc = pending.dc;
        resources->bitmap = pending.bitmap;
        resources->previous_bitmap = pending.previous_bitmap;
        pending.dc = NULL;
        pending.bitmap = NULL;
        pending.previous_bitmap = NULL;
        SetLastError(error);
        return TRUE;
    failed:
        SetLastError(ERROR_GEN_FAILURE);
        return FALSE;
    } __finally {
        DWORD cleanup_error = GetLastError();
        if (screen) ReleaseDC(NULL, screen);
        wow_button_resources_release(&pending);
        SetLastError(cleanup_error);
    }
}

BOOL WINAPI wow_button_resources_ready(wow_button_resources *resources)
{
    return prepare_resources(resources, NULL);
}

BOOL WINAPI wow_button_resources_blit(wow_button_resources *resources,
    HDC destination, int x, int y, int width, int height,
    int source_x, int source_y, DWORD operation)
{
    if (!destination || source_x < 0 || source_y < 0 || width <= 0 || height <= 0 ||
            source_x > ATLAS_WIDTH || source_y > ATLAS_HEIGHT ||
            width > ATLAS_WIDTH - source_x ||
            height > ATLAS_HEIGHT - source_y ||
            (operation != SRCCOPY && operation != SRCAND && operation != SRCINVERT)) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    {
        RECT region = {source_x, source_y, source_x + width, source_y + height};
        if (!prepare_resources(resources, &region)) return FALSE;
    }
    return BitBlt(destination, x, y, width, height,
        resources->dc, source_x, source_y, operation);
}
