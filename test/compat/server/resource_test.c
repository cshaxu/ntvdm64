#include "../../../src/compat/xp-abi/server.h"
#include <stdio.h>
static unsigned compat_server_test_errors;
#define COMPAT_SERVER_TEST_CHECK(x) do { if (!(x)) { ++compat_server_test_errors; fprintf(stderr,"resource failure line %u\n",__LINE__); } } while (0)
static DWORD WINAPI compat_server_test_independent_thread(void *unused)
{
    (void)unused;
    return compat_server_base_bind_resources(NULL)!=NULL;
}
int main(void)
{
    compat_server_base_resource_scope scope,nested={0};
    compat_base_broker_vdm_receipts streams;
    HANDLE event=CreateEventW(NULL,TRUE,FALSE,NULL),copy=NULL,thread,rejected;
    DWORD code=99,next=0;
    uint32_t id=0;
    COMPAT_SERVER_TEST_CHECK(event!=NULL);
    COMPAT_SERVER_TEST_CHECK(compat_base_broker_vdm_receipts_initialize(&streams,1)==0);
    compat_server_base_initialize_resource_scope(&scope,&streams,1,COMPAT_BASE_BROKER_VDM_PARENT_WAIT,&next);
    COMPAT_SERVER_TEST_CHECK(!compat_server_base_bind_resources(&scope));
    COMPAT_SERVER_TEST_CHECK(compat_server_base_bind_resources(&nested)==&scope);
    COMPAT_SERVER_TEST_CHECK(compat_server_base_bind_resources(&scope)==&nested);
    COMPAT_SERVER_TEST_CHECK(compat_server_base_deliver_scoped_wait(&scope,event,&id)==STATUS_SUCCESS && id);
    COMPAT_SERVER_TEST_CHECK(!compat_base_broker_vdm_receipt_resolve(&streams,1,id,COMPAT_BASE_BROKER_VDM_PARENT_WAIT,&copy));
    COMPAT_SERVER_TEST_CHECK(next==2 && !(id&1));
    COMPAT_SERVER_TEST_CHECK(copy && copy!=event && SetEvent(copy) && WaitForSingleObject(event,0)==WAIT_OBJECT_0);
    COMPAT_SERVER_TEST_CHECK(compat_base_broker_vdm_receipt_resolve(&streams,2,id,COMPAT_BASE_BROKER_VDM_PARENT_WAIT,&rejected)==ERROR_ACCESS_DENIED && !rejected);
    COMPAT_SERVER_TEST_CHECK(compat_base_broker_vdm_receipt_resolve(&streams,1,id,COMPAT_BASE_BROKER_VDM_WORKER_WAIT,&rejected)==ERROR_ACCESS_DENIED && !rejected);
    COMPAT_SERVER_TEST_CHECK(!compat_base_broker_vdm_receipt_revoke(&streams,1,id));
    __try {
        COMPAT_SERVER_TEST_CHECK(!GetHandleInformation(copy,&code) && GetLastError()==ERROR_INVALID_HANDLE);
    } __except (GetExceptionCode()==STATUS_INVALID_HANDLE?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH) {
        /* Strict handle checking can report a closed handle as an exception. */
    }
    COMPAT_SERVER_TEST_CHECK(compat_base_broker_vdm_receipt_revoke(&streams,1,id)==ERROR_NOT_FOUND);
    scope.generation=2;
    COMPAT_SERVER_TEST_CHECK(compat_server_base_deliver_scoped_wait(&scope,event,&id)==STATUS_INVALID_HANDLE);
    COMPAT_SERVER_TEST_CHECK(WaitForSingleObject(event,0)==WAIT_OBJECT_0);
    thread=CreateThread(NULL,0,compat_server_test_independent_thread,NULL,0,NULL);
    COMPAT_SERVER_TEST_CHECK(thread && WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
    COMPAT_SERVER_TEST_CHECK(GetExitCodeThread(thread,&code) && !code);
    COMPAT_SERVER_TEST_CHECK(compat_server_base_bind_resources(NULL)==&scope);
    COMPAT_SERVER_TEST_CHECK(CloseHandle(thread) && CloseHandle(event));
    compat_base_broker_vdm_receipts_drain(&streams);
    printf("BASE_RESOURCE errors=%u duplicates=1 closes=1\n",compat_server_test_errors);
    return compat_server_test_errors?1:0;
}
