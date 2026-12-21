/* Service pump unit: real threads/events, local frontend client bindings.
 * NTSRV authentication and Console restoration require integration tests. */
#include "frontend-base/service.h"
#include "common/base_srv/frontend_client.h"
#include "common/protocol/frontend_lifecycle.h"
#include <stdio.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %u: %s error=%lu\n",__LINE__,#x,GetLastError());ExitProcess(1);}}while(0)
typedef struct fixture {
    common_frontend_key key;
    frontend_base_service *service;
    HANDLE notify,state,broker,retire,attached,detached,faulted,retired,prepared,channel;
    volatile LONG request,action,starts,stops,acks,faults;
    DWORD stop_error,fault_error,retire_error;
} fixture;
DWORD OpenNtBaseClientRetireWorkerlessFrontend(const common_frontend_key *key,DWORD *action)
{
    fixture *f=CONTAINING_RECORD(key,fixture,key);
    ResetEvent(f->state);
    *action=(DWORD)InterlockedExchange(&f->action,0);
    if(*action)SetEvent(f->retired);
    return f->retire_error;
}
static DWORD prepare(void *context)
{
    fixture *f=context;
    CHECK(SetEvent(f->prepared));
    return ERROR_SUCCESS;
}
DWORD OpenNtBaseClientFrontendRequest(const common_frontend_key *key,DWORD *id,HANDLE *worker)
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
static DWORD channel_start(void *context,DWORD id,HANDLE worker,void **channel)
{
    fixture *f=context;
    CHECK(id==17 && worker && !f->channel);CloseHandle(worker);
    f->channel=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(f->channel);
    *channel=f->channel;InterlockedIncrement(&f->starts);
    SetEvent(f->attached);return 0;
}
static DWORD channel_stop(void *context,void *channel)
{
    fixture *f=context;
    CHECK(channel==f->channel);
    if(f->stop_error)return f->stop_error;
    CloseHandle(f->channel);f->channel=NULL;InterlockedIncrement(&f->stops);
    return 0;
}
static HANDLE channel_thread(void *context,void *channel){(void)context;return channel;}
DWORD OpenNtBaseClientFrontendIoDisconnected(const common_frontend_key *key)
{
    fixture *f=CONTAINING_RECORD(key,fixture,key);
    CHECK(!f->channel && f->starts==f->stops);
    InterlockedIncrement(&f->acks);SetEvent(f->detached);return 0;
}
DWORD OpenNtBaseClientCloseFrontendInstance(const common_frontend_key *key)
{
    fixture *f=CONTAINING_RECORD(key,fixture,key);
    InterlockedIncrement(&f->faults);SetEvent(f->faulted);return f->fault_error;
}
static const frontend_base_service_ops ops={NULL,prepare,channel_start,channel_stop,channel_thread};
static void initialize(fixture *f)
{
    ZeroMemory(f,sizeof(*f));
    f->notify=CreateEventW(NULL,TRUE,FALSE,NULL);f->state=CreateEventW(NULL,TRUE,FALSE,NULL);
    /* Waitable local event substitutes service liveness only in this unit. */
    f->broker=CreateEventW(NULL,TRUE,FALSE,NULL);f->retire=CreateEventW(NULL,TRUE,FALSE,NULL);
    f->attached=CreateEventW(NULL,TRUE,FALSE,NULL);f->detached=CreateEventW(NULL,TRUE,FALSE,NULL);
    f->faulted=CreateEventW(NULL,TRUE,FALSE,NULL);
    f->retired=CreateEventW(NULL,TRUE,FALSE,NULL);
    f->prepared=CreateEventW(NULL,TRUE,FALSE,NULL);
    CHECK(f->notify && f->state && f->broker && f->retire && f->attached && f->detached && f->faulted && f->retired && f->prepared);
    CHECK(!frontend_base_service_start(&f->key,f->notify,f->retire,f->broker,f->state,&ops,f,&f->service));
}
static void attach(fixture *f)
{
    ResetEvent(f->attached);InterlockedExchange(&f->request,1);SetEvent(f->notify);
    CHECK(WaitForSingleObject(f->attached,5000)==WAIT_OBJECT_0);
}
static void dispose(fixture *f)
{
    CHECK(!frontend_base_service_stop(f->service));
    CHECK(!f->channel);
    CloseHandle(f->notify);CloseHandle(f->state);CloseHandle(f->broker);CloseHandle(f->retire);
    CloseHandle(f->attached);CloseHandle(f->detached);CloseHandle(f->faulted);CloseHandle(f->retired);CloseHandle(f->prepared);
}
static DWORD wait_exit(fixture *f)
{
    DWORD code;
    HANDLE thread=frontend_base_service_thread(f->service);
    CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
    CHECK(GetExitCodeThread(thread,&code));return code;
}
int main(void)
{
    fixture a,b;
    frontend_base_service *rejected;
    initialize(&a);initialize(&b);attach(&a);attach(&b);
    rejected=a.service;
    CHECK(frontend_base_service_start(&a.key,NULL,a.retire,a.broker,a.state,&ops,&a,&rejected)==ERROR_INVALID_PARAMETER);
    CHECK(!rejected);
    rejected=a.service;
    CHECK(frontend_base_service_start(&a.key,a.notify,a.retire,a.broker,NULL,&ops,&a,&rejected)==ERROR_INVALID_PARAMETER);
    CHECK(!rejected);
    rejected=a.service;
    CHECK(frontend_base_service_start(&a.key,a.notify,a.retire,a.broker,a.state,NULL,&a,&rejected)==ERROR_INVALID_PARAMETER);
    CHECK(!rejected);
    CHECK(frontend_base_service_start(&a.key,a.notify,a.retire,a.broker,a.state,&ops,&a,NULL)==ERROR_INVALID_PARAMETER);
    InterlockedExchange(&a.request,2);SetEvent(a.notify);
    CHECK(WaitForSingleObject(a.detached,5000)==WAIT_OBJECT_0);
    CHECK(a.acks==1 && !a.channel && b.channel && b.stops==0);
    attach(&a);CHECK(a.starts==2);
    dispose(&a);CHECK(b.channel && b.stops==0);dispose(&b);

    initialize(&a);attach(&a);
    SetEvent(a.channel); /* EOF is not an NTSRV release. */
    CHECK(WaitForSingleObject(a.faulted,5000)==WAIT_OBJECT_0);
    CHECK(a.faults==1 && a.acks==0 && a.stops==0);
    InterlockedExchange(&a.action,OPENNT_FRONTEND_RETIRE_FINAL_CLOSE);SetEvent(a.state);
    CHECK(wait_exit(&a)==ERROR_PIPE_NOT_CONNECTED);
    dispose(&a);CHECK(a.stops==1 && a.faults==1);

    initialize(&a);attach(&a);a.stop_error=ERROR_BUSY;
    CHECK(frontend_base_service_stop(a.service)==ERROR_BUSY);
    CHECK(a.channel && !a.stops && !a.acks);
    a.stop_error=0;dispose(&a);CHECK(a.stops==1);

    initialize(&a);attach(&a);SetEvent(a.broker);
    CHECK(wait_exit(&a)==ERROR_INVALID_HANDLE);
    CHECK(!a.faults && !a.acks);dispose(&a);

    initialize(&a);attach(&a);a.fault_error=ERROR_ACCESS_DENIED;
    SetEvent(a.channel);
    CHECK(WaitForSingleObject(a.faulted,5000)==WAIT_OBJECT_0);
    SetEvent(a.broker);CHECK(wait_exit(&a)==ERROR_INVALID_HANDLE);
    CHECK(a.faults==1 && !a.acks);dispose(&a);
    initialize(&a);attach(&a);
    InterlockedExchange(&a.action,OPENNT_FRONTEND_RETIRE_RETURN_CONSOLE);SetEvent(a.state);
    CHECK(WaitForSingleObject(a.retired,5000)==WAIT_OBJECT_0);
    /* Return preparation freezes new I/O admission and ignores channel EOF. */
    InterlockedExchange(&a.request,1);SetEvent(a.notify);SetEvent(a.channel);
    InterlockedExchange(&a.action,OPENNT_FRONTEND_RETIRE_FINAL_CLOSE);SetEvent(a.state);
    CHECK(wait_exit(&a)==ERROR_SUCCESS);
    CHECK(a.starts==1 && !a.acks && !a.faults);dispose(&a);

    initialize(&a);attach(&a);a.retire_error=ERROR_WRITE_FAULT;
    InterlockedExchange(&a.action,OPENNT_FRONTEND_RETIRE_RETURN_CONSOLE);SetEvent(a.state);
    CHECK(WaitForSingleObject(a.faulted,5000)==WAIT_OBJECT_0);
    CHECK(a.faults==1 && !a.acks && !a.stops);
    SetEvent(a.broker);CHECK(wait_exit(&a)==ERROR_INVALID_HANDLE);dispose(&a);

    initialize(&a);
    CHECK(SetEvent(a.retire));
    CHECK(WaitForSingleObject(a.prepared,5000)==WAIT_OBJECT_0);
    CHECK(ResetEvent(a.retire) && ResetEvent(a.prepared));
    InterlockedExchange(&a.action,OPENNT_FRONTEND_RETIRE_PARK);SetEvent(a.state);
    CHECK(WaitForSingleObject(a.retired,5000)==WAIT_OBJECT_0);
    /* PARK must re-arm retirement even if no channel was attached. */
    CHECK(SetEvent(a.retire));
    CHECK(WaitForSingleObject(a.prepared,5000)==WAIT_OBJECT_0);
    CHECK(ResetEvent(a.retire));
    dispose(&a);CHECK(!a.starts && !a.acks && !a.faults);

    initialize(&a);
    InterlockedExchange(&a.action,-1);SetEvent(a.state);
    CHECK(WaitForSingleObject(a.faulted,5000)==WAIT_OBJECT_0);
    InterlockedExchange(&a.action,OPENNT_FRONTEND_RETIRE_FINAL_CLOSE);SetEvent(a.state);
    CHECK(wait_exit(&a)==ERROR_INVALID_DATA);
    dispose(&a);CHECK(a.faults==1 && !a.starts && !a.acks);

    /* Without a broker the notification occupies slot one. Reuse the
     * fixture only after the previous service has joined. */
    initialize(&a);
    CHECK(!frontend_base_service_stop(a.service));
    CHECK(!frontend_base_service_start(&a.key,a.notify,NULL,NULL,NULL,&ops,&a,&a.service));
    attach(&a);CHECK(a.starts==1 && !a.faults);
    dispose(&a);CHECK(a.stops==1);

    puts("PASS frontend-base service isolation release ordering fault authority and retained failed join");
    return 0;
}
