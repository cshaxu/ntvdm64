#include "ntvdm-exe/softpc/task_observation.h"
#include <stdio.h>
#define NTVDM_EXE_TEST_CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %u: %s\n",__LINE__,#x);return 1;}}while(0)
typedef struct ntvdm_exe_test_fixture {
    HANDLE entered,release,done;
    DWORD producer,consumer;
    LONG count,gaps,cancelled;
    uint64_t seen[NTVDM_EXE_WORKER_OBSERVATION_CAPACITY+1];
} ntvdm_exe_test_fixture;
static ntvdm_exe_test_fixture *ntvdm_exe_test_current;
DWORD common_base_srv_client_observe_dos_event(const common_dos_observation *fact,BOOL gap,HANDLE stop)
{
    ntvdm_exe_test_fixture *state=ntvdm_exe_test_current;
    HANDLE waits[]={stop,state->release};LONG index=state->count;
    state->consumer=GetCurrentThreadId();
    if(!index){SetEvent(state->entered);if(WaitForMultipleObjects(2,waits,FALSE,5000)==WAIT_TIMEOUT)return ERROR_TIMEOUT;}
    if(gap)InterlockedIncrement(&state->gaps);
    if(index>=NTVDM_EXE_WORKER_OBSERVATION_CAPACITY+1)return ERROR_INVALID_DATA;
    state->seen[index]=fact->occurrence;
    if(InterlockedIncrement(&state->count)==NTVDM_EXE_WORKER_OBSERVATION_CAPACITY+1)SetEvent(state->done);
    return ERROR_SUCCESS;
}
static void ntvdm_exe_test_stop_observer(ntvdm_exe_worker_task_observer *q)
{
    HANDLE signal = NULL;
    if(q->thread && !DuplicateHandle(GetCurrentProcess(),q->stop,GetCurrentProcess(),
        &signal,SYNCHRONIZE,FALSE,0)) return;
    ntvdm_exe_worker_task_observer_stop(q);
    if(signal) {
        if(WaitForSingleObject(signal,0)==WAIT_OBJECT_0) ++ntvdm_exe_test_current->cancelled;
        CloseHandle(signal);
    }
}
static int ntvdm_exe_test_start_held(ntvdm_exe_worker_task_observer *observer,ntvdm_exe_test_fixture *state,const common_dos_observation *fact)
{
    state->count=state->gaps=state->cancelled=0;
    NTVDM_EXE_TEST_CHECK(ResetEvent(state->entered) && ResetEvent(state->release));
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_worker_task_observer_start(observer));
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_worker_task_observer_offer(observer,fact));
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(state->entered,5000)==WAIT_OBJECT_0);
    return 0;
}
int main(void)
{
    ntvdm_exe_worker_task_observer observer;ntvdm_exe_test_fixture state={0};common_dos_observation fact={0};DWORD index;
    ntvdm_exe_test_current=&state;state.producer=GetCurrentThreadId();
    state.entered=CreateEventW(NULL,TRUE,FALSE,NULL);
    state.release=CreateEventW(NULL,TRUE,FALSE,NULL);
    state.done=CreateEventW(NULL,TRUE,FALSE,NULL);
    NTVDM_EXE_TEST_CHECK(state.entered && state.release && state.done);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_worker_task_observer_start(NULL)==ERROR_INVALID_PARAMETER);
    fact.event=COMMON_PROTOCOL_DOS_OBSERVATION_ENTER;fact.occurrence=1;
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_start_held(&observer,&state,&fact));
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(observer.drained,0)==WAIT_TIMEOUT);
    /* The consumer is held outside the queue lock. Filling/overflow never
     * waits for transport and preserves all accepted distinct events. */
    for(index=0;index<NTVDM_EXE_WORKER_OBSERVATION_CAPACITY;++index){fact.occurrence=index+2;NTVDM_EXE_TEST_CHECK(ntvdm_exe_worker_task_observer_offer(&observer,&fact));}
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(observer.drained,0)==WAIT_TIMEOUT);
    ++fact.occurrence;NTVDM_EXE_TEST_CHECK(!ntvdm_exe_worker_task_observer_offer(&observer,&fact));
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(observer.drained,0)==WAIT_TIMEOUT);
    NTVDM_EXE_TEST_CHECK(SetEvent(state.release));NTVDM_EXE_TEST_CHECK(WaitForSingleObject(state.done,5000)==WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_worker_task_observer_drain(&observer));
    ntvdm_exe_test_stop_observer(&observer);
    NTVDM_EXE_TEST_CHECK(state.count==NTVDM_EXE_WORKER_OBSERVATION_CAPACITY+1 && state.gaps==1);
    NTVDM_EXE_TEST_CHECK(state.consumer!=state.producer && state.cancelled==1 && !observer.thread);
    for(index=0;index<NTVDM_EXE_WORKER_OBSERVATION_CAPACITY+1;++index)NTVDM_EXE_TEST_CHECK(state.seen[index]==index+1);
    ntvdm_exe_test_stop_observer(&observer);NTVDM_EXE_TEST_CHECK(state.cancelled==1);
    /* Pending publication cancellation joins before context/handles die. */
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_start_held(&observer,&state,&fact));
    ntvdm_exe_test_stop_observer(&observer);
    NTVDM_EXE_TEST_CHECK(state.cancelled==1 && state.count==1 && !observer.thread);
    /* Actual publisher exit also releases drain; pending facts must not be
     * mistaken for successful delivery merely because the thread stopped. */
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_start_held(&observer,&state,&fact));
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_worker_task_observer_offer(&observer,&fact));
    NTVDM_EXE_TEST_CHECK(SetEvent(observer.stop) && SetEvent(state.release));
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(observer.thread,5000)==WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_worker_task_observer_drain(&observer)==ERROR_OPERATION_ABORTED);
    ntvdm_exe_test_stop_observer(&observer);
    NTVDM_EXE_TEST_CHECK(state.cancelled==1 && state.count==1 && !observer.thread);
    CloseHandle(state.entered);CloseHandle(state.release);CloseHandle(state.done);
    puts("PASS copied ordered outbox, explicit overflow, off-producer publication and cancellation/join");
    return 0;
}
