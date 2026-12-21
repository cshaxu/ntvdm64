/* Project-added frontend control RPC exchanges extracted from the standalone
 * BaseClient adapter. Decisions and per-process resource owners stay local. */
#include "frontend_control.h"
#include "common/rpc/call.h"
#include "common/protocol/frontend_lifecycle.h"

DWORD common_rpc_start_frontend(const common_rpc_connection *state,uint64_t window,BOOL borrowed,
    HANDLE *root,HANDLE *capability,HANDLE *restored)
{
    DWORD error;
    if(!root || !capability || !restored)return ERROR_INVALID_PARAMETER;
    *root=*capability=*restored=NULL;
    if(!common_rpc_connected(state))return ERROR_INVALID_STATE;
    COMMON_RPC_ASYNC(error,Client_StartFrontend,COMMON_RPC_PEER(state),
        (LONGLONG)window,borrowed!=FALSE,root,capability,restored);
    if(error){
        common_rpc_discard(root);
        common_rpc_discard(capability);
        common_rpc_discard(restored);
    }
    return error;
}

DWORD common_rpc_wait_frontend_console_restored(const common_rpc_connection *state)
{
    DWORD error;
    if(!common_rpc_connected(state))return ERROR_INVALID_STATE;
    COMMON_RPC_ASYNC(error,Client_WaitFrontendConsoleRestored,COMMON_RPC_PEER(state));
    return error;
}
