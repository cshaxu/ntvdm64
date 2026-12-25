#include "worker-base/input_watch_interface.h"
#include <stdio.h>
#define WORKER_BASE_TEST_CHECK(x) do { if(!(x)){printf("FAIL line %d: %s (%lu)\n",__LINE__,#x,GetLastError());return 1;} ++worker_base_test_checks; } while(0)
static unsigned worker_base_test_checks;
typedef struct worker_base_test_probe { HANDLE seen,source; volatile LONG count; DWORD error; volatile LONG failures; HANDLE task; } worker_base_test_probe;
static DWORD worker_base_test_ready(void *context)
{
    worker_base_test_probe *p=context;
    ResetEvent(p->source);InterlockedIncrement(&p->count);SetEvent(p->seen);
    return p->error;
}
static void worker_base_test_closed(void *context)
{worker_base_test_probe *p=context;InterlockedIncrement(&p->count);SetEvent(p->seen);}
static DWORD worker_base_test_task_closed(void *context)
{worker_base_test_probe *p=context;ResetEvent(p->task);InterlockedIncrement(&p->count);SetEvent(p->seen);return ERROR_SUCCESS;}
static void worker_base_test_failed(void *context,DWORD error)
{worker_base_test_probe *p=context;p->error=error;InterlockedIncrement(&p->failures);SetEvent(p->seen);}
static void worker_base_test_dispose_probe(worker_base_test_probe *p,HANDLE stop,HANDLE shutdown)
{
    CloseHandle(p->seen);
    if(p->source)CloseHandle(p->source);
    CloseHandle(stop);CloseHandle(shutdown);
}
static void worker_base_test_console_closed(void *context)
{worker_base_test_probe *p=context;InterlockedAdd(&p->count,10);SetEvent(p->seen);}
int main(void)
{
    enum { WORKER_BASE_TEST_OWNERSHIP_CYCLES = 8 };
    DWORD before,after;unsigned i;
    WORKER_BASE_TEST_CHECK(worker_base_input_watch_create(NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL)==NULL);
    WORKER_BASE_TEST_CHECK(GetLastError()==ERROR_INVALID_PARAMETER);
    WORKER_BASE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    for(i=0;i<WORKER_BASE_TEST_OWNERSHIP_CYCLES;++i) {
        HANDLE shutdown=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE stop=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE source=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE next=CreateEventW(NULL,TRUE,FALSE,NULL);
        worker_base_input_watch *w=worker_base_input_watch_create(NULL,shutdown,NULL,stop,NULL,NULL,NULL,NULL,NULL,NULL);
        WORKER_BASE_TEST_CHECK(w!=NULL);WORKER_BASE_TEST_CHECK(!worker_base_input_watch_bind(w,source));
        compat_console_input_readiness *r=worker_base_input_watch_readiness(w);
        WORKER_BASE_TEST_CHECK(SetEvent(source));
        WORKER_BASE_TEST_CHECK(WaitForSingleObject(r->wake,3000)==WAIT_OBJECT_0);
        WORKER_BASE_TEST_CHECK(ResetEvent(source));WORKER_BASE_TEST_CHECK(!compat_console_input_readiness_ack(r));
        /* One bounded wait checks that the watcher does not publish stale
         * readiness again. Later cycles check synchronous reset and cleanup. */
        WORKER_BASE_TEST_CHECK(WaitForSingleObject(r->wake, i == 0 ? 20 : 0)==WAIT_TIMEOUT);
        CloseHandle(source);WORKER_BASE_TEST_CHECK(!worker_base_input_watch_bind(w,NULL));
        WORKER_BASE_TEST_CHECK(!worker_base_input_watch_bind(w,next));WORKER_BASE_TEST_CHECK(SetEvent(next));
        WORKER_BASE_TEST_CHECK(WaitForSingleObject(r->wake,3000)==WAIT_OBJECT_0);
        WORKER_BASE_TEST_CHECK(SetEvent(stop));worker_base_input_watch_destroy(w);
        CloseHandle(next);CloseHandle(stop);CloseHandle(shutdown);
    }
    {
        HANDLE shutdown=CreateEventW(NULL,TRUE,FALSE,NULL),stop=CreateEventW(NULL,TRUE,FALSE,NULL);
        worker_base_test_probe p={CreateEventW(NULL,TRUE,FALSE,NULL),CreateEventW(NULL,TRUE,FALSE,NULL),0,0};
        worker_base_input_watch *w=worker_base_input_watch_create(NULL,shutdown,NULL,stop,worker_base_test_ready,NULL,worker_base_test_closed,NULL,worker_base_test_failed,&p);
        WORKER_BASE_TEST_CHECK(w!=NULL);WORKER_BASE_TEST_CHECK(!worker_base_input_watch_bind(w,p.source));
        WORKER_BASE_TEST_CHECK(SetEvent(p.source));WORKER_BASE_TEST_CHECK(WaitForSingleObject(p.seen,3000)==WAIT_OBJECT_0);
        WORKER_BASE_TEST_CHECK(p.count==1);WORKER_BASE_TEST_CHECK(!compat_console_input_readiness_ack(worker_base_input_watch_readiness(w)));
        ResetEvent(p.seen);WORKER_BASE_TEST_CHECK(SetEvent(p.source));
        WORKER_BASE_TEST_CHECK(WaitForSingleObject(p.seen,3000)==WAIT_OBJECT_0);WORKER_BASE_TEST_CHECK(p.count==2);
        WORKER_BASE_TEST_CHECK(SetEvent(shutdown));ResetEvent(p.seen);
        /* Destroy joins the shutdown callback; no sleep guesses completion. */
        worker_base_input_watch_destroy(w);WORKER_BASE_TEST_CHECK(p.count==3);
        worker_base_test_dispose_probe(&p,stop,shutdown);
    }
    {
        HANDLE shutdown=CreateEventW(NULL,TRUE,FALSE,NULL),stop=CreateEventW(NULL,TRUE,FALSE,NULL);
        worker_base_test_probe p={CreateEventW(NULL,TRUE,FALSE,NULL),CreateEventW(NULL,TRUE,FALSE,NULL),0,ERROR_INVALID_DATA};
        worker_base_input_watch *w=worker_base_input_watch_create(NULL,shutdown,NULL,stop,worker_base_test_ready,NULL,NULL,NULL,worker_base_test_failed,&p);
        WORKER_BASE_TEST_CHECK(w!=NULL);WORKER_BASE_TEST_CHECK(!worker_base_input_watch_bind(w,p.source));
        WORKER_BASE_TEST_CHECK(SetEvent(p.source));WORKER_BASE_TEST_CHECK(WaitForSingleObject(p.seen,3000)==WAIT_OBJECT_0);
        worker_base_input_watch_destroy(w);WORKER_BASE_TEST_CHECK(p.count==1 && p.error==ERROR_INVALID_DATA && p.failures==1);
        worker_base_test_dispose_probe(&p,stop,shutdown);
    }
    {
        HANDLE shutdown=CreateEventW(NULL,TRUE,FALSE,NULL),stop=CreateEventW(NULL,TRUE,TRUE,NULL);
        worker_base_test_probe p={CreateEventW(NULL,TRUE,FALSE,NULL),CreateEventW(NULL,TRUE,TRUE,NULL),0,0};
        worker_base_input_watch *w=worker_base_input_watch_create(NULL,shutdown,NULL,stop,worker_base_test_ready,NULL,worker_base_test_closed,NULL,worker_base_test_failed,&p);
        WORKER_BASE_TEST_CHECK(w!=NULL);WORKER_BASE_TEST_CHECK(!worker_base_input_watch_bind(w,p.source));
        worker_base_input_watch_destroy(w);WORKER_BASE_TEST_CHECK(p.count==0);
        worker_base_test_dispose_probe(&p,stop,shutdown);
    }
    {
        HANDLE shutdown=CreateEventW(NULL,TRUE,TRUE,NULL),stop=CreateEventW(NULL,TRUE,FALSE,NULL);
        worker_base_test_probe p={CreateEventW(NULL,TRUE,FALSE,NULL),CreateEventW(NULL,TRUE,TRUE,NULL),0,0};
        worker_base_input_watch *w=worker_base_input_watch_create(NULL,shutdown,NULL,stop,worker_base_test_ready,NULL,worker_base_test_closed,NULL,worker_base_test_failed,&p);
        WORKER_BASE_TEST_CHECK(w!=NULL);WORKER_BASE_TEST_CHECK(WaitForSingleObject(p.seen,3000)==WAIT_OBJECT_0);
        worker_base_input_watch_destroy(w);WORKER_BASE_TEST_CHECK(p.count==1);
        worker_base_test_dispose_probe(&p,stop,shutdown);
    }
    /* Lifecycle-only consumer: no source and no character callbacks. */
    {
        HANDLE stop=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE shutdown=CreateEventW(NULL,TRUE,FALSE,NULL);
        worker_base_test_probe p={CreateEventW(NULL,TRUE,FALSE,NULL),NULL,0,0};
        worker_base_input_watch *w=worker_base_input_watch_create(NULL,shutdown,NULL,stop,NULL,NULL,worker_base_test_closed,NULL,worker_base_test_failed,&p);
        WORKER_BASE_TEST_CHECK(w!=NULL);WORKER_BASE_TEST_CHECK(SetEvent(shutdown));
        WORKER_BASE_TEST_CHECK(WaitForSingleObject(p.seen,10000)==WAIT_OBJECT_0);
        worker_base_input_watch_destroy(w);WORKER_BASE_TEST_CHECK(p.count==1 && !p.failures);
        worker_base_test_dispose_probe(&p,stop,shutdown);
    }
    /* A task-close instruction is non-terminal: it must not consume the
     * worker-close path or prevent a subsequent input-source rearm. */
    {
        HANDLE task=CreateEventW(NULL,TRUE,FALSE,NULL),stop=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE source=CreateEventW(NULL,TRUE,FALSE,NULL);
        worker_base_test_probe p={CreateEventW(NULL,TRUE,FALSE,NULL),source,0,0};
        worker_base_input_watch *w=worker_base_input_watch_create(NULL,NULL,task,stop,
            worker_base_test_ready,NULL,NULL,worker_base_test_task_closed,worker_base_test_failed,&p);
        WORKER_BASE_TEST_CHECK(w!=NULL);WORKER_BASE_TEST_CHECK(!worker_base_input_watch_bind(w,source));
        p.task=task;
        WORKER_BASE_TEST_CHECK(SetEvent(task));WORKER_BASE_TEST_CHECK(WaitForSingleObject(p.seen,3000)==WAIT_OBJECT_0);
        WORKER_BASE_TEST_CHECK(p.count==1);WORKER_BASE_TEST_CHECK(ResetEvent(p.seen));
        WORKER_BASE_TEST_CHECK(SetEvent(source));WORKER_BASE_TEST_CHECK(WaitForSingleObject(p.seen,3000)==WAIT_OBJECT_0);
        WORKER_BASE_TEST_CHECK(p.count==2);WORKER_BASE_TEST_CHECK(SetEvent(stop));worker_base_input_watch_destroy(w);
        worker_base_test_dispose_probe(&p,stop,task);
    }
    /* No optional controls. Rebinding a pending wake must arm only its replacement. */
    {
        HANDLE stop=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE first=CreateEventW(NULL,TRUE,TRUE,NULL),next=CreateEventW(NULL,TRUE,FALSE,NULL);
        worker_base_input_watch *w=worker_base_input_watch_create(NULL,NULL,NULL,stop,NULL,NULL,NULL,NULL,NULL,NULL);
        WORKER_BASE_TEST_CHECK(w && !worker_base_input_watch_bind(w,first));
        compat_console_input_readiness *r=worker_base_input_watch_readiness(w);
        WORKER_BASE_TEST_CHECK(WaitForSingleObject(r->wake,3000)==WAIT_OBJECT_0);
        WORKER_BASE_TEST_CHECK(!worker_base_input_watch_bind(w,next));
        WORKER_BASE_TEST_CHECK(WaitForSingleObject(r->wake,0)==WAIT_TIMEOUT);
        WORKER_BASE_TEST_CHECK(SetEvent(next));
        WORKER_BASE_TEST_CHECK(WaitForSingleObject(r->wake,3000)==WAIT_OBJECT_0);
        worker_base_input_watch_destroy(w);
        WORKER_BASE_TEST_CHECK(WaitForSingleObject(stop,0)==WAIT_OBJECT_0);
        CloseHandle(first);CloseHandle(next);CloseHandle(stop);
    }
    /* All optional controls present. Console close outranks worker close
     * and both outrank stop. Stop suppresses task dispatch. */
    for(i=0;i<3;++i) {
        HANDLE stop=CreateEventW(NULL,TRUE,TRUE,NULL),task=CreateEventW(NULL,TRUE,TRUE,NULL);
        HANDLE console=CreateEventW(NULL,TRUE,i==0,NULL),shutdown=CreateEventW(NULL,TRUE,i<2,NULL);
        worker_base_test_probe p={CreateEventW(NULL,TRUE,FALSE,NULL),NULL,0,0,0,task};
        worker_base_input_watch *w=worker_base_input_watch_create(console,shutdown,task,stop,
            NULL,worker_base_test_console_closed,worker_base_test_closed,worker_base_test_task_closed,worker_base_test_failed,&p);
        WORKER_BASE_TEST_CHECK(w && stop && task && console && shutdown && p.seen);
        worker_base_input_watch_destroy(w);
        WORKER_BASE_TEST_CHECK(p.count==(i==0 ? 10 : i==1 ? 1 : 0) && !p.failures);
        WORKER_BASE_TEST_CHECK(WaitForSingleObject(task,0)==WAIT_OBJECT_0);
        CloseHandle(task);CloseHandle(console);worker_base_test_dispose_probe(&p,stop,shutdown);
    }
    WORKER_BASE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&after));WORKER_BASE_TEST_CHECK(after==before);
    printf("PASS shared input watcher: %u assertions; event/callback, rearm, source replacement, close priority, %u ownership cycles\n",
        worker_base_test_checks, (unsigned)WORKER_BASE_TEST_OWNERSHIP_CYCLES);
    return 0;
}
