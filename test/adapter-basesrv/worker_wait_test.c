/* Actual termination body and OS wait. Observe cancellation, not a substitute
 * cleanup algorithm. Trusted watch seed is not worker-admission coverage. */
#include <service_internal.h>
#include <assert.h>
#include <stdio.h>
static HANDLE done,expected_wait;
static DWORD callback_thread;
static unsigned cancellations,pending;
static BOOL WINAPI cancel_wait(HANDLE wait,HANDLE completion)
{
    BOOL result;DWORD error;
    assert(wait==expected_wait && !completion && GetCurrentThreadId()==callback_thread);
    result=UnregisterWaitEx(wait,completion);error=GetLastError();
    assert(result || error==ERROR_IO_PENDING);
    ++cancellations;if(!result)++pending;
    SetLastError(error);return result;
}
#define service_worker_terminated tested_worker_terminated
#define UnregisterWaitEx cancel_wait
#include "worker-exit.inc"
#undef service_worker_terminated
#undef UnregisterWaitEx
static VOID CALLBACK completed(PVOID context,BOOLEAN timed_out)
{
    assert(!timed_out);callback_thread=GetCurrentThreadId();
    tested_worker_terminated(context,timed_out);
    SetEvent(done);
}
int main(void)
{
    WCHAR image[MAX_PATH],line[MAX_PATH+32];
    assert(GetModuleFileNameW(NULL,image,ARRAYSIZE(image)));
    done=CreateEventW(NULL,TRUE,FALSE,NULL);assert(done);
    for(unsigned iteration=0;iteration<16;++iteration) {
        OPENNT_BASE_SERVICE *service=OpenNtBaseServiceStart();
        OPENNT_BASE_CONNECTION *connection=NULL;DWORD generation;
        OPENNT_BASE_WORKER_WATCH *watch=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*watch));
        STARTUPINFOW startup={sizeof(startup)};PROCESS_INFORMATION child={0};
        assert(service && watch);ResetEvent(done);
        swprintf_s(line,ARRAYSIZE(line),L"\"%s\"",image);
        assert(CreateProcessW(image,line,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,NULL,NULL,&startup,&child));
        assert(!OpenNtBaseServiceConnect(service,child.hProcess,&connection,&generation));
        watch->service=service;watch->kind=OPENNT_BASE_WORKER_NATIVE;
        watch->process=connection->process;
        assert(DuplicateHandle(GetCurrentProcess(),child.hProcess,GetCurrentProcess(),
            &watch->process.ProcessHandle,0,FALSE,DUPLICATE_SAME_ACCESS));
        InitializeListHead(&watch->management_labels);InitializeListHead(&watch->wow_task_closes);
        EnterCriticalSection(&service->lock);
        InsertTailList(&service->worker_watches,&watch->link);
        assert(RegisterWaitForSingleObject(&watch->wait,watch->process.ProcessHandle,
            completed,watch,INFINITE,WT_EXECUTEONLYONCE));
        expected_wait=watch->wait;
        LeaveCriticalSection(&service->lock);
        if(iteration%2==0)assert(!OpenNtBaseServiceDisconnect(connection));
        assert(TerminateProcess(child.hProcess,0));
        /* The other half races context rundown against process-exit cleanup. */
        if(iteration%2)assert(!OpenNtBaseServiceDisconnect(connection));
        assert(WaitForSingleObject(done,5000)==WAIT_OBJECT_0);
        assert(cancellations==iteration+1 && OpenNtBaseServiceIsEmpty(service));
        assert(OpenNtBaseServiceStop(service));
        CloseHandle(child.hThread);CloseHandle(child.hProcess);
    }
    CloseHandle(done);
    printf("WORKER-WAIT-PASS lifetimes=16 cancellations=%u pending=%u disconnect-before/racing-exit shutdown=16\n",cancellations,pending);
    return 0;
}
