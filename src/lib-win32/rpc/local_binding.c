#include "local_binding_interface.h"

RPC_STATUS lib_win32_rpc_bind_local(PCWSTR endpoint,RPC_BINDING_HANDLE *out_binding)
{
    RPC_WSTR address;
    if(!out_binding)return RPC_S_INVALID_ARG;
    *out_binding=NULL;
    if(!endpoint || !*endpoint)return RPC_S_INVALID_ARG;
    RPC_STATUS status=RpcStringBindingComposeW(NULL,(RPC_WSTR)L"ncalrpc",NULL,
        (RPC_WSTR)endpoint,NULL,&address);
    if(status)return status;
    RPC_BINDING_HANDLE local;
    status=RpcBindingFromStringBindingW(address,&local);
    RpcStringFreeW(&address);
    if(status)return status;
    status=RpcBindingSetAuthInfoW(local,NULL,RPC_C_AUTHN_LEVEL_PKT_PRIVACY,
        RPC_C_AUTHN_WINNT,NULL,RPC_C_AUTHZ_NONE);
    if(status)RpcBindingFree(&local);
    else *out_binding=local;
    return status;
}
