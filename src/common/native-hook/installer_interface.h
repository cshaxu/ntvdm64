#pragma once
#include "common/native-hook/context_interface.h"
EXTERN_C DWORD common_native_hook_launcher_target(HANDLE, const common_native_hook_context *, BOOL *);
EXTERN_C DWORD common_native_hook_helper_apply(HANDLE, const void *, DWORD, PCWSTR, void *);
/* Creator retains both handles and must abort a failed suspended launch. */
EXTERN_C DWORD common_native_hook_install(HANDLE, const common_native_hook_context *, DWORD mode);
