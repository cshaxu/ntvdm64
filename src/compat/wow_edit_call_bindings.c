#include <windows.h>
#include "immutable_binding.h"
#include "wow_draw_text.h"
#include <winternl.h>
#include "wow_edit_call_bindings.h"
#include "wow_native_controls.h"
#include "wow_user_task_lifecycle.h"
#include "wow_control_extent_bindings.h"

static wow_control_fnid_provider fnid_provider;

BOOL WINAPI wow_control_fnid_bind(wow_control_fnid_provider provider)
{
    return compat_bind_once((PVOID volatile *)&fnid_provider, (PVOID)provider);
}

BOOL WINAPI wow_control_set_fnid(HWND window, WORD fnid)
{
    if (!fnid_provider) RaiseFailFastException(NULL, NULL, 0);
    return fnid_provider(window, fnid);
}


static wow_control_extent_provider extent_provider;

BOOL WINAPI wow_control_extent_bind(wow_control_extent_provider provider)
{
    return compat_bind_once((PVOID volatile *)&extent_provider, (PVOID)provider);
}

DWORD WINAPI wow_edit_control_extent(WORD fnid)
{
    DWORD extent;
    /* Original EDIT passes the literal FNID_EDIT. Retain the registered
     * size rather than deriving it from the current window or PED layout. */
    if (!extent_provider) RaiseFailFastException(NULL, NULL, 0);
    if (!extent_provider(fnid, &extent))
        wow_user_native_call_failed("edit-control-extent", ERROR_INVALID_STATE);
    return extent;
}

int WINAPI wow_user_draw_text_ex(HDC dc, LPSTR text, int count, LPRECT rect,
    UINT flags, LPDRAWTEXTPARAMS params)
{
    return wow_draw_text(wow_edit_client_info()->dwExpWinVer, dc, text, count, rect, flags, params);
}

const struct wow_task_client_info *WINAPI wow_edit_client_info(void)
{
    wow_user_runtime_thread *binding = wow_user_runtime_current();
    /* Original usercli.h GetAppVer reads current client state populated by
     * xxxInitTask. It is not GETEXPWINVER(module) or WND.dwExpWinVer. The
     * canonical EDIT entry retains this task across native/guest callouts. */
    if (!binding || !binding->thread || !binding->thread->ptdb ||
            !binding->thread->pClientInfo)
        wow_user_native_call_failed("edit-client-info", ERROR_INVALID_STATE);
    return binding->thread->pClientInfo;
}

BOOL WINAPI wow_edit_FillWindow(HWND brush_window, HWND paint_window,
    HDC dc, HBRUSH brush)
{
    DWORD error = GetLastError();
    wow_user_native_call call;
    BOOL result = FALSE, restored = FALSE;
    /* Original client FillWindow rejects null DC before its server call.
     * The EDIT consumer already carries native GDI handles, not guest IDs. */
    if (!dc) return FALSE;
    /* Original xxxFillWindow falls back to paint_window when brush_window
     * is absent; the potential CTLCOLOR receiver owns the native callout. */
    if (!wow_user_native_call_begin(&call, brush_window ? brush_window : paint_window))
        return FALSE;
    __try {
        SetLastError(error);
        result = wow_edit_native_NtUserFillWindow(brush_window, paint_window, dc, brush);
    } __finally {
        error = GetLastError();
        restored = wow_user_native_call_end(&call);
        if (restored) SetLastError(error);
    }
    return restored ? result : FALSE;
}
