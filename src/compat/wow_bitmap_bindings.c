#include "wow_bitmap_bindings.h"

__declspec(thread) wow_bitmap_context *wow_bitmap_current;
static wow_bitmap_load_provider load_bitmap;

BOOL WINAPI wow_bitmap_bind_provider(wow_bitmap_load_provider provider)
{
    if (!provider || (load_bitmap && load_bitmap != provider)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    load_bitmap = provider;
    return TRUE;
}

BOOL WINAPI wow_bitmap_bindings_enter(wow_bitmap_context *context)
{
    HDC screen;
    if (!context) return FALSE;
    ZeroMemory(context, sizeof(*context));
    screen = GetDC(NULL);
    if (!screen) return FALSE;
    context->server.Planes = (BYTE)GetDeviceCaps(screen, PLANES);
    context->server.BitsPixel = (BYTE)GetDeviceCaps(screen, BITSPIXEL);
    context->dc = CreateCompatibleDC(screen);
    ReleaseDC(NULL, screen);
    if (!context->dc) return FALSE;
    context->previous = wow_bitmap_current;
    wow_bitmap_current = context;
    return TRUE;
}

void WINAPI wow_bitmap_bindings_leave(wow_bitmap_context *context)
{
    assert(context && wow_bitmap_current == context);
    DeleteDC(context->dc);
    wow_bitmap_current = context->previous;
    ZeroMemory(context, sizeof(*context));
}

HBITMAP WINAPI wow_bitmap_load(HINSTANCE module, LPCSTR name,
    LPBYTE resource, DWORD resource_size)
{
    wow_bitmap_context context;
    HBITMAP result;
    if (!load_bitmap) RaiseFailFastException(NULL, NULL, 0);
    if (!resource) return load_bitmap(module, name, NULL, resource_size);
    if (!wow_bitmap_bindings_enter(&context)) return NULL;
    __try {
        result = load_bitmap(module, name, resource, resource_size);
    } __finally {
        wow_bitmap_bindings_leave(&context);
    }
    return result;
}
