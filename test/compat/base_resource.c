#include "server.h"
#include <stdio.h>
static unsigned errors;
#define CHECK(x) do { if (!(x)) { ++errors; fprintf(stderr,"resource failure line %u\n",__LINE__); } } while (0)
static DWORD WINAPI independent_thread(void *unused)
{
    (void)unused;
    return OpenNtBaseBindResources(NULL)!=NULL;
}
int main(void)
{
    OPENNT_BASE_RESOURCE_SCOPE scope;
    broker_vdm_receipts streams;
    HANDLE event=CreateEventW(NULL,TRUE,FALSE,NULL),copy=NULL,thread,rejected;
    DWORD code=99,next=0;
    uint32_t id=0;
    CHECK(event!=NULL);
    CHECK(broker_vdm_receipts_initialize(&streams,1)==0);
    OpenNtBaseInitializeResourceScope(&scope,GetCurrentProcess(),&streams,1,BROKER_VDM_PARENT_WAIT,&next);
    CHECK(!OpenNtBaseBindResources(&scope.binding));
    CHECK(OpenNtBaseDeliverScopedWait(&scope,event,&id)==STATUS_SUCCESS && id);
    CHECK(!broker_vdm_receipt_resolve(&streams,1,id,BROKER_VDM_PARENT_WAIT,&copy));
    CHECK(next==2 && !(id&1));
    CHECK(copy && copy!=event && SetEvent(copy) && WaitForSingleObject(event,0)==WAIT_OBJECT_0);
    CHECK(broker_vdm_receipt_resolve(&streams,2,id,BROKER_VDM_PARENT_WAIT,&rejected)==ERROR_ACCESS_DENIED && !rejected);
    CHECK(broker_vdm_receipt_resolve(&streams,1,id,BROKER_VDM_WORKER_WAIT,&rejected)==ERROR_ACCESS_DENIED && !rejected);
    CHECK(!broker_vdm_receipt_revoke(&streams,1,id));
    __try {
        CHECK(!GetHandleInformation(copy,&code) && GetLastError()==ERROR_INVALID_HANDLE);
    } __except (GetExceptionCode()==STATUS_INVALID_HANDLE?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH) {
        /* Strict handle checking can report a closed handle as an exception. */
    }
    CHECK(broker_vdm_receipt_revoke(&streams,1,id)==ERROR_NOT_FOUND);
    scope.generation=2;
    CHECK(OpenNtBaseDeliverScopedWait(&scope,event,&id)==STATUS_INVALID_HANDLE);
    CHECK(WaitForSingleObject(event,0)==WAIT_OBJECT_0);
    thread=CreateThread(NULL,0,independent_thread,NULL,0,NULL);
    CHECK(thread && WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
    CHECK(GetExitCodeThread(thread,&code) && !code);
    CHECK(OpenNtBaseBindResources(NULL)==&scope.binding);
    CHECK(CloseHandle(thread) && CloseHandle(event));
    broker_vdm_receipts_drain(&streams);
    printf("BASE_RESOURCE errors=%u duplicates=1 closes=1\n",errors);
    return errors?1:0;
}
