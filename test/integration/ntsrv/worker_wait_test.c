/* Actual termination body and OS wait. Observe cancellation, not a substitute
 * cleanup algorithm. Trusted watch seed is not worker-admission coverage. */
#include <service_internal.h>
#include <assert.h>
#include <stdio.h>
static HANDLE done,expected_wait,arrived,early_exit;
static DWORD callback_thread;
static unsigned cancellations,pending;
static BOOL WINAPI cancel_wait(HANDLE wait,HANDLE completion)
{
    BOOL result;DWORD error;
    if(wait!=expected_wait){
        fputs("FAIL worker callback read wait before registration published it\n",stderr);
        ExitProcess(1);
    }
    assert(!completion && GetCurrentThreadId()==callback_thread);
    result=UnregisterWaitEx(wait,completion);error=GetLastError();
    assert(result || error==ERROR_IO_PENDING);
    ++cancellations;if(!result)++pending;
    SetLastError(error);return result;
}
static VOID CALLBACK completed(PVOID,BOOLEAN);
static BOOL WINAPI register_wait(HANDLE *wait,HANDLE object,WAITORTIMERCALLBACK callback,
                                 void *context,ULONG timeout,ULONG flags)
{
    assert(callback==ntsrv_exe_service_worker_terminated && timeout==INFINITE && flags==WT_EXECUTEONLYONCE);
    assert(RegisterWaitForSingleObject(&expected_wait,object,completed,context,timeout,flags));
    if(early_exit){
        /* A callback may start before RegisterWaitForSingleObject returns.
         * Keep its output private until the callback reaches the service lock. */
        assert(TerminateProcess(early_exit,0));
        assert(WaitForSingleObject(arrived,5000)==WAIT_OBJECT_0);
    }
    *wait=expected_wait;
    return TRUE;
}
#define EnterCriticalSection(lock) (SetEvent(arrived), EnterCriticalSection(lock))
#define RegisterWaitForSingleObject register_wait
#define UnregisterWaitEx cancel_wait
#include "ntsrv-exe/service/worker_registry.c"
#undef UnregisterWaitEx
#undef RegisterWaitForSingleObject
#undef EnterCriticalSection
static VOID CALLBACK completed(PVOID context,BOOLEAN timed_out)
{
    assert(!timed_out);callback_thread=GetCurrentThreadId();
    ntsrv_exe_service_worker_terminated(context,timed_out);
    SetEvent(done);
}
int main(void)
{
    WCHAR image[MAX_PATH],line[MAX_PATH+32];
    assert(GetModuleFileNameW(NULL,image,ARRAYSIZE(image)));
    done=CreateEventW(NULL,TRUE,FALSE,NULL);assert(done);
    arrived=CreateEventW(NULL,TRUE,FALSE,NULL);assert(arrived);
    for(unsigned iteration=0;iteration<16;++iteration) {
        ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();
        ntsrv_exe_base_connection *connection=NULL;DWORD generation;
        ntsrv_exe_base_worker_watch *watch=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*watch));
        STARTUPINFOW startup={sizeof(startup)};PROCESS_INFORMATION child={0};
        assert(service && watch);ResetEvent(done);
        swprintf_s(line,ARRAYSIZE(line),L"\"%s\"",image);
        assert(CreateProcessW(image,line,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,NULL,NULL,&startup,&child));
        assert(!ntsrv_exe_base_service_connect(service,child.hProcess,&connection,&generation));
        watch->service=service;watch->kind=NTSRV_EXE_BASE_WORKER_NATIVE;
        watch->process=connection->process;
        assert(DuplicateHandle(GetCurrentProcess(),child.hProcess,GetCurrentProcess(),
            &watch->process.ProcessHandle,0,FALSE,DUPLICATE_SAME_ACCESS));
        early_exit=iteration ? NULL : child.hProcess;
        EnterCriticalSection(&service->lock);
        assert(!ntsrv_exe_observe_worker(connection,watch));
        if(early_exit){
            assert(!ntsrv_exe_base_service_disconnect(connection));
            assert(IsListEmpty(&service->connections) && IsListEmpty(&service->gui_records));
            assert(ntsrv_exe_base_reservations_is_empty(service->reservations) && !IsListEmpty(&service->worker_watches));
            assert(!ntsrv_exe_base_service_stop(service) && GetLastError()==ERROR_BUSY);
            assert(!cancellations);
        }
        LeaveCriticalSection(&service->lock);
        if(iteration && iteration%2==0)assert(!ntsrv_exe_base_service_disconnect(connection));
        if(iteration)assert(TerminateProcess(child.hProcess,0));
        /* The other half races context rundown against process-exit cleanup. */
        if(iteration%2)assert(!ntsrv_exe_base_service_disconnect(connection));
        assert(WaitForSingleObject(done,5000)==WAIT_OBJECT_0);
        assert(cancellations==iteration+1 && ntsrv_exe_base_service_is_empty(service));
        assert(ntsrv_exe_base_service_stop(service));
        CloseHandle(child.hThread);CloseHandle(child.hProcess);
    }
    CloseHandle(arrived);CloseHandle(done);
    printf("WORKER-WAIT-PASS lifetimes=16 cancellations=%u pending=%u disconnect-before/racing-exit shutdown=16\n",cancellations,pending);
    return 0;
}
