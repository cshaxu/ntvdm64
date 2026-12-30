#include "client_fixture.h"
#include "common/codec/native_launch_interface.h"
#include <rpcasync.h>
#include <stdio.h>

static unsigned common_base_srv_test_checks,common_base_srv_test_failures,common_base_srv_test_calls;
static DWORD common_base_srv_test_injected;
static DWORD common_base_srv_test_completion_error,common_base_srv_test_disconnect_after_reply;
static BOOL common_base_srv_test_raise_error;
static HANDLE common_base_srv_test_exported[3];
static DWORD common_base_srv_test_completed_value=1;
#define COMMON_BASE_SRV_TEST_CHECK(x) do {++common_base_srv_test_checks;if(!(x)){++common_base_srv_test_failures;printf("FAIL %u %s\n",__LINE__,#x);}} while(0)
/* Deterministic client-unit seam, not an RPC transport test. Compile the same
 * client body with only completion mocked; actual wire/deadline fixtures must
 * separately prove marshalling, service execution and cancellation. */
static RPC_STATUS RPC_ENTRY common_base_srv_test_complete(PRPC_ASYNC_STATE call,void *reply)
{
    COMMON_BASE_SRV_TEST_CHECK(WaitForSingleObject(call->u.hEvent,0)==WAIT_OBJECT_0);
    common_base_srv_test_latched=common_base_srv_test_disconnect_after_reply;
    *(DWORD *)reply=common_base_srv_test_injected;return common_base_srv_test_completion_error;
}
#define RpcAsyncCompleteCall common_base_srv_test_complete
#include "common/base-srv/native_command.c"
#undef RpcAsyncCompleteCall
static error_status_t common_base_srv_test_issue(PRPC_ASYNC_STATE call)
{
    if(common_base_srv_test_raise_error)RpcRaiseException(common_base_srv_test_injected);
    COMMON_BASE_SRV_TEST_CHECK(SetEvent(call->u.hEvent));return ERROR_SUCCESS;
}
static void common_base_srv_test_peer(handle_t binding,VDM_CONNECTION connection,HANDLE process,DWORD generation)
{
    ++common_base_srv_test_calls;
    COMMON_BASE_SRV_TEST_CHECK(binding==common_base_srv_test_expected.binding && connection==common_base_srv_test_expected.connection &&
        process==common_base_srv_test_expected.process && generation==common_base_srv_test_expected.generation);
}
error_status_t Client_GetNextNativeCommand(handle_t binding,VDM_CONNECTION connection,
    HANDLE process,unsigned long generation,VDM_NATIVE *start,HANDLE *sender,HANDLE *execution,HANDLE *frontend,
    unsigned long *request,unsigned long *caller_generation)
{
    unsigned i;
    common_base_srv_test_peer(binding,connection,process,generation);
    for(i=0;i<3;++i){common_base_srv_test_exported[i]=CreateEventW(NULL,TRUE,FALSE,NULL);COMMON_BASE_SRV_TEST_CHECK(common_base_srv_test_exported[i]!=NULL);}
    *sender=common_base_srv_test_exported[0];*execution=common_base_srv_test_exported[1];*frontend=common_base_srv_test_exported[2];
    start->console_mask=4;*request=71;*caller_generation=81;
    if(common_base_srv_test_raise_error)RpcRaiseException(common_base_srv_test_injected);
    return common_base_srv_test_injected;
}
error_status_t Client_NativeStartupResult(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,
    HANDLE process,unsigned long generation,unsigned long caller_generation,
    unsigned long request,unsigned long status,HANDLE target,HANDLE receipt)
{
    common_base_srv_test_peer(binding,connection,process,generation);
    COMMON_BASE_SRV_TEST_CHECK(caller_generation==81 && request==71 && status==ERROR_ACCESS_DENIED);
    COMMON_BASE_SRV_TEST_CHECK(target==common_base_srv_test_expected.process && receipt==NULL);
    return common_base_srv_test_issue(async);
}
error_status_t Client_CompleteWorkerChannel(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,
    HANDLE process,unsigned long generation,unsigned long request,unsigned long exit_code,
    unsigned long io_error,unsigned long io_flags)
{
    common_base_srv_test_peer(binding,connection,process,generation);
    COMMON_BASE_SRV_TEST_CHECK(request==0 && exit_code==37 && io_error==ERROR_BROKEN_PIPE && io_flags==2);
    return common_base_srv_test_issue(async);
}

