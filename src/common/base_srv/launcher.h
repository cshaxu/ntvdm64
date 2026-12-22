#pragma once
#include "base_rpc_client.h"
#include "common/codec/native_launch.h"

/* One connection, one zero-initialized scope. Finish even on partial admission.
 * Inherited bindings stay borrowed until finish. */
typedef struct { HANDLE capability; DWORD mask; BOOL nested,attached,owned; } LaunchScope;
DWORD launcher_attach(LaunchScope *,BOOL seeded,HANDLE frontend,HANDLE execution,BOOL text,BOOL own);
DWORD launcher_finish(LaunchScope *);
DWORD launcher_wait(HANDLE server,HANDLE receipt);
DWORD launcher_submit(HANDLE, const run16_native_start *,HANDLE *,HANDLE *,DWORD *);
DWORD launcher_native(LaunchScope *,PCWSTR app,PCWSTR cmd,DWORD type,BOOL wait);
DWORD launcher_vdm(LaunchScope *,DWORD binary,PCWSTR app,PCWSTR cmd,PCWSTR directory,DWORD flags,BOOL wait);
