#include "client_fixture.h"
#include "common/codec/native_launch.h"
#include <rpcasync.h>
#include <stdio.h>

static unsigned checks,failures,calls;
static DWORD injected;
static DWORD completion_error,disconnect_after_reply;
static BOOL raise_error;
static HANDLE exported[3];
static DWORD completed_value=1;
#define CHECK(x) do {++checks;if(!(x)){++failures;printf("FAIL %u %s\n",__LINE__,#x);}} while(0)
/* Deterministic client-unit seam, not an RPC transport test. Compile the same
 * client body with only completion mocked; actual wire/deadline fixtures must
 * separately prove marshalling, service execution and cancellation. */
static RPC_STATUS RPC_ENTRY unit_complete(PRPC_ASYNC_STATE call,void *reply)
{
    CHECK(WaitForSingleObject(call->u.hEvent,0)==WAIT_OBJECT_0);
    latched=disconnect_after_reply;
    *(DWORD *)reply=injected;return completion_error;
}
#define RpcAsyncCompleteCall unit_complete
#include "common/base_srv/native_command.c"
#undef RpcAsyncCompleteCall
static error_status_t unit_issue(PRPC_ASYNC_STATE call)
{
    if(raise_error)RpcRaiseException(injected);
    CHECK(SetEvent(call->u.hEvent));return ERROR_SUCCESS;
}
static void peer(handle_t binding,VDM_CONNECTION connection,HANDLE process,DWORD generation)
{
    ++calls;
    CHECK(binding==expected.binding && connection==expected.connection &&
        process==expected.process && generation==expected.generation);
}
error_status_t Client_GetNextNativeCommand(handle_t binding,VDM_CONNECTION connection,
    HANDLE process,unsigned long generation,unsigned long capacity,byte *payload,
    unsigned long *bytes,HANDLE *sender,HANDLE *execution,HANDLE *frontend,
    unsigned long *request,unsigned long *caller_generation)
{
    unsigned i;
    peer(binding,connection,process,generation);
    CHECK(capacity>=4);
    for(i=0;i<3;++i){exported[i]=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(exported[i]!=NULL);}
    *sender=exported[0];*execution=exported[1];*frontend=exported[2];
    CopyMemory(payload,"RPC!",4);*bytes=4;*request=71;*caller_generation=81;
    if(raise_error)RpcRaiseException(injected);
    return injected;
}
error_status_t Client_NativeStartupResult(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,
    HANDLE process,unsigned long generation,unsigned long caller_generation,
    unsigned long request,unsigned long status,HANDLE target,HANDLE receipt)
{
    peer(binding,connection,process,generation);
    CHECK(caller_generation==81 && request==71 && status==ERROR_ACCESS_DENIED);
    CHECK(target==expected.process && receipt==NULL);
    return unit_issue(async);
}
error_status_t Client_CompleteWorkerChannel(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,
    HANDLE process,unsigned long generation,unsigned long request,unsigned long exit_code,
    unsigned long io_error,unsigned long io_flags)
{
    peer(binding,connection,process,generation);
    CHECK(request==0 && exit_code==37 && io_error==ERROR_BROKEN_PIPE && io_flags==2);
    return unit_issue(async);
}

error_status_t Client_SubmitNativeRequest(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,
    HANDLE process,unsigned long generation,unsigned long operation,HANDLE frontend,unsigned long bytes,
    byte *payload,HANDLE *target,HANDLE *receipt,unsigned long *request)
{
    peer(binding,connection,process,generation);
    CHECK(operation==OPENNT_BASE_NATIVE_REQUEST_LAUNCH && frontend==expected.process && bytes==4 && !memcmp(payload,"RPC!",4));
    exported[0]=CreateEventW(NULL,TRUE,FALSE,NULL);
    exported[1]=CreateEventW(NULL,TRUE,FALSE,NULL);
    CHECK(exported[0] && exported[1]);
    *target=exported[0];*receipt=exported[1];*request=71;
    return unit_issue(async);
}

