#pragma once
#include <windows.h>
#include <rpc.h>
#include "service.h"

typedef struct common_rpc_connection {
    RPC_BINDING_HANDLE binding;
    VDM_CONNECTION connection;
    HANDLE process;
    DWORD generation;
} common_rpc_connection;
#define COMMON_RPC_PEER(c) (c)->binding,(c)->connection,(c)->process,(c)->generation
static __inline BOOL common_rpc_connected(const common_rpc_connection *c)
{ return c && c->binding && c->process && c->connection; }
static __inline void common_rpc_discard(HANDLE *slot)
{
    if(slot && *slot) {
        CloseHandle(*slot);
        *slot=NULL;
    }
}
