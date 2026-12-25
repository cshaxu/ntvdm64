#pragma once
#include <windows.h>
#include <rpc.h>
RPC_STATUS lib_win32_rpc_local_peer_process(RPC_BINDING_HANDLE binding,HANDLE process,DWORD *out_pid);
