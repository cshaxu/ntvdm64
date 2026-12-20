#include <windows.h>
#include "wow_user_registration_state.h"
#include "wow_dialog_creation_binding.h"
#include "wow_dialog_flags.h"
#include "wow_user_task_lifecycle.h"
#include "wow_user_borrow_scope.h"

/* Without DS_LOCALEDIT the edits share a separate Win16 segment. */
HANDLE WINAPI wow_dialog_allocate_ds(void)
{
    return (HANDLE)wow_user_registered_lifecycle()->callbacks.allocate16(GHND | GMEM_SHARE, 256);
}

VOID WINAPI wow_dialog_release_ds(HANDLE segment)
{
    if (segment) wow_user_registered_lifecycle()->callbacks.free16(LOWORD(HandleToUlong(segment)));
}

VOID WINAPI wow_dialog_announce(HWND window)
{
    wow_user_registered_lifecycle()->callbacks.announce_dialog(window);
}

/* The guest owns the converted template until the native call returns.
 * Modal and modeless entry use the same WOW task and window leases. */
static INT_PTR create_dialog(wow_dialog_request *request)
{
    DWORD error = GetLastError();
    wow_user_runtime_thread *runtime = wow_user_runtime_current();
    wow_task_callback_scope task;
    wow_user_borrow_scope borrow;
    INT_PTR result = request->modal ? -1 : 0;
    if (!request->resource || (request->flags & ~(SCDLG_CLIENT | SCDLG_ANSI |
            SCDLG_NOREVALIDATE | SCDLG_16BIT))) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return result;
    }
    if (!runtime || !runtime->thread || !runtime->thread->ppi ||
            !runtime->thread->ppi->objects ||
            (runtime->thread->TIF_flags & WOW_TASK_TIF_INCLEANUP)) {
        SetLastError(ERROR_INVALID_STATE);
        return result;
    }
    if (!wow_task_callback_enter(&task)) return result;
    __try {
        if (!wow_user_borrow_enter(&borrow)) __leave;
        __try {
            SetLastError(error);
            result = wow_window_create_dialog(request);
        } __finally {
            error = GetLastError();
            wow_user_borrow_leave_required(&borrow);
            SetLastError(error);
        }
    } __finally {
        error = GetLastError();
        (void)wow_task_callback_leave(&task);
        SetLastError(error);
    }
    return result;
}

HWND WINAPI wow_user_server_create_dialog(HANDLE module,
    LPDLGTEMPLATE resource, DWORD bytes, HWND owner, DLGPROC procedure,
    LONG parameter, UINT flags)
{
    wow_dialog_request request = {module, resource, owner, procedure, parameter, flags, FALSE};
    if (bytes < sizeof(*resource)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return NULL;
    }
    return (HWND)create_dialog(&request);
}

int WINAPI wow_user_dialog_box_indirect_param(HINSTANCE module,
    LPCDLGTEMPLATEW resource, HWND owner, DLGPROC procedure, LPARAM parameter, UINT flags)
{
    wow_dialog_request request = {module, resource, owner, procedure, parameter, flags, TRUE};
    return (int)create_dialog(&request);
}