error_status_t Client_FinishNativeRequest(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,
    HANDLE process,unsigned long generation,unsigned long request,unsigned long *exit_code,
    unsigned long *target_completed)
{
    peer(binding,connection,process,generation);
    CHECK(request==71);
    *exit_code=37;*target_completed=completed_value;
    return unit_issue(async);
}

int main(void)
{
    RPC_ASYNC_STATE runtime;
    BYTE payload[4];
    DWORD bytes=99,request=99,generation=99,before,after,exit_code,completed;
    HANDLE sender=NULL,execution=NULL,frontend=NULL;
    unsigned i,j;
    /* Account for RPC's process-wide initialization before checking project
     * call/attachment lifetime. No product call is warmed up or excluded. */
    CHECK(RpcAsyncInitializeHandle(&runtime,sizeof(runtime))==RPC_S_OK);
    expected.binding=(RPC_BINDING_HANDLE)(ULONG_PTR)1;
    expected.connection=(VDM_CONNECTION)(ULONG_PTR)2;
    expected.process=GetCurrentProcess();expected.generation=3;
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    CHECK(OpenNtBaseClientGetNextNativeCommand(0,payload,&bytes,&sender,&execution,&frontend,&request,&generation)==ERROR_INVALID_PARAMETER);
    CHECK(OpenNtBaseClientGetNextNativeCommand(NATIVE_LAUNCH_MAX_BYTES+1,payload,&bytes,&sender,&execution,&frontend,&request,&generation)==ERROR_INVALID_PARAMETER);
    CHECK(OpenNtBaseClientGetNextNativeCommand(4,payload,&bytes,&sender,&execution,NULL,&request,&generation)==ERROR_INVALID_PARAMETER);
    offline=TRUE;
    CHECK(OpenNtBaseClientGetNextNativeCommand(4,payload,&bytes,&sender,&execution,&frontend,&request,&generation)==ERROR_INVALID_STATE);
    CHECK(!bytes && !sender && !execution && !frontend && !request && !generation && !calls);
    CHECK(OpenNtBaseClientNativeStartupResult(81,71,5,expected.process,NULL)==ERROR_INVALID_STATE);
    CHECK(OpenNtBaseClientCompleteNativeRequest(0,37,109,2)==ERROR_INVALID_STATE && !calls);
    offline=FALSE;
    CHECK(!OpenNtBaseClientGetNextNativeCommand(4,payload,&bytes,&sender,&execution,&frontend,&request,&generation));
    CHECK(bytes==4 && !memcmp(payload,"RPC!",4) && request==71 && generation==81);
    CHECK(sender==exported[0] && execution==exported[1] && frontend==exported[2]);
    for(i=0;i<3;++i){CHECK(WaitForSingleObject(exported[i],0)==WAIT_TIMEOUT);CloseHandle(exported[i]);}
    for(j=0;j<2;++j) {
        raise_error=j!=0;injected=j ? RPC_S_SERVER_UNAVAILABLE : ERROR_ACCESS_DENIED;
        CHECK(OpenNtBaseClientGetNextNativeCommand(4,payload,&bytes,&sender,&execution,&frontend,&request,&generation)==injected);
        CHECK(!bytes && !sender && !execution && !frontend && !request && !generation);
        for(i=0;i<3;++i)CHECK(WaitForSingleObject(exported[i],0)==WAIT_FAILED);
        CHECK(OpenNtBaseClientNativeStartupResult(81,71,ERROR_ACCESS_DENIED,expected.process,NULL)==injected);
        CHECK(OpenNtBaseClientCompleteNativeRequest(0,37,ERROR_BROKEN_PIPE,2)==injected);
    }
    raise_error=FALSE;injected=0;
    CHECK(!OpenNtBaseClientNativeStartupResult(81,71,ERROR_ACCESS_DENIED,expected.process,NULL));
    CHECK(!OpenNtBaseClientCompleteNativeRequest(0,37,ERROR_BROKEN_PIPE,2));
    CHECK(OpenNtBaseClientSubmitNativeRequest(OPENNT_BASE_NATIVE_REQUEST_LAUNCH,expected.process,4,payload,NULL,&execution,&request)==ERROR_INVALID_PARAMETER);
    CHECK(OpenNtBaseClientSubmitNativeRequest(0,expected.process,4,payload,&sender,&execution,&request)==ERROR_INVALID_PARAMETER);
    offline=TRUE;
    CHECK(OpenNtBaseClientSubmitNativeRequest(OPENNT_BASE_NATIVE_REQUEST_LAUNCH,expected.process,4,payload,&sender,&execution,&request)==ERROR_INVALID_STATE);
    CHECK(!sender && !execution && !request);
    CHECK(OpenNtBaseClientFinishNativeRequest(0,&exit_code,&completed)==ERROR_INVALID_PARAMETER);
    CHECK(OpenNtBaseClientFinishNativeRequest(71,NULL,&completed)==ERROR_INVALID_PARAMETER);
    CHECK(OpenNtBaseClientFinishNativeRequest(71,&exit_code,&completed)==ERROR_INVALID_STATE);
    offline=FALSE;
    CHECK(!exit_code && !completed);
    CopyMemory(payload,"RPC!",4);
    CHECK(!OpenNtBaseClientSubmitNativeRequest(OPENNT_BASE_NATIVE_REQUEST_LAUNCH,expected.process,4,payload,&sender,&execution,&request));
    CHECK(sender==exported[0] && execution==exported[1] && request==71);
    CHECK(WaitForSingleObject(sender,0)==WAIT_TIMEOUT && WaitForSingleObject(execution,0)==WAIT_TIMEOUT);
    CloseHandle(sender);CloseHandle(execution);
    disconnect_after_reply=ERROR_BROKEN_PIPE;
    CHECK(OpenNtBaseClientSubmitNativeRequest(OPENNT_BASE_NATIVE_REQUEST_LAUNCH,expected.process,4,payload,&sender,&execution,&request)==ERROR_BROKEN_PIPE);
    CHECK(!sender && !execution && !request);
    for(i=0;i<2;++i)CHECK(WaitForSingleObject(exported[i],0)==WAIT_FAILED);
    latched=disconnect_after_reply=0;
    CHECK(!OpenNtBaseClientFinishNativeRequest(71,&exit_code,&completed));
    CHECK(exit_code==37 && completed==1);
    completed_value=0;
    CHECK(!OpenNtBaseClientFinishNativeRequest(71,&exit_code,&completed));
    CHECK(exit_code==37 && !completed);
    completed_value=2;
    CHECK(OpenNtBaseClientFinishNativeRequest(71,&exit_code,&completed)==ERROR_INVALID_DATA);
    CHECK(!exit_code && !completed);
    completed_value=1;
    injected=ERROR_WRITE_FAULT;
    CHECK(OpenNtBaseClientFinishNativeRequest(71,&exit_code,&completed)==ERROR_WRITE_FAULT);
    CHECK(exit_code==37 && completed==1);
    completion_error=RPC_S_CALL_FAILED;
    CHECK(OpenNtBaseClientFinishNativeRequest(71,&exit_code,&completed)==RPC_S_CALL_FAILED);
    CHECK(!exit_code && !completed);
    completion_error=0;
    for(j=0;j<2;++j) {
        raise_error=j!=0;injected=j ? RPC_S_SERVER_UNAVAILABLE : ERROR_ACCESS_DENIED;
        CHECK(OpenNtBaseClientSubmitNativeRequest(OPENNT_BASE_NATIVE_REQUEST_LAUNCH,expected.process,4,payload,&sender,&execution,&request)==injected);
        CHECK(!sender && !execution && !request);
        for(i=0;i<2;++i)CHECK(WaitForSingleObject(exported[i],0)==WAIT_FAILED);
        CHECK(OpenNtBaseClientFinishNativeRequest(71,&exit_code,&completed)==injected);
        /* Preserve the existing facade's exact contract: an RPC exception
         * clears partial scalar outputs; an ordinary status is forwarded. */
        CHECK(raise_error ? (!exit_code && !completed) : (exit_code==37 && completed==1));
    }
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && before==after);
    printf("COMMON-NATIVE-RPC checks=%u failures=%u handle-delta=%ld\n",checks,failures,(LONG)after-(LONG)before);
    return failures ? 1 : 0;
}
