#pragma once
#include <windows.h>
#include <rpc.h>
DWORD common_rpc_classify_interface(RPC_BINDING_HANDLE,const RPC_IF_ID *,ULONGLONG deadline);
