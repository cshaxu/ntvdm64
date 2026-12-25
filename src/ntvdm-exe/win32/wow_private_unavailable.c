#include <windows.h>
#include "nt.h"
#include "wow_hard_error_dialog.h"
#include "compat/include/mvdm_softpc_termination.h"
#include "ntvdm-exe/session/session.h"

NTSTATUS WINAPI ntvdm_exe_present_hard_error(NTSTATUS code, ULONG count, ULONG mask,
    PULONG_PTR args, ULONG options, PULONG reply)
{
    if (session_thread_current()) {
        int handled;
        NTSTATUS result = ntvdm_exe_mvdm_wow_hard_error_present(code, count, mask, args, options, reply, &handled);
        if (handled) return result;
    }
    mvdm_softpc_terminate_current_session(0, ERROR_CALL_NOT_IMPLEMENTED);
    SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
    return (NTSTATUS)0xc0000002L;
}
