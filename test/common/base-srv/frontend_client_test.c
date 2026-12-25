#include "common/protocol/frontend_instance_interface.h"
static const common_frontend_key common_base_srv_test_frontend_key={0x123456789ULL,17};
#include <stdio.h>
#include "common/base-srv/frontend_client_interface.h"

static unsigned common_base_srv_test_checks,common_base_srv_test_failures,common_base_srv_test_calls,common_base_srv_test_mode;
#include "client_fixture.h"
static HANDLE common_base_srv_test_attachments[3];
#define COMMON_BASE_SRV_TEST_CHECK(x) do {++common_base_srv_test_checks;if(!(x)){++common_base_srv_test_failures;printf("FAIL %u %s\n",__LINE__,#x);}} while(0)
static void common_base_srv_test_peer(handle_t binding,VDM_CONNECTION connection,HANDLE process,DWORD generation)
{
    ++common_base_srv_test_calls;
    COMMON_BASE_SRV_TEST_CHECK(binding==common_base_srv_test_expected.binding && connection==common_base_srv_test_expected.connection &&
        process==common_base_srv_test_expected.process && generation==common_base_srv_test_expected.generation);
}
static HANDLE common_base_srv_test_attachment(unsigned index)
{
    common_base_srv_test_attachments[index]=CreateEventW(NULL,TRUE,FALSE,NULL);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_test_attachments[index]!=NULL);
    return common_base_srv_test_attachments[index];
}
error_status_t Client_StartFrontend(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,
    HANDLE process,unsigned long generation,__int64 window,unsigned long borrowed,
    HANDLE *root,HANDLE *capability,HANDLE *restored)
{
    common_base_srv_test_peer(binding,connection,process,generation);COMMON_BASE_SRV_TEST_CHECK(async && window==0x123456789LL && borrowed==1);
    *root=common_base_srv_test_attachment(0);*capability=common_base_srv_test_attachment(1);*restored=common_base_srv_test_attachment(2);
    RpcRaiseException(common_base_srv_test_mode==1 ? ERROR_ACCESS_DENIED : RPC_S_CALL_FAILED);return ERROR_SUCCESS;
}
error_status_t Client_RetireWorkerlessFrontend(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,
    HANDLE process,unsigned long generation,common_frontend_key key,unsigned long *retired)
{
    COMMON_BASE_SRV_TEST_CHECK(key.instance==common_base_srv_test_frontend_key.instance && key.generation==common_base_srv_test_frontend_key.generation);
    common_base_srv_test_peer(binding,connection,process,generation);COMMON_BASE_SRV_TEST_CHECK(async!=NULL);*retired=1;
    RpcRaiseException(common_base_srv_test_mode==1 ? ERROR_ACCESS_DENIED : RPC_S_CALL_FAILED);
    return ERROR_SUCCESS;
}
error_status_t Client_FrontendStartupResult(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,
    HANDLE process,unsigned long generation,HANDLE capability,unsigned long status)
{
    common_base_srv_test_peer(binding,connection,process,generation);
    COMMON_BASE_SRV_TEST_CHECK(async && capability==common_base_srv_test_expected.process && status==ERROR_WRITE_FAULT);
    RpcRaiseException(common_base_srv_test_mode==1 ? ERROR_ACCESS_DENIED : RPC_S_CALL_FAILED);return ERROR_SUCCESS;
}
/* Completion and positive replies belong to actual RPC/CAF tests. These
 * stubs exercise synchronous issuance exceptions and local event cleanup. */
#define COMMON_BASE_SRV_TEST_NO_OUTPUT(name) error_status_t Client_##name(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection, \
    HANDLE process,unsigned long generation) {common_base_srv_test_peer(binding,connection,process,generation);COMMON_BASE_SRV_TEST_CHECK(async!=NULL); \
    RpcRaiseException(common_base_srv_test_mode==1 ? ERROR_ACCESS_DENIED : RPC_S_CALL_FAILED);return ERROR_SUCCESS;}
COMMON_BASE_SRV_TEST_NO_OUTPUT(WaitFrontendConsoleRestored)

#define COMMON_BASE_SRV_TEST_KEY_ARGS PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection, \
    HANDLE process,unsigned long generation,common_frontend_key key
