#ifndef COMMON_RPC_CONNECTION_H
#define COMMON_RPC_CONNECTION_H
#include <windows.h>
#include <rpc.h>
#include "service.h" /* Generated from common/protocol/service.idl. */

/* Borrowed authenticated connection view. The owner keeps all references
 * alive across each call and serializes disconnect against in-flight calls.
 * No registration, execution policy or connection lifetime is owned here. */
typedef struct common_rpc_connection {
    RPC_BINDING_HANDLE binding;
    VDM_CONNECTION connection;
    HANDLE process;
    DWORD generation;
} common_rpc_connection;

static __inline BOOL common_rpc_connected(const common_rpc_connection *state)
{
    return state && state->binding && state->connection && state->process;
}
#define COMMON_RPC_PEER(view) (view)->binding,(view)->connection,(view)->process,(view)->generation

static __inline void common_rpc_discard(HANDLE *output)
{
    if (*output) CloseHandle(*output);
    *output=NULL;
}
#endif
