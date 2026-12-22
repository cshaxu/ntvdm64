#pragma once
#include <windows.h>
#include <rpc.h>
#include "service.h"

/* Process-owned context. All synchronous borrowers finish before disconnect. */
typedef struct common_rpc_connection {
    RPC_BINDING_HANDLE binding;
    VDM_CONNECTION connection;
    HANDLE process;
    DWORD generation;
} common_rpc_connection;
#define COMMON_RPC_PEER(p) (p)->binding,(p)->connection,(p)->process,(p)->generation

static __inline BOOL common_rpc_connected(const common_rpc_connection *p)
{ return p && p->binding && p->connection && p->process; }

static __inline void common_rpc_discard(HANDLE *out)
{
    if(*out) CloseHandle(*out);
    *out=NULL;
}
