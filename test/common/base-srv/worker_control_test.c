#include "client_fixture.h"
#include "common/protocol/frontend_protocol_interface.h"
#include <stdio.h>

static unsigned common_base_srv_test_checks,common_base_srv_test_failures,common_base_srv_test_calls,common_base_srv_test_mode,common_base_srv_test_waits;
static HANDLE common_base_srv_test_exported[3];
#define COMMON_BASE_SRV_TEST_CHECK(x) do {++common_base_srv_test_checks;if(!(x)){++common_base_srv_test_failures;printf("FAIL %u %s\n",__LINE__,#x);}} while(0)
static void common_base_srv_test_peer(handle_t binding,VDM_CONNECTION connection,HANDLE process,DWORD generation)
{
    ++common_base_srv_test_calls;
    COMMON_BASE_SRV_TEST_CHECK(binding==common_base_srv_test_expected.binding && connection==common_base_srv_test_expected.connection &&
        process==common_base_srv_test_expected.process && generation==common_base_srv_test_expected.generation);
}
static error_status_t common_base_srv_test_result(void)
{
    RpcRaiseException(common_base_srv_test_mode==1 ? ERROR_ACCESS_DENIED : RPC_S_CALL_FAILED);
    return ERROR_SUCCESS;
}
static HANDLE common_base_srv_test_attachment(unsigned index)
{
    common_base_srv_test_exported[index]=common_base_srv_test_mode==3 ? NULL : CreateEventW(NULL,TRUE,FALSE,NULL);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_test_mode==3 || common_base_srv_test_exported[index]!=NULL);return common_base_srv_test_exported[index];
}
#define COMMON_BASE_SRV_TEST_EVENT_CALL(name) error_status_t Client_##name(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection, \
    HANDLE process,unsigned long generation,HANDLE *output) { \
    common_base_srv_test_peer(binding,connection,process,generation);COMMON_BASE_SRV_TEST_CHECK(async!=NULL);*output=common_base_srv_test_attachment(0); \
    RpcRaiseException(common_base_srv_test_mode==1 ? ERROR_ACCESS_DENIED : RPC_S_CALL_FAILED);return ERROR_SUCCESS;}
COMMON_BASE_SRV_TEST_EVENT_CALL(WorkerFrontendCapability)
COMMON_BASE_SRV_TEST_EVENT_CALL(OpenNativeBackend)
error_status_t Client_WorkerIoCheckpoint(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,
    HANDLE process,unsigned long generation,unsigned long reason,unsigned long request,unsigned long *decision)
{
    common_base_srv_test_peer(binding,connection,process,generation);
    COMMON_BASE_SRV_TEST_CHECK(reason==COMMON_PROTOCOL_WORKER_IO_CHECKPOINT_COMPLETE && request==42);
    *decision=common_base_srv_test_mode==3 ? 99 : common_base_srv_test_mode==4 ? COMMON_PROTOCOL_WORKER_IO_KEEP : COMMON_PROTOCOL_WORKER_IO_RELEASE;
    return common_base_srv_test_result();
}
error_status_t Client_WorkerIoTransition(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,
    HANDLE process,unsigned long generation,unsigned long action)
{
    common_base_srv_test_peer(binding,connection,process,generation);COMMON_BASE_SRV_TEST_CHECK(action==1);return common_base_srv_test_result();
}

