#include <windows.h>
#include "immutable_binding.h"
#include <winternl.h>
#include "wow_edit_entry_bindings.h"
#include "wow_window_access_provider.h"
#include "wow_edit_native_bindings.h"
#include "wow_control_brushes.h"
#include "wow_edit_lookaside_provider.h"
#include "wow_registration_provider.h"
#include "wow_user_task_lifecycle.h"
#include "wow_user_borrow_scope.h"
#include "wow_task_profile_bindings.h"
#include "wow_default_message_bindings.h"
#include "wow_default_window_bindings.h"

__declspec(thread) wow_edit_context *wow_edit_current;

static BOOL capture_context(wow_edit_context *context, BOOL drawing_only)
{
    DWORD error = GetLastError();
    wow_edit_context value = {0};
    HDC dc;
    HGDIOBJ previous;
    BOOL measured = FALSE;
    int planes, bits;
    if (!context) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    /* Original clinit.c initializes rcScreen from a DISPLAY IC, not work
     * area or SM_CXSCREEN. Both combo placement and dialog clipping consume
     * this one scoped input; keep its coordinate contract unchanged. */
    dc = CreateICW(L"DISPLAY", NULL, NULL, NULL);
    if (!dc) return FALSE;
    value.screen_rect.right = GetDeviceCaps(dc, DESKTOPHORZRES);
    value.screen_rect.bottom = GetDeviceCaps(dc, DESKTOPVERTRES);
    planes = GetDeviceCaps(dc, PLANES);
    bits = GetDeviceCaps(dc, BITSPIXEL);
    DeleteDC(dc);
    if (value.screen_rect.right <= 0 || value.screen_rect.bottom <= 0 ||
            planes <= 0 || bits <= 0 || (UINT)planes > MAXDWORD / (UINT)bits) {
        SetLastError(ERROR_INVALID_DATA); return FALSE;
    }
    value.screen.BitCount = (UINT)planes * (UINT)bits;
    /* Dialog drawing callees consume display/font/class
     * inputs, not EDIT overlap or list/combo timing/animation preferences.
     * Each reentrant control entry captures its own required inputs. */
    if (!drawing_only) {
        if (!SystemParametersInfoW(SPI_GETWHEELSCROLLLINES, 0,
                &value.ucWheelScrollLines, 0)) return FALSE;
        value.dtScroll = GetDoubleClickTime() * 4 / 5;
        if (!SystemParametersInfoW(SPI_GETCARETWIDTH, 0, &value.uCaretWidth, 0)) return FALSE;
        value.wMaxLeftOverlapChars = (int)wow_profile_int(4, L"LeftOverlapChars", 3);
        value.wMaxRightOverlapChars = (int)wow_profile_int(4, L"RightOverlapChars", 3);
    }
    /* Original init.c measures SYSTEM_FONT on its bits DC through
     * GetCharDimensions. Reuse the audited GDI implementation, including
     * its average-width rounding, not tmAveCharWidth or dialog base units. */
    dc = CreateCompatibleDC(NULL);
    if (!dc) return FALSE;
    previous = SelectObject(dc, GetStockObject(SYSTEM_FONT));
    if (previous && previous != HGDI_ERROR) {
        value.cxSysFontChar = wow_edit_native_GdiGetCharDimensions(dc,
            &value.tmSysFont, &value.cySysFontChar);
        measured = value.cxSysFontChar > 0 && value.cySysFontChar > 0;
        SelectObject(dc, previous);
    }
    DeleteDC(dc);
    if (!measured) { SetLastError(ERROR_INVALID_DATA); return FALSE; }
    *context = value;
    SetLastError(error);
    return TRUE;
}

BOOL WINAPI wow_edit_capture_context(wow_edit_context *context)
{
    return capture_context(context, FALSE);
}

BOOL WINAPI wow_control_capture_drawing_context(wow_edit_context *context)
{
    return capture_context(context, TRUE);
}

MONITORINFO *WINAPI wow_control_monitor(HWND window, DWORD flags)
{
    DWORD error = GetLastError();
    MONITORINFO value = { sizeof(value) };
    HMONITOR monitor = MonitorFromWindow(window, flags);
    if (!wow_edit_current || !monitor || !GetMonitorInfoW(monitor, &value))
        wow_user_native_call_failed("control-monitor", GetLastError());
    wow_edit_current->monitor = value;
    SetLastError(error);
    return &wow_edit_current->monitor;
}

/* ADAPTER-WOW-058: original EDIT/combo/list entries, with the original /Gz ABI.
 * The editor's private A/W branch may call these while this outer entry
 * retains its scopes. External canonical dispatch uses the wrappers below.
 * The complete original control consumer/lifetime group must be linked. */
static const wow_control_entry_provider *control_provider;
BOOL WINAPI wow_control_entry_bind(const wow_control_entry_provider *provider)
{
    return compat_bind_once((PVOID volatile *)&control_provider, provider);
}
const wow_control_entry_provider *WINAPI wow_control_original_provider(void)
{
    if (!control_provider) RaiseFailFastException(NULL, NULL, 0);
    return control_provider;
}
C_ASSERT(sizeof(LPARAM) == sizeof(LONG));

