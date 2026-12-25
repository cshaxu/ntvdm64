#pragma once
#include "base_rpc_client_interface.h"
#include "common/codec/native_launch_interface.h"

/* One connection, one zero-initialized scope. Finish even on partial admission.
 * Inherited bindings stay borrowed until finish. */
typedef struct { HANDLE capability; DWORD mask; BOOL nested,attached,owned; } common_base_srv_launch_scope;
DWORD common_base_srv_launcher_attach(common_base_srv_launch_scope *,BOOL seeded,HANDLE frontend,HANDLE execution,BOOL text,BOOL own);
DWORD common_base_srv_launcher_finish(common_base_srv_launch_scope *);
DWORD common_base_srv_launcher_wait(HANDLE server,HANDLE receipt);
DWORD common_base_srv_launcher_submit(HANDLE, const common_codec_run16_native_start *,HANDLE *,HANDLE *,DWORD *);
DWORD common_base_srv_launcher_native(common_base_srv_launch_scope *,PCWSTR app,PCWSTR cmd,DWORD type,BOOL wait);
DWORD common_base_srv_launcher_vdm(common_base_srv_launch_scope *,DWORD binary,PCWSTR app,PCWSTR cmd,PCWSTR directory,DWORD flags,BOOL wait);