#define COMMON_BASE_SRV_TEST_KEY_FAIL() do { common_base_srv_test_peer(binding,connection,process,generation); \
    COMMON_BASE_SRV_TEST_CHECK(async && key.instance==common_base_srv_test_frontend_key.instance && key.generation==common_base_srv_test_frontend_key.generation); \
    RpcRaiseException(common_base_srv_test_mode==1 ? ERROR_ACCESS_DENIED : RPC_S_CALL_FAILED); } while(0)
error_status_t Client_FrontendNotice(COMMON_BASE_SRV_TEST_KEY_ARGS,unsigned long action)
{
    COMMON_BASE_SRV_TEST_CHECK(action>=COMMON_PROTOCOL_FE_NOTICE_DETACHED && action<=COMMON_PROTOCOL_FE_NOTICE_UNREGISTER);
    COMMON_BASE_SRV_TEST_KEY_FAIL();return 0;
}
error_status_t Client_RegisterFrontendLease(COMMON_BASE_SRV_TEST_KEY_ARGS,LONGLONG window,unsigned long creator,
    unsigned long borrowed,HANDLE restored)
{(void)window;(void)creator;(void)borrowed;(void)restored;COMMON_BASE_SRV_TEST_KEY_FAIL();return 0;}
error_status_t Client_FrontendJoinCandidate(COMMON_BASE_SRV_TEST_KEY_ARGS,unsigned long *nonce,unsigned long *pid)
{(void)nonce;(void)pid;COMMON_BASE_SRV_TEST_KEY_FAIL();return 0;}
error_status_t Client_FrontendJoinDecision(COMMON_BASE_SRV_TEST_KEY_ARGS,unsigned long nonce,unsigned long same)
{(void)nonce;(void)same;COMMON_BASE_SRV_TEST_KEY_FAIL();return 0;}
error_status_t Client_FrontendRequest(COMMON_BASE_SRV_TEST_KEY_ARGS,unsigned long *request,HANDLE *worker)
{(void)request;(void)worker;COMMON_BASE_SRV_TEST_KEY_FAIL();return 0;}
error_status_t Client_AttachFrontendRequest(COMMON_BASE_SRV_TEST_KEY_ARGS,unsigned long request,HANDLE channel,HANDLE ready)
{(void)request;(void)channel;(void)ready;COMMON_BASE_SRV_TEST_KEY_FAIL();return 0;}

