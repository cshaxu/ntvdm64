/* Query classification uses a supplied management reply. The actual RPC
 * provider, cancellation and late completion run in platform qualification. */
#include "common/rpc/interface_query_interface.h"
#include "common/rpc/call_interface.h"
#include "rpc_management.h"
#include <string.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static DWORD common_rpc_test_transport,common_rpc_test_reply;
static management_if_vector common_rpc_test_list;
static unsigned common_rpc_test_calls,common_rpc_test_allocations;

static DWORD common_rpc_test_exchange(RPC_BINDING_HANDLE binding,management_if_vector *list,DWORD *reply)
{
    assert(binding==NULL);
    ++common_rpc_test_calls;
    *list=common_rpc_test_list;
    *reply=common_rpc_test_reply;
    return common_rpc_test_transport;
}

void __RPC_USER MIDL_user_free(void *ptr)
{
    if(ptr){assert(common_rpc_test_allocations);--common_rpc_test_allocations;free(ptr);}
}

#undef COMMON_RPC_EXCHANGE
#define COMMON_RPC_EXCHANGE(error,reply,stop,ms,method,...) ((error)=common_rpc_test_exchange(__VA_ARGS__))
#include "common/rpc/interface_query.c"

static void common_rpc_test_versions(const char *versions,DWORD expected)
{
    RPC_IF_ID wanted={0};
    wanted.VersMajor=1;
    size_t n=strlen(versions);
    management_if_vector list=calloc(1,sizeof(*list)+n*sizeof(*list->IfId));
    assert(list);
    ++common_rpc_test_allocations;
    for(size_t i=0;i<n;++i) {
        management_if_id *item=calloc(1,sizeof(*item));
        assert(item);
        ++common_rpc_test_allocations;
        item->VersMajor=versions[i]=='M'?2:1;
        item->VersMinor=versions[i]=='m';
        item->Uuid.Data1=versions[i]=='X';
        list->IfId[list->Count++]=item;
    }
    common_rpc_test_list=list;
    assert(common_rpc_classify_interface(NULL,&wanted,0)==expected);
    assert(!common_rpc_test_allocations);
    common_rpc_test_list=NULL;
}

int main(void)
{
    common_rpc_test_versions("=",RPC_S_SERVER_UNAVAILABLE);
    common_rpc_test_versions("M",ERROR_REVISION_MISMATCH);
    common_rpc_test_versions("m",ERROR_REVISION_MISMATCH);
    common_rpc_test_versions("X",RPC_S_SERVER_UNAVAILABLE);
    common_rpc_test_versions("M=",RPC_S_SERVER_UNAVAILABLE);
    common_rpc_test_versions("=m",RPC_S_SERVER_UNAVAILABLE);
    common_rpc_test_reply=RPC_S_NO_INTERFACES;
    common_rpc_test_versions("",RPC_S_NO_INTERFACES);
    common_rpc_test_transport=RPC_S_ACCESS_DENIED;
    common_rpc_test_versions("M",RPC_S_ACCESS_DENIED);
    assert(common_rpc_test_calls==8);
    puts("PASS interface classification: 8 replies, no outstanding allocations");
    return 0;
}
