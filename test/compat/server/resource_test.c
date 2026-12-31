#include "../../../src/compat/xp-abi/server.h"
#include <stdio.h>
static unsigned compat_server_test_errors;
#define COMPAT_SERVER_TEST_CHECK(x) do { if (!(x)) { ++compat_server_test_errors; fprintf(stderr,"resource failure line %u\n",__LINE__); } } while (0)
static DWORD WINAPI compat_server_test_independent_thread(void *unused)
{
    (void)unused;
    return compat_server_base_bind_resources(NULL)!=NULL ||
           compat_server_base_server_request_thread()!=NULL ||
           compat_base_bind_interactive_scope(NULL)!=NULL ||
           compat_base_bind_process_registry(NULL)!=NULL;
}

static void compat_server_test_registry(compat_base_process_registry *registry)
{
    CSR_PROCESS first={0},second={0};
    HANDLE held=NULL,stale=GetCurrentProcess();
    DWORD pid=GetCurrentProcessId();
    COMPAT_SERVER_TEST_CHECK(compat_base_register_process(registry,&first,GetCurrentProcess()));
    COMPAT_SERVER_TEST_CHECK(first.SequenceNumber==1 && compat_server_process(ULongToHandle(pid))==&first);
    COMPAT_SERVER_TEST_CHECK(!compat_base_register_process(registry,&second,GetCurrentProcess()) &&
                             GetLastError()==ERROR_ALREADY_EXISTS);
    COMPAT_SERVER_TEST_CHECK(compat_base_retain_registered_process(registry,pid,1,&held));
    COMPAT_SERVER_TEST_CHECK(compat_base_remove_process(registry,&first) && !first.ProcessHandle);
    COMPAT_SERVER_TEST_CHECK(held && GetProcessId(held)==pid && CloseHandle(held));

    /* Reusing the PID must not authorize the previous record or generation. */
    COMPAT_SERVER_TEST_CHECK(compat_base_register_process(registry,&second,GetCurrentProcess()));
    COMPAT_SERVER_TEST_CHECK(second.SequenceNumber==2);
    COMPAT_SERVER_TEST_CHECK(!compat_base_remove_process(registry,&first) && GetLastError()==ERROR_NOT_FOUND);
    COMPAT_SERVER_TEST_CHECK(!compat_base_retain_registered_process(registry,pid,1,&stale) &&
                             GetLastError()==ERROR_ACCESS_DENIED && !stale);
    COMPAT_SERVER_TEST_CHECK(compat_server_process(ULongToHandle(pid))==&second);
    COMPAT_SERVER_TEST_CHECK(compat_base_remove_process(registry,&second));
    COMPAT_SERVER_TEST_CHECK(!compat_server_process(ULongToHandle(pid)));
    registry->next=MAXDWORD;
    COMPAT_SERVER_TEST_CHECK(!compat_base_register_process(registry,&first,GetCurrentProcess()) &&
                             GetLastError()==ERROR_ARITHMETIC_OVERFLOW);
    COMPAT_SERVER_TEST_CHECK(compat_base_process_registry_is_empty(registry));
}
static void compat_server_test_bindings(void)
{
    HANDLE thread;
    DWORD code=99;
    compat_base_process_registry registry;
    CSR_THREAD caller={0},peer={0};
    compat_base_interactive_scope user={0},other={0};
    if(!compat_base_initialize_process_registry(&registry)){++compat_server_test_errors;return;}
    COMPAT_SERVER_TEST_CHECK(!compat_base_bind_process_registry(&registry));
    COMPAT_SERVER_TEST_CHECK(!compat_server_base_bind_server_request_thread(&caller));
    COMPAT_SERVER_TEST_CHECK(!compat_base_bind_interactive_scope(&user));
    COMPAT_SERVER_TEST_CHECK(compat_server_base_bind_server_request_thread(&peer)==&caller);
    COMPAT_SERVER_TEST_CHECK(compat_server_base_server_request_thread()==&peer);
    COMPAT_SERVER_TEST_CHECK(compat_base_bind_interactive_scope(&other)==&user);
    COMPAT_SERVER_TEST_CHECK(compat_server_base_bind_server_request_thread(&caller)==&peer);
    COMPAT_SERVER_TEST_CHECK(compat_base_bind_interactive_scope(&user)==&other);
    compat_server_test_registry(&registry);
    thread=CreateThread(NULL,0,compat_server_test_independent_thread,NULL,0,NULL);
    COMPAT_SERVER_TEST_CHECK(thread && WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
    COMPAT_SERVER_TEST_CHECK(GetExitCodeThread(thread,&code) && !code);
    if(thread)COMPAT_SERVER_TEST_CHECK(CloseHandle(thread));
    COMPAT_SERVER_TEST_CHECK(compat_base_bind_process_registry(NULL)==&registry);
    COMPAT_SERVER_TEST_CHECK(compat_server_base_bind_server_request_thread(NULL)==&caller);
    COMPAT_SERVER_TEST_CHECK(compat_base_bind_interactive_scope(NULL)==&user);
    COMPAT_SERVER_TEST_CHECK(compat_base_destroy_process_registry(&registry));
}

static void compat_server_test_transfer(compat_base_broker_vdm_receipts *streams,HANDLE source)
{
    uint32_t key;
    HANDLE taken=NULL,missing=NULL;
    COMPAT_SERVER_TEST_CHECK(!compat_base_broker_vdm_receipt_accept(streams,COMPAT_BASE_BROKER_VDM_STDOUT,source,&key));
    COMPAT_SERVER_TEST_CHECK(compat_base_broker_vdm_receipt_take(streams,2,key,COMPAT_BASE_BROKER_VDM_STDIN,&taken)==ERROR_ACCESS_DENIED && !taken);
    COMPAT_SERVER_TEST_CHECK(!compat_base_broker_vdm_receipt_take(streams,1,key,COMPAT_BASE_BROKER_VDM_STDIN,&taken));
    COMPAT_SERVER_TEST_CHECK(compat_base_broker_vdm_receipt_take(streams,1,key,COMPAT_BASE_BROKER_VDM_STDIN,&missing)==ERROR_NOT_FOUND && !missing);
    COMPAT_SERVER_TEST_CHECK(taken && taken!=source && ResetEvent(taken) && WaitForSingleObject(source,0)==WAIT_TIMEOUT);
    COMPAT_SERVER_TEST_CHECK(CloseHandle(taken));
}

int main(void)
{
    compat_server_base_resource_scope scope,nested={0};
    compat_base_broker_vdm_receipts streams;
    HANDLE event=CreateEventW(NULL,TRUE,FALSE,NULL),copy=NULL,rejected;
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
    compat_server_test_transfer(&streams,event);
    compat_server_test_bindings();
    COMPAT_SERVER_TEST_CHECK(compat_server_base_bind_resources(NULL)==&scope);
    COMPAT_SERVER_TEST_CHECK(CloseHandle(event));
    compat_base_broker_vdm_receipts_drain(&streams);
    printf("BASE_RESOURCE errors=%u duplicates=1 closes=1\n",compat_server_test_errors);
    return compat_server_test_errors?1:0;
}
