#include "common/rpc/management_interface.h"
#include "common/protocol/version_interface.h"
#include "common/protocol/task_trace_interface.h"
#include <rpcasync.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned common_rpc_test_checks,common_rpc_test_failures,common_rpc_test_calls,common_rpc_test_allocations,common_rpc_test_mode;
static common_rpc_management common_rpc_test_expected;
static const unsigned char common_rpc_test_version[APP_VERSION_BYTES]=APP_VERSION;
static DTASKMGR_KEY common_rpc_test_selected={17,2,123,0};
C_ASSERT(sizeof(common_protocol_task_trace_node)==sizeof(WORKER_TRACE_NODE));
C_ASSERT(sizeof(common_protocol_task_trace_node)==592);
C_ASSERT(offsetof(common_protocol_task_trace_node,image)==72);
C_ASSERT(offsetof(WORKER_TRACE_NODE,image)==72);
#define COMMON_RPC_TEST_CHECK(x) do { ++common_rpc_test_checks; if (!(x)) { ++common_rpc_test_failures;printf("FAIL %u %s\n",__LINE__,#x); } } while(0)
void *__RPC_USER MIDL_user_allocate(size_t size) {void *p=malloc(size);if(p)++common_rpc_test_allocations;return p;}
void __RPC_USER MIDL_user_free(void *p) {if(p){--common_rpc_test_allocations;free(p);}}
static void common_rpc_test_peer(handle_t binding,HANDLE process,unsigned long protocol,unsigned char *application)
{
    ++common_rpc_test_calls;COMMON_RPC_TEST_CHECK(binding==common_rpc_test_expected.binding);COMMON_RPC_TEST_CHECK(process==common_rpc_test_expected.process);
    COMMON_RPC_TEST_CHECK(protocol==APP_PROTOCOL_VERSION);COMMON_RPC_TEST_CHECK(!memcmp(application,common_rpc_test_version,APP_VERSION_BYTES));
}
/* Deterministic completion seam only; real replies/cancellation use RPC fixtures. */
static RPC_STATUS RPC_ENTRY common_rpc_test_complete(PRPC_ASYNC_STATE async,void *reply)
{
    COMMON_RPC_TEST_CHECK(WaitForSingleObject(async->u.hEvent,0)==WAIT_OBJECT_0);
    *(DWORD *)reply=common_rpc_test_mode==1 ? ERROR_ACCESS_DENIED : ERROR_SUCCESS;
    return ERROR_SUCCESS;
}
#define RpcAsyncCompleteCall common_rpc_test_complete
#include "common/rpc/management.c"
#undef RpcAsyncCompleteCall
static DWORD common_rpc_test_result(PRPC_ASYNC_STATE async)
{
    if(common_rpc_test_mode==2)RpcRaiseException(RPC_S_CALL_FAILED);
    COMMON_RPC_TEST_CHECK(SetEvent(async->u.hEvent));
    return ERROR_SUCCESS;
}
error_status_t Client_TaskSnapshot(PRPC_ASYNC_STATE async,handle_t binding,HANDLE process,unsigned long protocol,
    unsigned char *application,unsigned long *count,DTASKMGR_WORKER **items)
{
    common_rpc_test_peer(binding,process,protocol,application);
    *count=common_rpc_test_mode==3 ? 0 : 1;
    *items=common_rpc_test_mode==3 ? NULL : MIDL_user_allocate(sizeof(**items));
    if(*items){ZeroMemory(*items,sizeof(**items));(*items)->process_id=123;}
    return common_rpc_test_result(async);
}
error_status_t Client_CloseManagementNode(PRPC_ASYNC_STATE async,handle_t binding,HANDLE process,unsigned long protocol,
    unsigned char *application,DTASKMGR_KEY *key)
{
    common_rpc_test_peer(binding,process,protocol,application);
    COMMON_RPC_TEST_CHECK(key && key->instance==common_rpc_test_selected.instance && key->category==common_rpc_test_selected.category &&
        key->generation==common_rpc_test_selected.generation && key->object==common_rpc_test_selected.object);
    COMMON_RPC_TEST_CHECK(async!=NULL);
    /* Real reply and cancellation are exercised by monitor RPC/CAF fixtures;
     * this mock is limited to synchronous stub exceptions. */
    RpcRaiseException(common_rpc_test_mode==1 ? ERROR_ACCESS_DENIED : RPC_S_CALL_FAILED);
    return ERROR_SUCCESS;
}
error_status_t Client_WorkerTaskTrace(PRPC_ASYNC_STATE async,handle_t binding,HANDLE process,unsigned long protocol,
    unsigned char *application,DTASKMGR_KEY *key,unsigned long *coverage,
    unsigned long *count,WORKER_TRACE_NODE **items)
{
    common_rpc_test_peer(binding,process,protocol,application);COMMON_RPC_TEST_CHECK(key->instance==common_rpc_test_selected.instance);
    *coverage=1;*count=common_rpc_test_mode==3 ? 0 : 1;
    *items=common_rpc_test_mode==3 ? NULL : MIDL_user_allocate(sizeof(**items));
    if(*items){ZeroMemory(*items,sizeof(**items));(*items)->node=19;}
    return common_rpc_test_result(async);
}
error_status_t Client_ObserveNativeCreationAsync(PRPC_ASYNC_STATE async,handle_t binding,
    HANDLE process,unsigned long protocol,unsigned char *application,HANDLE child,
    unsigned long flags)
{
    /* Only synchronous issuance failures are mocked here. Actual async reply,
     * abort and completion require the real RPC fault/production fixtures. */
    common_rpc_test_peer(binding,process,protocol,application);
    COMMON_RPC_TEST_CHECK(async && child==common_rpc_test_expected.process && flags==CREATE_SUSPENDED);
    RpcRaiseException(common_rpc_test_mode==1 ? ERROR_ACCESS_DENIED : RPC_S_CALL_FAILED);
    return ERROR_SUCCESS;
}
int main(void)
{
    ULONG count;DTASKMGR_WORKER *items;unsigned i,before;
    common_rpc_test_expected.binding=(RPC_BINDING_HANDLE)(ULONG_PTR)11;
    common_rpc_test_expected.process=CreateEventW(NULL,TRUE,FALSE,NULL);COMMON_RPC_TEST_CHECK(common_rpc_test_expected.process!=NULL);
    for(i=0;i<4;++i){
        DWORD error;common_rpc_test_mode=i;count=99;items=(DTASKMGR_WORKER *)(ULONG_PTR)1;
        error=common_rpc_task_snapshot(&common_rpc_test_expected,&count,&items);
        COMMON_RPC_TEST_CHECK(error==(DWORD)(i==1 ? ERROR_ACCESS_DENIED : i==2 ? RPC_S_CALL_FAILED : ERROR_SUCCESS));
        if(i==0){COMMON_RPC_TEST_CHECK(count==1 && items && items->process_id==123);MIDL_user_free(items);}
        else COMMON_RPC_TEST_CHECK(count==0 && items==NULL);
        COMMON_RPC_TEST_CHECK(common_rpc_test_allocations==0);
        if(i==1 || i==2)COMMON_RPC_TEST_CHECK(common_rpc_close_management_node(&common_rpc_test_expected,&common_rpc_test_selected)==error);
        if(i==1 || i==2) {
            COMMON_RPC_TEST_CHECK(common_rpc_observe_native_creation_bounded(&common_rpc_test_expected,common_rpc_test_expected.process,CREATE_SUSPENDED)==error);
            COMMON_RPC_TEST_CHECK(!common_rpc_test_allocations);
        }
        {
            ULONG coverage=99,trace_count=99;
            WORKER_TRACE_NODE *trace=(WORKER_TRACE_NODE *)(ULONG_PTR)1;
            COMMON_RPC_TEST_CHECK(common_rpc_worker_task_trace(&common_rpc_test_expected,&common_rpc_test_selected,&coverage,&trace_count,&trace)==error);
            if(i==0){COMMON_RPC_TEST_CHECK(trace_count==1 && coverage==1 && trace->node==19);MIDL_user_free(trace);}
            else if(i==3)COMMON_RPC_TEST_CHECK(!trace_count && !trace && coverage==1);
            else COMMON_RPC_TEST_CHECK(!trace_count && !trace && !coverage);
            COMMON_RPC_TEST_CHECK(!common_rpc_test_allocations);
        }
    }
    before=common_rpc_test_calls;count=99;items=(DTASKMGR_WORKER *)(ULONG_PTR)1;
    COMMON_RPC_TEST_CHECK(common_rpc_observe_native_creation_bounded(NULL,common_rpc_test_expected.process,0)==ERROR_INVALID_STATE);
    COMMON_RPC_TEST_CHECK(common_rpc_observe_native_creation_bounded(&common_rpc_test_expected,NULL,0)==ERROR_INVALID_STATE);
    COMMON_RPC_TEST_CHECK(common_rpc_task_snapshot(NULL,&count,&items)==ERROR_INVALID_STATE);
    COMMON_RPC_TEST_CHECK(count==0 && items==NULL);
    COMMON_RPC_TEST_CHECK(common_rpc_task_snapshot(&common_rpc_test_expected,NULL,&items)==ERROR_INVALID_PARAMETER);
    COMMON_RPC_TEST_CHECK(common_rpc_task_snapshot(&common_rpc_test_expected,&count,NULL)==ERROR_INVALID_PARAMETER);
    COMMON_RPC_TEST_CHECK(common_rpc_close_management_node(NULL,&common_rpc_test_selected)==ERROR_INVALID_STATE);
    COMMON_RPC_TEST_CHECK(common_rpc_close_management_node(&common_rpc_test_expected,NULL)==ERROR_INVALID_PARAMETER);
    COMMON_RPC_TEST_CHECK(common_rpc_test_calls==before);COMMON_RPC_TEST_CHECK(common_rpc_test_allocations==0);
    COMMON_RPC_TEST_CHECK(WaitForSingleObject(common_rpc_test_expected.process,0)==WAIT_TIMEOUT);
    {
        common_rpc_management missing=common_rpc_test_expected;
        missing.binding=NULL;
        COMMON_RPC_TEST_CHECK(common_rpc_task_snapshot(&missing,&count,&items)==ERROR_INVALID_STATE);
        COMMON_RPC_TEST_CHECK(common_rpc_close_management_node(&missing,&common_rpc_test_selected)==ERROR_INVALID_STATE);
        missing=common_rpc_test_expected;missing.process=NULL;
        COMMON_RPC_TEST_CHECK(common_rpc_task_snapshot(&missing,&count,&items)==ERROR_INVALID_STATE);
        COMMON_RPC_TEST_CHECK(common_rpc_close_management_node(&missing,&common_rpc_test_selected)==ERROR_INVALID_STATE);
        COMMON_RPC_TEST_CHECK(common_rpc_test_calls==before);
    }
    common_rpc_test_mode=3;common_rpc_test_expected.binding=(RPC_BINDING_HANDLE)(ULONG_PTR)22;
    COMMON_RPC_TEST_CHECK(common_rpc_task_snapshot(&common_rpc_test_expected,&count,&items)==ERROR_SUCCESS);
    COMMON_RPC_TEST_CHECK(count==0 && items==NULL);
    CloseHandle(common_rpc_test_expected.process);
    printf("common-management: %u checks, %u failures, %u allocations\n",common_rpc_test_checks,common_rpc_test_failures,common_rpc_test_allocations);
    return common_rpc_test_failures ? 1 : 0;
}
