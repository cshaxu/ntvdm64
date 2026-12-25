#pragma once
#include "common/base-srv/scope_interface.h"
#include "common/rpc/connection_interface.h"
#include "common/rpc/management_interface.h"
#include "lib-win32/rpc/local_binding_interface.h"

/* The owner supplies zeroed storage and chooses how long to reuse it. */
static __inline DWORD common_base_srv_management_open(common_rpc_management *c)
{
    common_base_srv_broker_rpc_scope scope;
    if(!common_base_srv_broker_rpc_capture_scope(&scope))return GetLastError();
    DWORD error=lib_win32_rpc_bind_local(scope.endpoint,&c->binding);
    if(error)return error;
    c->process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,GetCurrentProcessId());
    if(c->process)return 0;
    error=GetLastError();
    RpcBindingFree(&c->binding);
    return error;
}
static __inline void common_base_srv_management_close(common_rpc_management *c)
{
    if(c->binding)RpcBindingFree(&c->binding);
    lib_win32_handle_discard(&c->process);
}
