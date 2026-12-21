#include "dos_observation.h"
#include "common/rpc/call.h"
#include "common/protocol/version.h"
#include <string.h>
DWORD common_rpc_observe_dos_event(const common_rpc_connection *state,
    const common_dos_observation *fact,BOOL gap,HANDLE stop)
{
    DOS_OBSERVATION_FACT copied;
    DWORD error;
    static unsigned char application[APP_VERSION_BYTES]=APP_VERSION;
    typedef char fact_abi[sizeof(copied)==sizeof(*fact)?1:-1];
    if(!common_rpc_connected(state) || !fact || !stop)
        return ERROR_INVALID_PARAMETER;
    if(WaitForSingleObject(stop,0)==WAIT_OBJECT_0)return ERROR_OPERATION_ABORTED;
    memcpy(&copied,fact,sizeof(copied));
    COMMON_RPC_ASYNC_WAIT(error,stop,INFINITE,Client_ObserveDosEventAsync,COMMON_RPC_PEER(state),
        APP_PROTOCOL_VERSION,application,&copied,gap ? 1u : 0u);
    return error;
}