/* Other facade exports are linked but are not exercised by this fixture. */
error_status_t Client_RegisterFrontendRoot(PRPC_ASYNC_STATE async,handle_t binding,
    VDM_CONNECTION connection,HANDLE process,unsigned long generation,HANDLE capability,
    common_frontend_key *key,HANDLE *event)
{
    common_base_srv_test_peer(binding,connection,process,generation);
    COMMON_BASE_SRV_TEST_CHECK(async && capability==common_base_srv_test_expected.process && key);
    *event=common_base_srv_test_attachment(0);
    RpcRaiseException(common_base_srv_test_mode==1 ? ERROR_ACCESS_DENIED : RPC_S_CALL_FAILED);return ERROR_SUCCESS;
}
error_status_t Client_RegisterEmbeddedFrontend(PRPC_ASYNC_STATE async,handle_t binding,
    VDM_CONNECTION connection,HANDLE process,unsigned long generation,LONGLONG vm,LONGLONG incarnation,
    common_frontend_key *key,HANDLE *notification,HANDLE *event)
{
    common_base_srv_test_peer(binding,connection,process,generation);
    COMMON_BASE_SRV_TEST_CHECK(async && vm==2 && incarnation==3 && key);
    *notification=common_base_srv_test_attachment(0);*event=common_base_srv_test_attachment(1);
    RpcRaiseException(common_base_srv_test_mode==1 ? ERROR_ACCESS_DENIED : RPC_S_CALL_FAILED);return ERROR_SUCCESS;
}
static void common_base_srv_test_facade_keys(void)
{
    common_frontend_key empty_instance={0,17},empty_generation={1,0};
    const common_frontend_key *keys[]={NULL,&empty_instance,&empty_generation,&common_base_srv_test_frontend_key};
    unsigned i,pass,initial;DWORD before,after,a,b,want;HANDLE worker;
    COMMON_BASE_SRV_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    for(pass=1;pass<=2;++pass)for(i=0;i<4;++i) {

        common_base_srv_test_mode=pass;initial=common_base_srv_test_calls;
        want=i<3 ? ERROR_INVALID_PARAMETER : (common_base_srv_test_mode==1 ? ERROR_ACCESS_DENIED : RPC_S_CALL_FAILED);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_notice(keys[i],COMMON_PROTOCOL_FE_NOTICE_QUIESCED)==want);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_register_frontend_lease(keys[i],0,0,FALSE,NULL)==want);
        a=b=91;
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_join_candidate(keys[i],&a,&b)==want);COMMON_BASE_SRV_TEST_CHECK(a==0 && b==0);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_join_decision(keys[i],1,FALSE)==want);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_notice(keys[i],COMMON_PROTOCOL_FE_NOTICE_READY)==want);
        a=91;worker=(HANDLE)1;
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_request(keys[i],&a,&worker)==want);COMMON_BASE_SRV_TEST_CHECK(a==0 && worker==NULL);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_attach_frontend_request(keys[i],1,NULL,NULL)==want);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_notice(keys[i],COMMON_PROTOCOL_FE_NOTICE_CLOSE)==want);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_notice(keys[i],COMMON_PROTOCOL_FE_NOTICE_UNREGISTER)==want);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_test_calls==initial+(i<3 ? 0u : 9u));
    }
    {
        common_rpc_connection saved=common_base_srv_test_expected;
        initial=common_base_srv_test_calls;
        common_base_srv_test_latched=ERROR_BROKEN_PIPE;
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_notice(NULL,COMMON_PROTOCOL_FE_NOTICE_READY)==common_base_srv_test_latched);
        for(i=0;i<3;++i) {
            common_base_srv_test_expected=saved;
            if(!i)common_base_srv_test_expected.binding=NULL;
            else if(i==1)common_base_srv_test_expected.connection=NULL;
            else common_base_srv_test_expected.process=NULL;
            COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_notice(NULL,COMMON_PROTOCOL_FE_NOTICE_READY)==ERROR_INVALID_STATE);
            COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_notice(NULL,COMMON_PROTOCOL_FE_NOTICE_QUIESCED)==common_base_srv_test_latched);
            COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_notice(NULL,COMMON_PROTOCOL_FE_NOTICE_CLOSE)==ERROR_INVALID_PARAMETER);
            COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_notice(NULL,COMMON_PROTOCOL_FE_NOTICE_UNREGISTER)==ERROR_INVALID_PARAMETER);
        }
        common_base_srv_test_expected=saved;common_base_srv_test_latched=0;
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_test_calls==initial);
    }
    COMMON_BASE_SRV_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && after==before);
}

