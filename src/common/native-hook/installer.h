#pragma once
#include "common/native-hook/context.h"
EXTERN_C DWORD nthook_launcher_target(HANDLE, const nthook_context *, BOOL *);
EXTERN_C DWORD nthook_helper_apply(HANDLE, const void *, DWORD, PCWSTR, void *);
/* Creator retains both handles and must abort a failed suspended launch. */
EXTERN_C DWORD nthook_install(HANDLE, const nthook_context *, DWORD mode);
EXTERN_C DWORD nthook_abort_child(PROCESS_INFORMATION *, DWORD startup_error);
