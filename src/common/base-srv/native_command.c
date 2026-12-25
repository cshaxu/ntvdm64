#include "base_rpc_client_internal.h"
#include "common/codec/native_launch_interface.h"
#include <stdlib.h>

DWORD common_base_srv_client_submit_native_request(DWORD op,HANDLE frontend,VDM_NATIVE *start,
    HANDLE *target,HANDLE *receipt,DWORD *request)
{
    DWORD error;
    if(!target || !receipt || !request || op<1 || op>2)return ERROR_INVALID_PARAMETER;
    *target=*receipt=NULL;
    *request=0;
    COMMON_BASE_SRV_WAIT(error,Client_SubmitNativeRequest,op,frontend,start,target,receipt,request);
    if(error)*request=0;
    return common_base_srv_release(error,target,receipt,NULL);
}

DWORD common_base_srv_client_finish_native_request(DWORD request,DWORD *code,DWORD *completed)
{
    DWORD error,transport;
    if(!request || !code || !completed)return ERROR_INVALID_PARAMETER;
    *code=*completed=0;
    COMMON_BASE_SRV_FINISH(error,transport,Client_FinishNativeRequest,request,code,completed);
    /* A completed target can also report a final I/O error. */
    if(transport || *completed>1){
        *code=*completed=0;
        if(!transport)return ERROR_INVALID_DATA;
    }
    return error;
}

DWORD common_base_srv_client_get_next_native_command(VDM_NATIVE *start,HANDLE *sender,HANDLE *execution,
    HANDLE *frontend,DWORD *request,DWORD *generation)
{
    if(!start || !sender || !execution || !frontend || !request || !generation)return ERROR_INVALID_PARAMETER;
    *sender=*execution=*frontend=NULL;
    ZeroMemory(start,sizeof(*start));
    common_rpc_connection peer=common_base_srv_client_control_connection(NULL);
    DWORD error=common_base_srv_client_failure(0);
    if(!error && !common_rpc_connected(&peer))error=ERROR_INVALID_STATE;
    if(!error){
        COMMON_RPC_TRY(error,error=Client_GetNextNativeCommand(COMMON_RPC_PEER(&peer),
            start,sender,execution,frontend,request,generation));
        error=common_base_srv_client_failure(error);
    }
    if(error){
        for(unsigned i=0;i<ARRAYSIZE(start->fields);i++)free(start->fields[i].data);
        ZeroMemory(start,sizeof(*start));
        *request=*generation=0;
    }
    return common_base_srv_release(error,sender,execution,frontend);
}

DWORD common_base_srv_client_native_startup_result(DWORD generation,DWORD request,DWORD status,HANDLE target,HANDLE receipt)
{ COMMON_BASE_SRV_RETURN(Client_NativeStartupResult,generation,request,status,target,receipt); }

DWORD common_base_srv_client_complete_native_request(DWORD request,DWORD code,DWORD error,DWORD flags)
{ COMMON_BASE_SRV_RETURN(Client_CompleteWorkerChannel,request,code,error,flags); }
