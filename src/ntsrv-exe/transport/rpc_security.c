#include "rpc_security.h"
#include "common/base-srv/scope_interface.h"
#include "lib-win32/rpc/peer_interface.h"

RPC_STATUS ntsrv_exe_broker_rpc_authorize(const common_base_srv_broker_rpc_scope *scope,RPC_BINDING_HANDLE binding)
{
    ULONG level,provider;
    if(!scope || !scope->valid ||
        RpcBindingInqAuthClientW(binding,NULL,NULL,&level,&provider,NULL) ||
        provider!=RPC_C_AUTHN_WINNT || level!=RPC_C_AUTHN_LEVEL_PKT_PRIVACY ||
        RpcImpersonateClient(binding))return RPC_S_ACCESS_DENIED;
    common_base_srv_broker_rpc_scope caller;
    BOOL match=common_base_srv_broker_rpc_token_scope(GetCurrentThreadToken(),&caller) &&
        caller.session==scope->session && caller.logon.HighPart==scope->logon.HighPart &&
        caller.logon.LowPart==scope->logon.LowPart;
    if(RpcRevertToSelf())RaiseFailFastException(NULL,NULL,0);
    return match ? RPC_S_OK : RPC_S_ACCESS_DENIED;
}

RPC_STATUS ntsrv_exe_broker_rpc_peer_process(const common_base_srv_broker_rpc_scope *scope,RPC_BINDING_HANDLE binding,
    HANDLE process,DWORD *pid)
{
    *pid=0;
    RPC_STATUS status=ntsrv_exe_broker_rpc_authorize(scope,binding);
    return status ? status : lib_win32_rpc_local_peer_process(binding,process,pid);
}