error_status_t Client_SubmitNativeRequest(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,
    HANDLE process,unsigned long generation,unsigned long operation,HANDLE frontend,VDM_NATIVE *start,HANDLE *target,HANDLE *receipt,unsigned long *request)
{
    common_base_srv_test_peer(binding,connection,process,generation);
    COMMON_BASE_SRV_TEST_CHECK(operation==COMMON_CODEC_NATIVE_REQUEST_LAUNCH && frontend==common_base_srv_test_expected.process && start->console_mask==4);
    common_base_srv_test_exported[0]=CreateEventW(NULL,TRUE,FALSE,NULL);
    common_base_srv_test_exported[1]=CreateEventW(NULL,TRUE,FALSE,NULL);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_test_exported[0] && common_base_srv_test_exported[1]);
    *target=common_base_srv_test_exported[0];*receipt=common_base_srv_test_exported[1];*request=71;
    return common_base_srv_test_issue(async);
}

error_status_t Client_FinishNativeRequest(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,
    HANDLE process,unsigned long generation,unsigned long request,unsigned long *exit_code,
    unsigned long *target_completed)
{
    common_base_srv_test_peer(binding,connection,process,generation);
    COMMON_BASE_SRV_TEST_CHECK(request==71);
    *exit_code=37;*target_completed=common_base_srv_test_completed_value;
    return common_base_srv_test_issue(async);
}

