/* Actual termination body and OS wait. Observe cancellation, not a substitute
 * cleanup algorithm. Trusted watch seed is not worker-admission coverage. */
#include <service_internal.h>
#include <assert.h>
#include <stdio.h>
static HANDLE ntsrv_exe_test_done,ntsrv_exe_test_expected_wait,ntsrv_exe_test_arrived,ntsrv_exe_test_early_exit;
static DWORD ntsrv_exe_test_callback_thread;
static HANDLE ntsrv_exe_test_exit_signal;
static unsigned ntsrv_exe_test_cancellations,ntsrv_exe_test_pending;
static BOOL WINAPI ntsrv_exe_test_cancel_wait(HANDLE wait,HANDLE completion)
{
    BOOL result;DWORD error;
    if(wait!=ntsrv_exe_test_expected_wait){
        fputs("FAIL worker callback read wait before registration published it\n",stderr);
        ExitProcess(1);
    }
    assert(!completion && GetCurrentThreadId()==ntsrv_exe_test_callback_thread);
    result=UnregisterWaitEx(wait,completion);error=GetLastError();
    assert(result || error==ERROR_IO_PENDING);
    ++ntsrv_exe_test_cancellations;if(!result)++ntsrv_exe_test_pending;
    SetLastError(error);return result;
}
static VOID CALLBACK ntsrv_exe_test_completed(PVOID,BOOLEAN);
static BOOL WINAPI ntsrv_exe_test_register_wait(HANDLE *wait,HANDLE object,WAITORTIMERCALLBACK callback,
                                 void *context,ULONG timeout,ULONG flags)
{
    assert(callback==ntsrv_exe_service_worker_terminated && timeout==INFINITE && flags==WT_EXECUTEONLYONCE);
    assert(object==((ntsrv_exe_base_worker_watch *)context)->process.ProcessHandle);
    if(ntsrv_exe_test_exit_signal)object=ntsrv_exe_test_exit_signal;
    assert(RegisterWaitForSingleObject(&ntsrv_exe_test_expected_wait,object,ntsrv_exe_test_completed,context,timeout,flags));
    if(ntsrv_exe_test_early_exit){
        /* A callback may start before RegisterWaitForSingleObject returns.
         * Keep its output private until the callback reaches the service lock. */
        assert(TerminateProcess(ntsrv_exe_test_early_exit,0));
        assert(WaitForSingleObject(ntsrv_exe_test_arrived,5000)==WAIT_OBJECT_0);
    }
    *wait=ntsrv_exe_test_expected_wait;
    return TRUE;
}
#define EnterCriticalSection(lock) (SetEvent(ntsrv_exe_test_arrived), EnterCriticalSection(lock))
#define RegisterWaitForSingleObject ntsrv_exe_test_register_wait
#define UnregisterWaitEx ntsrv_exe_test_cancel_wait
#include "ntsrv-exe/service/worker_registry.c"
#undef UnregisterWaitEx
#undef RegisterWaitForSingleObject
#undef EnterCriticalSection
static VOID CALLBACK ntsrv_exe_test_completed(PVOID context,BOOLEAN timed_out)
{
    assert(!timed_out);ntsrv_exe_test_callback_thread=GetCurrentThreadId();
    ntsrv_exe_service_worker_terminated(context,timed_out);
    SetEvent(ntsrv_exe_test_done);
}
int main(void)
{
    WCHAR image[MAX_PATH],line[MAX_PATH+32];
    assert(GetModuleFileNameW(NULL,image,ARRAYSIZE(image)));
    ntsrv_exe_test_done=CreateEventW(NULL,TRUE,FALSE,NULL);assert(ntsrv_exe_test_done);
    ntsrv_exe_test_arrived=CreateEventW(NULL,TRUE,FALSE,NULL);assert(ntsrv_exe_test_arrived);
    for(unsigned iteration=0;iteration<16;++iteration) {
        ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();
        ntsrv_exe_base_connection *connection=NULL;DWORD generation;
        ntsrv_exe_base_worker_watch *watch=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*watch));
        STARTUPINFOW startup={sizeof(startup)};PROCESS_INFORMATION child={0};
        assert(service && watch);ResetEvent(ntsrv_exe_test_done);
        /* Use one real process exit per ordering. Further races need a
         * fresh signal and thread-pool wait, not another process image. */
        if(iteration<3) {
            swprintf_s(line,ARRAYSIZE(line),L"\"%s\"",image);
            assert(CreateProcessW(image,line,NULL,NULL,FALSE,CREATE_SUSPENDED|DETACHED_PROCESS,NULL,NULL,&startup,&child));
        } else {
            ntsrv_exe_test_exit_signal=CreateEventW(NULL,TRUE,FALSE,NULL);
            assert(ntsrv_exe_test_exit_signal);
        }
        HANDLE identity=child.hProcess ? child.hProcess : GetCurrentProcess();
        assert(!ntsrv_exe_base_service_connect(service,identity,&connection,&generation));
        watch->service=service;watch->kind=NTSRV_EXE_BASE_WORKER_NATIVE;
        watch->process=connection->process;
        assert(DuplicateHandle(GetCurrentProcess(),identity,GetCurrentProcess(),
            &watch->process.ProcessHandle,0,FALSE,DUPLICATE_SAME_ACCESS));
        ntsrv_exe_test_early_exit=iteration ? NULL : child.hProcess;
        EnterCriticalSection(&service->lock);
        assert(!ntsrv_exe_observe_worker(connection,watch));
        if(ntsrv_exe_test_early_exit){
            assert(!ntsrv_exe_base_service_disconnect(connection));
            assert(IsListEmpty(&service->connections) && IsListEmpty(&service->gui_records));
            assert(ntsrv_exe_base_reservations_is_empty(service->reservations) && !IsListEmpty(&service->worker_watches));
            assert(!ntsrv_exe_base_service_stop(service) && GetLastError()==ERROR_BUSY);
            assert(!ntsrv_exe_test_cancellations);
        }
        LeaveCriticalSection(&service->lock);
        if(iteration && iteration%2==0)assert(!ntsrv_exe_base_service_disconnect(connection));
        if(ntsrv_exe_test_exit_signal)assert(SetEvent(ntsrv_exe_test_exit_signal));
        else if(iteration)assert(TerminateProcess(child.hProcess,0));
        /* The other half races context rundown against process-exit cleanup. */
        if(iteration%2)assert(!ntsrv_exe_base_service_disconnect(connection));
        assert(WaitForSingleObject(ntsrv_exe_test_done,5000)==WAIT_OBJECT_0);
        assert(ntsrv_exe_test_cancellations==iteration+1 && ntsrv_exe_base_service_is_empty(service));
        assert(ntsrv_exe_base_service_stop(service));
        if(child.hProcess){CloseHandle(child.hThread);CloseHandle(child.hProcess);}
        else {CloseHandle(ntsrv_exe_test_exit_signal);ntsrv_exe_test_exit_signal=NULL;}
    }
    CloseHandle(ntsrv_exe_test_arrived);CloseHandle(ntsrv_exe_test_done);
    printf("WORKER-WAIT-PASS lifetimes=16 cancellations=%u pending=%u disconnect-before/racing-exit shutdown=16\n",ntsrv_exe_test_cancellations,ntsrv_exe_test_pending);
    return 0;
}
