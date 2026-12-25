/* Service pump unit: real threads/events, local frontend client bindings.
 * NTSRV authentication and Console restoration require integration tests. */
#include "frontend-base/channel.h"
#include "common/base-srv/frontend_client_interface.h"
#include "common/protocol/frontend_lifecycle_interface.h"
#include <stdio.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %u: %s error=%lu\n",__LINE__,#x,GetLastError());ExitProcess(1);}}while(0)
typedef struct fixture {
    common_frontend_key key;
    frontend_base_service service;
    HANDLE notify,state,broker,attached,detached,faulted,retired,prepared,input_ready;
    volatile LONG request,action,starts,stops,acks,faults,returns;
    DWORD stop_error,fault_error,retire_error,return_error,park_error;
} fixture;
DWORD common_base_srv_client_retire_workerless_frontend(const common_frontend_key *key,DWORD *action)
{
    fixture *f=CONTAINING_RECORD(key,fixture,key);
    ResetEvent(f->state);
    *action=(DWORD)InterlockedExchange(&f->action,0);
    if(*action)SetEvent(f->retired);
    return f->retire_error;
}
static DWORD retirement(void *context,const common_frontend_key *key,DWORD action)
{
    fixture *f=context;
    CHECK(key==&f->key);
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
static DWORD prepare(const common_frontend_key *key)
{
    fixture *f=CONTAINING_RECORD(key,fixture,key);
    CHECK(SetEvent(f->prepared));
    return ERROR_SUCCESS;
}
DWORD common_base_srv_client_frontend_request(const common_frontend_key *key,DWORD *id,HANDLE *worker)
{
    fixture *f=CONTAINING_RECORD(key,fixture,key);
    LONG value=InterlockedExchange(&f->request,0);
    ResetEvent(f->notify);*id=0;*worker=NULL;
    if(!value)return ERROR_NOT_FOUND;
    if(value==2)return 0;
    *id=17;
    CHECK(DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),worker,SYNCHRONIZE,FALSE,0));
    return 0;
}
DWORD frontend_base_channel_start(frontend_base_service *s,DWORD id,HANDLE worker)
{
    fixture *f=s->context;
    CHECK(id==17 && worker && !s->reader);CloseHandle(worker);
    s->reader=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(s->reader);
    InterlockedIncrement(&f->starts);SetEvent(f->attached);return 0;
}
DWORD frontend_base_channel_stop(frontend_base_service *s)
{
    fixture *f=s->context;
    if(!s->reader)return 0;
    if(f->stop_error)return f->stop_error;
    CloseHandle(s->reader);s->reader=NULL;InterlockedIncrement(&f->stops);
    return 0;
}
DWORD common_base_srv_client_frontend_notice(const common_frontend_key *key,enum common_protocol_frontend_notice action)
{
    fixture *f=CONTAINING_RECORD(key,fixture,key);
    if(action==COMMON_PROTOCOL_FE_NOTICE_CLOSE) {
        InterlockedIncrement(&f->faults);SetEvent(f->faulted);return f->fault_error;
    }
    CHECK(action==COMMON_PROTOCOL_FE_NOTICE_DETACHED && !f->service.reader && f->starts==f->stops);
    InterlockedIncrement(&f->acks);SetEvent(f->detached);return 0;
}
static const frontend_base_ops ops={.retirement=retirement,.prepare_requests=prepare};
static void configure(fixture *f)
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
    CHECK(f->notify && f->state && f->broker && f->attached && f->detached && f->faulted && f->retired && f->prepared);
    f->input_ready=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(f->input_ready);
    s->key=&f->key;s->notification=f->notify;s->broker=f->broker;
    s->changed=f->state;s->input_ready=f->input_ready;s->context=f;s->ops=&ops;
}
static void initialize(fixture *f)
{
    configure(f);
    CHECK(!frontend_base_service_start(&f->service));
}
static void attach(fixture *f)
{
    ResetEvent(f->attached);InterlockedExchange(&f->request,1);SetEvent(f->notify);
    CHECK(WaitForSingleObject(f->attached,5000)==WAIT_OBJECT_0);
}
static void dispose(fixture *f)
{
    CHECK(!frontend_base_service_stop(&f->service));
    CHECK(!f->service.reader);
    CloseHandle(f->input_ready);CloseHandle(f->notify);CloseHandle(f->state);CloseHandle(f->broker);
    CloseHandle(f->attached);CloseHandle(f->detached);CloseHandle(f->faulted);CloseHandle(f->retired);CloseHandle(f->prepared);
}
static DWORD wait_exit(fixture *f)
{
    DWORD code;
    HANDLE thread=f->service.thread;
    CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
    CHECK(GetExitCodeThread(thread,&code));return code;
}
int main(void)
{
    fixture a,b;
    frontend_base_service rejected;
    configure(&a);initialize(&b);
#define REJECT(member) do { rejected=a.service;rejected.member=NULL; \
    CHECK(frontend_base_service_start(&rejected)==ERROR_INVALID_PARAMETER && !rejected.thread); } while(0)
    REJECT(key);REJECT(notification);REJECT(broker);REJECT(changed);REJECT(input_ready);REJECT(ops);
