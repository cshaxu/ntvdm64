#ifndef BROKER_RPC_SECURITY_H
#define BROKER_RPC_SECURITY_H
#include "common/base-srv/scope_interface.h"
#ifdef __cplusplus
extern "C" {
#endif
RPC_STATUS broker_rpc_authorize(const common_base_srv_broker_rpc_scope *scope, RPC_BINDING_HANDLE binding);
RPC_STATUS broker_rpc_peer_process(const common_base_srv_broker_rpc_scope *, RPC_BINDING_HANDLE, HANDLE, DWORD *);
#ifdef __cplusplus
}
#endif
#endif