error_status_t Client_AcquireConsoleContext(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,
    HANDLE process,unsigned long generation,HANDLE frontend,HANDLE *capability)
{
    common_base_srv_test_peer(binding,connection,process,generation);COMMON_BASE_SRV_TEST_CHECK(frontend==common_base_srv_test_expected.process);
    *capability=common_base_srv_test_attachment(0);return common_base_srv_test_result();
}
error_status_t Client_JoinFrontend(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,
    HANDLE process,unsigned long generation,HANDLE frontend,HANDLE execution,HANDLE *root,ULONG *owner)
{
    common_base_srv_test_peer(binding,connection,process,generation);COMMON_BASE_SRV_TEST_CHECK(frontend==common_base_srv_test_expected.process && execution==NULL);
    *root=common_base_srv_test_attachment(0); *owner=41; return common_base_srv_test_result();
}
error_status_t Client_RegisterNativeBackend(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,
    HANDLE process,unsigned long generation,HANDLE frontend)
{
    common_base_srv_test_peer(binding,connection,process,generation);
    COMMON_BASE_SRV_TEST_CHECK(frontend==common_base_srv_test_expected.process);return common_base_srv_test_result();
}
static error_status_t common_base_srv_test_route(handle_t binding,VDM_CONNECTION connection,HANDLE process,
    unsigned long generation,HANDLE *pipe,HANDLE *frontend,unsigned long *root_generation,HANDLE *ready)
{
    common_base_srv_test_peer(binding,connection,process,generation);*pipe=common_base_srv_test_attachment(0);
    *frontend=common_base_srv_test_attachment(1);*ready=common_base_srv_test_attachment(2);*root_generation=42;return common_base_srv_test_result();
}
error_status_t Client_WaitFrontend(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,HANDLE process,
    unsigned long generation,HANDLE *pipe,HANDLE *frontend,unsigned long *root_generation,HANDLE *ready)
{
    if (++common_base_srv_test_waits%2==0)common_base_srv_test_latched=ERROR_BROKEN_PIPE;
    return common_base_srv_test_route(binding,connection,process,generation,pipe,frontend,root_generation,ready);
}
static void common_base_srv_test_closed(unsigned count)
{
    unsigned i;DWORD flags;
    for(i=0;i<count;++i)COMMON_BASE_SRV_TEST_CHECK(!GetHandleInformation(common_base_srv_test_exported[i],&flags));
}
typedef DWORD (*common_base_srv_test_event_client)(HANDLE *);
int main(void)
{
    DWORD before=0,after=0,generation,want,error;HANDLE output,pipe,frontend,ready;
    unsigned i,initial;
    RPC_ASYNC_STATE runtime;
    /* Exclude RPC's first-use process resources, not per-call resources. */
    COMMON_BASE_SRV_TEST_CHECK(RpcAsyncInitializeHandle(&runtime,sizeof(runtime))==RPC_S_OK);
    common_base_srv_test_event_client events[]={common_base_srv_client_worker_frontend_capability,
        common_base_srv_client_open_native_backend};
    common_base_srv_test_expected.binding=(RPC_BINDING_HANDLE)(ULONG_PTR)11;
    common_base_srv_test_expected.connection=(VDM_CONNECTION)(ULONG_PTR)12;
    common_base_srv_test_expected.process=CreateEventW(NULL,TRUE,FALSE,NULL);common_base_srv_test_expected.generation=13;
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_test_expected.process && GetProcessHandleCount(GetCurrentProcess(),&before));
    for(i=0;i<ARRAYSIZE(events);++i) {
        COMMON_BASE_SRV_TEST_CHECK(events[i](NULL)==ERROR_INVALID_PARAMETER);
        common_base_srv_test_offline=TRUE;output=common_base_srv_test_expected.process;COMMON_BASE_SRV_TEST_CHECK(events[i](&output)==ERROR_INVALID_STATE && !output);
        common_base_srv_test_offline=FALSE;
        common_base_srv_test_latched=ERROR_BROKEN_PIPE;
        output=common_base_srv_test_expected.process;COMMON_BASE_SRV_TEST_CHECK(events[i](&output)==common_base_srv_test_latched && !output);
        common_base_srv_test_latched=0;
    }
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_acquire_console_context(NULL,NULL)==ERROR_INVALID_PARAMETER);
    output=common_base_srv_test_expected.process;
    common_base_srv_test_offline=TRUE;
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_acquire_console_context(NULL,&output)==ERROR_INVALID_STATE && !output);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_join_frontend(NULL,NULL,&output,&generation)==ERROR_INVALID_STATE && !output && !generation);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_register_native_backend(NULL)==ERROR_INVALID_STATE);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_worker_io_transition(1)==ERROR_INVALID_STATE);
    common_base_srv_test_offline=FALSE;
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_worker_io_checkpoint(2,42,NULL)==ERROR_INVALID_PARAMETER);
    generation=99;
    common_base_srv_test_offline=TRUE;
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_worker_io_checkpoint(2,42,&generation)==ERROR_INVALID_STATE && generation==COMMON_PROTOCOL_WORKER_IO_KEEP);
    common_base_srv_test_offline=FALSE;
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_wait_frontend(NULL,&frontend,&generation,&ready)==ERROR_INVALID_PARAMETER);
    pipe=frontend=ready=common_base_srv_test_expected.process;generation=99;
    common_base_srv_test_offline=TRUE;
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_wait_frontend(&pipe,&frontend,&generation,&ready)==ERROR_INVALID_STATE);
    common_base_srv_test_offline=FALSE;
    COMMON_BASE_SRV_TEST_CHECK(!pipe && !frontend && !ready && !generation && !common_base_srv_test_calls);
    for(common_base_srv_test_mode=1;common_base_srv_test_mode<3;++common_base_srv_test_mode) {
        generation=99;
        want=common_base_srv_test_mode==1 ? ERROR_ACCESS_DENIED : RPC_S_CALL_FAILED;
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_worker_io_checkpoint(COMMON_PROTOCOL_WORKER_IO_CHECKPOINT_COMPLETE,42,&generation)==want);
        COMMON_BASE_SRV_TEST_CHECK(generation==COMMON_PROTOCOL_WORKER_IO_KEEP);
    }
    for(common_base_srv_test_mode=1;common_base_srv_test_mode<3;++common_base_srv_test_mode) {
        initial=common_base_srv_test_calls;want=common_base_srv_test_mode==1 ? ERROR_ACCESS_DENIED : RPC_S_CALL_FAILED;
        /* Successful async replies use the actual NTSRV/runtime tests.
         * These stubs assert issuance exceptions and attachment cleanup. */
        for(i=0;i<ARRAYSIZE(events);++i) {
            COMMON_BASE_SRV_TEST_CHECK(events[i](&output)==want);
            COMMON_BASE_SRV_TEST_CHECK(!output);common_base_srv_test_closed(1);
        }
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_acquire_console_context(common_base_srv_test_expected.process,&output)==want);
        COMMON_BASE_SRV_TEST_CHECK(!output);common_base_srv_test_closed(1);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_join_frontend(common_base_srv_test_expected.process,NULL,&output,&generation)==want);
        COMMON_BASE_SRV_TEST_CHECK(!output && !generation);common_base_srv_test_closed(1);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_register_native_backend(common_base_srv_test_expected.process)==want);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_worker_io_transition(1)==want);
        /* Actual RPC/CAF exercises successful completion; this stub only
         * covers issuance failure and notification-event cleanup. */
        for(i=0;i<2;++i) {
            generation=99;
            error=common_base_srv_client_wait_frontend(&pipe,&frontend,&generation,&ready);
            COMMON_BASE_SRV_TEST_CHECK(error==(i ? ERROR_BROKEN_PIPE : want));
            common_base_srv_test_latched=0;
            COMMON_BASE_SRV_TEST_CHECK(!pipe && !frontend && !ready && !generation);common_base_srv_test_closed(3);
        }
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_test_calls==initial+ARRAYSIZE(events)+6);
    }
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_test_waits==4);
    common_base_srv_test_mode=2;common_base_srv_test_expected.binding=(RPC_BINDING_HANDLE)(ULONG_PTR)21;
    common_base_srv_test_expected.connection=(VDM_CONNECTION)(ULONG_PTR)22;common_base_srv_test_expected.generation=23;
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_open_native_backend(&output)==RPC_S_CALL_FAILED && !output);common_base_srv_test_closed(1);
    COMMON_BASE_SRV_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && before==after);
    COMMON_BASE_SRV_TEST_CHECK(WaitForSingleObject(common_base_srv_test_expected.process,0)==WAIT_TIMEOUT);CloseHandle(common_base_srv_test_expected.process);
    printf("%s common worker-control RPC %u checks %u failures; handle delta=%ld\n",
        common_base_srv_test_failures ? "FAIL" : "PASS",common_base_srv_test_checks,common_base_srv_test_failures,(LONG)after-(LONG)before);
    return common_base_srv_test_failures ? 1 : 0;
}
