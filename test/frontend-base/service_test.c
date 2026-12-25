/* Service pump unit: real threads/events, local frontend client bindings.
 * NTSRV authentication and Console restoration require integration tests. */
#include "frontend-base/channel_internal.h"
#include "common/base-srv/frontend_client_interface.h"
#include "common/protocol/frontend_lifecycle_interface.h"
#include <stdio.h>
#define FRONTEND_BASE_TEST_CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %u: %s error=%lu\n",__LINE__,#x,GetLastError());ExitProcess(1);}}while(0)
typedef struct frontend_base_test_service_fixture {
    common_frontend_key key;
    frontend_base_service service;
    HANDLE notify,state,broker,attached,detached,faulted,retired,prepared,input_ready;
    volatile LONG request,action,starts,stops,acks,faults,returns;
    DWORD stop_error,fault_error,retire_error,return_error,park_error;
} frontend_base_test_service_fixture;
DWORD common_base_srv_client_retire_workerless_frontend(const common_frontend_key *key,DWORD *action)
{
    frontend_base_test_service_fixture *f=CONTAINING_RECORD(key,frontend_base_test_service_fixture,key);
    ResetEvent(f->state);
    *action=(DWORD)InterlockedExchange(&f->action,0);
    if(*action)SetEvent(f->retired);
    return f->retire_error;
}
static DWORD frontend_base_test_retirement(void *context,const common_frontend_key *key,DWORD action)
{
    frontend_base_test_service_fixture *f=context;
    FRONTEND_BASE_TEST_CHECK(key==&f->key);
    if(action==COMMON_PROTOCOL_FRONTEND_RETIRE_PARK && f->park_error) {
        InterlockedExchange(&f->action,COMMON_PROTOCOL_FRONTEND_RETIRE_RETURN_CONSOLE);
        return f->park_error;
    }
    if(action==COMMON_PROTOCOL_FRONTEND_RETIRE_RETURN_CONSOLE) {
        InterlockedIncrement(&f->returns);
        if(f->park_error)SetEvent(f->prepared);
        if(f->return_error) {
            InterlockedExchange(&f->action,action); /* NTSRV still requires return. */
            SetEvent(f->state);
            return f->return_error;
        }
    }
    return 0;
}
static DWORD frontend_base_test_prepare(const common_frontend_key *key)
{
    frontend_base_test_service_fixture *f=CONTAINING_RECORD(key,frontend_base_test_service_fixture,key);
    FRONTEND_BASE_TEST_CHECK(SetEvent(f->prepared));
    return ERROR_SUCCESS;
}
DWORD common_base_srv_client_frontend_request(const common_frontend_key *key,DWORD *id,HANDLE *worker)
{
    frontend_base_test_service_fixture *f=CONTAINING_RECORD(key,frontend_base_test_service_fixture,key);
    LONG value=InterlockedExchange(&f->request,0);
    ResetEvent(f->notify);*id=0;*worker=NULL;
    if(!value)return ERROR_NOT_FOUND;
    if(value==2)return 0;
    *id=17;
    FRONTEND_BASE_TEST_CHECK(DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),worker,SYNCHRONIZE,FALSE,0));
    return 0;
}
DWORD frontend_base_channel_open(frontend_base_service *s,DWORD id,HANDLE worker)
{
    frontend_base_test_service_fixture *f=s->context;
    FRONTEND_BASE_TEST_CHECK(id==17 && worker && !s->reader);CloseHandle(worker);
    s->reader=CreateEventW(NULL,TRUE,FALSE,NULL);FRONTEND_BASE_TEST_CHECK(s->reader);
    InterlockedIncrement(&f->starts);SetEvent(f->attached);return 0;
}
DWORD frontend_base_channel_close(frontend_base_service *s)
{
    frontend_base_test_service_fixture *f=s->context;
    if(!s->reader)return 0;
    if(f->stop_error)return f->stop_error;
    CloseHandle(s->reader);s->reader=NULL;InterlockedIncrement(&f->stops);
    return 0;
}
DWORD common_base_srv_client_frontend_notice(const common_frontend_key *key,enum common_protocol_frontend_notice action)
{
    frontend_base_test_service_fixture *f=CONTAINING_RECORD(key,frontend_base_test_service_fixture,key);
    if(action==COMMON_PROTOCOL_FE_NOTICE_CLOSE) {
        InterlockedIncrement(&f->faults);SetEvent(f->faulted);return f->fault_error;
    }
    FRONTEND_BASE_TEST_CHECK(action==COMMON_PROTOCOL_FE_NOTICE_DETACHED && !f->service.reader && f->starts==f->stops);
    InterlockedIncrement(&f->acks);SetEvent(f->detached);return 0;
}
static const frontend_base_ops frontend_base_test_service_ops={.retirement=frontend_base_test_retirement,.prepare_requests=frontend_base_test_prepare};
static void frontend_base_test_configure(frontend_base_test_service_fixture *f)
{
    frontend_base_service *s=&f->service;
    ZeroMemory(f,sizeof(*f));
    f->notify=CreateEventW(NULL,TRUE,FALSE,NULL);f->state=CreateEventW(NULL,TRUE,FALSE,NULL);
    /* Waitable local event substitutes service liveness only in this unit. */
    f->broker=CreateEventW(NULL,TRUE,FALSE,NULL);
    f->attached=CreateEventW(NULL,TRUE,FALSE,NULL);f->detached=CreateEventW(NULL,TRUE,FALSE,NULL);
    f->faulted=CreateEventW(NULL,TRUE,FALSE,NULL);
    f->retired=CreateEventW(NULL,TRUE,FALSE,NULL);
    f->prepared=CreateEventW(NULL,TRUE,FALSE,NULL);
    FRONTEND_BASE_TEST_CHECK(f->notify && f->state && f->broker && f->attached && f->detached && f->faulted && f->retired && f->prepared);
    f->input_ready=CreateEventW(NULL,TRUE,FALSE,NULL);FRONTEND_BASE_TEST_CHECK(f->input_ready);
    s->key=&f->key;s->notification=f->notify;s->broker=f->broker;
    s->changed=f->state;s->input_ready=f->input_ready;s->context=f;s->ops=&frontend_base_test_service_ops;
}
static void frontend_base_test_initialize(frontend_base_test_service_fixture *f)
{
    frontend_base_test_configure(f);
    FRONTEND_BASE_TEST_CHECK(!frontend_base_service_start(&f->service));
}
static void frontend_base_test_attach(frontend_base_test_service_fixture *f)
{
    ResetEvent(f->attached);InterlockedExchange(&f->request,1);SetEvent(f->notify);
    FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(f->attached,5000)==WAIT_OBJECT_0);
}
static void frontend_base_test_dispose(frontend_base_test_service_fixture *f)
{
    FRONTEND_BASE_TEST_CHECK(!frontend_base_service_stop(&f->service));
    FRONTEND_BASE_TEST_CHECK(!f->service.reader);
    CloseHandle(f->input_ready);CloseHandle(f->notify);CloseHandle(f->state);CloseHandle(f->broker);
    CloseHandle(f->attached);CloseHandle(f->detached);CloseHandle(f->faulted);CloseHandle(f->retired);CloseHandle(f->prepared);
}
static DWORD frontend_base_test_wait_exit(frontend_base_test_service_fixture *f)
{
    DWORD code;
    HANDLE thread=f->service.thread;
    FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
    FRONTEND_BASE_TEST_CHECK(GetExitCodeThread(thread,&code));return code;
}
int main(void)
{
    frontend_base_test_service_fixture a,b;
    frontend_base_service rejected;
    frontend_base_test_configure(&a);frontend_base_test_initialize(&b);
#define FRONTEND_BASE_TEST_REJECT(member) do { rejected=a.service;rejected.member=NULL; \
    FRONTEND_BASE_TEST_CHECK(frontend_base_service_start(&rejected)==ERROR_INVALID_PARAMETER && !rejected.thread); } while(0)
    FRONTEND_BASE_TEST_REJECT(key);FRONTEND_BASE_TEST_REJECT(notification);FRONTEND_BASE_TEST_REJECT(broker);FRONTEND_BASE_TEST_REJECT(changed);FRONTEND_BASE_TEST_REJECT(input_ready);FRONTEND_BASE_TEST_REJECT(ops);
