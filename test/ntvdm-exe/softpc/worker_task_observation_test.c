#include "ntvdm-exe/softpc/include/task_observation.h"
#include <stdio.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %u: %s\n",__LINE__,#x);return 1;}}while(0)
typedef struct fixture {
    HANDLE entered,release,done;
    DWORD producer,consumer;
    LONG count,gaps,cancelled;
    uint64_t seen[WORKER_OBSERVATION_CAPACITY+1];
} fixture;
static fixture *current;
DWORD common_base_srv_client_observe_dos_event(const common_dos_observation *fact,BOOL gap,HANDLE stop)
{
    fixture *state=current;
    HANDLE waits[]={stop,state->release};LONG index=state->count;
    state->consumer=GetCurrentThreadId();
    if(!index){SetEvent(state->entered);if(WaitForMultipleObjects(2,waits,FALSE,5000)==WAIT_TIMEOUT)return ERROR_TIMEOUT;}
    if(gap)InterlockedIncrement(&state->gaps);
    if(index>=WORKER_OBSERVATION_CAPACITY+1)return ERROR_INVALID_DATA;
    state->seen[index]=fact->occurrence;
    if(InterlockedIncrement(&state->count)==WORKER_OBSERVATION_CAPACITY+1)SetEvent(state->done);
    return ERROR_SUCCESS;
}
static void stop_observer(worker_task_observer *q)
{
    HANDLE signal = NULL;
    if(q->thread && !DuplicateHandle(GetCurrentProcess(),q->stop,GetCurrentProcess(),
        &signal,SYNCHRONIZE,FALSE,0)) return;
    worker_task_observer_stop(q);
    if(signal) {
        if(WaitForSingleObject(signal,0)==WAIT_OBJECT_0) ++current->cancelled;
        CloseHandle(signal);
    }
}
static int start_held(worker_task_observer *observer,fixture *state,const common_dos_observation *fact)
{
    state->count=state->gaps=state->cancelled=0;
    CHECK(ResetEvent(state->entered) && ResetEvent(state->release));
    CHECK(!worker_task_observer_start(observer));
    CHECK(worker_task_observer_offer(observer,fact));
    CHECK(WaitForSingleObject(state->entered,5000)==WAIT_OBJECT_0);
    return 0;
}
int main(void)
{
    worker_task_observer observer;fixture state={0};common_dos_observation fact={0};DWORD index;
    current=&state;state.producer=GetCurrentThreadId();
    state.entered=CreateEventW(NULL,TRUE,FALSE,NULL);
    state.release=CreateEventW(NULL,TRUE,FALSE,NULL);
    state.done=CreateEventW(NULL,TRUE,FALSE,NULL);
    CHECK(state.entered && state.release && state.done);
    CHECK(worker_task_observer_start(NULL)==ERROR_INVALID_PARAMETER);
    fact.event=COMMON_PROTOCOL_DOS_OBSERVATION_ENTER;fact.occurrence=1;
    CHECK(!start_held(&observer,&state,&fact));
    CHECK(WaitForSingleObject(observer.drained,0)==WAIT_TIMEOUT);
    /* The consumer is held outside the queue lock. Filling/overflow never
     * waits for transport and preserves all accepted distinct events. */
    for(index=0;index<WORKER_OBSERVATION_CAPACITY;++index){fact.occurrence=index+2;CHECK(worker_task_observer_offer(&observer,&fact));}
    CHECK(WaitForSingleObject(observer.drained,0)==WAIT_TIMEOUT);
    ++fact.occurrence;CHECK(!worker_task_observer_offer(&observer,&fact));
    CHECK(WaitForSingleObject(observer.drained,0)==WAIT_TIMEOUT);
    CHECK(SetEvent(state.release));CHECK(WaitForSingleObject(state.done,5000)==WAIT_OBJECT_0);
    CHECK(!worker_task_observer_drain(&observer));
    stop_observer(&observer);
    CHECK(state.count==WORKER_OBSERVATION_CAPACITY+1 && state.gaps==1);
    CHECK(state.consumer!=state.producer && state.cancelled==1 && !observer.thread);
    for(index=0;index<WORKER_OBSERVATION_CAPACITY+1;++index)CHECK(state.seen[index]==index+1);
    stop_observer(&observer);CHECK(state.cancelled==1);
    /* Pending publication cancellation joins before context/handles die. */
    CHECK(!start_held(&observer,&state,&fact));
    stop_observer(&observer);
    CHECK(state.cancelled==1 && state.count==1 && !observer.thread);
    /* Actual publisher exit also releases drain; pending facts must not be
     * mistaken for successful delivery merely because the thread stopped. */
    CHECK(!start_held(&observer,&state,&fact));
    CHECK(worker_task_observer_offer(&observer,&fact));
    CHECK(SetEvent(observer.stop) && SetEvent(state.release));
    CHECK(WaitForSingleObject(observer.thread,5000)==WAIT_OBJECT_0);
    CHECK(worker_task_observer_drain(&observer)==ERROR_OPERATION_ABORTED);
    stop_observer(&observer);
    CHECK(state.cancelled==1 && state.count==1 && !observer.thread);
    CloseHandle(state.entered);CloseHandle(state.release);CloseHandle(state.done);
    puts("PASS copied ordered outbox, explicit overflow, off-producer publication and cancellation/join");
    return 0;
}
