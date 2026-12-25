#include "worker-base/input_watch.h"
#include <stdio.h>
#define CHECK(x) do { if(!(x)){printf("FAIL line %d: %s (%lu)\n",__LINE__,#x,GetLastError());return 1;} ++checks; } while(0)
static unsigned checks;
typedef struct probe { HANDLE seen,source; volatile LONG count; DWORD error; volatile LONG failures; HANDLE task; } probe;
static DWORD ready(void *context)
{
    probe *p=context;
    ResetEvent(p->source);InterlockedIncrement(&p->count);SetEvent(p->seen);
    return p->error;
}
static void closed(void *context)
{probe *p=context;InterlockedIncrement(&p->count);SetEvent(p->seen);}
static DWORD task_closed(void *context)
{probe *p=context;ResetEvent(p->task);InterlockedIncrement(&p->count);SetEvent(p->seen);return ERROR_SUCCESS;}
static void failed(void *context,DWORD error)
{probe *p=context;p->error=error;InterlockedIncrement(&p->failures);SetEvent(p->seen);}
static void dispose_probe(probe *p,HANDLE stop,HANDLE shutdown)
{
    CloseHandle(p->seen);
    if(p->source)CloseHandle(p->source);
    CloseHandle(stop);CloseHandle(shutdown);
}
static void console_closed(void *context)
{probe *p=context;InterlockedAdd(&p->count,10);SetEvent(p->seen);}
int main(void)
{
    enum { ownership_cycles = 8 };
    DWORD before,after;unsigned i;
    CHECK(worker_base_input_watch_create(NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL)==NULL);
    CHECK(GetLastError()==ERROR_INVALID_PARAMETER);
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    for(i=0;i<ownership_cycles;++i) {
        HANDLE shutdown=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE stop=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE source=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE next=CreateEventW(NULL,TRUE,FALSE,NULL);
        worker_base_input_watch *w=worker_base_input_watch_create(NULL,shutdown,NULL,stop,NULL,NULL,NULL,NULL,NULL,NULL);
        CHECK(w!=NULL);CHECK(!worker_base_input_watch_bind(w,source));
        compat_console_input_readiness *r=worker_base_input_watch_readiness(w);
        CHECK(SetEvent(source));
        CHECK(WaitForSingleObject(r->wake,3000)==WAIT_OBJECT_0);
        CHECK(ResetEvent(source));CHECK(!compat_console_input_readiness_ack(r));
        /* One bounded wait checks that the watcher does not publish stale
         * readiness again. Later cycles check synchronous reset and cleanup. */
        CHECK(WaitForSingleObject(r->wake, i == 0 ? 20 : 0)==WAIT_TIMEOUT);
        CloseHandle(source);CHECK(!worker_base_input_watch_bind(w,NULL));
        CHECK(!worker_base_input_watch_bind(w,next));CHECK(SetEvent(next));
        CHECK(WaitForSingleObject(r->wake,3000)==WAIT_OBJECT_0);
        CHECK(SetEvent(stop));worker_base_input_watch_destroy(w);
        CloseHandle(next);CloseHandle(stop);CloseHandle(shutdown);
    }
    {
        HANDLE shutdown=CreateEventW(NULL,TRUE,FALSE,NULL),stop=CreateEventW(NULL,TRUE,FALSE,NULL);
        probe p={CreateEventW(NULL,TRUE,FALSE,NULL),CreateEventW(NULL,TRUE,FALSE,NULL),0,0};
        worker_base_input_watch *w=worker_base_input_watch_create(NULL,shutdown,NULL,stop,ready,NULL,closed,NULL,failed,&p);
        CHECK(w!=NULL);CHECK(!worker_base_input_watch_bind(w,p.source));
        CHECK(SetEvent(p.source));CHECK(WaitForSingleObject(p.seen,3000)==WAIT_OBJECT_0);
        CHECK(p.count==1);CHECK(!compat_console_input_readiness_ack(worker_base_input_watch_readiness(w)));
        ResetEvent(p.seen);CHECK(SetEvent(p.source));
        CHECK(WaitForSingleObject(p.seen,3000)==WAIT_OBJECT_0);CHECK(p.count==2);
        CHECK(SetEvent(shutdown));ResetEvent(p.seen);
        /* Destroy joins the shutdown callback; no sleep guesses completion. */
        worker_base_input_watch_destroy(w);CHECK(p.count==3);
        dispose_probe(&p,stop,shutdown);
    }
    {
        HANDLE shutdown=CreateEventW(NULL,TRUE,FALSE,NULL),stop=CreateEventW(NULL,TRUE,FALSE,NULL);
        probe p={CreateEventW(NULL,TRUE,FALSE,NULL),CreateEventW(NULL,TRUE,FALSE,NULL),0,ERROR_INVALID_DATA};
        worker_base_input_watch *w=worker_base_input_watch_create(NULL,shutdown,NULL,stop,ready,NULL,NULL,NULL,failed,&p);
        CHECK(w!=NULL);CHECK(!worker_base_input_watch_bind(w,p.source));
        CHECK(SetEvent(p.source));CHECK(WaitForSingleObject(p.seen,3000)==WAIT_OBJECT_0);
        worker_base_input_watch_destroy(w);CHECK(p.count==1 && p.error==ERROR_INVALID_DATA && p.failures==1);
        dispose_probe(&p,stop,shutdown);
    }
    {
        HANDLE shutdown=CreateEventW(NULL,TRUE,FALSE,NULL),stop=CreateEventW(NULL,TRUE,TRUE,NULL);
        probe p={CreateEventW(NULL,TRUE,FALSE,NULL),CreateEventW(NULL,TRUE,TRUE,NULL),0,0};
        worker_base_input_watch *w=worker_base_input_watch_create(NULL,shutdown,NULL,stop,ready,NULL,closed,NULL,failed,&p);
        CHECK(w!=NULL);CHECK(!worker_base_input_watch_bind(w,p.source));
        worker_base_input_watch_destroy(w);CHECK(p.count==0);
        dispose_probe(&p,stop,shutdown);
    }
    {
        HANDLE shutdown=CreateEventW(NULL,TRUE,TRUE,NULL),stop=CreateEventW(NULL,TRUE,FALSE,NULL);
        probe p={CreateEventW(NULL,TRUE,FALSE,NULL),CreateEventW(NULL,TRUE,TRUE,NULL),0,0};
        worker_base_input_watch *w=worker_base_input_watch_create(NULL,shutdown,NULL,stop,ready,NULL,closed,NULL,failed,&p);
        CHECK(w!=NULL);CHECK(WaitForSingleObject(p.seen,3000)==WAIT_OBJECT_0);
        worker_base_input_watch_destroy(w);CHECK(p.count==1);
        dispose_probe(&p,stop,shutdown);
    }
    /* Lifecycle-only consumer: no source and no character callbacks. */
    {
        HANDLE stop=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE shutdown=CreateEventW(NULL,TRUE,FALSE,NULL);
        probe p={CreateEventW(NULL,TRUE,FALSE,NULL),NULL,0,0};
        worker_base_input_watch *w=worker_base_input_watch_create(NULL,shutdown,NULL,stop,NULL,NULL,closed,NULL,failed,&p);
        CHECK(w!=NULL);CHECK(SetEvent(shutdown));
        CHECK(WaitForSingleObject(p.seen,10000)==WAIT_OBJECT_0);
        worker_base_input_watch_destroy(w);CHECK(p.count==1 && !p.failures);
        dispose_probe(&p,stop,shutdown);
    }
    /* A task-close instruction is non-terminal: it must not consume the
     * worker-close path or prevent a subsequent input-source rearm. */
    {
        HANDLE task=CreateEventW(NULL,TRUE,FALSE,NULL),stop=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE source=CreateEventW(NULL,TRUE,FALSE,NULL);
        probe p={CreateEventW(NULL,TRUE,FALSE,NULL),source,0,0};
        worker_base_input_watch *w=worker_base_input_watch_create(NULL,NULL,task,stop,
            ready,NULL,NULL,task_closed,failed,&p);
        CHECK(w!=NULL);CHECK(!worker_base_input_watch_bind(w,source));
        p.task=task;
        CHECK(SetEvent(task));CHECK(WaitForSingleObject(p.seen,3000)==WAIT_OBJECT_0);
        CHECK(p.count==1);CHECK(ResetEvent(p.seen));
        CHECK(SetEvent(source));CHECK(WaitForSingleObject(p.seen,3000)==WAIT_OBJECT_0);
        CHECK(p.count==2);CHECK(SetEvent(stop));worker_base_input_watch_destroy(w);
        dispose_probe(&p,stop,task);
    }
    /* No optional controls. Rebinding a pending wake must arm only its replacement. */
    {
        HANDLE stop=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE first=CreateEventW(NULL,TRUE,TRUE,NULL),next=CreateEventW(NULL,TRUE,FALSE,NULL);
        worker_base_input_watch *w=worker_base_input_watch_create(NULL,NULL,NULL,stop,NULL,NULL,NULL,NULL,NULL,NULL);
        CHECK(w && !worker_base_input_watch_bind(w,first));
        compat_console_input_readiness *r=worker_base_input_watch_readiness(w);
        CHECK(WaitForSingleObject(r->wake,3000)==WAIT_OBJECT_0);
        CHECK(!worker_base_input_watch_bind(w,next));
        CHECK(WaitForSingleObject(r->wake,0)==WAIT_TIMEOUT);
        CHECK(SetEvent(next));
        CHECK(WaitForSingleObject(r->wake,3000)==WAIT_OBJECT_0);
        worker_base_input_watch_destroy(w);
        CHECK(WaitForSingleObject(stop,0)==WAIT_OBJECT_0);
        CloseHandle(first);CloseHandle(next);CloseHandle(stop);
    }
    /* All optional controls present. Console close outranks worker close
     * and both outrank stop. Stop suppresses task dispatch. */
    for(i=0;i<3;++i) {
        HANDLE stop=CreateEventW(NULL,TRUE,TRUE,NULL),task=CreateEventW(NULL,TRUE,TRUE,NULL);
        HANDLE console=CreateEventW(NULL,TRUE,i==0,NULL),shutdown=CreateEventW(NULL,TRUE,i<2,NULL);
        probe p={CreateEventW(NULL,TRUE,FALSE,NULL),NULL,0,0,0,task};
        worker_base_input_watch *w=worker_base_input_watch_create(console,shutdown,task,stop,
            NULL,console_closed,closed,task_closed,failed,&p);
        CHECK(w && stop && task && console && shutdown && p.seen);
        worker_base_input_watch_destroy(w);
        CHECK(p.count==(i==0 ? 10 : i==1 ? 1 : 0) && !p.failures);
        CHECK(WaitForSingleObject(task,0)==WAIT_OBJECT_0);
        CloseHandle(task);CloseHandle(console);dispose_probe(&p,stop,shutdown);
    }
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&after));CHECK(after==before);
    printf("PASS shared input watcher: %u assertions; event/callback, rearm, source replacement, close priority, %u ownership cycles\n",
        checks, (unsigned)ownership_cycles);
    return 0;
}
