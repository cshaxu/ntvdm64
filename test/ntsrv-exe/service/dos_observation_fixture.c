/* Trusted unit seeds only. Real Get metadata and guest callback/RPC proof are
 * separate gates; this does not pretend to execute a DOS program. */
#include <stdlib.h>
#include <service_internal.h>
#include <stdio.h>
#include <string.h>
#define NTSRV_EXE_TEST_CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %u: %s\n",__LINE__,#x);return 1;}}while(0)
static int ntsrv_exe_test_snapshot_order(ntsrv_exe_base_service *service)
{
    static const DWORD starts[]={0,30,10,10,20};
    static const DWORD order[]={2,3,4,1,0};
    ntsrv_exe_base_worker_watch watches[ARRAYSIZE(starts)]={0};
    ntsrv_exe_base_worker_info *tree=NULL;
    uint32_t count;
    uint64_t epoch;
    DWORD error;
    EnterCriticalSection(&service->lock);
    for(unsigned i=0;i<ARRAYSIZE(starts);++i) {
        watches[i].service=service;
        watches[i].kind=NTSRV_EXE_BASE_WORKER_NATIVE;
        watches[i].process.ProcessHandle=GetCurrentProcess();
        watches[i].process.SequenceNumber=100+i;
        watches[i].started.dwLowDateTime=starts[i];
        InitializeListHead(&watches[i].management_labels);
        InsertTailList(&service->worker_watches,&watches[i].link);
    }
    LeaveCriticalSection(&service->lock);
    error=ntsrv_exe_base_service_snapshot_copy(service,&epoch,&tree,&count);
    EnterCriticalSection(&service->lock);
    for(unsigned i=0;i<ARRAYSIZE(starts);++i)RemoveEntryList(&watches[i].link);
    LeaveCriticalSection(&service->lock);
    NTSRV_EXE_TEST_CHECK(!error && count==ARRAYSIZE(order) && epoch==service->management_epoch);
    for(unsigned i=0;i<count;++i)
        NTSRV_EXE_TEST_CHECK(tree[i].key.generation==100+order[i] && tree[i].started_filetime==starts[order[i]]);
    free(tree);
    return 0;
}
static int ntsrv_exe_test_attach_dead(ntsrv_exe_base_service *service,
    ntsrv_exe_base_worker_watch *dead,DWORD dead_generation,HANDLE self)
{
    dead->service=service;dead->kind=NTSRV_EXE_BASE_WORKER_DOS;
    dead->process.SequenceNumber=dead_generation;
    InitializeListHead(&dead->management_labels);InitializeListHead(&dead->wow_task_closes);
    InsertTailList(&service->worker_watches,&dead->link);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_service_observation_dos_bind(service,dead_generation,600,2,L"MISSING-EXIT.COM"));
    ntsrv_exe_service_observation_bind(service,dead_generation,3,self);
    return 0;
}

