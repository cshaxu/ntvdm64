#ifndef COMMON_NATIVE_HOOK_INSTALLER_H
#define COMMON_NATIVE_HOOK_INSTALLER_H
#include "common/native-hook/context.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Borrows a newly created suspended child, never resumes or closes its
 * handles, and may wait for a finite cross-width installer. On failure the
 * caller must abort the uncommitted child instead of resuming it. */
DWORD nthook_helper_apply(HANDLE child,const void *packet,DWORD bytes,PCWSTR dll,void *unused);
DWORD nthook_install(HANDLE child,const nthook_context *context,DWORD mode);
DWORD nthook_launcher_target(HANDLE child,const nthook_context *context,BOOL *launcher);
/* Consume a failed creator's unpublished child. Return the cleanup error
 * (zero only after exit confirmation), clear its handles, and preserve the
 * startup error in LastError. Failed cleanup is also reported to the debugger;
 * closing handles alone does not establish process termination. */
DWORD nthook_abort_child(PROCESS_INFORMATION *child,DWORD startup_error);
#ifdef __cplusplus
}
#endif
#endif