#undef REJECT
    CHECK(frontend_base_service_start(NULL)==ERROR_INVALID_PARAMETER);
    rejected=a.service;
    CHECK(!frontend_base_service_start(&a.service));
    CHECK(!frontend_base_service_stop(&a.service));
    a.service=rejected; /* Reuse the borrowed handles after join. */
    CHECK(!frontend_base_service_start(&a.service));
    attach(&a);attach(&b);
    InterlockedExchange(&a.request,2);SetEvent(a.notify);
    CHECK(WaitForSingleObject(a.detached,5000)==WAIT_OBJECT_0);
    CHECK(a.acks==1 && !a.service.reader && b.service.reader && b.stops==0);
    attach(&a);CHECK(a.starts==2);
    dispose(&a);CHECK(b.service.reader && b.stops==0);dispose(&b);

    initialize(&a);attach(&a);
    SetEvent(a.service.reader); /* EOF is not an NTSRV release. */
    CHECK(WaitForSingleObject(a.faulted,5000)==WAIT_OBJECT_0);
    CHECK(a.faults==1 && a.acks==0 && a.stops==0);
    InterlockedExchange(&a.action,COMMON_PROTOCOL_FRONTEND_RETIRE_FINAL_CLOSE);SetEvent(a.state);
    CHECK(wait_exit(&a)==ERROR_PIPE_NOT_CONNECTED);
    dispose(&a);CHECK(a.stops==1 && a.faults==1);

    initialize(&a);attach(&a);a.stop_error=ERROR_BUSY;
    CHECK(frontend_base_service_stop(&a.service)==ERROR_BUSY);
    CHECK(a.service.thread && a.service.reader && !a.stops && !a.acks);
    a.stop_error=0;dispose(&a);CHECK(a.stops==1);

    initialize(&a);attach(&a);SetEvent(a.broker);
    CHECK(wait_exit(&a)==ERROR_INVALID_HANDLE);
    CHECK(!a.faults && !a.acks);dispose(&a);

    initialize(&a);attach(&a);a.fault_error=ERROR_ACCESS_DENIED;
    SetEvent(a.service.reader);
    CHECK(WaitForSingleObject(a.faulted,5000)==WAIT_OBJECT_0);
    SetEvent(a.broker);CHECK(wait_exit(&a)==ERROR_INVALID_HANDLE);
    CHECK(a.faults==1 && !a.acks);dispose(&a);
    initialize(&a);attach(&a);
    InterlockedExchange(&a.action,COMMON_PROTOCOL_FRONTEND_RETIRE_RETURN_CONSOLE);SetEvent(a.state);
    CHECK(WaitForSingleObject(a.retired,5000)==WAIT_OBJECT_0);
    /* Return preparation freezes new I/O admission and ignores channel EOF. */
    InterlockedExchange(&a.request,1);SetEvent(a.notify);SetEvent(a.service.reader);
    InterlockedExchange(&a.action,COMMON_PROTOCOL_FRONTEND_RETIRE_FINAL_CLOSE);SetEvent(a.state);
    CHECK(wait_exit(&a)==ERROR_SUCCESS);
    CHECK(a.starts==1 && !a.acks && !a.faults);dispose(&a);

    initialize(&a);attach(&a);a.retire_error=ERROR_WRITE_FAULT;
    InterlockedExchange(&a.action,COMMON_PROTOCOL_FRONTEND_RETIRE_RETURN_CONSOLE);SetEvent(a.state);
    CHECK(WaitForSingleObject(a.faulted,5000)==WAIT_OBJECT_0);
    CHECK(a.faults==1 && !a.acks && !a.stops);
    SetEvent(a.broker);CHECK(wait_exit(&a)==ERROR_INVALID_HANDLE);dispose(&a);

    /* Management close supersedes PARK before READY can be acknowledged. */
    initialize(&a);a.park_error=ERROR_ACCESS_DENIED;
    InterlockedExchange(&a.action,COMMON_PROTOCOL_FRONTEND_RETIRE_PARK);SetEvent(a.state);
    CHECK(WaitForSingleObject(a.prepared,5000)==WAIT_OBJECT_0);
    CHECK(a.returns==1 && a.faults==1 && !a.acks);
    InterlockedExchange(&a.action,COMMON_PROTOCOL_FRONTEND_RETIRE_FINAL_CLOSE);SetEvent(a.state);
    CHECK(wait_exit(&a)==ERROR_ACCESS_DENIED);dispose(&a);

    initialize(&a);attach(&a);a.return_error=ERROR_WRITE_FAULT;
    InterlockedExchange(&a.action,COMMON_PROTOCOL_FRONTEND_RETIRE_RETURN_CONSOLE);SetEvent(a.state);
    CHECK(WaitForSingleObject(a.faulted,5000)==WAIT_OBJECT_0);
    CHECK(WaitForSingleObject(a.service.thread,0)==WAIT_TIMEOUT);
    SetEvent(a.broker);CHECK(wait_exit(&a)==ERROR_INVALID_HANDLE);
    CHECK(a.returns==1 && a.faults==1 && !a.acks && !a.stops);
    CHECK(a.action==COMMON_PROTOCOL_FRONTEND_RETIRE_RETURN_CONSOLE && WaitForSingleObject(a.state,0)==WAIT_OBJECT_0);
    dispose(&a);

    initialize(&a);
    CHECK(SetEvent(a.notify));
    CHECK(WaitForSingleObject(a.prepared,5000)==WAIT_OBJECT_0);
    CHECK(ResetEvent(a.prepared));
    InterlockedExchange(&a.action,COMMON_PROTOCOL_FRONTEND_RETIRE_PARK);SetEvent(a.state);
    CHECK(WaitForSingleObject(a.retired,5000)==WAIT_OBJECT_0);
    /* PARK must keep observing work even if no channel was attached. */
    CHECK(SetEvent(a.notify));
    CHECK(WaitForSingleObject(a.prepared,5000)==WAIT_OBJECT_0);
    CHECK(WaitForSingleObject(a.state,0)==WAIT_TIMEOUT);
    dispose(&a);CHECK(!a.starts && !a.acks && !a.faults);

    initialize(&a);
    InterlockedExchange(&a.action,-1);SetEvent(a.state);
    CHECK(WaitForSingleObject(a.faulted,5000)==WAIT_OBJECT_0);
    InterlockedExchange(&a.action,COMMON_PROTOCOL_FRONTEND_RETIRE_FINAL_CLOSE);SetEvent(a.state);
    CHECK(wait_exit(&a)==ERROR_INVALID_DATA);
    dispose(&a);CHECK(a.faults==1 && !a.starts && !a.acks);

    puts("PASS frontend-base service isolation release ordering fault authority and retained failed join");
    return 0;
}
