/* Private composition seam, never a wire declaration or copied resource. */
#ifndef OPENNT_BASE_RPC_CLIENT_INTERNAL_H
#define OPENNT_BASE_RPC_CLIENT_INTERNAL_H
#include "common/rpc/connection.h"
#include "common/rpc/call.h"
#include "base_rpc_client.h"

/* Preserve the disconnect status on either side of the wire call. */
#define BASE_CALL(status,stub,...) do { \
    common_rpc_connection call_peer=OpenNtBaseClientControlConnection(NULL); \
    (status)=OpenNtBaseClientFailure(0); \
    if (!(status) && !common_rpc_connected(&call_peer)) (status)=ERROR_INVALID_STATE; \
    if (!(status)) { \
        COMMON_RPC_ASYNC(status,stub,COMMON_RPC_PEER(&call_peer),__VA_ARGS__); \
        (status)=OpenNtBaseClientFailure(status); \
    } \
} while (0)
/* One statically linked execution extension per client. The callback only
 * releases its local state during core disconnect, after RPCs have stopped.
 * It cannot reconnect or replace connection authority. */
void OpenNtBaseClientOnDisconnect(void (*cleanup)(void));
/* Borrowed process identity and optional server wait handle; no ownership
 * transfer and no role/instance state is stored by this accessor. */
common_rpc_connection OpenNtBaseClientControlConnection(HANDLE *server);
/* Release the local management binding on original WOW ExitVDM. */
void OpenNtBaseClientForgetWowTask(ULONG task);
#endif
