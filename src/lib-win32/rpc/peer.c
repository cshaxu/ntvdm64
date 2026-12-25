#include "peer_interface.h"
#include <rpcasync.h>

RPC_STATUS lib_win32_rpc_local_peer_process(RPC_BINDING_HANDLE binding,HANDLE process,DWORD *out_pid)
{
    RPC_CALL_ATTRIBUTES_V2_W caller={0};
    if(!out_pid)return RPC_S_INVALID_ARG;
    *out_pid=0;
    caller.Version=2;
    caller.Flags=RPC_QUERY_IS_CLIENT_LOCAL|RPC_QUERY_CLIENT_PID;
    RPC_STATUS status=RpcServerInqCallAttributesW(binding,&caller);
    if(status)return status;
    DWORD id=GetProcessId(process);
    if(!id || caller.IsClientLocal!=rcclLocal || (ULONG_PTR)caller.ClientPID!=id ||
        WaitForSingleObject(process,0)!=WAIT_TIMEOUT)return RPC_S_ACCESS_DENIED;
    *out_pid=id;
    return RPC_S_OK;
}
