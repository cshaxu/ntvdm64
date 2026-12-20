#include "include/wow_native_controls.h"

typedef BOOL (WINAPI *fill_window_fn)(HWND, HWND, HDC, HBRUSH);
static INIT_ONCE exports_once = INIT_ONCE_STATIC_INIT;
static fill_window_fn fill_window;

static BOOL CALLBACK resolve_fill_window(PINIT_ONCE once, PVOID parameter, PVOID *context)
{
    HMODULE user = GetModuleHandleW(L"win32u.dll");
    (void)once; (void)parameter; (void)context;
    if (!user) {
        SetLastError(ERROR_MOD_NOT_FOUND);
        return FALSE;
    }
    fill_window = (fill_window_fn)GetProcAddress(user, "NtUserFillWindow");
    return TRUE;
}

static BOOL fill_window_ready(void)
{
    DWORD error = GetLastError();
    if (!InitOnceExecuteOnce(&exports_once, resolve_fill_window, NULL, NULL)) return FALSE;
    if (!fill_window) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return FALSE;
    }
    SetLastError(error);
    return TRUE;
}

BOOL WINAPI wow_edit_native_NtUserFillWindow(HWND brush_window, HWND paint_window,
    HDC dc, HBRUSH brush)
{
    return fill_window_ready() && fill_window(brush_window, paint_window, dc, brush);
}

/* DIVERGENCE(ADAPTER-WIN32-056): OpenNT's GdiCleanCacheDC validates a private
 * local-DC tag, then returns TRUE without mutating the DC; its own source
 * calls out that a server-side cleanup would be preferable.  WOW calls it
 * only before the existing public GdiFlush.  Modern public HDCs do not expose
 * that private tag, so preserve the reached successful no-state direction. */
BOOL GdiCleanCacheDC(HDC device_context)
{
    UNREFERENCED_PARAMETER(device_context);
    return TRUE;
}
