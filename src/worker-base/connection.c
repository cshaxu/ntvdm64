#include "connection.h"
#include "common/base_srv/base_rpc_client.h"
#include "common/protocol/frontend_protocol.h"

DWORD worker_base_io_open(HANDLE *pipe,HANDLE *peer,HANDLE *ready,DWORD *generation)
{
    DWORD error;
    if(!pipe || !peer || !ready || !generation || *pipe || *peer || *ready)
        return ERROR_INVALID_PARAMETER;
    error=OpenNtBaseClientWorkerIoTransition(WORKER_IO_ACQUIRE);
    if(error)return error;
    /* A failed granted connection is an infrastructure failure. Never claim
     * release acknowledgement without both endpoints actually closing. */
    return OpenNtBaseClientWaitFrontend(pipe,peer,generation,ready);
}
DWORD worker_base_io_close(HANDLE *pipe,HANDLE *peer,HANDLE *ready)
{
    DWORD error;
    if(!pipe || !peer || !ready || !*pipe)return ERROR_INVALID_PARAMETER;
    error=OpenNtBaseClientWorkerIoTransition(WORKER_IO_RELEASE_BEGIN);
    if(error)return error;
    CloseHandle(*pipe);
    if(*peer)CloseHandle(*peer);
    if(*ready)CloseHandle(*ready);
    *pipe=*peer=*ready=NULL;
    return OpenNtBaseClientWorkerIoTransition(WORKER_IO_RELEASED);
}
