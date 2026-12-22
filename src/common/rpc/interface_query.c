#include "interface_query.h"
#include "common/rpc/call.h"
#include "rpc_management.h"

DWORD common_rpc_classify_interface(RPC_BINDING_HANDLE binding,const RPC_IF_ID *wanted,ULONGLONG deadline)
{
    if(!binding || !wanted)return ERROR_INVALID_PARAMETER;
    if(!common_rpc_remaining_ms(deadline))return ERROR_TIMEOUT;
    RPC_ASYNC_STATE call;
    DWORD error=common_rpc_begin_async(&call);
    if(error)return error;
    management_if_vector list=NULL;
    DWORD result=ERROR_INVALID_STATE;
    COMMON_RPC_TRY(error,management_inquire_interfaces(&call,binding,&list,&result));
    error=common_rpc_finish_async(&call,error,NULL,common_rpc_remaining_ms(deadline),NULL);
    if(!error)error=result;
    if(!list)return error ? error : ERROR_INVALID_DATA;
    /* A cancelled call can still deliver the generated output graph. */
    result=RPC_S_SERVER_UNAVAILABLE;
    for(ULONG i=0;i<list->Count;i++) {
        management_if_id *id=list->IfId[i];
        if(result==RPC_S_SERVER_UNAVAILABLE) {
            if(!id)result=ERROR_INVALID_DATA;
            else if(IsEqualGUID(&id->Uuid,&wanted->Uuid) &&
                (id->VersMajor!=wanted->VersMajor || id->VersMinor!=wanted->VersMinor))
                result=ERROR_REVISION_MISMATCH;
        }
        MIDL_user_free(id);
    }
    MIDL_user_free(list);
    return error ? error : result;
}