#undef FRONTEND_BASE_TEST_REJECT
    FRONTEND_BASE_TEST_CHECK(frontend_base_service_start(NULL)==ERROR_INVALID_PARAMETER);
    rejected=a.service;
    FRONTEND_BASE_TEST_CHECK(!frontend_base_service_start(&a.service));
    FRONTEND_BASE_TEST_CHECK(!frontend_base_service_stop(&a.service));
    a.service=rejected; /* Reuse the borrowed handles after join. */
    FRONTEND_BASE_TEST_CHECK(!frontend_base_service_start(&a.service));
    frontend_base_test_attach(&a);frontend_base_test_attach(&b);
    InterlockedExchange(&a.request,2);SetEvent(a.notify);
    FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(a.detached,5000)==WAIT_OBJECT_0);
    FRONTEND_BASE_TEST_CHECK(a.acks==1 && !a.service.reader && b.service.reader && b.stops==0);
    frontend_base_test_attach(&a);FRONTEND_BASE_TEST_CHECK(a.starts==2);
    frontend_base_test_dispose(&a);FRONTEND_BASE_TEST_CHECK(b.service.reader && b.stops==0);frontend_base_test_dispose(&b);

    frontend_base_test_initialize(&a);frontend_base_test_attach(&a);
    SetEvent(a.service.reader); /* EOF is not an NTSRV release. */
    FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(a.faulted,5000)==WAIT_OBJECT_0);
    FRONTEND_BASE_TEST_CHECK(a.faults==1 && a.acks==0 && a.stops==0);
    InterlockedExchange(&a.action,COMMON_PROTOCOL_FRONTEND_RETIRE_FINAL_CLOSE);SetEvent(a.state);
    FRONTEND_BASE_TEST_CHECK(frontend_base_test_wait_exit(&a)==ERROR_PIPE_NOT_CONNECTED);
    frontend_base_test_dispose(&a);FRONTEND_BASE_TEST_CHECK(a.stops==1 && a.faults==1);

    frontend_base_test_initialize(&a);frontend_base_test_attach(&a);a.stop_error=ERROR_BUSY;
    FRONTEND_BASE_TEST_CHECK(frontend_base_service_stop(&a.service)==ERROR_BUSY);
    FRONTEND_BASE_TEST_CHECK(a.service.thread && a.service.reader && !a.stops && !a.acks);
    a.stop_error=0;frontend_base_test_dispose(&a);FRONTEND_BASE_TEST_CHECK(a.stops==1);

    frontend_base_test_initialize(&a);frontend_base_test_attach(&a);SetEvent(a.broker);
    FRONTEND_BASE_TEST_CHECK(frontend_base_test_wait_exit(&a)==ERROR_INVALID_HANDLE);
    FRONTEND_BASE_TEST_CHECK(!a.faults && !a.acks);frontend_base_test_dispose(&a);

    frontend_base_test_initialize(&a);frontend_base_test_attach(&a);a.fault_error=ERROR_ACCESS_DENIED;
    SetEvent(a.service.reader);
    FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(a.faulted,5000)==WAIT_OBJECT_0);
    SetEvent(a.broker);FRONTEND_BASE_TEST_CHECK(frontend_base_test_wait_exit(&a)==ERROR_INVALID_HANDLE);
    FRONTEND_BASE_TEST_CHECK(a.faults==1 && !a.acks);frontend_base_test_dispose(&a);
    frontend_base_test_initialize(&a);frontend_base_test_attach(&a);
    InterlockedExchange(&a.action,COMMON_PROTOCOL_FRONTEND_RETIRE_RETURN_CONSOLE);SetEvent(a.state);
    FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(a.retired,5000)==WAIT_OBJECT_0);
    /* Return preparation freezes new I/O admission and ignores channel EOF. */
    InterlockedExchange(&a.request,1);SetEvent(a.notify);SetEvent(a.service.reader);
    InterlockedExchange(&a.action,COMMON_PROTOCOL_FRONTEND_RETIRE_FINAL_CLOSE);SetEvent(a.state);
    FRONTEND_BASE_TEST_CHECK(frontend_base_test_wait_exit(&a)==ERROR_SUCCESS);
    FRONTEND_BASE_TEST_CHECK(a.starts==1 && !a.acks && !a.faults);frontend_base_test_dispose(&a);

    frontend_base_test_initialize(&a);frontend_base_test_attach(&a);a.retire_error=ERROR_WRITE_FAULT;
    InterlockedExchange(&a.action,COMMON_PROTOCOL_FRONTEND_RETIRE_RETURN_CONSOLE);SetEvent(a.state);
    FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(a.faulted,5000)==WAIT_OBJECT_0);
    FRONTEND_BASE_TEST_CHECK(a.faults==1 && !a.acks && !a.stops);
    SetEvent(a.broker);FRONTEND_BASE_TEST_CHECK(frontend_base_test_wait_exit(&a)==ERROR_INVALID_HANDLE);frontend_base_test_dispose(&a);

    /* Management close supersedes PARK before READY can be acknowledged. */
    frontend_base_test_initialize(&a);a.park_error=ERROR_ACCESS_DENIED;
    InterlockedExchange(&a.action,COMMON_PROTOCOL_FRONTEND_RETIRE_PARK);SetEvent(a.state);
    FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(a.prepared,5000)==WAIT_OBJECT_0);
    FRONTEND_BASE_TEST_CHECK(a.returns==1 && a.faults==1 && !a.acks);
    InterlockedExchange(&a.action,COMMON_PROTOCOL_FRONTEND_RETIRE_FINAL_CLOSE);SetEvent(a.state);
    FRONTEND_BASE_TEST_CHECK(frontend_base_test_wait_exit(&a)==ERROR_ACCESS_DENIED);frontend_base_test_dispose(&a);

    frontend_base_test_initialize(&a);frontend_base_test_attach(&a);a.return_error=ERROR_WRITE_FAULT;
    InterlockedExchange(&a.action,COMMON_PROTOCOL_FRONTEND_RETIRE_RETURN_CONSOLE);SetEvent(a.state);
    FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(a.faulted,5000)==WAIT_OBJECT_0);
    FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(a.service.thread,0)==WAIT_TIMEOUT);
    SetEvent(a.broker);FRONTEND_BASE_TEST_CHECK(frontend_base_test_wait_exit(&a)==ERROR_INVALID_HANDLE);
    FRONTEND_BASE_TEST_CHECK(a.returns==1 && a.faults==1 && !a.acks && !a.stops);
    FRONTEND_BASE_TEST_CHECK(a.action==COMMON_PROTOCOL_FRONTEND_RETIRE_RETURN_CONSOLE && WaitForSingleObject(a.state,0)==WAIT_OBJECT_0);
    frontend_base_test_dispose(&a);

    frontend_base_test_initialize(&a);
    FRONTEND_BASE_TEST_CHECK(SetEvent(a.notify));
    FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(a.prepared,5000)==WAIT_OBJECT_0);
    FRONTEND_BASE_TEST_CHECK(ResetEvent(a.prepared));
    InterlockedExchange(&a.action,COMMON_PROTOCOL_FRONTEND_RETIRE_PARK);SetEvent(a.state);
    FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(a.retired,5000)==WAIT_OBJECT_0);
    /* PARK must keep observing work even if no channel was attached. */
    FRONTEND_BASE_TEST_CHECK(SetEvent(a.notify));
    FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(a.prepared,5000)==WAIT_OBJECT_0);
    FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(a.state,0)==WAIT_TIMEOUT);
    frontend_base_test_dispose(&a);FRONTEND_BASE_TEST_CHECK(!a.starts && !a.acks && !a.faults);

    frontend_base_test_initialize(&a);
    InterlockedExchange(&a.action,-1);SetEvent(a.state);
    FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(a.faulted,5000)==WAIT_OBJECT_0);
    InterlockedExchange(&a.action,COMMON_PROTOCOL_FRONTEND_RETIRE_FINAL_CLOSE);SetEvent(a.state);
    FRONTEND_BASE_TEST_CHECK(frontend_base_test_wait_exit(&a)==ERROR_INVALID_DATA);
    frontend_base_test_dispose(&a);FRONTEND_BASE_TEST_CHECK(a.faults==1 && !a.starts && !a.acks);

    puts("PASS frontend-base service isolation release ordering fault authority and retained failed join");
    return 0;
}