int main(int argc,char **argv)
{
    ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();ntsrv_exe_base_connection *worker=NULL;
    ntsrv_exe_base_worker_watch watch={0};DWORD generation,pid=GetCurrentProcessId();
    HANDLE self=OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    common_dos_observation fact={0};common_protocol_task_trace_node *rows=NULL;uint32_t count,coverage;
    ntsrv_exe_base_management_key key;uint64_t first_child;
    const BOOL worker_exit=argc==2 && !strcmp(argv[1],"--worker-exit");
    if(argc!=1 && !worker_exit)return 2;
    NTSRV_EXE_TEST_CHECK(service && self && !ntsrv_exe_base_service_connect(service,self,&worker,&generation));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_snapshot_order(service));
    watch.service=service;watch.kind=NTSRV_EXE_BASE_WORKER_DOS;watch.process=worker->process;
    InitializeListHead(&watch.management_labels);
    EnterCriticalSection(&service->lock);
    worker->process.fVDM=TRUE;InsertTailList(&service->worker_watches,&watch.link);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_service_observation_dos_bind(service,generation,500,1,L"ROOT.COM"));
    LeaveCriticalSection(&service->lock);
    key=(ntsrv_exe_base_management_key){service->management_epoch,COMMON_PROTOCOL_MANAGEMENT_WORKER,generation,0};
    fact.event=COMMON_PROTOCOL_DOS_OBSERVATION_ENTER;fact.occurrence=1;fact.psp=0x120;fact.direct=500;
    fact.event_filetime=123000000;
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_observe_dos_event(worker,pid,generation,&fact,FALSE));
    fact.occurrence=2;fact.parent=1;fact.psp=0x200;fact.parent_psp=0x120;lstrcpyW(fact.image,L"CHILD.COM");
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_observe_dos_event(worker,pid,generation,&fact,FALSE));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_observe_dos_event(worker,pid,generation,&fact,FALSE));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_task_trace(service,&key,&coverage,&rows,&count) && count==2);
    NTSRV_EXE_TEST_CHECK(rows[0].node==500 && rows[0].dos_psp==0x120 && rows[1].dos_psp==0x200 &&
        rows[1].relation==COMMON_PROTOCOL_TASK_TRACE_OBSERVED && rows[1].source==COMMON_PROTOCOL_TASK_TRACE_SOURCE_DOS &&
        rows[1].parent==500 && rows[1].task==0x200 && rows[1].state==COMMON_PROTOCOL_TASK_TRACE_UNCERTAIN);
    NTSRV_EXE_TEST_CHECK(rows[0].created_filetime==fact.event_filetime && rows[1].created_filetime==fact.event_filetime &&
        rows[0].entered_order && rows[1].entered_order>rows[0].entered_order);
    first_child=rows[1].node;free(rows);rows=NULL;
    fact.event=COMMON_PROTOCOL_DOS_OBSERVATION_EXIT;fact.parent=0;fact.parent_psp=0;
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_observe_dos_event(worker,pid,generation,&fact,FALSE));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_observe_dos_event(worker,pid,generation,&fact,FALSE));
    fact.event=COMMON_PROTOCOL_DOS_OBSERVATION_ENTER;fact.occurrence=3;fact.parent=1;fact.parent_psp=0x120;
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_observe_dos_event(worker,pid,generation,&fact,FALSE));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_task_trace(service,&key,&coverage,&rows,&count) && count==2);
    NTSRV_EXE_TEST_CHECK(rows[1].node!=first_child && rows[1].task==0x200 && rows[1].state==COMMON_PROTOCOL_TASK_TRACE_UNCERTAIN);
    NTSRV_EXE_TEST_CHECK(service->observation_count==2); /* No ended occurrence/history. */
    free(rows);rows=NULL;
    fact.direct=501;
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_observe_dos_event(worker,pid,generation,&fact,FALSE)==ERROR_NOT_FOUND);
    fact.direct=500;fact.occurrence=4;fact.parent_psp=0x999;
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_observe_dos_event(worker,pid,generation,&fact,FALSE)==ERROR_INVALID_DATA);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_observe_dos_event(worker,pid,generation+1,&fact,FALSE)==ERROR_ACCESS_DENIED);
    EnterCriticalSection(&service->lock);service->observation_count=NTSRV_EXE_SERVICE_OBSERVATION_MAX;LeaveCriticalSection(&service->lock);
    fact.parent_psp=0x120;
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_observe_dos_event(worker,pid,generation,&fact,FALSE)==ERROR_NOT_ENOUGH_QUOTA);
    EnterCriticalSection(&service->lock);service->observation_count=2;LeaveCriticalSection(&service->lock);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_task_trace(service,&key,&coverage,&rows,&count) && count==2 && (coverage&COMMON_PROTOCOL_TASK_TRACE_TRUNCATED));
    free(rows);
    fact.occurrence=3;fact.event=COMMON_PROTOCOL_DOS_OBSERVATION_EXIT;
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_observe_dos_event(worker,pid,generation,&fact,FALSE));
    NTSRV_EXE_TEST_CHECK(service->observation_count==1);
    fact.event=COMMON_PROTOCOL_DOS_OBSERVATION_ENTER;
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_observe_dos_event(worker,pid,generation,&fact,FALSE));
    NTSRV_EXE_TEST_CHECK(service->observation_count==1); /* Ended ENTER replay cannot resurrect. */
    for(uint64_t occurrence=4;occurrence<304;++occurrence) {
        fact.occurrence=occurrence;fact.event=COMMON_PROTOCOL_DOS_OBSERVATION_ENTER;
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_observe_dos_event(worker,pid,generation,&fact,FALSE));
        fact.event=COMMON_PROTOCOL_DOS_OBSERVATION_EXIT;
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_observe_dos_event(worker,pid,generation,&fact,FALSE));
        NTSRV_EXE_TEST_CHECK(service->observation_count==1); /* Resident reuse cannot fill a history quota. */
    }
    if(worker_exit) {
        /* Deliver the actual termination callback after a real process exit.
         * The trusted watch seed isolates observation retirement, not worker
         * admission or registration of the production process wait. */
        ntsrv_exe_base_worker_watch *dead=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*dead));
        WCHAR image[MAX_PATH],line[MAX_PATH+32];STARTUPINFOW startup={sizeof(startup)};
        PROCESS_INFORMATION child={0};DWORD dead_generation=generation+100;
        NTSRV_EXE_TEST_CHECK(dead && GetModuleFileNameW(NULL,image,MAX_PATH));
        swprintf_s(line,ARRAYSIZE(line),L"\"%s\"",image);
        NTSRV_EXE_TEST_CHECK(CreateProcessW(image,line,NULL,NULL,FALSE,CREATE_SUSPENDED|DETACHED_PROCESS,NULL,NULL,&startup,&child));
        dead->process.ClientId.UniqueProcess=(HANDLE)(ULONG_PTR)child.dwProcessId;
        NTSRV_EXE_TEST_CHECK(DuplicateHandle(GetCurrentProcess(),child.hProcess,GetCurrentProcess(),
            &dead->process.ProcessHandle,0,FALSE,DUPLICATE_SAME_ACCESS));
        EnterCriticalSection(&service->lock);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_attach_dead(service,dead,dead_generation,self));
        NTSRV_EXE_TEST_CHECK(service->observation_count==3);
        LeaveCriticalSection(&service->lock);
        NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,23) && WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        ntsrv_exe_service_worker_terminated(dead,FALSE);
        EnterCriticalSection(&service->lock);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_service_find_worker_watch(service,dead_generation) && service->observation_count==2);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_service_observation_direct_id(service,dead_generation,3));
        ntsrv_exe_service_observation_dos_retire(service,dead_generation); /* Repeated retirement is harmless. */
        NTSRV_EXE_TEST_CHECK(service->observation_count==2);
        LeaveCriticalSection(&service->lock);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_task_trace(service,&key,&coverage,&rows,&count) && count==1 && rows[0].node==500);
        free(rows);rows=NULL;
        CloseHandle(child.hThread);CloseHandle(child.hProcess);
        puts("PASS dead-worker retirement preserves the native observation");
    }
    /* Missing internal EXIT is removed too; it cannot complete a Direct task. */
    fact.occurrence=304;fact.event=COMMON_PROTOCOL_DOS_OBSERVATION_ENTER;
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_observe_dos_event(worker,pid,generation,&fact,FALSE));
    NTSRV_EXE_TEST_CHECK(service->observation_count==(worker_exit?3u:2u));
    EnterCriticalSection(&service->lock);
    ntsrv_exe_service_observation_dos_retire(service,generation);
    NTSRV_EXE_TEST_CHECK(service->observation_count==(worker_exit?1u:0u));
    if(worker_exit)NTSRV_EXE_TEST_CHECK(ntsrv_exe_service_observation_direct_id(service,generation+100,3));
    if(!worker_exit) {
        /* Exercise the same retirement callback with a synthetic generation
         * after the default path has proved that the original list is empty. */
        ntsrv_exe_base_worker_watch *dead=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*dead));
        NTSRV_EXE_TEST_CHECK(dead);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_attach_dead(service,dead,generation+100,self));
        NTSRV_EXE_TEST_CHECK(service->observation_count==2);
        LeaveCriticalSection(&service->lock);
        ntsrv_exe_service_worker_terminated(dead,FALSE);
        EnterCriticalSection(&service->lock);
        ntsrv_exe_service_observation_dos_retire(service,generation+100);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_service_find_worker_watch(service,generation+100));
        NTSRV_EXE_TEST_CHECK(service->observation_count==1 && ntsrv_exe_service_observation_direct_id(service,generation+100,3));
        puts("PASS simulated worker exit preserved direct task");
    }
    RemoveEntryList(&watch.link);worker->process.fVDM=FALSE;LeaveCriticalSection(&service->lock);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(worker)==ERROR_SUCCESS);NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_is_empty(service));NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_stop(service));
    CloseHandle(self);
    puts("PASS DOS occurrence/parent/replay/reuse, true EXIT versus uncertainty and scope/quota");return 0;
}