/* Original public/internal/windows/inc/winuserp.h message, not a native
 * application message or a substitute for WM_NCDESTROY. */
#define WOW_EDIT_WM_FINALDESTROY 0x0070


static LRESULT edit_entry(HWND window, UINT message, WPARAM wp, LPARAM lp,
    WNDPROC procedure, BOOL finalize)
{
    DWORD entry_error = GetLastError();
    wow_user_runtime_thread *runtime = wow_user_runtime_current();
    wow_window_words_binding *words;
    struct tagWND *state;
    wow_cleanup_window *owner;
    wow_task_callback_scope task_scope;
    wow_user_borrow_scope borrow_scope;
    wow_edit_context context, *previous_context = wow_edit_current;
    BOOL cleanup;
    BOOL needs_context = !finalize && message != WM_NCDESTROY &&
        message != WOW_EDIT_WM_FINALDESTROY;
    LRESULT result = 0;

    /* Original Local*16 callbacks need the calling WOW context even though
     * this WNDPROC is native code. Do not create/rebind a task from the HWND. */
    if (!runtime || !runtime->thread || !runtime->thread->ptdb ||
            !runtime->thread->pClientInfo) {
        SetLastError(ERROR_INVALID_STATE);
        return 0;
    }
    if (!wow_registration_provider_current()->edit_callbacks_ready() ||
            !wow_edit_lookaside_ready() || !wow_edit_drawing_ready() ||
            !wow_default_messages_ready()) return 0;
    /* Final destruction reads no system metrics. Never make release of an
     * existing PED depend on acquiring a fresh font DC or profile snapshot. */
    if (needs_context) {
        wow_user_task_lifecycle *lifecycle = runtime->runtime ? runtime->runtime->lifecycle : NULL;

        if (!lifecycle || !lifecycle->initialized ||
                runtime->thread->ppi != &lifecycle->process) {
            SetLastError(ERROR_INVALID_STATE);
            return 0;
        }
        if (!wow_edit_capture_context(&context)) return 0;
    }
    words = wow_window_words_acquire(window);
    if (!words) return 0;
    /* ADAPTER-WOW-076: saved control procedures may be called with HWND32's
     * short carrier. Retain native validation, then publish the binding's
     * full WND identity to the strict graph/callback owners. */
    state = wow_window_words_client_state_value(words);
    if (state) window = wow_window_access_current()->window_handle(state);
    owner = wow_window_words_cleanup_value(words);
    cleanup = (runtime->thread->TIF_flags & WOW_TASK_TIF_INCLEANUP) != 0;
    if (!owner || (cleanup && (owner->thread != runtime->thread ||
            (message != WM_NCDESTROY && message != WOW_EDIT_WM_FINALDESTROY)))) {
        wow_window_words_release(words);
        SetLastError(ERROR_INVALID_STATE);
        return 0;
    }
    if (!(cleanup ? wow_task_resource_cleanup_enter(&task_scope) :
            wow_task_callback_enter(&task_scope))) {
        DWORD error = GetLastError();
        wow_window_words_release(words);
        SetLastError(error);
        return 0;
    }
    if (!wow_user_borrow_enter(&borrow_scope)) {
        DWORD error = GetLastError();
        wow_window_words_release(words);
        (void)wow_task_callback_leave(&task_scope);
        SetLastError(error);
        return 0;
    }
    __try {
        if (needs_context) {
            wow_edit_current = &context;
        }
        SetLastError(entry_error);
        if (finalize) result = wow_control_original_provider()->finalize(window);
        else if (wow_window_client_ensure_state(window)) {
            if (wow_window_client_prepare_graph(window) &&
                    wow_user_borrow_set_callback(window)) {
                SetLastError(entry_error);
                result = procedure(window, message, wp, lp);
            }
        }
    } __finally {
        DWORD error = GetLastError();
        wow_edit_current = previous_context;
        /* Release this entry's reference while its scopes are still live.
         * This is NOT terminal cleanup: the outer destruction owner must
         * complete original EDIT finalization before removing HWND identity.
         * A nested destroy may already have consumed that terminal owner. */
        wow_window_words_release(words);
        wow_user_borrow_leave_required(&borrow_scope);
        (void)wow_task_callback_leave(&task_scope);
        SetLastError(error);
    }
    return result;
}

LRESULT CALLBACK wow_edit_window_procA(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    return edit_entry(window, message, wp, lp, wow_control_original_provider()->edit_a, FALSE);
}

LRESULT CALLBACK wow_edit_window_procW(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    return edit_entry(window, message, wp, lp, wow_control_original_provider()->edit_w, FALSE);
}

BOOL WINAPI wow_control_finalize_bound(HWND window)
{
    return (BOOL)edit_entry(window, WOW_EDIT_WM_FINALDESTROY, 0, 0, NULL, TRUE);
}
