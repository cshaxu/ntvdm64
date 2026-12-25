#include "interface_query_interface.h"
#include "call_interface.h"
#include "rpc_management.h"

DWORD common_rpc_classify_interface(RPC_BINDING_HANDLE binding,const RPC_IF_ID *wanted,ULONGLONG deadline)
{
    management_if_vector list=NULL;
    DWORD status,reply=RPC_S_NO_INTERFACES;
    if(!lib_win32_rpc_remaining_ms(deadline))return ERROR_TIMEOUT;
    COMMON_RPC_EXCHANGE(status,NULL,NULL,lib_win32_rpc_remaining_ms(deadline),
        management_inquire_interfaces,binding,&list,&reply);
    if(!status)status=reply;
    if(list) {
        BOOL match=FALSE,different=FALSE;
        for(ULONG n=0;n<list->Count;n++) {
            management_if_id *item=list->IfId[n];
            if(item && IsEqualGUID(&item->Uuid,&wanted->Uuid)) {
                if(item->VersMajor==wanted->VersMajor && item->VersMinor==wanted->VersMinor)match=TRUE;
                else different=TRUE;
            }
            MIDL_user_free(item);
        }
        MIDL_user_free(list);
        if(!status && different && !match)return ERROR_REVISION_MISMATCH;
    }
    return status ? status : RPC_S_SERVER_UNAVAILABLE;
}