static void common_base_srv_test_closed(unsigned count)
{
    unsigned i;DWORD flags;
    for(i=0;i<count;++i)COMMON_BASE_SRV_TEST_CHECK(!GetHandleInformation(common_base_srv_test_attachments[i],&flags));
}
int main(void)
{
    DWORD before=0,after=0,retired,want;
    HANDLE root,capability,restored,event;unsigned initial;
    RPC_ASYNC_STATE runtime;
    common_frontend_key key;
    common_protocol_frontend_location location={2,3};

    /* Initialize RPC's process-wide resources before measuring per-call
     * attachment and notification cleanup. No project call is warmed up. */
    COMMON_BASE_SRV_TEST_CHECK(RpcAsyncInitializeHandle(&runtime,sizeof(runtime))==RPC_S_OK);
    common_base_srv_test_expected.binding=(RPC_BINDING_HANDLE)(ULONG_PTR)11;
    common_base_srv_test_expected.connection=(VDM_CONNECTION)(ULONG_PTR)12;
    common_base_srv_test_expected.process=CreateEventW(NULL,TRUE,FALSE,NULL);common_base_srv_test_expected.generation=13;
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_test_expected.process && GetProcessHandleCount(GetCurrentProcess(),&before));
    common_base_srv_test_offline=TRUE;root=capability=restored=common_base_srv_test_expected.process;
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_start_frontend(0,FALSE,&root,&capability,&restored)==ERROR_INVALID_STATE);
    COMMON_BASE_SRV_TEST_CHECK(!root && !capability && !restored);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_start_frontend(0,FALSE,NULL,&capability,&restored)==ERROR_INVALID_PARAMETER);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_retire_workerless_frontend(&common_base_srv_test_frontend_key,NULL)==ERROR_INVALID_PARAMETER);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_register_frontend_root(common_base_srv_test_expected.process,&key,NULL)==ERROR_INVALID_PARAMETER);
    retired=77;event=common_base_srv_test_expected.process;
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_retire_workerless_frontend(&common_base_srv_test_frontend_key,&retired)==ERROR_INVALID_STATE && retired==77);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_register_frontend_root(common_base_srv_test_expected.process,&key,&event)==ERROR_INVALID_STATE && !event);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_notice(&common_base_srv_test_frontend_key,COMMON_PROTOCOL_FE_NOTICE_RESTORED)==ERROR_INVALID_STATE);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_startup_result(NULL,0)==ERROR_INVALID_STATE);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_wait_frontend_console_restored()==ERROR_INVALID_STATE);
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_notice(&common_base_srv_test_frontend_key,COMMON_PROTOCOL_FE_NOTICE_DETACHED)==ERROR_INVALID_STATE);
    COMMON_BASE_SRV_TEST_CHECK(!common_base_srv_test_calls);
    common_base_srv_test_offline=FALSE;
    COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_notice(&common_base_srv_test_frontend_key,0)==ERROR_INVALID_PARAMETER && !common_base_srv_test_calls);
    for(common_base_srv_test_mode=1;common_base_srv_test_mode<3;++common_base_srv_test_mode) {
        initial=common_base_srv_test_calls;want=common_base_srv_test_mode==1 ? ERROR_ACCESS_DENIED : RPC_S_CALL_FAILED;
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_start_frontend(0x123456789ULL,17,&root,&capability,&restored)==want);
        COMMON_BASE_SRV_TEST_CHECK(!root && !capability && !restored);common_base_srv_test_closed(3);
        retired=77;
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_retire_workerless_frontend(&common_base_srv_test_frontend_key,&retired)==want);COMMON_BASE_SRV_TEST_CHECK(retired==77);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_register_frontend_root(common_base_srv_test_expected.process,&key,&event)==want);
        COMMON_BASE_SRV_TEST_CHECK(!event && !key.instance && !key.generation);common_base_srv_test_closed(1);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_register_embedded_frontend(&location,&key,&root,&event)==want);
        COMMON_BASE_SRV_TEST_CHECK(!root && !event && !key.instance && !key.generation);common_base_srv_test_closed(2);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_notice(&common_base_srv_test_frontend_key,COMMON_PROTOCOL_FE_NOTICE_RESTORED)==want);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_wait_frontend_console_restored()==want);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_startup_result(common_base_srv_test_expected.process,ERROR_WRITE_FAULT)==want);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_notice(&common_base_srv_test_frontend_key,COMMON_PROTOCOL_FE_NOTICE_DETACHED)==want);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_test_calls==initial+8U);
        common_base_srv_test_latched=ERROR_BROKEN_PIPE;
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_notice(&common_base_srv_test_frontend_key,COMMON_PROTOCOL_FE_NOTICE_DETACHED)==common_base_srv_test_latched);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_notice(&common_base_srv_test_frontend_key,COMMON_PROTOCOL_FE_NOTICE_RESTORED)==common_base_srv_test_latched);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_frontend_startup_result(common_base_srv_test_expected.process,ERROR_WRITE_FAULT)==common_base_srv_test_latched);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_retire_workerless_frontend(&common_base_srv_test_frontend_key,&retired)==common_base_srv_test_latched);COMMON_BASE_SRV_TEST_CHECK(retired==77);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_client_register_frontend_root(common_base_srv_test_expected.process,&key,&event)==common_base_srv_test_latched);COMMON_BASE_SRV_TEST_CHECK(!event);
        COMMON_BASE_SRV_TEST_CHECK(common_base_srv_test_calls==initial+8U);
        common_base_srv_test_latched=0;
    }
    common_base_srv_test_facade_keys();
    COMMON_BASE_SRV_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && before==after);
    COMMON_BASE_SRV_TEST_CHECK(WaitForSingleObject(common_base_srv_test_expected.process,0)==WAIT_TIMEOUT);
    CloseHandle(common_base_srv_test_expected.process);
    printf("%s common frontend-control RPC %u checks %u failures; handle delta=%ld\n",
        common_base_srv_test_failures ? "FAIL" : "PASS",common_base_srv_test_checks,common_base_srv_test_failures,(LONG)after-(LONG)before);
    return common_base_srv_test_failures ? 1 : 0;
}
