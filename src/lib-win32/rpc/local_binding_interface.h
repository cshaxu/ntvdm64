#pragma once
#include <windows.h>
#include <rpc.h>
#ifdef __cplusplus
extern "C"
#endif
RPC_STATUS lib_win32_rpc_bind_local(PCWSTR endpoint,RPC_BINDING_HANDLE *out_binding);