int main(void)
{
    RPC_ASYNC_STATE runtime;
    VDM_NATIVE start={0};
    DWORD request=99,generation=99,before,after,exit_code,completed;
    HANDLE sender=NULL,execution=NULL,frontend=NULL;
    unsigned i,j;
    /* Account for RPC's process-wide initialization before checking project
     * call/attachment lifetime. No product call is warmed up or excluded. */
    COMMON_BASE_SRV_TEST_CHECK(RpcAsyncInitializeHandle(&runtime,sizeof(runtime))==RPC_S_OK);
    common_base_srv_test_expected.binding=(RPC_BINDING_HANDLE)(ULONG_PTR)1;
    common_base_srv_test_expected.connection=(VDM_CONNECTION)(ULONG_PTR)2;
    common_base_srv_test_expected.process=GetCurrentProcess();common_base_srv_test_expected.generation=3;
    COMMON_BASE_SRV_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_get_next_native_command(NULL,&sender,&execution,&frontend,&request,&generation)==ERROR_INVALID_PARAMETER);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_get_next_native_command(&start,&sender,&execution,NULL,&request,&generation)==ERROR_INVALID_PARAMETER);
    common_base_srv_test_offline=TRUE;
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_get_next_native_command(&start,&sender,&execution,&frontend,&request,&generation)==ERROR_INVALID_STATE);
    COMMON_BASE_SRV_TEST_CHECK(!start.console_mask && !sender && !execution && !frontend && !request && !generation && !common_base_srv_test_calls);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_native_startup_result(81,71,5,common_base_srv_test_expected.process,NULL)==ERROR_INVALID_STATE);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_complete_native_request(0,37,109,2)==ERROR_INVALID_STATE && !common_base_srv_test_calls);
    common_base_srv_test_offline=FALSE;
    COMMON_BASE_SRV_TEST_CHECK(!common_base_srv_client_get_next_native_command(&start,&sender,&execution,&frontend,&request,&generation));
    COMMON_BASE_SRV_TEST_CHECK(start.console_mask==4 && request==71 && generation==81);
    COMMON_BASE_SRV_TEST_CHECK(sender==common_base_srv_test_exported[0] && execution==common_base_srv_test_exported[1] && frontend==common_base_srv_test_exported[2]);
    for(i=0;i<3;++i){COMMON_BASE_SRV_TEST_CHECK(WaitForSingleObject(common_base_srv_test_exported[i],0)==WAIT_TIMEOUT);CloseHandle(common_base_srv_test_exported[i]);}
    for(j=0;j<2;++j) {
        common_base_srv_test_raise_error=j!=0;common_base_srv_test_injected=j ? RPC_S_SERVER_UNAVAILABLE : ERROR_ACCESS_DENIED;
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_get_next_native_command(&start,&sender,&execution,&frontend,&request,&generation)==common_base_srv_test_injected);
        COMMON_BASE_SRV_TEST_CHECK(!start.console_mask && !sender && !execution && !frontend && !request && !generation);
        for(i=0;i<3;++i)COMMON_BASE_SRV_TEST_CHECK(WaitForSingleObject(common_base_srv_test_exported[i],0)==WAIT_FAILED);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_native_startup_result(81,71,ERROR_ACCESS_DENIED,common_base_srv_test_expected.process,NULL)==common_base_srv_test_injected);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_complete_native_request(0,37,ERROR_BROKEN_PIPE,2)==common_base_srv_test_injected);
    }
    common_base_srv_test_raise_error=FALSE;common_base_srv_test_injected=0;
    COMMON_BASE_SRV_TEST_CHECK(!common_base_srv_client_native_startup_result(81,71,ERROR_ACCESS_DENIED,common_base_srv_test_expected.process,NULL));
    COMMON_BASE_SRV_TEST_CHECK(!common_base_srv_client_complete_native_request(0,37,ERROR_BROKEN_PIPE,2));
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_submit_native_request(COMMON_CODEC_NATIVE_REQUEST_LAUNCH,common_base_srv_test_expected.process,&start,NULL,&execution,&request)==ERROR_INVALID_PARAMETER);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_submit_native_request(0,common_base_srv_test_expected.process,&start,&sender,&execution,&request)==ERROR_INVALID_PARAMETER);
    common_base_srv_test_offline=TRUE;
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_submit_native_request(COMMON_CODEC_NATIVE_REQUEST_LAUNCH,common_base_srv_test_expected.process,&start,&sender,&execution,&request)==ERROR_INVALID_STATE);
    COMMON_BASE_SRV_TEST_CHECK(!sender && !execution && !request);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_finish_native_request(0,&exit_code,&completed)==ERROR_INVALID_PARAMETER);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_finish_native_request(71,NULL,&completed)==ERROR_INVALID_PARAMETER);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_finish_native_request(71,&exit_code,&completed)==ERROR_INVALID_STATE);
    common_base_srv_test_offline=FALSE;
    COMMON_BASE_SRV_TEST_CHECK(!exit_code && !completed);
    start.console_mask=4;
    COMMON_BASE_SRV_TEST_CHECK(!common_base_srv_client_submit_native_request(COMMON_CODEC_NATIVE_REQUEST_LAUNCH,common_base_srv_test_expected.process,&start,&sender,&execution,&request));
    COMMON_BASE_SRV_TEST_CHECK(sender==common_base_srv_test_exported[0] && execution==common_base_srv_test_exported[1] && request==71);
    COMMON_BASE_SRV_TEST_CHECK(WaitForSingleObject(sender,0)==WAIT_TIMEOUT && WaitForSingleObject(execution,0)==WAIT_TIMEOUT);
    CloseHandle(sender);CloseHandle(execution);
    common_base_srv_test_disconnect_after_reply=ERROR_BROKEN_PIPE;
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_submit_native_request(COMMON_CODEC_NATIVE_REQUEST_LAUNCH,common_base_srv_test_expected.process,&start,&sender,&execution,&request)==ERROR_BROKEN_PIPE);
    COMMON_BASE_SRV_TEST_CHECK(!sender && !execution && !request);
    for(i=0;i<2;++i)COMMON_BASE_SRV_TEST_CHECK(WaitForSingleObject(common_base_srv_test_exported[i],0)==WAIT_FAILED);
    common_base_srv_test_latched=common_base_srv_test_disconnect_after_reply=0;
    COMMON_BASE_SRV_TEST_CHECK(!common_base_srv_client_finish_native_request(71,&exit_code,&completed));
    COMMON_BASE_SRV_TEST_CHECK(exit_code==37 && completed==1);
    common_base_srv_test_completed_value=0;
    COMMON_BASE_SRV_TEST_CHECK(!common_base_srv_client_finish_native_request(71,&exit_code,&completed));
    COMMON_BASE_SRV_TEST_CHECK(exit_code==37 && !completed);
    common_base_srv_test_completed_value=2;
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_finish_native_request(71,&exit_code,&completed)==ERROR_INVALID_DATA);
    COMMON_BASE_SRV_TEST_CHECK(!exit_code && !completed);
    common_base_srv_test_completed_value=1;
    /* Final presentation errors preserve the completed target's result. */
    const DWORD io_errors[]={ERROR_WRITE_FAULT,ERROR_BROKEN_PIPE};
    for(i=0;i<ARRAYSIZE(io_errors);++i) {
        common_base_srv_test_injected=io_errors[i];
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_finish_native_request(71,&exit_code,&completed)==io_errors[i]);
        COMMON_BASE_SRV_TEST_CHECK(exit_code==37 && completed==1);
    }
    /* A known dead channel must not issue an RPC or expose stale results. */
    common_base_srv_test_latched=ERROR_PROCESS_ABORTED;
    unsigned calls=common_base_srv_test_calls;
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_finish_native_request(71,&exit_code,&completed)==ERROR_PROCESS_ABORTED);
    COMMON_BASE_SRV_TEST_CHECK(!exit_code && !completed && common_base_srv_test_calls==calls);
    common_base_srv_test_latched=0;
    common_base_srv_test_completion_error=RPC_S_CALL_FAILED;
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_finish_native_request(71,&exit_code,&completed)==RPC_S_CALL_FAILED);
    COMMON_BASE_SRV_TEST_CHECK(!exit_code && !completed);
    common_base_srv_test_completion_error=0;
    for(j=0;j<2;++j) {
        common_base_srv_test_raise_error=j!=0;common_base_srv_test_injected=j ? RPC_S_SERVER_UNAVAILABLE : ERROR_ACCESS_DENIED;
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_submit_native_request(COMMON_CODEC_NATIVE_REQUEST_LAUNCH,common_base_srv_test_expected.process,&start,&sender,&execution,&request)==common_base_srv_test_injected);
        COMMON_BASE_SRV_TEST_CHECK(!sender && !execution && !request);
        for(i=0;i<2;++i)COMMON_BASE_SRV_TEST_CHECK(WaitForSingleObject(common_base_srv_test_exported[i],0)==WAIT_FAILED);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_finish_native_request(71,&exit_code,&completed)==common_base_srv_test_injected);
        /* Preserve the existing facade's exact contract: an RPC exception
         * clears partial scalar outputs; an ordinary status is forwarded. */
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_test_raise_error ? (!exit_code && !completed) : (exit_code==37 && completed==1));
    }
    COMMON_BASE_SRV_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && before==after);
    printf("COMMON-NATIVE-RPC checks=%u failures=%u handle-delta=%ld\n",common_base_srv_test_checks,common_base_srv_test_failures,(LONG)after-(LONG)before);
    return common_base_srv_test_failures ? 1 : 0;
}
