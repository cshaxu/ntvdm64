#pragma once
#include <windows.h>
#include <rpc.h>
RPC_STATUS win32_rpc_local_peer_process(RPC_BINDING_HANDLE binding,HANDLE process,DWORD *pid);
