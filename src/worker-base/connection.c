#include "connection.h"
#include "common/base-srv/base_rpc_client_interface.h"
#include "common/protocol/frontend_protocol_interface.h"
DWORD worker_base_io_open(HANDLE *pipe,HANDLE *peer,HANDLE *ready,DWORD *generation) {
    DWORD error;
    if(!pipe || !peer || !ready || !generation || *pipe || *peer || *ready)return ERROR_INVALID_PARAMETER;
    error=common_base_srv_client_worker_io_transition(COMMON_PROTOCOL_WORKER_IO_ACQUIRE);
    return error ? error : common_base_srv_client_wait_frontend(pipe,peer,generation,ready);
}
DWORD worker_base_io_close(HANDLE *pipe,HANDLE *peer,HANDLE *ready) {
    DWORD error;
    if(!pipe || !peer || !ready || !*pipe)return ERROR_INVALID_PARAMETER;
    error=common_base_srv_client_worker_io_transition(COMMON_PROTOCOL_WORKER_IO_RELEASE_BEGIN);
    if(error)return error;
    CloseHandle(*pipe);
    if(*peer)CloseHandle(*peer);
    if(*ready)CloseHandle(*ready);
    *pipe=*peer=*ready=NULL;
    return common_base_srv_client_worker_io_transition(COMMON_PROTOCOL_WORKER_IO_RELEASED);
}
