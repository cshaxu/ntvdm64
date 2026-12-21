int fixture_frontend_chains(void);
int fixture_frontend_instances(void);
#include <service_internal.h>
#include "common/protocol/frontend_lifecycle.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

extern PCONSOLERECORD DOSHead;
DWORD fixture_connection_control(BOOL,OPENNT_BASE_CONNECTION *,DWORD,DWORD,HANDLE *);

/* Test-only entry to the actual private copied queue/take implementation.
 * Real RPC authentication/startup remains covered by cross-process fixtures. */
DWORD fixture_queue_native_command(OPENNT_BASE_CONNECTION *,DWORD,DWORD,HANDLE,DWORD,const BYTE *);
DWORD fixture_take_native_command(OPENNT_BASE_CONNECTION *,DWORD,DWORD,DWORD,BYTE *,DWORD *,HANDLE *,HANDLE *,HANDLE *,DWORD *);
DWORD fixture_frontend_notification_denied(OPENNT_BASE_CONNECTION *,DWORD,DWORD,DWORD,BOOL,BOOL *);
int fixture_io_authority(void);
int fixture_route_cancellation(void);
int fixture_prepared_native_root_loss(void);
int fixture_parent_resume_origin(void);
int fixture_shared_worker_residency(void);
int fixture_management_gui(void);
int fixture_borrowed_console_identity_loss(void);
int fixture_native_command_distinct_context(void);
static const BYTE native_payload[3]={'N','T','C'};
#define TEST_NATIVE_CUI_TYPE (sizeof(void *)==8 ? \
    OPENNT_BASE_NATIVE_LAUNCH_WIN64_CUI : OPENNT_BASE_NATIVE_LAUNCH_WIN32_CUI)
static DWORD test_native_request;
#define queue_native_fixture(a,b,c,d,e) \
    fixture_queue_native_command(a,b,c,d,3,e)
#define take_native_fixture(a,b,c,d,e,f,g,h,i) \
    fixture_take_native_command(a,b,c,d,e,f,g,h,i,&test_native_request)
#include "common/protocol/frontend_protocol.h"
#define complete_test_request(a,b,c) \
    OpenNtBaseServiceCompleteNativeRequest(a,b,c,test_native_request,37,0,0)

#define CHECK(value) do { if (!(value)) { fprintf(stderr,"FAIL %d\\n",__LINE__);return 1; } } while (0)

/* This in-process fixture is the trusted service producer, not an RPC client.
 * Seed the same exact-object admission used by StartFrontend. Keep real
 * ungranted registration coverage in the broker bootstrap RPC fixture. */
static DWORD fixture_register_root(OPENNT_BASE_CONNECTION *root,DWORD pid,
    DWORD generation,HANDLE capability)
{
    HANDLE process=NULL;
    DWORD error=OpenNtBaseServiceRetainPeer(root,pid,generation,&process);
    if(error)return error;
    error=broker_frontend_admit(root,pid,generation,process,capability,capability,capability,NULL);
    if(!error) {
        error=OpenNtBaseServiceRegisterFrontendRoot(root,pid,generation,capability);
        broker_frontend_clear_admission(root);
    }
    CloseHandle(process);
    return error;
}
#define OpenNtBaseServiceRegisterFrontendRoot(a,b,c,d) fixture_register_root(a,b,c,d)

static int frontend_pair(HANDLE *server,HANDLE *client)
{
    char name[96];
    sprintf_s(name,sizeof(name),"\\\\.\\pipe\\ntvdm-frontend-test-%lu",GetCurrentProcessId());
    /* Both ends belong to this fixture.  Let the host create the ordinary
     * same-token pipe ACL; a hand-built descriptor has no owner and can be
     * denied by the restricted runner despite its NULL DACL. */
    *server=CreateNamedPipeA(name,PIPE_ACCESS_DUPLEX|FILE_FLAG_FIRST_PIPE_INSTANCE,
        PIPE_TYPE_BYTE|PIPE_WAIT,1,1024,1024,0,NULL);
    CHECK(*server!=INVALID_HANDLE_VALUE);
    /* The pipe endpoint needs byte read/write only.  GENERIC_* also asks this
     * restricted test token for metadata rights which the pipe DACL need not
     * grant, turning an otherwise valid in-process frontend pair into ACCESS_DENIED. */
    *client=CreateFileA(name,FILE_READ_DATA|FILE_WRITE_DATA,0,NULL,OPEN_EXISTING,0,NULL);
    CHECK(*client!=INVALID_HANDLE_VALUE);
    CHECK(ConnectNamedPipe(*server,NULL) || GetLastError()==ERROR_PIPE_CONNECTED);
    return 0;
}

typedef struct FRONTEND_WAIT_TEST {
    OPENNT_BASE_CONNECTION *connection;
    DWORD pid,generation,error,frontend_generation;
    HANDLE pipe,frontend,ready;
} FRONTEND_WAIT_TEST;
static DWORD WINAPI frontend_wait(void *context)
{
    FRONTEND_WAIT_TEST *test=context;
    test->error=OpenNtBaseServiceWaitFrontend(test->connection,test->pid,test->generation,
        &test->pipe,&test->frontend,&test->frontend_generation,&test->ready);
    return 0;
}

typedef struct RUNDOWN_RACE_TEST {
    OPENNT_BASE_CONNECTION *connection;
    HANDLE ready,go;
    DWORD error;
} RUNDOWN_RACE_TEST;
static DWORD WINAPI competing_rundown(void *context)
{
    RUNDOWN_RACE_TEST *test=context;
    if (!SetEvent(test->ready) || WaitForSingleObject(test->go,5000)!=WAIT_OBJECT_0)
        return ERROR_TIMEOUT;
    test->error=OpenNtBaseServiceDisconnect(test->connection);
    return 0;
}

typedef struct NATIVE_CLOSE_TEST {
    HANDLE stop,closed,process;
    DWORD observed;
} NATIVE_CLOSE_TEST;

static DWORD WINAPI acknowledge_native_close(void *context)
{
    NATIVE_CLOSE_TEST *test=context;
    test->observed=WaitForSingleObject(test->stop,5000);
    if(test->observed!=WAIT_OBJECT_0)return ERROR_TIMEOUT;
    if(!TerminateProcess(test->process,ERROR_CANCELLED))return GetLastError();
    return SetEvent(test->closed) ? ERROR_SUCCESS : GetLastError();
}

typedef struct FRONTEND_CLOSE_TEST {
    OPENNT_BASE_CONNECTION *root;
    HANDLE changed,process;
    DWORD pid,generation;
} FRONTEND_CLOSE_TEST;
static DWORD WINAPI acknowledge_frontend_close(void *context)
{
    FRONTEND_CLOSE_TEST *test=context;
    DWORD closing=0,error;
    if(WaitForSingleObject(test->changed,5000)!=WAIT_OBJECT_0)return ERROR_TIMEOUT;
    error=OpenNtBaseServiceRetireWorkerlessFrontend(test->root,test->pid,test->generation,&closing);
    if(error || closing!=OPENNT_FRONTEND_RETIRE_RETURN_CONSOLE)return error ? error : ERROR_INVALID_STATE;
    error=OpenNtBaseServiceFrontendCloseQuiesced(test->root,test->pid,test->generation);
    if(error)return error;
    error=OpenNtBaseServiceReconcileFrontends(test->root->service);
    if(error)return error;
    error=OpenNtBaseServiceRetireWorkerlessFrontend(test->root,test->pid,test->generation,&closing);
    if(error || closing!=OPENNT_FRONTEND_RETIRE_FINAL_CLOSE)return error ? error : ERROR_INVALID_STATE;
    return TerminateProcess(test->process,ERROR_CANCELLED) ? ERROR_SUCCESS : GetLastError();
}

static int management_frontend_close(void)
{
    OPENNT_BASE_SERVICE *service=OpenNtBaseServiceStart();
    OPENNT_BASE_CONNECTION *root=NULL;
    PROCESS_INFORMATION child={0};STARTUPINFOA startup={sizeof(startup)};
    HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL),changed=NULL,thread;
    char image[MAX_PATH],command[MAX_PATH+32];
    DWORD generation=0,exit=ERROR_GEN_FAILURE;
    OPENNT_BASE_WORKER_INFO *tree=NULL;
    uint64_t epoch=0;uint32_t count=0;
    FRONTEND_CLOSE_TEST actor={0};
    CHECK(service && capability && GetModuleFileNameA(NULL,image,MAX_PATH));
    sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",image);
    CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
        NULL,NULL,&startup,&child));
    CHECK(!OpenNtBaseServiceConnect(service,child.hProcess,&root,&generation));
    CHECK(!OpenNtBaseServiceRegisterFrontendRoot(root,child.dwProcessId,generation,capability));
    /* Borrow the same clock source for a second row to force a timestamp
     * tie. Only the snapshot sees this row, never registration or close. */
    {
        OPENNT_BASE_CONNECTION tie={0};
        tie.process.SequenceNumber=generation+1;
        tie.process.ProcessHandle=child.hProcess;
        tie.frontend.capability=capability;
        tie.frontend.closing=TRUE;
        EnterCriticalSection(&service->lock);
        InsertTailList(&service->connections,&tie.service_link);
        DWORD error=OpenNtBaseServiceSnapshotCopy(service,&epoch,&tree,&count);
        RemoveEntryList(&tie.service_link);
        LeaveCriticalSection(&service->lock);
        CHECK(!error && count==2 && tree[0].started_filetime &&
            tree[0].started_filetime==tree[1].started_filetime &&
            tree[0].key.generation==generation && tree[1].key.generation==generation+1 &&
            tree[1].display_state==MANAGEMENT_CLOSING);
        HeapFree(GetProcessHeap(),0,tree);tree=NULL;
    }
    CHECK(!OpenNtBaseServiceFrontendStateChangedInstance(root,child.dwProcessId,generation,&root->frontend.key,&changed));
    while(WaitForSingleObject(changed,0)==WAIT_OBJECT_0) {}
    CHECK(!OpenNtBaseServiceSnapshotCopy(service,&epoch,&tree,&count) && count==1);
    CHECK(tree[0].key.category==MANAGEMENT_FRONTEND && tree[0].actions==MANAGEMENT_CAN_CLOSE);
    {
        OPENNT_BASE_MANAGEMENT_KEY stale=tree[0].key;
        ++stale.generation;
        CHECK(OpenNtBaseServiceCloseManagementNode(service,&stale)==ERROR_NOT_FOUND);
        CHECK(WaitForSingleObject(changed,0)==WAIT_TIMEOUT);
    }
    actor.root=root;actor.changed=changed;actor.process=child.hProcess;
    actor.pid=child.dwProcessId;actor.generation=generation;
    thread=CreateThread(NULL,0,acknowledge_frontend_close,&actor,0,NULL);CHECK(thread);
    CHECK(!OpenNtBaseServiceCloseManagementNode(service,&tree[0].key));
    CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0 && GetExitCodeThread(thread,&exit) && !exit);
    /* Accepted RPC no longer supplies a process-exit wait for the observer. */
    CHECK(WaitForSingleObject(child.hProcess,10000)==WAIT_OBJECT_0);
    HeapFree(GetProcessHeap(),0,tree);tree=NULL;
    CHECK(!OpenNtBaseServiceSnapshotCopy(service,&epoch,&tree,&count) && !count && !tree);
    CHECK(!OpenNtBaseServiceDisconnect(root));
    CHECK(OpenNtBaseServiceIsEmpty(service) && OpenNtBaseServiceStop(service));
    CloseHandle(thread);CloseHandle(changed);CloseHandle(capability);
    CloseHandle(child.hThread);CloseHandle(child.hProcess);
    puts("PASS management frontend: stale selector has no wake, authoritative closing instruction, wait outside lock, actual exit");
    return 0;
}

typedef struct FRONTEND_COMPLETION_CALL {
    OPENNT_BASE_CONNECTION *caller;
    DWORD pid,generation,error;
    HANDLE done;
} FRONTEND_COMPLETION_CALL;

static DWORD WINAPI call_frontend_completion(void *context)
{
    FRONTEND_COMPLETION_CALL *call=context;
    call->error=OpenNtBaseServiceWaitFrontendConsoleRestored(call->caller,
        call->pid,call->generation);
    SetEvent(call->done);
    return call->error;
}

/* Production service policy with real events/threads. The test supplies the
 * authenticated lease relationship; it does not replace the completion path. */
static int frontend_completion_barrier(void)
{
    OPENNT_BASE_SERVICE *service=OpenNtBaseServiceStart();
    OPENNT_BASE_CONNECTION *root=NULL,*caller=NULL;
    PROCESS_INFORMATION child={0};STARTUPINFOA startup={sizeof(startup)};
    HANDLE self=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,GetCurrentProcessId());
    HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL),thread;
    DWORD root_generation=0,generation=0;
    char image[MAX_PATH],command[MAX_PATH+32];FRONTEND_COMPLETION_CALL call={0};
    CHECK(service && self && capability && GetModuleFileNameA(NULL,image,MAX_PATH));
    sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",image);
    CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
        NULL,NULL,&startup,&child));
    CHECK(!OpenNtBaseServiceConnect(service,self,&caller,&generation));
    CHECK(!OpenNtBaseServiceConnect(service,child.hProcess,&root,&root_generation));
    CHECK(!OpenNtBaseServiceRegisterFrontendRoot(root,child.dwProcessId,root_generation,capability));
    CHECK(OpenNtBaseServiceWaitFrontendConsoleRestored(caller,GetCurrentProcessId(),generation+1)==ERROR_ACCESS_DENIED);
    CHECK(!OpenNtBaseServiceWaitFrontendConsoleRestored(caller,GetCurrentProcessId(),generation));
    root->frontend.native.creator_generation=generation;
    root->frontend.retire=CreateEventW(NULL,TRUE,FALSE,NULL);
    root->frontend.native.restored=CreateEventW(NULL,TRUE,FALSE,NULL);
    CHECK(root->frontend.retire && root->frontend.native.restored);
    caller->retained_frontend_root=root->frontend.key.instance;
    /* A nested participant neither waits for nor retires the outer lease. */
    root->retained_frontend_root=root->frontend.key.instance;
    CHECK(!OpenNtBaseServiceWaitFrontendConsoleRestored(root,child.dwProcessId,root_generation));
    CHECK(WaitForSingleObject(root->frontend.retire,0)==WAIT_TIMEOUT);
    call.caller=caller;call.pid=GetCurrentProcessId();call.generation=generation;
    call.done=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(call.done);
    thread=CreateThread(NULL,0,call_frontend_completion,&call,0,NULL);CHECK(thread);
    CHECK(WaitForSingleObject(root->frontend.retire,5000)==WAIT_OBJECT_0);
    CHECK(WaitForSingleObject(call.done,0)==WAIT_TIMEOUT);
    EnterCriticalSection(&service->lock);
    root->frontend.close_draining=root->frontend.native.close_return_required=TRUE;
    root->frontend.close_requested=TRUE;
    LeaveCriticalSection(&service->lock);
    CHECK(OpenNtBaseServiceFrontendConsoleRestored(root,child.dwProcessId,root_generation)==ERROR_INVALID_STATE);
    CHECK(!OpenNtBaseServiceFrontendCloseQuiesced(root,child.dwProcessId,root_generation));
    CHECK(WaitForSingleObject(call.done,0)==WAIT_TIMEOUT);
    {
        DWORD action=MAXDWORD;
        CHECK(!OpenNtBaseServiceRetireWorkerlessFrontend(root,child.dwProcessId,root_generation,&action));
        CHECK(action==OPENNT_FRONTEND_RETIRE_NONE);
    }
    CHECK(!OpenNtBaseServiceFrontendCloseQuiesced(root,child.dwProcessId,root_generation));
    CHECK(WaitForSingleObject(call.done,0)==WAIT_TIMEOUT);
    EnterCriticalSection(&service->lock);
    root->frontend.close_draining=root->frontend.native.close_return_required=FALSE;
    root->frontend.closing=TRUE;
    LeaveCriticalSection(&service->lock);
    CHECK(!OpenNtBaseServiceFrontendConsoleRestored(root,child.dwProcessId,root_generation));
    CHECK(WaitForSingleObject(call.done,5000)==WAIT_OBJECT_0 && !call.error);
    CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
    CHECK(!OpenNtBaseServiceDisconnect(root));
    CHECK(!OpenNtBaseServiceWaitFrontendConsoleRestored(caller,GetCurrentProcessId(),generation));
    CHECK(!OpenNtBaseServiceDisconnect(caller));
    CHECK(OpenNtBaseServiceStop(service));
    CHECK(TerminateProcess(child.hProcess,0));
    CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
    CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
    CloseHandle(capability);CloseHandle(thread);CloseHandle(call.done);
    puts("PASS service-owned request completion: nested no-op, prepare not final, final ack survives root rundown");
    return 0;
}

/* The service owns one close transaction.  A lifecycle sweep during the
 * acknowledgement barrier must not translate it into ordinary worker-close;
 * elapsed time cannot advance it; acknowledgement and real worker exit do. */
static int management_frontend_close_ordering(unsigned phase,unsigned competing)
{
    BOOL preparing=competing==6;
    BOOL worker_console=competing==5;
    BOOL self_exit=competing>=3;
    OPENNT_BASE_SERVICE *service=OpenNtBaseServiceStart();
    OPENNT_BASE_CONNECTION *root=NULL,*worker=NULL;
    PROCESS_INFORMATION root_child={0},worker_child={0};
    STARTUPINFOA startup={sizeof(startup)};
    OPENNT_BASE_WORKER_WATCH watch={0};
    HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL);
    char image[MAX_PATH],command[MAX_PATH+32];
    DWORD root_generation=0,worker_generation=0,action=0;
    OPENNT_BASE_WORKER_INFO *tree=NULL;OPENNT_BASE_MANAGEMENT_KEY key={0},worker_key={0};
    uint64_t epoch=0;uint32_t count=0,index;
    ULONGLONG before;
    CHECK(service && capability && GetModuleFileNameA(NULL,image,MAX_PATH));
    sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",image);
    CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
        NULL,NULL,&startup,&root_child));
    CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
        NULL,NULL,&startup,&worker_child));
    CHECK(!OpenNtBaseServiceConnect(service,root_child.hProcess,&root,&root_generation));
    CHECK(!OpenNtBaseServiceConnect(service,worker_child.hProcess,&worker,&worker_generation));
    worker->native_worker=TRUE;worker->registered_worker=!preparing;
    CHECK(!OpenNtBaseServiceRegisterFrontendRoot(root,root_child.dwProcessId,root_generation,capability));
    watch.process=worker->process;watch.service=service;watch.kind=OPENNT_BASE_WORKER_NATIVE;
    CHECK(!service_bind_frontend_watch(&watch,&root->frontend));
    watch.shutdown=CreateEventW(NULL,TRUE,FALSE,NULL);
    watch.console_close=CreateEventW(NULL,TRUE,FALSE,NULL);
    watch.wow_task_close=CreateEventW(NULL,TRUE,FALSE,NULL);
    CHECK(watch.shutdown && watch.console_close && watch.wow_task_close);
    EnterCriticalSection(&service->lock);InsertTailList(&service->worker_watches,&watch.link);
    LeaveCriticalSection(&service->lock);
    if(preparing) {
        HANDLE shutdown=NULL,console_close=NULL,task_close=NULL,saved=watch.console_close;
        CHECK(!OpenNtBaseServiceConnectionControls(root,root_child.dwProcessId,
            root_generation,&shutdown,&console_close,&task_close) && !shutdown && !console_close && !task_close);
        CHECK(OpenNtBaseServiceConnectionControls(worker,worker_child.dwProcessId,
            worker_generation+1,&shutdown,&console_close,&task_close)==ERROR_ACCESS_DENIED);
        CHECK(!shutdown && !console_close && !task_close);
        watch.console_close=NULL;
        CHECK(OpenNtBaseServiceConnectionControls(worker,worker_child.dwProcessId,
            worker_generation,&shutdown,&console_close,&task_close)==ERROR_INVALID_HANDLE);
        CHECK(!shutdown && !console_close && !task_close); /* Roll back the first duplicate. */
        watch.console_close=saved;
        watch.wow=TRUE;
        CHECK(!OpenNtBaseServiceConnectionControls(worker,worker_child.dwProcessId,
            worker_generation,&shutdown,&console_close,&task_close) && shutdown && !console_close && task_close);
        CHECK(!SetEvent(shutdown) && GetLastError()==ERROR_ACCESS_DENIED);
        CloseHandle(shutdown);CloseHandle(task_close);shutdown=task_close=NULL;watch.wow=FALSE;
        CHECK(!OpenNtBaseServiceConnectionControls(worker,worker_child.dwProcessId,
            worker_generation,&shutdown,&console_close,&task_close) && shutdown && console_close && !task_close);
        CHECK(!SetEvent(console_close) && GetLastError()==ERROR_ACCESS_DENIED);
        CloseHandle(shutdown);CloseHandle(console_close);
        puts("PASS atomic connection controls: identity, role, wait-only rights and partial rollback");
    }
    CHECK(!OpenNtBaseServiceSnapshotCopy(service,&epoch,&tree,&count));
    for(index=0;index<count;++index)
        if(tree[index].key.category==MANAGEMENT_FRONTEND)key=tree[index].key;
        else if(tree[index].key.category==MANAGEMENT_WORKER)worker_key=tree[index].key;
    CHECK(key.category==MANAGEMENT_FRONTEND);
    if(self_exit) {
        competing=preparing ? 1 : worker_console ? 0 : competing-2;
        CHECK(OpenNtBaseServiceRequestParticipantExit(root,root_child.dwProcessId,root_generation+1,OPENNT_EXIT_PARTICIPANT)==ERROR_ACCESS_DENIED);
        CHECK(OpenNtBaseServiceRequestParticipantExit(worker,worker_child.dwProcessId,worker_generation+1,OPENNT_EXIT_CONSOLE)==ERROR_ACCESS_DENIED);
        CHECK(OpenNtBaseServiceRequestParticipantExit(worker,worker_child.dwProcessId,worker_generation,MAXDWORD)==ERROR_INVALID_PARAMETER);
        watch.wow=TRUE;
        CHECK(OpenNtBaseServiceRequestParticipantExit(worker,worker_child.dwProcessId,worker_generation,OPENNT_EXIT_CONSOLE)==ERROR_NOT_SUPPORTED);
        watch.wow=FALSE;watch.native_gui_launcher=TRUE;
        CHECK(OpenNtBaseServiceRequestParticipantExit(worker,worker_child.dwProcessId,worker_generation,OPENNT_EXIT_CONSOLE)==ERROR_NOT_SUPPORTED);
        OPENNT_FRONTEND_ASSOCIATION *saved_association=watch.frontend_association;
        watch.native_gui_launcher=FALSE;watch.frontend_root_generation=0;watch.frontend_association=NULL;
        CHECK(OpenNtBaseServiceRequestParticipantExit(worker,worker_child.dwProcessId,worker_generation,OPENNT_EXIT_CONSOLE)==ERROR_NOT_READY);
        watch.frontend_root_generation=root_generation;watch.frontend_association=saved_association;
        CHECK(!root->frontend.close_requested);
        CHECK(watch.close_kind==WORKER_CLOSE_NONE);
    }
    if(competing==1) {
        CHECK(!(self_exit ? OpenNtBaseServiceRequestParticipantExit(worker,worker_child.dwProcessId,worker_generation,OPENNT_EXIT_PARTICIPANT) :
            OpenNtBaseServiceCloseManagementNode(service,&worker_key)));
        CHECK(watch.close_kind==WORKER_CLOSE_WORKER);
        if(preparing) {
            HANDLE late_receiver=NULL;
            CHECK(!worker->registered_worker);
            CHECK(!fixture_connection_control(FALSE,worker,worker_child.dwProcessId,
                worker_generation,&late_receiver));
            CHECK(WaitForSingleObject(late_receiver,0)==WAIT_OBJECT_0);
            CloseHandle(late_receiver);
        }
    }
    before=GetTickCount64();
    CHECK(!(worker_console ? OpenNtBaseServiceRequestParticipantExit(worker,worker_child.dwProcessId,worker_generation,OPENNT_EXIT_CONSOLE) :
        self_exit ? OpenNtBaseServiceRequestParticipantExit(root,root_child.dwProcessId,root_generation,OPENNT_EXIT_PARTICIPANT) :
        OpenNtBaseServiceCloseManagementNode(service,&key)));
    if(competing==2) {
        CHECK(!(self_exit ? OpenNtBaseServiceRequestParticipantExit(worker,worker_child.dwProcessId,worker_generation,OPENNT_EXIT_PARTICIPANT) :
            OpenNtBaseServiceCloseManagementNode(service,&worker_key)));
        CHECK(watch.close_kind==WORKER_CLOSE_CONSOLE);
    }
    CHECK(GetTickCount64()-before<1000); /* No requester-held lifetime wait. */
    if(worker_console)
        CHECK(!OpenNtBaseServiceRequestParticipantExit(worker,worker_child.dwProcessId,worker_generation,OPENNT_EXIT_CONSOLE));
    if(self_exit) {
        CHECK(!OpenNtBaseServiceRequestParticipantExit(worker,worker_child.dwProcessId,worker_generation,OPENNT_EXIT_PARTICIPANT));
        CHECK(!OpenNtBaseServiceRequestParticipantExit(root,root_child.dwProcessId,root_generation,OPENNT_EXIT_PARTICIPANT));
    }
    CHECK(root->frontend.close_requested);
    CHECK(!OpenNtBaseServiceCloseManagementNode(service,&key));
    CHECK(root->frontend.close_requested); /* Duplicate preserves the same transaction. */
    CHECK(!OpenNtBaseServiceReconcileFrontends(service));
    CHECK(root->frontend.close_draining);
    CHECK(WaitForSingleObject(watch.console_close,0)==WAIT_TIMEOUT);
    CHECK(WaitForSingleObject(watch.shutdown,0)==(competing==1 ? WAIT_OBJECT_0 : WAIT_TIMEOUT));
    CHECK(!OpenNtBaseServiceRetireWorkerlessFrontend(root,root_child.dwProcessId,root_generation,&action));
    CHECK(action==OPENNT_FRONTEND_RETIRE_RETURN_CONSOLE);
    CHECK(OpenNtBaseServiceFrontendConsoleRestored(root,root_child.dwProcessId,root_generation)==ERROR_INVALID_STATE);
    CHECK(OpenNtBaseServiceFrontendCloseQuiesced(root,root_child.dwProcessId,root_generation+1)==ERROR_ACCESS_DENIED);
    if(phase==2) {
        CHECK(!OpenNtBaseServiceReconcileFrontends(service));
        CHECK(root->frontend.close_requested && root->frontend.close_draining);
        CHECK(WaitForSingleObject(watch.console_close,0)==WAIT_TIMEOUT);
    }
    CHECK(!OpenNtBaseServiceFrontendCloseQuiesced(root,root_child.dwProcessId,root_generation));
    CHECK(!OpenNtBaseServiceFrontendCloseQuiesced(root,root_child.dwProcessId,root_generation));
    CHECK(!OpenNtBaseServiceReconcileFrontends(service));
    CHECK(WaitForSingleObject(watch.console_close,0)==(competing==1 ? WAIT_TIMEOUT : WAIT_OBJECT_0));
    CHECK(WaitForSingleObject(watch.shutdown,0)==(competing==1 ? WAIT_OBJECT_0 : WAIT_TIMEOUT));
    if(phase==1) {
        CHECK(!OpenNtBaseServiceReconcileFrontends(service));
        CHECK(root->frontend.close_requested && root->frontend.close_draining);
        CHECK(TerminateProcess(root_child.hProcess,ERROR_CANCELLED));
        CHECK(WaitForSingleObject(root_child.hProcess,5000)==WAIT_OBJECT_0);
        /* Real context rundown removes the root, unlike merely marking its
         * process dead. The retained worker must not receive a new close kind. */
        CHECK(!OpenNtBaseServiceDisconnect(root));root=NULL;
        if(competing==2)CHECK(!OpenNtBaseServiceCloseManagementNode(service,&worker_key));
        CHECK(!OpenNtBaseServiceReconcileFrontends(service));
        CHECK(WaitForSingleObject(watch.shutdown,0)==WAIT_TIMEOUT);
    }
    CHECK(TerminateProcess(worker_child.hProcess,ERROR_CANCELLED));
    CHECK(WaitForSingleObject(worker_child.hProcess,5000)==WAIT_OBJECT_0);
    CHECK(!OpenNtBaseServiceReconcileFrontends(service));
    if(root)CHECK(!root->frontend.close_draining && root->frontend.closing);
    if(phase!=1) {
        CHECK(!OpenNtBaseServiceRetireWorkerlessFrontend(root,root_child.dwProcessId,root_generation,&action));
        CHECK(action==OPENNT_FRONTEND_RETIRE_FINAL_CLOSE);
        CHECK(!OpenNtBaseServiceFrontendCloseQuiesced(root,root_child.dwProcessId,root_generation));
        CHECK(TerminateProcess(root_child.hProcess,ERROR_CANCELLED));
        CHECK(WaitForSingleObject(root_child.hProcess,5000)==WAIT_OBJECT_0);
    }
    if(root)CHECK(root->frontend.close_requested);
    CHECK(WaitForSingleObject(watch.shutdown,0)==(competing==1 ? WAIT_OBJECT_0 : WAIT_TIMEOUT));
    EnterCriticalSection(&service->lock);RemoveEntryList(&watch.link);service_release_frontend_association(watch.frontend_association);watch.frontend_association=NULL;LeaveCriticalSection(&service->lock);
    CloseHandle(watch.shutdown);CloseHandle(watch.console_close);CloseHandle(watch.wow_task_close);
    CHECK(!OpenNtBaseServiceDisconnect(worker));
    if(root)CHECK(!OpenNtBaseServiceDisconnect(root));
    CHECK(OpenNtBaseServiceStop(service));
    HeapFree(GetProcessHeap(),0,tree);CloseHandle(capability);
    CloseHandle(worker_child.hThread);CloseHandle(worker_child.hProcess);
    CloseHandle(root_child.hThread);CloseHandle(root_child.hProcess);
    puts("PASS accepted close outlives caller; event-driven phases, participant loss and Console-close only");
    return 0;
}

/* A named release event keeps the real native target and its ordinary child
 * alive after the Direct receipt completes. Neither the child nor its exit
 * is fabricated as another broker task; Windows owns that internal chain. */
static int reservation_wait_child(const char *release_name)
{
    HANDLE release=OpenEventA(SYNCHRONIZE,FALSE,release_name);
    DWORD result;
    if(!release)return 2;
    result=WaitForSingleObject(release,15000);
    CloseHandle(release);
    return result==WAIT_OBJECT_0 ? 0 : 3;
}

static int reservation_descendant(const char *release_name)
{
    char executable[MAX_PATH],command[MAX_PATH+128];
    STARTUPINFOA startup={sizeof(startup)};
    PROCESS_INFORMATION child={0};
    HANDLE release;
    DWORD result;
    if(!GetModuleFileNameA(NULL,executable,MAX_PATH))return 2;
    sprintf_s(command,sizeof(command),"\"%s\" --reservation-wait-child %s",
        executable,release_name);
    if(!CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,
        &startup,&child))return 2;
    CloseHandle(child.hThread);
    release=OpenEventA(SYNCHRONIZE,FALSE,release_name);
    if(!release) { TerminateProcess(child.hProcess,ERROR_CANCELLED);CloseHandle(child.hProcess);return 2; }
    result=WaitForSingleObject(release,15000);
    CloseHandle(release);
    (void)WaitForSingleObject(child.hProcess,5000);
    CloseHandle(child.hProcess);
    return result==WAIT_OBJECT_0 ? 0 : 3;
}

static int detached_reservation(OPENNT_BASE_SERVICE *service,HANDLE self,ULONG binary)
{
    OPENNT_BASE_CONNECTION *connection=NULL;
    BASE_API_MSG request={0},reply={0};
    DWORD generation=0,error;
    uint32_t bytes=0,required=0,receipt=0;
    HANDLE event=NULL;
    uint64_t reservation=0;
    void *wire,*answer;
    char app[]="MEM.EXE",cmd[]="MEM.EXE\r\n",directory[]="C:\\",environment[]="X=Y\0";
    CHECK(OpenNtBaseServiceConnect(service,self,&connection,&generation)==ERROR_SUCCESS);
    /* A fresh connection has no WOW worker authority, even for clearing HWND. */
    CHECK(OpenNtBaseServiceRegisterWowExec(connection,GetCurrentProcessId(),generation,0)==ERROR_ACCESS_DENIED);
    CHECK(OpenNtBaseServiceRegisterWowExec(connection,GetCurrentProcessId(),generation+1,
        (DWORD)(ULONG_PTR)GetDesktopWindow())==ERROR_ACCESS_DENIED);
    CHECK(OpenNtBaseServiceRegisterWowExec(connection,GetCurrentProcessId(),generation,
        (DWORD)(ULONG_PTR)GetDesktopWindow())==ERROR_ACCESS_DENIED);
    request.u.CheckVDM.BinaryType=binary;
    request.u.CheckVDM.ConsoleHandle=NULL;
    request.u.CheckVDM.CodePage=437;
    request.u.CheckVDM.AppName=app;request.u.CheckVDM.AppLen=sizeof(app);
    request.u.CheckVDM.CmdLine=cmd;request.u.CheckVDM.CmdLen=sizeof(cmd);
    request.u.CheckVDM.CurDirectory=directory;request.u.CheckVDM.CurDirectoryLen=sizeof(directory);
    request.u.CheckVDM.Env=environment;request.u.CheckVDM.EnvLen=sizeof(environment);
    CHECK(OpenNtBaseEncodeCheckCommand(&request,1,generation,NULL,0,&bytes));
    wire=malloc(bytes);
    CHECK(wire && OpenNtBaseEncodeCheckCommand(&request,1,generation,wire,bytes,&bytes));
    CHECK(OpenNtBaseServiceCheck(connection,GetCurrentProcessId(),generation,wire,bytes,
        NULL,0,&required,&event,&receipt)==ERROR_INSUFFICIENT_BUFFER);
    answer=malloc(required);
    CHECK(answer && OpenNtBaseServiceCheck(connection,GetCurrentProcessId(),generation,
        wire,bytes,answer,required,&required,&event,&receipt)==ERROR_SUCCESS);
    CHECK(OpenNtBaseApplyCheckReply(answer,required,generation,1,&reply));
    CHECK(reply.ReturnValue==STATUS_SUCCESS && reply.u.CheckVDM.iTask &&
        reply.u.CheckVDM.VDMState==VDM_NOT_PRESENT);
    error=OpenNtBaseServiceCreateReservation(connection,GetCurrentProcessId(),generation,
        reply.u.CheckVDM.iTask,&reservation);
    fprintf(stderr,"detached CheckDOS task=%lu reservation-error=%lu\n",reply.u.CheckVDM.iTask,error);
    CHECK(error==ERROR_SUCCESS && reservation);
    {
        PROCESS_INFORMATION child={0};
        STARTUPINFOA startup={sizeof(startup)};
        BASE_API_MSG update={0};
        char child_command[MAX_PATH+32];
        HANDLE selected=NULL;
        OPENNT_BASE_CONNECTION *worker_connection=NULL;
        DWORD worker_generation=0;
        unsigned char update_wire[48];void *update_reply;
        uint32_t update_bytes=0,reply_bytes=0;
        CHECK(GetModuleFileNameA(NULL,child_command,MAX_PATH));
        strcat_s(child_command,sizeof(child_command)," --reservation-child");
        CHECK(CreateProcessA(NULL,child_command,NULL,NULL,FALSE,CREATE_SUSPENDED,NULL,NULL,&startup,&child));
        CHECK(!OpenNtBaseServicePrepareWorker(connection,GetCurrentProcessId(),generation,reservation,child.hProcess));
        CHECK(OpenNtBaseServiceRetainCommandWorker(connection,GetCurrentProcessId(),generation,&selected)==ERROR_NOT_READY && !selected);
        update.u.UpdateVDMEntry.EntryIndex=UPDATE_VDM_PROCESS_HANDLE;
        update.u.UpdateVDMEntry.BinaryType=binary;
        update.u.UpdateVDMEntry.iTask=reply.u.CheckVDM.iTask;
        CHECK(OpenNtBaseEncodeUpdateCommand(&update,2,generation,NULL,0,&update_bytes));
        CHECK(update_bytes==sizeof(update_wire));
        CHECK(OpenNtBaseEncodeUpdateCommand(&update,2,generation,update_wire,update_bytes,&update_bytes));
        CHECK(OpenNtBaseServiceUpdate(connection,GetCurrentProcessId(),generation,update_wire,update_bytes,
            NULL,0,&reply_bytes,&event,&receipt)==ERROR_INSUFFICIENT_BUFFER);
        update_reply=malloc(reply_bytes);CHECK(update_reply);
        CHECK(!OpenNtBaseServiceUpdate(connection,GetCurrentProcessId(),generation,update_wire,update_bytes,
            update_reply,reply_bytes,&reply_bytes,&event,&receipt));
        /* Original new-Console Update waits on the process, not a pair event. */
        CHECK(!event && !receipt);
        CHECK(!OpenNtBaseServiceRetainCommandWorker(connection,GetCurrentProcessId(),generation,&selected));
        CHECK(GetProcessId(selected)==child.dwProcessId);CloseHandle(selected);selected=NULL;
        CHECK(!OpenNtBaseServiceConnect(service,child.hProcess,&worker_connection,&worker_generation));
        CHECK(DOSHead && DOSHead->task==reply.u.CheckVDM.iTask &&
            DOSHead->SequenceNumber==worker_generation);
        {
            BASE_API_MSG get={0}; STARTUPINFOA startup_info={sizeof(startup_info)};
            void *get_wire=NULL,*get_reply=NULL; HANDLE wait=NULL,streams[3]={0};
            uint32_t get_bytes=0,get_reply_bytes=0;
            ULONG stream_count=0;
            get.u.GetNextVDMCommand.StartupInfo=&startup_info;
            get.u.GetNextVDMCommand.iTask=reply.u.CheckVDM.iTask;
            get.u.GetNextVDMCommand.VDMState=ASKING_FOR_PIF |
                (binary==BINARY_TYPE_SEPWOW ? ASKING_FOR_SEPWOW_BINARY : ASKING_FOR_DOS_BINARY);
            CHECK(OpenNtBaseEncodeGetCommand(&get,3,worker_generation,NULL,0,&get_bytes));
            get_wire=malloc(get_bytes);CHECK(get_wire);
            CHECK(OpenNtBaseEncodeGetCommand(&get,3,worker_generation,get_wire,get_bytes,&get_bytes));
            CHECK(OpenNtBaseServiceGet(worker_connection,child.dwProcessId,worker_generation+1,
                get_wire,get_bytes,&get_reply,&get_reply_bytes,&wait,streams,&stream_count)==ERROR_ACCESS_DENIED);
            CHECK(!OpenNtBaseServiceGet(worker_connection,child.dwProcessId,worker_generation,
                get_wire,get_bytes,&get_reply,&get_reply_bytes,&wait,streams,&stream_count));
            CHECK(!wait && !stream_count);
            OpenNtBaseServiceReleaseCommandReply(get_reply);free(get_wire);
        }
        if(binary==BINARY_TYPE_SEPWOW) {
            BASE_API_MSG get={0};STARTUPINFOA info={sizeof(info)};
            OPENNT_BASE_RESOURCE_SCOPE resources;
            HANDLE completion=CreateEventW(NULL,TRUE,FALSE,NULL),ready=NULL,wait=NULL,streams[3]={0};
            DWORD completion_receipt=0;BOOL started=TRUE;
            char command_text[256],app_text[256],env_text[256],directory_text[256];
            void *input=NULL,*output=NULL;uint32_t size=0,output_size=0;ULONG count=0;
            CHECK(completion && !worker_connection->separate_wow_delivered);
            CHECK(OpenNtBaseServiceWowStarted(worker_connection,child.dwProcessId,worker_generation,0)==ERROR_ACCESS_DENIED);
            /* Model only the service's startup admission receipt; exercise
             * actual typed receipt ownership and original command dispatch. */
            EnterCriticalSection(&connection->service->lock);
            service_resources_init(&resources,connection,BROKER_VDM_PARENT_WAIT,FALSE);
            CHECK(OpenNtBaseDeliverScopedWait(&resources,completion,&completion_receipt)==STATUS_SUCCESS);
            LeaveCriticalSection(&connection->service->lock);
            CloseHandle(completion);connection->parent_receipt=completion_receipt;
            CHECK(!OpenNtBaseServiceWowStartup(connection,GetCurrentProcessId(),generation,
                completion_receipt,&ready,&started) && !started);
            CHECK(OpenNtBaseServiceWowStartup(connection,GetCurrentProcessId(),generation,
                completion_receipt+1,&wait,&started)==ERROR_ACCESS_DENIED && !wait);
            get.u.GetNextVDMCommand.StartupInfo=&info;
            get.u.GetNextVDMCommand.VDMState=ASKING_FOR_SEPWOW_BINARY;
            get.u.GetNextVDMCommand.CmdLine=command_text;get.u.GetNextVDMCommand.CmdLen=sizeof(command_text);
            get.u.GetNextVDMCommand.AppName=app_text;get.u.GetNextVDMCommand.AppLen=sizeof(app_text);
            get.u.GetNextVDMCommand.Env=env_text;get.u.GetNextVDMCommand.EnvLen=sizeof(env_text);
            get.u.GetNextVDMCommand.CurDirectory=directory_text;get.u.GetNextVDMCommand.CurDirectoryLen=sizeof(directory_text);
            CHECK(OpenNtBaseEncodeGetCommand(&get,4,worker_generation,NULL,0,&size));
            input=malloc(size);CHECK(input);
            CHECK(OpenNtBaseEncodeGetCommand(&get,4,worker_generation,input,size,&size));
            CHECK(!OpenNtBaseServiceGet(worker_connection,child.dwProcessId,worker_generation,
                input,size,&output,&output_size,&wait,streams,&count));
            CHECK(output && !wait && !count && worker_connection->separate_wow_delivered);
            CHECK(WaitForSingleObject(ready,0)==WAIT_TIMEOUT);
            CHECK(OpenNtBaseServiceWowStarted(worker_connection,child.dwProcessId,worker_generation,1)==ERROR_ACCESS_DENIED);
            CHECK(!OpenNtBaseServiceWowStarted(worker_connection,child.dwProcessId,worker_generation,0));
            CHECK(WaitForSingleObject(ready,0)==WAIT_OBJECT_0);
            CHECK(!OpenNtBaseServiceWowStarted(worker_connection,child.dwProcessId,worker_generation,0));
            CloseHandle(ready);OpenNtBaseServiceReleaseCommandReply(output);free(input);
        }
        CHECK(!OpenNtBaseServiceDisconnect(worker_connection));
        CHECK(TerminateProcess(child.hProcess,17));CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        error=OpenNtBaseServiceRetainCommandWorker(connection,GetCurrentProcessId(),generation,&selected);
        /* The registered wait may already have reclaimed the reservation. */
        CHECK((error==ERROR_PROCESS_ABORTED || error==ERROR_NOT_FOUND || error==ERROR_NOT_READY) && !selected);
        CloseHandle(child.hThread);CloseHandle(child.hProcess);
        free(update_reply);
        puts("PASS new-Console original process completion authorizes only the registered live worker");
    }
    CHECK(OpenNtBaseServiceDisconnect(connection)==ERROR_SUCCESS);
    { DWORD deadline=GetTickCount()+5000;while(!OpenNtBaseServiceIsEmpty(service) && (LONG)(deadline-GetTickCount())>0)Sleep(10); }
    CHECK(OpenNtBaseServiceIsEmpty(service));
    free(answer);free(wire);
    return 0;
}

static int frontend_console_identity(void)
{
    OPENNT_BASE_SERVICE *service=OpenNtBaseServiceStart();
    OPENNT_BASE_CONNECTION *root=NULL,*launcher=NULL;
    HANDLE self=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,
        FALSE,GetCurrentProcessId());
    HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL),retained=NULL;
    STARTUPINFOA startup={sizeof(startup)};
    PROCESS_INFORMATION child={0};
    char image[MAX_PATH],command[MAX_PATH+32];
    DWORD root_generation=0,launcher_generation=0,verified_generation=0;
    DWORD member=GetCurrentProcessId(),duplicates[2]={member,member},missing=0;
    CHECK(service && self && capability);
    CHECK(!OpenNtBaseServiceConnect(service,self,&root,&root_generation));
    CHECK(GetModuleFileNameA(NULL,image,MAX_PATH));
    sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",image);
    CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
        NULL,NULL,&startup,&child));
    CHECK(!OpenNtBaseServiceConnect(service,child.hProcess,&launcher,&launcher_generation));
    CHECK(OpenNtBaseServiceReportConsoleMembers(launcher,child.dwProcessId,launcher_generation,
        1,&member)==ERROR_ACCESS_DENIED);
    CHECK(OpenNtBaseServiceReportConsoleMembers(root,member,root_generation,
        1,&member)==ERROR_ACCESS_DENIED);
    CHECK(!OpenNtBaseServiceRegisterFrontendRoot(root,member,root_generation,capability));
    CHECK(OpenNtBaseServiceReportConsoleMembers(root,member,root_generation,
        0,&member)==ERROR_INVALID_PARAMETER);
    CHECK(OpenNtBaseServiceReportConsoleMembers(root,member,root_generation,
        2,duplicates)==ERROR_INVALID_DATA);
    CHECK(OpenNtBaseServiceReportConsoleMembers(root,member,root_generation,
        1,&missing)!=ERROR_SUCCESS);
    CHECK(OpenNtBaseServiceReportConsoleMembers(root,member,root_generation+1,
        1,&member)==ERROR_ACCESS_DENIED);
    CHECK(!OpenNtBaseServiceReportConsoleMembers(root,member,root_generation,1,&member));
    CHECK(OpenNtBaseServiceReportConsoleMembers(root,member,root_generation,
        1,&member)==ERROR_ALREADY_EXISTS);
    CHECK(!OpenNtBaseServiceRetainFrontendRoot(launcher,child.dwProcessId,launcher_generation,
        capability,&retained,&verified_generation));
    CHECK(retained && GetProcessId(retained)==member && verified_generation==root_generation);
    CloseHandle(retained);
    CHECK(!OpenNtBaseServiceDisconnect(launcher));
    CHECK(!OpenNtBaseServiceDisconnect(root));
    CHECK(OpenNtBaseServiceStop(service));
    CHECK(TerminateProcess(child.hProcess,0));
    CloseHandle(child.hThread);CloseHandle(child.hProcess);
    CloseHandle(capability);CloseHandle(self);
    puts("PASS: only an authenticated frontend root publishes a live, self-containing Console identity");
    return 0;
}

/* Broker retirement is independent of borrowed/dedicated presentation and
 * of LeaseReady. Only an authenticated, bounded startup owner may defer it. */
typedef struct NATIVE_COMMAND_WAIT_TEST {
    OPENNT_BASE_CONNECTION *connection;
    DWORD pid,generation,error,request,caller_generation;
    HANDLE started,channel,caller,execution,frontend;
} NATIVE_COMMAND_WAIT_TEST;
static DWORD WINAPI native_command_wait(void *context)
{
    NATIVE_COMMAND_WAIT_TEST *test=context;
    BYTE payload;DWORD bytes=0;
    SetEvent(test->started);
    test->error=OpenNtBaseServiceGetNextNativeCommand(test->connection,test->pid,test->generation,
        1,&payload,&bytes,&test->caller,&test->execution,&test->frontend,&test->request,&test->caller_generation);
    return test->error;
}
static void WINAPI frontend_notification_cleanup(void *context);
static int frontend_authority(void)
{
    DWORD phase;
    for(phase=0;phase<6;++phase) {
        DWORD borrowed=phase%2;
        OPENNT_BASE_SERVICE *service=OpenNtBaseServiceStart();
        OPENNT_BASE_CONNECTION *launcher=NULL,*root=NULL;
        HANDLE self=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,GetCurrentProcessId());
        HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE retire=CreateEventW(NULL,TRUE,FALSE,NULL),restored=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE startup_result=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE worker_cleanup=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE selected=NULL,selected_cap=NULL,selected_retire=NULL,selected_restored=NULL,shutdown=NULL;
        PROCESS_INFORMATION child={0};
        STARTUPINFOA startup={sizeof(startup)};
        char image[MAX_PATH],command[MAX_PATH+32];
        DWORD launcher_generation=0,root_generation=0,create=0,closing=0;
        DWORD members[2];
        CHECK(service && self && capability && retire && restored && startup_result);
        CHECK(worker_cleanup && OpenNtBaseServiceConfigureEmptyNotify(service,
            frontend_notification_cleanup,worker_cleanup));
        CHECK(!OpenNtBaseServiceConnect(service,self,&launcher,&launcher_generation));
        CHECK(!OpenNtBaseServiceAcquireFrontendRoot(launcher,GetCurrentProcessId(),launcher_generation,
            phase>=4 ? 0 : 1234,&create,&selected,&selected_cap,&selected_retire,&selected_restored) && create);
        CHECK(GetModuleFileNameA(NULL,image,MAX_PATH));
        sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",image);
        CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
            NULL,NULL,&startup,&child));
        CHECK(!OpenNtBaseServiceConnect(service,child.hProcess,&root,&root_generation));
        CHECK(!broker_frontend_admit(launcher,GetCurrentProcessId(),launcher_generation,
            child.hProcess,capability,retire,restored,startup_result));
        CHECK(OpenNtBaseServiceFrontendStartupResult(root,child.dwProcessId,root_generation,
            capability,0)==ERROR_ACCESS_DENIED);
        CHECK(WaitForSingleObject(startup_result,0)==WAIT_TIMEOUT);
        if(!phase) {
            /* A genuine admitted frontend can report AttachConsole failure
             * before registration. It cannot fabricate a successful lease. */
            CHECK(!OpenNtBaseServiceFrontendStartupResult(root,child.dwProcessId,root_generation,
                capability,ERROR_INVALID_HANDLE));
            CHECK(WaitForSingleObject(startup_result,0)==WAIT_OBJECT_0);
            CHECK(OpenNtBaseServiceFrontendStartupResult(root,child.dwProcessId,root_generation,
                capability,ERROR_INVALID_HANDLE)==ERROR_ALREADY_EXISTS);
            broker_frontend_clear_admission(launcher);
            CHECK(ResetEvent(startup_result));
            CHECK(!broker_frontend_admit(launcher,GetCurrentProcessId(),launcher_generation,
                child.hProcess,capability,retire,restored,startup_result));
        }
        CHECK(!(OpenNtBaseServiceRegisterFrontendRoot)(root,child.dwProcessId,root_generation,capability));
        /* NTCON samples its attached Console before it leases the root.  The
         * broker must receive that self-containing, authenticated identity
         * before it can arm borrowed-root lifetime waits. */
        members[0]=child.dwProcessId;
        members[1]=GetCurrentProcessId();
        CHECK(!OpenNtBaseServiceReportConsoleMembers(root,child.dwProcessId,root_generation,2,members));
        /* A host can expose a different HWND after the authenticated NTCON
         * attaches (for example a pseudoconsole message-only HWND).  The
         * creator reservation, not that presentation observation, admits it. */
        CHECK(!OpenNtBaseServiceRegisterFrontendLease(root,child.dwProcessId,root_generation,
            phase>=4 ? 0 : 4321,GetCurrentProcessId(),borrowed,retire,restored));
        CHECK(OpenNtBaseServiceFrontendStartupResult(launcher,GetCurrentProcessId(),launcher_generation,
            capability,0)==ERROR_ACCESS_DENIED);
        CHECK(OpenNtBaseServiceFrontendStartupResult(root,child.dwProcessId,root_generation,
            retire,0)==ERROR_ACCESS_DENIED);
        CHECK(OpenNtBaseServiceFrontendStartupResult(root,child.dwProcessId,root_generation+1,
            capability,0)==ERROR_ACCESS_DENIED);
        CHECK(WaitForSingleObject(startup_result,0)==WAIT_TIMEOUT);
        CHECK(!OpenNtBaseServiceFrontendStartupResult(root,child.dwProcessId,root_generation,
            capability,0));
        CHECK(WaitForSingleObject(startup_result,0)==WAIT_OBJECT_0);
        CHECK(OpenNtBaseServiceFrontendStartupResult(root,child.dwProcessId,root_generation,
            capability,0)==ERROR_ALREADY_EXISTS);
        broker_frontend_clear_admission(launcher);
        CHECK(OpenNtBaseServiceFrontendStartupResult(root,child.dwProcessId,root_generation,
            capability,0)==ERROR_ACCESS_DENIED);
        CloseHandle(startup_result);
        CHECK(fixture_connection_control(FALSE,root,child.dwProcessId,root_generation,&shutdown)==ERROR_SUCCESS);
        CHECK(!shutdown);
        CHECK(!OpenNtBaseServiceReconcileFrontends(service));
        CHECK(!OpenNtBaseServiceRetireWorkerlessFrontend(root,child.dwProcessId,root_generation,&closing) && !closing);
        if(phase>=2) {
            OPENNT_BASE_CONNECTION *worker=NULL;
            PROCESS_INFORMATION backend={0};
            DWORD worker_generation=0,retained_generation=0;
            uint64_t reservation=0;
            HANDLE retained=NULL;
            HANDLE command_wait=NULL;
            NATIVE_COMMAND_WAIT_TEST waiting={0};
            CHECK(!OpenNtBaseServiceRetainFrontendRoot(launcher,GetCurrentProcessId(),launcher_generation,
                capability,&retained,&retained_generation));CloseHandle(retained);
            CHECK(!OpenNtBaseServiceCreateNativeReservation(launcher,GetCurrentProcessId(),launcher_generation,
                TEST_NATIVE_CUI_TYPE,&reservation));
            CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
                NULL,NULL,&startup,&backend));
            CHECK(!OpenNtBaseServicePrepareWorker(launcher,GetCurrentProcessId(),launcher_generation,reservation,backend.hProcess));
            CHECK(!OpenNtBaseServiceConnect(service,backend.hProcess,&worker,&worker_generation));
            {
                /* Admission keeps the root available; reconciliation alone
                 * cannot turn a live participant into an expired lease. */
                CHECK(!OpenNtBaseServiceReconcileFrontends(service));
                CHECK(!OpenNtBaseServiceRetireWorkerlessFrontend(root,child.dwProcessId,root_generation,&closing) && !closing);
            }
            CHECK(fixture_connection_control(FALSE,worker,backend.dwProcessId,worker_generation+1,&shutdown)==ERROR_ACCESS_DENIED);
            CHECK(!fixture_connection_control(FALSE,worker,backend.dwProcessId,worker_generation,&shutdown));
            CHECK(WaitForSingleObject(shutdown,0)==WAIT_TIMEOUT);
            CHECK(!SetEvent(shutdown) && GetLastError()==ERROR_ACCESS_DENIED);
            if(phase>=4) {
                CHECK(TerminateProcess(backend.hProcess,0));
                CHECK(WaitForSingleObject(backend.hProcess,5000)==WAIT_OBJECT_0);
                CHECK(!OpenNtBaseServiceDisconnect(worker));worker=NULL;
                CHECK(!OpenNtBaseServiceReconcileFrontends(service));
                CHECK(!OpenNtBaseServiceRetireWorkerlessFrontend(root,child.dwProcessId,root_generation,&closing) && !closing);
                CHECK(!OpenNtBaseServiceDisconnect(root));root=NULL;
                CHECK(!OpenNtBaseServiceDisconnect(launcher));launcher=NULL;
                CloseHandle(shutdown);CloseHandle(backend.hThread);CloseHandle(backend.hProcess);
                CHECK(WaitForSingleObject(worker_cleanup,5000)==WAIT_OBJECT_0);
                goto authority_finish;
            }
            waiting.connection=worker;waiting.pid=backend.dwProcessId;waiting.generation=worker_generation;
            waiting.started=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(waiting.started);
            command_wait=CreateThread(NULL,0,native_command_wait,&waiting,0,NULL);CHECK(command_wait);
            CHECK(WaitForSingleObject(waiting.started,5000)==WAIT_OBJECT_0);
            CHECK(WaitForSingleObject(command_wait,0)==WAIT_TIMEOUT);
            CHECK(!OpenNtBaseServiceDisconnect(root));root=NULL;
            CHECK(WaitForSingleObject(shutdown,0)==WAIT_TIMEOUT); /* Not worker policy. */
            CHECK(!OpenNtBaseServiceReconcileFrontends(service));
            CHECK(WaitForSingleObject(shutdown,0)==WAIT_TIMEOUT);
            {
                HANDLE close=NULL;
                CHECK(!fixture_connection_control(TRUE,worker,backend.dwProcessId,worker_generation,&close));
                CHECK(WaitForSingleObject(close,0)==WAIT_OBJECT_0);CloseHandle(close);
            }
            CHECK(WaitForSingleObject(command_wait,5000)==WAIT_OBJECT_0);
            CHECK(waiting.error==ERROR_CANCELLED && !waiting.request && !waiting.channel &&
                !waiting.caller && !waiting.execution && !waiting.frontend);
            CloseHandle(command_wait);CloseHandle(waiting.started);
            CHECK(WaitForSingleObject(backend.hProcess,0)==WAIT_TIMEOUT); /* Instruction, not tree kill. */
            CHECK(TerminateProcess(backend.hProcess,0));
            CHECK(!OpenNtBaseServiceDisconnect(worker));
            CloseHandle(shutdown);CloseHandle(backend.hThread);CloseHandle(backend.hProcess);
            CHECK(!OpenNtBaseServiceDisconnect(launcher));launcher=NULL;
            CHECK(WaitForSingleObject(worker_cleanup,5000)==WAIT_OBJECT_0);
        } else {
        /* With no launcher or worker, park the live frontend. Only an actual
         * lifecycle transition, not a synthetic expiry, may retire it. */
        CHECK(!OpenNtBaseServiceDisconnect(launcher));launcher=NULL;
        CHECK(!OpenNtBaseServiceReconcileFrontends(service));
        CHECK(!OpenNtBaseServiceRetireWorkerlessFrontend(root,child.dwProcessId,root_generation,&closing) &&
            closing==OPENNT_FRONTEND_RETIRE_PARK);
        {
            HANDLE state_changed=NULL;
            CHECK(!OpenNtBaseServiceFrontendStateChangedInstance(root,child.dwProcessId,root_generation,&root->frontend.key,&state_changed));
            while(WaitForSingleObject(state_changed,0)==WAIT_OBJECT_0) {}
            CHECK(!OpenNtBaseServiceReconcileFrontends(service));
            CHECK(WaitForSingleObject(state_changed,0)==WAIT_TIMEOUT);
            CHECK(!OpenNtBaseServiceRetireWorkerlessFrontend(root,child.dwProcessId,root_generation,&closing) &&
                closing==OPENNT_FRONTEND_RETIRE_PARK);
            CloseHandle(state_changed);
        }
        CHECK(!OpenNtBaseServiceRetireWorkerlessFrontend(root,child.dwProcessId,root_generation,&closing) &&
            closing==OPENNT_FRONTEND_RETIRE_PARK);
        CHECK(!OpenNtBaseServiceIsEmpty(service));
        CHECK(!OpenNtBaseServiceDisconnect(root));root=NULL;
        }
authority_finish:
        CHECK(OpenNtBaseServiceIsEmpty(service) && OpenNtBaseServiceStop(service));
        CloseHandle(worker_cleanup);
        CHECK(TerminateProcess(child.hProcess,0));
        CloseHandle(child.hThread);CloseHandle(child.hProcess);
        CloseHandle(capability);CloseHandle(retire);CloseHandle(restored);CloseHandle(self);
    }
    puts("PASS: authenticated startup, worker loss and explicit root retirement; live workerless roots park without expiry");
    return 0;
}

typedef struct FRONTEND_JOIN_WAIT_TEST {
    OPENNT_BASE_CONNECTION *caller;
    DWORD generation,error,create;
    HANDLE process,capability,retire,restored;
} FRONTEND_JOIN_WAIT_TEST;

static DWORD WINAPI frontend_join_wait(void *context)
{
    FRONTEND_JOIN_WAIT_TEST *test=context;
    test->error=OpenNtBaseServiceAcquireFrontendRoot(test->caller,
        GetCurrentProcessId(),test->generation,1234,&test->create,
        &test->process,&test->capability,&test->retire,&test->restored);
    return test->error;
}

static void WINAPI frontend_notification_cleanup(void *context)
{
    SetEvent((HANDLE)context);
}

/* Execute the NTCON empty-join / empty-channel interleaving through the
 * production service. Event publication, not a timer, positions the join. */
static int frontend_notification(BOOL baseline)
{
    DWORD phase;
    for(phase=0;phase<(baseline ? 1u : 7u);++phase) {
    BOOL overlap=phase==2 || phase==3;
    OPENNT_BASE_SERVICE *service=OpenNtBaseServiceStart();
    OPENNT_BASE_CONNECTION *launcher=NULL,*root=NULL;
    HANDLE self=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,
        FALSE,GetCurrentProcessId());
    HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL);
    HANDLE retire=CreateEventW(NULL,TRUE,FALSE,NULL);
    HANDLE restored=CreateEventW(NULL,TRUE,FALSE,NULL);
    HANDLE startup_result=CreateEventW(NULL,TRUE,FALSE,NULL),thread,worker=NULL;
    HANDLE worker_cleanup=CreateEventW(NULL,TRUE,FALSE,NULL);
    HANDLE selected=NULL,selected_cap=NULL,selected_retire=NULL,selected_restored=NULL;
    PROCESS_INFORMATION child={0};STARTUPINFOA startup={sizeof(startup)};
    PROCESS_INFORMATION backend={0};
    OPENNT_BASE_CONNECTION *backend_connection=NULL;
    DWORD backend_generation=0,verified_generation=0;
    uint64_t reservation=0;
    HANDLE retained=NULL,server=NULL,client=NULL,ready=NULL;
    FRONTEND_JOIN_WAIT_TEST waiting={0};
    char image[MAX_PATH],command[MAX_PATH+32];
    DWORD generation=0,root_generation=0,create=0,nonce=0,candidate=0,request=0;
    DWORD notification,join_result,after_decision,after_completion;
    CHECK(service && self && capability && retire && restored && startup_result);
    CHECK(worker_cleanup && OpenNtBaseServiceConfigureEmptyNotify(service,
        frontend_notification_cleanup,worker_cleanup));
    CHECK(!OpenNtBaseServiceConnect(service,self,&launcher,&generation));
    CHECK(!OpenNtBaseServiceAcquireFrontendRoot(launcher,GetCurrentProcessId(),generation,
        1234,&create,&selected,&selected_cap,&selected_retire,&selected_restored) && create);
    CHECK(GetModuleFileNameA(NULL,image,MAX_PATH));
    sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",image);
    CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
        NULL,NULL,&startup,&child));
    CHECK(!OpenNtBaseServiceConnect(service,child.hProcess,&root,&root_generation));
    CHECK(!broker_frontend_admit(launcher,GetCurrentProcessId(),generation,
        child.hProcess,capability,retire,restored,startup_result));
    CHECK(!(OpenNtBaseServiceRegisterFrontendRoot)(root,child.dwProcessId,root_generation,capability));
    CHECK(!OpenNtBaseServiceRegisterFrontendLease(root,child.dwProcessId,root_generation,
        1234,GetCurrentProcessId(),TRUE,retire,restored));
    CHECK(!OpenNtBaseServiceFrontendStartupResult(root,child.dwProcessId,root_generation,capability,0));
    broker_frontend_clear_admission(launcher);
    if(overlap) {
        DWORD members[2]={child.dwProcessId,GetCurrentProcessId()};
        CHECK(!OpenNtBaseServiceReportConsoleMembers(root,child.dwProcessId,root_generation,2,members));
        CHECK(!OpenNtBaseServiceRetainFrontendRoot(launcher,GetCurrentProcessId(),generation,
            capability,&retained,&verified_generation));
        CHECK(verified_generation==root_generation);CloseHandle(retained);
        CHECK(!OpenNtBaseServiceCreateNativeReservation(launcher,GetCurrentProcessId(),generation,
            TEST_NATIVE_CUI_TYPE,&reservation));
        CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
            NULL,NULL,&startup,&backend));
        CHECK(!OpenNtBaseServicePrepareWorker(launcher,GetCurrentProcessId(),generation,reservation,backend.hProcess));
        CHECK(!OpenNtBaseServiceConnect(service,backend.hProcess,&backend_connection,&backend_generation));
    }
    CHECK(OpenNtBaseServiceFrontendJoinCandidate(root,child.dwProcessId,root_generation,
        &nonce,&candidate)==ERROR_NOT_FOUND);
    waiting.caller=launcher;waiting.generation=generation;
    thread=CreateThread(NULL,0,frontend_join_wait,&waiting,0,NULL);CHECK(thread);
    CHECK(WaitForSingleObject(capability,5000)==WAIT_OBJECT_0);
    if(overlap) {
        DWORD channel_error=OpenNtBaseServiceRequestFrontend(launcher,GetCurrentProcessId(),generation,capability);
        fprintf(stderr,"overlap RequestFrontend=%lu\n",channel_error);
        CHECK(!channel_error);
        CHECK(!OpenNtBaseServiceFrontendRequestInstance(root,child.dwProcessId,root_generation,&root->frontend.key,&request,&worker));
        CHECK(request==generation && GetProcessId(worker)==backend.dwProcessId);
        CloseHandle(worker);worker=NULL;
    } else CHECK(OpenNtBaseServiceFrontendRequestInstance(root,child.dwProcessId,root_generation,&root->frontend.key,
        &request,&worker)==ERROR_NOT_FOUND && !worker);
    notification=WaitForSingleObject(capability,0);
    CHECK(!OpenNtBaseServiceFrontendJoinCandidate(root,child.dwProcessId,root_generation,
        &nonce,&candidate) && candidate==GetCurrentProcessId());
    if(phase>=4) {
        /* Root loss must wake this authenticated admission, not strand it on
         * a departed root's join. The caller may reserve a replacement, but
         * receives no old process/event capabilities. */
        if(phase==4){CHECK(!OpenNtBaseServiceDisconnect(root));root=NULL;}
        else {
            BOOL closing=FALSE;
            CHECK(fixture_frontend_notification_denied(root,child.dwProcessId,
                root_generation,nonce,phase==6,&closing)==ERROR_ACCESS_DENIED && closing);
            /* Notification Set/Reset failure may not grant this broken root
             * or strand the acquisition on its condition-variable wait. */
        }
        CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
        CHECK(!waiting.error && waiting.create && !waiting.process &&
            !waiting.capability && !waiting.retire && !waiting.restored);
        broker_frontend_clear_admission(launcher);
        after_decision=after_completion=WAIT_TIMEOUT;
        join_result=waiting.error;
        goto notification_cleanup;
    }
    CHECK(OpenNtBaseServiceFrontendJoinDecision(root,child.dwProcessId,
        root_generation,nonce+1,FALSE)==ERROR_ACCESS_DENIED);
    CHECK(!OpenNtBaseServiceFrontendJoinDecision(root,child.dwProcessId,root_generation,nonce,phase==1));
    after_decision=WaitForSingleObject(capability,0);
    if(phase==1) {
        /* A granted join cannot proceed until the prior lease is returned.
         * It must wait on the existing condition variable, not spin the pump. */
        CHECK(WaitForSingleObject(thread,0)==WAIT_TIMEOUT);
        CHECK(OpenNtBaseServiceFrontendJoinCandidate(root,child.dwProcessId,
            root_generation,&nonce,&candidate)==ERROR_NOT_FOUND);
        CHECK(!OpenNtBaseServiceFrontendLeaseReady(root,child.dwProcessId,root_generation));
    }
    CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
    join_result=waiting.error;
    if(overlap) {
        if(phase==2) {
            CHECK(!frontend_pair(&server,&client));
            ready=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(ready);
            CHECK(!OpenNtBaseServiceAttachFrontendRequestInstance(root,child.dwProcessId,root_generation,&root->frontend.key,
                request,client,ready));
            CloseHandle(server);CloseHandle(client);CloseHandle(ready);
        } else {
            /* A worker can die before attachment. Its real watch removes the
             * route; the frontend then consumes the stale caller marker. */
            CHECK(TerminateProcess(backend.hProcess,0));
            CHECK(WaitForSingleObject(backend.hProcess,5000)==WAIT_OBJECT_0);
            CHECK(WaitForSingleObject(worker_cleanup,5000)==WAIT_OBJECT_0);
        }
        CHECK(OpenNtBaseServiceFrontendRequestInstance(root,child.dwProcessId,root_generation,&root->frontend.key,
            &request,&worker)==ERROR_NOT_FOUND && !worker);
        CHECK(!OpenNtBaseServiceDisconnect(backend_connection));
        if(phase==2)CHECK(TerminateProcess(backend.hProcess,0));
        CHECK(WaitForSingleObject(backend.hProcess,5000)==WAIT_OBJECT_0);
        CloseHandle(backend.hThread);CloseHandle(backend.hProcess);
    }
    after_completion=WaitForSingleObject(capability,0);
    if(phase==1) {
        CHECK(!join_result && !waiting.create && waiting.process && waiting.capability &&
            waiting.retire && waiting.restored && GetProcessId(waiting.process)==child.dwProcessId);
        CloseHandle(waiting.process);CloseHandle(waiting.capability);
        CloseHandle(waiting.retire);CloseHandle(waiting.restored);
    }
notification_cleanup:
    CloseHandle(thread);
    CHECK(!OpenNtBaseServiceDisconnect(launcher));
    if(root)CHECK(!OpenNtBaseServiceDisconnect(root));
    if(overlap)CHECK(WaitForSingleObject(worker_cleanup,5000)==WAIT_OBJECT_0);
    CHECK(OpenNtBaseServiceStop(service));
    CHECK(TerminateProcess(child.hProcess,0));
    CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
    CloseHandle(child.hThread);CloseHandle(child.hProcess);
    CloseHandle(startup_result);CloseHandle(capability);CloseHandle(retire);
    CloseHandle(restored);CloseHandle(self);
    CloseHandle(worker_cleanup);
    if(phase!=1 && phase<4)CHECK(join_result==ERROR_ACCESS_DENIED && !waiting.create && !waiting.process &&
        !waiting.capability && !waiting.retire && !waiting.restored);
    printf("frontend notification after empty-channel check: %lu; baseline=%u\n",
        notification,(unsigned)baseline);
    CHECK(notification==(baseline ? WAIT_TIMEOUT : WAIT_OBJECT_0));
    if(!baseline)CHECK(after_decision==(overlap ? WAIT_OBJECT_0 : WAIT_TIMEOUT) &&
        after_completion==WAIT_TIMEOUT);
    puts(baseline ? "PASS: S9 lost-wakeup interleaving reproduced" :
        "PASS: pending frontend join survives empty-channel check");
    }
    return 0;
}

/* Native peer for XP's real WOWEXEC window identity and reuse check. */
static int wow_window_child(DWORD parent)
{
    WCHAR name[80],caption[80];
    HWND window;
    HANDLE ready;
    MSG message;
    swprintf_s(name,80,L"Local\\ntvdm-wow-fixture-%lu",parent);
    swprintf_s(caption,80,L"ntvdm-wow-fixture-%lu",GetCurrentProcessId());
    ready=OpenEventW(EVENT_MODIFY_STATE,FALSE,name);
    if(!ready)return 1;
    window=CreateWindowExW(0,L"STATIC",caption,0,0,0,0,0,HWND_MESSAGE,NULL,NULL,NULL);
    if(!window || !SetTimer(window,1,15000,NULL) || !SetEvent(ready)) {
        if(window)DestroyWindow(window);
        CloseHandle(ready);return 1;
    }
    CloseHandle(ready);
    while(GetMessageW(&message,NULL,0,0)>0) {
        if(message.message==WM_TIMER)break;
        TranslateMessage(&message);DispatchMessageW(&message);
    }
    DestroyWindow(window);return 0;
}

/* Inspect worker rows from the same tree used by production management RPC. */
static DWORD snapshot_worker(OPENNT_BASE_SERVICE *service,uint64_t *epoch,
    OPENNT_BASE_WORKER_INFO *worker,uint32_t *count)
{
    OPENNT_BASE_WORKER_INFO *tree=NULL;
    uint32_t rows=0;
    DWORD error=OpenNtBaseServiceSnapshotCopy(service,epoch,&tree,&rows);
    *count=0;ZeroMemory(worker,sizeof(*worker));
    if(!error)for(uint32_t i=0;i<rows;++i)if(tree[i].key.category==MANAGEMENT_WORKER) {
        if(!*count)*worker=tree[i];
        ++*count;
    }
    if(tree)HeapFree(GetProcessHeap(),0,tree);
    return error;
}
int main(int argc,char **argv)
{
    uint64_t direct;
    OPENNT_BASE_SERVICE *service=NULL;
    OPENNT_BASE_CONNECTION *launcher=NULL,*worker=NULL,*later=NULL,*wowWorker=NULL;
    PROCESS_INFORMATION child={0},laterChild={0},wowChild={0};
    STARTUPINFOA startup={sizeof(startup)};
    HANDLE self=NULL,wowFrontend=NULL,wowContext=NULL,laterFrontend=NULL;
    DWORD launcherGeneration=0,workerGeneration=0,laterGeneration=0,wowGeneration=0;
    uint64_t reservation=0,claimed=0,wowReservation=0;
    ULONG task=0,wowTask=0;
    HANDLE wowStartup=NULL;
    BOOL wowStarted=FALSE;
    HANDLE console=NULL;
    char command[MAX_PATH+32];
    BASE_API_MSG check={0},reply={0},update={0},get={0};
    char wowDesktop[512],getDesktop[512],stationName[128],desktopName[128];
    DWORD desktopBytes;
    unsigned wowGetPhase;
    HANDLE wowWindowReady=NULL;
    WCHAR wowWindowName[80];
    HWND wowExecWindow;
    char cmd[]="MEM.EXE\r\n",app[]="MEM.EXE",directory[]="C:\\",environment[]="X=Y\0\0";
    char getCmd[128]={0},getApp[128]={0},getEnv[128]={0},getPif[MAX_PATH]={0},getDirectory[MAX_PATH]={0};
    void *wire=NULL,*answer=NULL,*updateAnswer=NULL,*getAnswer=NULL;
    unsigned char getWire[OPENNT_GET_REQUEST_BYTES],updateWire[48];
    uint32_t wireBytes=0,answerBytes=0,updateWireBytes=0,updateAnswerBytes=0,getWireBytes=0;
    HANDLE parentEvent=NULL,laterParentEvent=NULL,getWait=NULL,standard[3]={NULL,NULL,NULL};
    HANDLE stdinRead=NULL,stdinWrite=NULL,stdoutRead=NULL,stdoutWrite=NULL;
    DWORD stdinReceipt=0,stdoutReceipt=0,bytes=0;
    char streamText[16]={0};
    uint32_t parentReceipt=0,laterParentReceipt=0;
    uint64_t managementEpoch=0,firstTraceIdentity=0;
    OPENNT_BASE_WORKER_INFO workerInfo={0};
    uint32_t workerInfoCount=0;
    ULONG standardCount=0;
    STARTUPINFOA getStartup={sizeof(getStartup)};
    if(argc==2 && !strcmp(argv[1],"--runner-failure")) {
        char image[MAX_PATH],line[MAX_PATH+32];
        PROCESS_INFORMATION orphan={0};
        CHECK(GetModuleFileNameA(NULL,image,MAX_PATH));
        sprintf_s(line,sizeof(line),"\"%s\" --reservation-child",image);
        CHECK(CreateProcessA(NULL,line,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
            NULL,NULL,&getStartup,&orphan));
        /* Deliberately leave the test-owned suspended child on failure to
         * verify the runner's negative cleanup; never a product task. */
        CloseHandle(orphan.hThread);CloseHandle(orphan.hProcess);
        fputs("EXPECTED runner-failure with owned child\n",stderr);
        return 91;
    }
    if(argc==3 && !strcmp(argv[1],"--wow-window-child"))
        return wow_window_child(strtoul(argv[2],NULL,10));
    if(argc==2 && !strcmp(argv[1],"--frontend-chains"))return fixture_frontend_chains();
    if(argc==2 && !strcmp(argv[1],"--frontend-instances"))return fixture_frontend_instances();
    if(argc==2 && !strcmp(argv[1],"--io-authority"))return fixture_io_authority();
    if(argc==2 && !strcmp(argv[1],"--route-cancellation"))return fixture_route_cancellation();
    if(argc==2 && !strcmp(argv[1],"--prepared-native-root-loss"))return fixture_prepared_native_root_loss();
    if(argc==2 && !strcmp(argv[1],"--parent-resume-origin"))return fixture_parent_resume_origin();
    if(argc==2 && !strcmp(argv[1],"--management-gui"))return fixture_management_gui();
    if(argc==2 && !strcmp(argv[1],"--native-command-distinct-context"))return fixture_native_command_distinct_context();
    if(argc==2 && !strcmp(argv[1],"--frontend-completion-barrier"))return frontend_completion_barrier();
    if(argc==2 && !strcmp(argv[1],"--management-frontend-close"))return management_frontend_close();
    if(argc==2 && !strcmp(argv[1],"--management-frontend-close-order"))return management_frontend_close_ordering(0,0);
    if(argc==2 && !strcmp(argv[1],"--management-frontend-close-root-loss"))return management_frontend_close_ordering(1,0);
    if(argc==2 && !strcmp(argv[1],"--management-frontend-prepare-pending"))return management_frontend_close_ordering(2,0);
    if(argc==2 && !strcmp(argv[1],"--management-worker-then-console"))return management_frontend_close_ordering(0,1);
    if(argc==2 && !strcmp(argv[1],"--management-console-then-worker"))return management_frontend_close_ordering(1,2);
    if(argc==2 && !strcmp(argv[1],"--worker-exit-then-console"))return management_frontend_close_ordering(0,3);
    if(argc==2 && !strcmp(argv[1],"--console-then-worker-exit"))return management_frontend_close_ordering(2,4);
    if(argc==2 && !strcmp(argv[1],"--worker-console-exit"))return management_frontend_close_ordering(2,5);
    if(argc==2 && !strcmp(argv[1],"--preparing-worker-exit"))return management_frontend_close_ordering(0,6);
    if(argc==2 && !strcmp(argv[1],"--shared-worker-residency"))return fixture_shared_worker_residency();
    if(argc==3 && !strcmp(argv[1],"--reservation-wait-child"))
        return reservation_wait_child(argv[2]);
    if(argc==3 && !strcmp(argv[1],"--reservation-descendant"))
        return reservation_descendant(argv[2]);
    if(argc==2 && !strcmp(argv[1],"--console-identity"))
        return frontend_console_identity();
    if(argc==2 && !strcmp(argv[1],"--borrowed-console-identity-loss"))
        return fixture_borrowed_console_identity_loss();
    if(argc==2 && !strcmp(argv[1],"--frontend-authority"))
        return frontend_authority();
    if(argc==2 && !strcmp(argv[1],"--frontend-notification-baseline"))
        return frontend_notification(TRUE);
    if(argc==2 && !strcmp(argv[1],"--frontend-notification"))
        return frontend_notification(FALSE);
    if (argc!=1) {
        static const char *modes[]={
            "--reservation-child","--native-worker","--native-backend","--frontend-root","--native-command","--frontend-unclaimed-stop",
            "--frontend-unclaimed-reconnect","--frontend-delegated","--management-late-worker-close",
            "--frontend-wait-root-loss","--frontend-wait-request-loss",
            "--frontend-wait","--frontend-wait-worker-loss","--frontend-rundown",
            "--reenter-before-return","--reenter-after-return","--reenter-nested-return",
            "--reenter-pending-command","--reenter-before-increment",
            "--launcher-completed-rundown","--launcher-completed-uncollected",
            "--completed-worker-loss",
            "--completed-worker-exit",
            "--unfinished-worker-exit",
            "--management-terminate","--launcher-exit-survival","--launcher-disconnect-survival",
            "--completion-rundown-race","--wow-start-late-query",
            "--console-identity"
        };
        size_t index;
        if (argc!=2) return 64;
        for (index=0;index<sizeof(modes)/sizeof(modes[0]);++index)
            if (!strcmp(argv[1],modes[index])) break;
        if (index==sizeof(modes)/sizeof(modes[0])) {
            fprintf(stderr,"Unknown fixture mode: %s\n",argv[1]);return 64;
        }
    }
    if (argc==2 && !strcmp(argv[1],"--reservation-child")) { Sleep(15000);return 0; }
    self=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,GetCurrentProcessId());
    service=OpenNtBaseServiceStart();
    CHECK(self && service!=NULL);
    CHECK(OpenNtBaseServiceIsEmpty(service));
    {
        OPENNT_BASE_WORKER_INFO *empty=(OPENNT_BASE_WORKER_INFO *)(ULONG_PTR)1;
        uint64_t emptyEpoch=0;
        uint32_t emptyCount=1;
        CHECK(!OpenNtBaseServiceSnapshotCopy(service,&emptyEpoch,&empty,&emptyCount));
        CHECK(emptyEpoch && !empty && !emptyCount);
    }
    if(argc==2 && !strcmp(argv[1],"--native-worker")) {
        uint64_t duplicate=0;
        OPENNT_BASE_CONNECTION *initial_root=NULL;
        PROCESS_INFORMATION initial_process={0};
        HANDLE initial_capability=CreateEventW(NULL,TRUE,FALSE,NULL),retained_root=NULL;
        DWORD initial_generation=0,retained_generation=0;
        CHECK(!OpenNtBaseServiceConnect(service,self,&launcher,&launcherGeneration));
        CHECK(OpenNtBaseServiceCreateNativeReservation(launcher,GetCurrentProcessId(),
            launcherGeneration+1,TEST_NATIVE_CUI_TYPE,&reservation)==ERROR_ACCESS_DENIED && !reservation);
        CHECK(initial_capability && GetModuleFileNameA(NULL,command,MAX_PATH));
        {char executable[MAX_PATH];strcpy_s(executable,MAX_PATH,command);
            sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",executable);}
        CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
            NULL,NULL,&startup,&initial_process));
        CHECK(!OpenNtBaseServiceConnect(service,initial_process.hProcess,
            &initial_root,&initial_generation));
        CHECK(!OpenNtBaseServiceRegisterFrontendRoot(initial_root,initial_process.dwProcessId,
            initial_generation,initial_capability));
        {DWORD members[2]={initial_process.dwProcessId,GetCurrentProcessId()};
            CHECK(!OpenNtBaseServiceReportConsoleMembers(initial_root,initial_process.dwProcessId,
                initial_generation,2,members));}
        CHECK(!OpenNtBaseServiceRetainFrontendRoot(launcher,GetCurrentProcessId(),
            launcherGeneration,initial_capability,&retained_root,&retained_generation));
        CHECK(retained_generation==initial_generation);CloseHandle(retained_root);
        CHECK(!OpenNtBaseServiceCreateNativeReservation(launcher,GetCurrentProcessId(),
            launcherGeneration,TEST_NATIVE_CUI_TYPE,&reservation) && reservation);
        CHECK(OpenNtBaseServiceCreateNativeReservation(launcher,GetCurrentProcessId(),
            launcherGeneration,TEST_NATIVE_CUI_TYPE,&duplicate)==ERROR_INVALID_STATE && !duplicate);
        /* Reservation policy belongs to NTSRV, not a remote launcher API.
         * Retain the former wire fixture's release/reuse/stale assertions. */
        CHECK(OpenNtBaseServiceCreateNativeReservation(launcher,GetCurrentProcessId(),
            launcherGeneration,TEST_NATIVE_CUI_TYPE,NULL)==ERROR_INVALID_PARAMETER);
        CHECK(!OpenNtBaseServiceReleaseReservation(launcher,GetCurrentProcessId(),launcherGeneration,reservation));
        CHECK(!OpenNtBaseServiceCreateNativeReservation(launcher,GetCurrentProcessId(),
            launcherGeneration,TEST_NATIVE_CUI_TYPE,&duplicate) && duplicate && duplicate!=reservation);
        CHECK(OpenNtBaseServiceReleaseReservation(launcher,GetCurrentProcessId(),
            launcherGeneration,reservation)==ERROR_NOT_FOUND);
        reservation=duplicate;
        CHECK(GetModuleFileNameA(NULL,command,MAX_PATH));
        {char executable[MAX_PATH];strcpy_s(executable,MAX_PATH,command);
            sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",executable);}
        CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
            NULL,NULL,&startup,&child));
        CHECK(!OpenNtBaseServicePrepareWorker(launcher,GetCurrentProcessId(),launcherGeneration,
            reservation,child.hProcess));
        CHECK(!OpenNtBaseServiceConnect(service,child.hProcess,&worker,&workerGeneration));
        CHECK(OpenNtBaseServiceWorkerReservation(worker,&claimed,&task,&console));
        CHECK(claimed==reservation && !task && console && !DOSHead && !BaseSrvFindSharedWowBySequence(wowGeneration));
        CHECK(!snapshot_worker(service,&managementEpoch,&workerInfo,&workerInfoCount));
        CHECK(workerInfoCount==1 && workerInfo.kind==2 && workerInfo.sequence==workerGeneration &&
            workerInfo.process_id==child.dwProcessId && workerInfo.state);
        /* Cancellation before backend registration has its own isolated
         * preparing-worker-exit case; do not close this admission fixture. */
        CHECK(!worker->registered_worker);
        {
            HANDLE capability=NULL,foreign=CreateEventW(NULL,TRUE,FALSE,NULL);
            HANDLE ready=CreateEventW(NULL,TRUE,FALSE,NULL),server=NULL,client=NULL;
            HANDLE selected=NULL,taken=NULL,frontend=NULL,input_ready=NULL,retained=NULL;
            HANDLE participant_release=NULL;
            OPENNT_BASE_CONNECTION *root=NULL;
            DWORD request=0,frontend_generation=0,root_generation=0,old_generation;
            HANDLE shutdown=NULL;
            char participant_name[96],participant_command[MAX_PATH+192];
            /* GUI-only carrier registration has no private shutdown events:
             * every close request comes through its worker watch. */
            CHECK(OpenNtBaseServiceRegisterNativeBackend(worker,child.dwProcessId,
                workerGeneration+1,NULL)==ERROR_ACCESS_DENIED);
            CHECK(OpenNtBaseServiceRegisterNativeBackend(worker,child.dwProcessId,
                workerGeneration,NULL)==ERROR_SUCCESS);
            CHECK(OpenNtBaseServiceRegisterNativeBackend(worker,child.dwProcessId,
                workerGeneration,NULL)==ERROR_INVALID_STATE);
            CHECK(DuplicateHandle(GetCurrentProcess(),initial_capability,GetCurrentProcess(),
                &capability,0,FALSE,DUPLICATE_SAME_ACCESS));
            CHECK(capability && foreign && ready);
            CHECK(OpenNtBaseServiceWorkerFrontendCapability(launcher,GetCurrentProcessId(),
                launcherGeneration,&retained)==ERROR_ACCESS_DENIED && !retained);
            CHECK(OpenNtBaseServiceWorkerFrontendCapability(worker,child.dwProcessId,
                workerGeneration,&retained)==ERROR_NOT_FOUND && !retained);
            sprintf_s(participant_name,sizeof(participant_name),
                "Local\\ntvdm-native-participant-%lu",GetCurrentProcessId());
            participant_release=CreateEventA(NULL,TRUE,FALSE,participant_name);
            CHECK(participant_release);
            {
                char executable[MAX_PATH];
                CHECK(GetModuleFileNameA(NULL,executable,MAX_PATH));
                sprintf_s(participant_command,sizeof(participant_command),
                    "\"%s\" --reservation-descendant %s",executable,participant_name);
            }
            CHECK(CreateProcessA(NULL,participant_command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
                NULL,NULL,&startup,&laterChild));
            /* Reservation, launcher and route belong to one authenticated
             * root. The native target is a distinct process, not a replacement
             * frontend invented after the launcher retained its initial root. */
            root=initial_root;root_generation=initial_generation;
            {DWORD member=GetCurrentProcessId();
                CHECK(OpenNtBaseServiceReportConsoleMembers(launcher,GetCurrentProcessId(),
                    launcherGeneration,1,&member)==ERROR_ACCESS_DENIED);}
            /* The authenticated root explicitly selects its existing worker;
             * merely connecting did not grant command access. */
            CHECK(OpenNtBaseServiceRetainCommandWorker(root,initial_process.dwProcessId,
                root_generation,&selected)==ERROR_NOT_READY && !selected);
            CHECK(OpenNtBaseServiceSelectNativeWorker(root,initial_process.dwProcessId,
                root_generation+1,&selected)==ERROR_ACCESS_DENIED && !selected);
            CHECK(!OpenNtBaseServiceSelectNativeWorker(root,initial_process.dwProcessId,root_generation,&selected));
            CHECK(GetProcessId(selected)==child.dwProcessId);CloseHandle(selected);selected=NULL;
            CHECK(!OpenNtBaseServiceRetainCommandWorker(root,initial_process.dwProcessId,root_generation,&selected));
            CHECK(GetProcessId(selected)==child.dwProcessId);CloseHandle(selected);selected=NULL;
            CHECK(OpenNtBaseServiceCreateNativeReservation(root,initial_process.dwProcessId,
                root_generation,TEST_NATIVE_CUI_TYPE,&duplicate)==ERROR_INVALID_STATE && !duplicate);
            CHECK(OpenNtBaseServiceRegisterFrontendRoot(root,initial_process.dwProcessId,
                root_generation,capability)==ERROR_ALREADY_EXISTS);
            CHECK(OpenNtBaseServiceRequestFrontend(launcher,GetCurrentProcessId(),launcherGeneration,foreign)==ERROR_ACCESS_DENIED);
            CHECK(!OpenNtBaseServiceRequestFrontend(launcher,GetCurrentProcessId(),launcherGeneration,capability));
            CHECK(OpenNtBaseServiceFrontendRequestInstance(root,initial_process.dwProcessId,
                root_generation,&root->frontend.key,&request,&selected)==ERROR_NOT_FOUND);
            CHECK(!request && !selected);
            CHECK(OpenNtBaseServiceWorkerIoTransition(worker,child.dwProcessId,
                workerGeneration,WORKER_IO_ACQUIRE)==ERROR_ACCESS_DENIED);
            CHECK(!frontend_pair(&server,&client));
            {
                HANDLE sender=NULL,execution=NULL,io_capability=NULL;
                BYTE actual[4]={0};DWORD count=0,completed_request=0;
                CHECK(queue_native_fixture(launcher,GetCurrentProcessId(),
                    launcherGeneration+1,capability,native_payload)==ERROR_ACCESS_DENIED);
                CHECK(queue_native_fixture(launcher,GetCurrentProcessId(),
                    launcherGeneration,foreign,native_payload)==ERROR_ACCESS_DENIED);
                CHECK(queue_native_fixture(launcher,GetCurrentProcessId(),
                    launcherGeneration,capability,NULL)==ERROR_INVALID_PARAMETER);
                CHECK(!queue_native_fixture(launcher,GetCurrentProcessId(),
                    launcherGeneration,capability,native_payload));
                CHECK(queue_native_fixture(launcher,GetCurrentProcessId(),
                    launcherGeneration,capability,native_payload)==ERROR_BUSY);
                CHECK(take_native_fixture(root,initial_process.dwProcessId,root_generation,
                    sizeof(actual),actual,&count,&sender,&execution,&io_capability)==ERROR_ACCESS_DENIED);
                CHECK(take_native_fixture(worker,child.dwProcessId,workerGeneration+1,
                    sizeof(actual),actual,&count,&sender,&execution,&io_capability)==ERROR_ACCESS_DENIED);
                CHECK(take_native_fixture(worker,child.dwProcessId,workerGeneration,
                    2,actual,&count,&sender,&execution,&io_capability)==ERROR_INSUFFICIENT_BUFFER);
                CHECK(!count && !sender && !execution && !io_capability && !test_native_request);
                CHECK(!take_native_fixture(worker,child.dwProcessId,workerGeneration,
                    sizeof(actual),actual,&count,&sender,&execution,&io_capability));
                CHECK(count==3 && !memcmp(actual,native_payload,3));
                CHECK(execution && io_capability && GetProcessId(sender)==GetCurrentProcessId());
                completed_request=test_native_request;
                /* The worker, not a launcher-supplied number, binds its
                 * actual CreateProcess target to the direct WIN32RECORD. */
                {HANDLE completion=CreateEventW(NULL,TRUE,FALSE,NULL);
                    CHECK(completion);
                    if(sizeof(void *)==8) {
                        WCHAR wrong_image[MAX_PATH],wrong_line[MAX_PATH+32];
                        STARTUPINFOW wrong_start={sizeof(wrong_start)};
                        PROCESS_INFORMATION wrong_target={0};DWORD rejected;
                        CHECK(GetSystemWow64DirectoryW(wrong_image,MAX_PATH));
                        CHECK(!wcscat_s(wrong_image,MAX_PATH,L"\\cmd.exe"));
                        CHECK(swprintf_s(wrong_line,ARRAYSIZE(wrong_line),L"\"%ls\" /d /c exit",wrong_image)>0);
                        CHECK(CreateProcessW(wrong_image,wrong_line,NULL,NULL,FALSE,
                            CREATE_SUSPENDED|CREATE_NO_WINDOW,NULL,NULL,&wrong_start,&wrong_target));
                        rejected=OpenNtBaseServiceBindNativeTarget(worker,child.dwProcessId,workerGeneration,
                            test_native_request,wrong_target.hProcess,completion);
                        CHECK(TerminateProcess(wrong_target.hProcess,ERROR_CANCELLED));
                        CHECK(WaitForSingleObject(wrong_target.hProcess,10000)==WAIT_OBJECT_0);
                        CloseHandle(wrong_target.hThread);CloseHandle(wrong_target.hProcess);
                        CHECK(rejected==ERROR_ACCESS_DENIED);
                        CHECK(WaitForSingleObject(completion,0)==WAIT_TIMEOUT);
                    }
                    {DWORD bind_error=OpenNtBaseServiceBindNativeTarget(worker,child.dwProcessId,workerGeneration,
                        test_native_request,laterChild.hProcess,completion);
                        if(bind_error)fprintf(stderr,"native target binding error=%lu\n",bind_error);
                        CHECK(!bind_error);
                    }
                    CloseHandle(completion);
                }
                /* Bind precedes resume; it publishes only the admitted Direct
                 * target identity, never a sampled Console participant. */
                CHECK(ResumeThread(laterChild.hThread)!=(DWORD)-1);
                CHECK(!snapshot_worker(service,&managementEpoch,&workerInfo,&workerInfoCount));
                CHECK(workerInfoCount==1 && workerInfo.kind==
                    (sizeof(void *)==8 ? MANAGEMENT_KIND_WIN64 : MANAGEMENT_KIND_WIN32) &&
                    workerInfo.stack_depth==1 &&
                    workerInfo.task==test_native_request && workerInfo.image[0]);
                CHECK(!OpenNtBaseServiceRetainFrontendRoot(worker,child.dwProcessId,workerGeneration,
                    io_capability,&retained,&frontend_generation));
                CHECK(frontend_generation==root_generation && GetProcessId(retained)==initial_process.dwProcessId);
                CloseHandle(retained);retained=NULL;
                CloseHandle(sender);CloseHandle(execution);CloseHandle(io_capability);
                CHECK(take_native_fixture(worker,child.dwProcessId,workerGeneration,
                    sizeof(actual),actual,&count,&sender,&execution,&io_capability)==ERROR_NOT_FOUND);
                CHECK(!count && !sender && !execution && !io_capability);
                /* A no-command result clears the request. Keep the prior ID for
                 * the subsequent completion proof. */
                test_native_request=completed_request;
            }
            CHECK(!OpenNtBaseServiceWorkerIoTransition(worker,child.dwProcessId,
                workerGeneration,WORKER_IO_ACQUIRE));
            CHECK(!OpenNtBaseServiceFrontendRequestInstance(root,initial_process.dwProcessId,
                root_generation,&root->frontend.key,&request,&selected));
            CHECK(request==launcherGeneration && GetProcessId(selected)==child.dwProcessId);
            CloseHandle(selected);selected=NULL;
            CHECK(!OpenNtBaseServiceAttachFrontendRequestInstance(root,initial_process.dwProcessId,root_generation,&root->frontend.key,
                request,client,ready));
            CHECK(OpenNtBaseServiceTakeFrontend(worker,child.dwProcessId,workerGeneration+1,
                &taken,&frontend,&frontend_generation,&input_ready)==ERROR_ACCESS_DENIED);
            CHECK(!OpenNtBaseServiceTakeFrontend(worker,child.dwProcessId,workerGeneration,
                &taken,&frontend,&frontend_generation,&input_ready));
            CHECK(taken && input_ready && GetProcessId(frontend)==initial_process.dwProcessId && frontend_generation==root_generation);
            CHECK(!OpenNtBaseServiceWorkerFrontendCapability(worker,child.dwProcessId,workerGeneration,&retained));
            CloseHandle(retained);CloseHandle(taken);CloseHandle(frontend);CloseHandle(input_ready);
            CHECK(OpenNtBaseServiceTakeFrontend(worker,child.dwProcessId,workerGeneration,
                &taken,&frontend,&frontend_generation,&input_ready)==ERROR_ALREADY_EXISTS);
            CHECK(!taken && !frontend && !input_ready && !frontend_generation);
            {
                DWORD pending=0,tasks=0;
                CHECK(!OpenNtBaseServiceFrontendUsage(root,initial_process.dwProcessId,root_generation,&pending,&tasks));
                CHECK(pending==1 && !tasks);
                {DWORD action=~0u;CHECK(!OpenNtBaseServiceRetireWorkerlessFrontend(root,
                    initial_process.dwProcessId,root_generation,&action) && action==OPENNT_FRONTEND_RETIRE_NONE);}
                CHECK(complete_test_request(launcher,GetCurrentProcessId(),launcherGeneration)==ERROR_ACCESS_DENIED);
                CHECK(complete_test_request(worker,child.dwProcessId,workerGeneration+1)==ERROR_ACCESS_DENIED);
                CHECK(OpenNtBaseServiceCompleteNativeRequest(worker,child.dwProcessId,workerGeneration,
                    test_native_request,37,0,~NATIVE_COMPLETION_CONSOLE_EMPTY)==ERROR_INVALID_DATA);
                CHECK(!OpenNtBaseServiceCompleteNativeRequest(worker,child.dwProcessId,workerGeneration,
                    test_native_request,37,ERROR_WRITE_FAULT,0));
                CHECK(complete_test_request(worker,child.dwProcessId,workerGeneration)==ERROR_INVALID_STATE);
                {DWORD exit_code=0,target_completed=FALSE;
                    CHECK(OpenNtBaseServiceFinishNativeRequest(launcher,GetCurrentProcessId(),launcherGeneration,
                        test_native_request,&exit_code,&target_completed)==ERROR_WRITE_FAULT);
                    CHECK(exit_code==37 && target_completed);
                    CHECK(OpenNtBaseServiceFinishNativeRequest(launcher,GetCurrentProcessId(),launcherGeneration,
                        test_native_request,&exit_code,&target_completed)==ERROR_NOT_FOUND);
                    CHECK(!exit_code && !target_completed);}
                CHECK(!snapshot_worker(service,&managementEpoch,&workerInfo,&workerInfoCount));
                /* The still-live native process is not a broker task after
                 * its Direct receipt completes. Windows owns its lifetime. */
                CHECK(workerInfoCount==1 && workerInfo.state && !workerInfo.stack_depth &&
                    !workerInfo.task && !wcscmp(workerInfo.image,L"<EMPTY>"));
                CHECK(!OpenNtBaseServiceFrontendUsage(root,initial_process.dwProcessId,root_generation,&pending,&tasks));
                CHECK(!pending && !tasks);
            }
            /* Root loss is a broker retirement decision, not permission for
             * the old resident worker to switch to a different root. */
            CHECK(!OpenNtBaseServiceRegisterNativeBackend(worker,child.dwProcessId,workerGeneration,
                capability));
            CHECK(!snapshot_worker(service,&managementEpoch,&workerInfo,&workerInfoCount));
            /* Re-registering presentation does not turn an ordinary attached
             * native process into a broker Direct task. */
            CHECK(workerInfoCount==1 && workerInfo.kind==2 && !workerInfo.stack_depth &&
                workerInfo.process_id==child.dwProcessId && workerInfo.sequence==workerGeneration);
            old_generation=root_generation;
            CHECK(!queue_native_fixture(launcher,GetCurrentProcessId(),
                launcherGeneration,capability,native_payload));
            CHECK(!fixture_connection_control(FALSE,worker,child.dwProcessId,
                workerGeneration,&shutdown));
            CHECK(WaitForSingleObject(shutdown,0)==WAIT_TIMEOUT);
            CHECK(!OpenNtBaseServiceDisconnect(root));root=NULL;initial_root=NULL;
            {
                OPENNT_BASE_WORKER_INFO *tree=NULL;
                uint32_t count=0;uint64_t epoch=0;
                CHECK(!OpenNtBaseServiceSnapshotCopy(service,&epoch,&tree,&count) && count==3);
                CHECK(tree[0].key.category==MANAGEMENT_FRONTEND &&
                    tree[0].key.generation==old_generation && tree[0].display_state==MANAGEMENT_MISSING &&
                    !tree[0].actions && tree[0].process_id==initial_process.dwProcessId);
                CHECK(tree[1].key.category==MANAGEMENT_WORKER && tree[1].depth==1 &&
                    tree[1].key.generation==workerGeneration && tree[1].parent.generation==old_generation);
                CHECK(tree[2].key.category==MANAGEMENT_NATIVE_TASK && !tree[2].depth &&
                    tree[2].process_id==laterChild.dwProcessId && !tree[2].actions);
                CHECK(OpenNtBaseServiceCloseManagementNode(service,&tree[0].key)==ERROR_NOT_FOUND);
                HeapFree(GetProcessHeap(),0,tree);
            }
            CHECK(!OpenNtBaseServiceReconcileFrontends(service));
            CHECK(WaitForSingleObject(shutdown,0)==WAIT_TIMEOUT);
            {
                HANDLE close=NULL;
                CHECK(!fixture_connection_control(TRUE,worker,child.dwProcessId,workerGeneration,&close));
                CHECK(WaitForSingleObject(close,0)==WAIT_OBJECT_0);CloseHandle(close);
            }
            {
                HANDLE sender=NULL,execution=NULL,io_capability=NULL;
                BYTE actual[4];DWORD count=0;
                CHECK(take_native_fixture(worker,child.dwProcessId,workerGeneration,
                    sizeof(actual),actual,&count,&sender,&execution,&io_capability)==ERROR_NOT_FOUND);
                CHECK(!count && !sender && !execution && !io_capability);
            }
            CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
            CHECK(OpenNtBaseServiceWorkerFrontendCapability(worker,child.dwProcessId,
                workerGeneration,&retained)==ERROR_NOT_FOUND && !retained);
            CHECK(OpenNtBaseServiceTakeFrontend(worker,child.dwProcessId,workerGeneration,
                &taken,&frontend,&frontend_generation,&input_ready)==ERROR_NOT_READY);
            CHECK(!taken && !frontend && !input_ready && !frontend_generation);
            CHECK(OpenNtBaseServiceRequestFrontend(launcher,GetCurrentProcessId(),
                launcherGeneration,capability)==ERROR_ACCESS_DENIED);
            CloseHandle(capability);capability=CreateEventW(NULL,TRUE,FALSE,NULL);
            CHECK(capability && !OpenNtBaseServiceConnect(service,initial_process.hProcess,&root,&root_generation));
            CHECK(root_generation!=old_generation);
            CHECK(!OpenNtBaseServiceRegisterFrontendRoot(root,initial_process.dwProcessId,root_generation,capability));
            {DWORD members[2]={initial_process.dwProcessId,GetCurrentProcessId()};
                CHECK(!OpenNtBaseServiceReportConsoleMembers(root,initial_process.dwProcessId,
                    root_generation,2,members));}
            CHECK(OpenNtBaseServiceRegisterNativeBackend(worker,child.dwProcessId,workerGeneration,
                capability)==ERROR_PIPE_NOT_CONNECTED);
            {
                OPENNT_BASE_WORKER_INFO *tree=NULL;
                uint32_t count=0;uint64_t epoch=0;
                CHECK(!OpenNtBaseServiceSnapshotCopy(service,&epoch,&tree,&count) && count==4);
                CHECK(tree[0].key.generation==root_generation && tree[0].depth==0);
                CHECK(tree[1].key.generation==old_generation && tree[1].display_state==MANAGEMENT_MISSING);
                CHECK(tree[2].key.generation==workerGeneration && tree[2].parent.generation==old_generation);
                CHECK(tree[3].key.category==MANAGEMENT_NATIVE_TASK &&
                    tree[3].process_id==laterChild.dwProcessId && !tree[3].actions);
                HeapFree(GetProcessHeap(),0,tree);
            }
            CHECK(OpenNtBaseServiceRequestFrontend(launcher,GetCurrentProcessId(),
                launcherGeneration,capability)==ERROR_ACCESS_DENIED);
            CHECK(OpenNtBaseServiceAttachFrontendRequestInstance(root,initial_process.dwProcessId,old_generation,&root->frontend.key,
                request,client,ready)==ERROR_ACCESS_DENIED);
            {BYTE actual[4];DWORD count=0,caller_generation=0,command_request=0;
                HANDLE sender=NULL,execution=NULL,io_capability=NULL;
                CHECK(OpenNtBaseServiceGetNextNativeCommand(worker,child.dwProcessId,workerGeneration,
                    sizeof(actual),actual,&count,&sender,&execution,&io_capability,
                    &command_request,&caller_generation)==ERROR_CANCELLED);
                CHECK(!count && !sender && !execution && !io_capability &&
                    !command_request && !caller_generation);}
            CHECK(!OpenNtBaseServiceDisconnect(root));root=NULL;
            CloseHandle(shutdown);shutdown=NULL;
            CHECK(SetEvent(participant_release));
            CHECK(WaitForSingleObject(laterChild.hProcess,5000)==WAIT_OBJECT_0);
            /* No Job observer is admitted: exit does not complete an invented
             * Win32Record or change the already READY resident worker. */
            CHECK(!snapshot_worker(service,&managementEpoch,&workerInfo,&workerInfoCount));
            CHECK(workerInfoCount==1 && workerInfo.state && !workerInfo.stack_depth &&
                !workerInfo.task);
            CloseHandle(laterChild.hThread);CloseHandle(laterChild.hProcess);
            CloseHandle(participant_release);participant_release=NULL;
            CloseHandle(client);CloseHandle(server);CloseHandle(ready);CloseHandle(foreign);CloseHandle(capability);
            /* The full management-close acknowledgement is exercised by a
             * real worker-base client; this registry fixture only verifies
             * native admission and root binding. */
            CHECK(TerminateProcess(child.hProcess,ERROR_CANCELLED));
            CHECK(!DOSHead && !BaseSrvFindSharedWowBySequence(wowGeneration));
        }
        CHECK(!OpenNtBaseServiceDisconnect(launcher));launcher=NULL;
        CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        CHECK(!OpenNtBaseServiceDisconnect(worker));worker=NULL;
        CHECK(!initial_root);
        {DWORD deadline=GetTickCount()+5000;
            while(!OpenNtBaseServiceIsEmpty(service) && (LONG)(deadline-GetTickCount())>0)Sleep(10);}
        CHECK(!snapshot_worker(service,&managementEpoch,&workerInfo,&workerInfoCount));
        CHECK(!workerInfoCount && !DOSHead && !BaseSrvFindSharedWowBySequence(wowGeneration) && OpenNtBaseServiceIsEmpty(service));
        {
            OPENNT_BASE_WORKER_INFO *tree=NULL;uint32_t count=0;uint64_t epoch=0;
            CHECK(!OpenNtBaseServiceSnapshotCopy(service,&epoch,&tree,&count) && !count && !tree);
        }
        CHECK(OpenNtBaseServiceStop(service));
        CHECK(TerminateProcess(initial_process.hProcess,0));
        CloseHandle(initial_process.hThread);CloseHandle(initial_process.hProcess);
        CloseHandle(initial_capability);
        CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
        puts("PASS independent native worker: reservation/authentication, same-root copied command and negative capabilities, no guest record, broker root-loss retirement, actual process rundown");
        return 0;
    }
    if(argc==2 && !strcmp(argv[1],"--native-backend")) {
        HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL);
        CHECK(capability);
        CHECK(GetModuleFileNameA(NULL,command,MAX_PATH));
        {char executable[MAX_PATH];strcpy_s(executable,MAX_PATH,command);
            sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",executable);}
        CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&startup,&child));
        CloseHandle(child.hThread);
        CHECK(!OpenNtBaseServiceConnect(service,self,&launcher,&launcherGeneration));
        CHECK(!OpenNtBaseServiceConnect(service,child.hProcess,&worker,&workerGeneration));
        CHECK(!OpenNtBaseServiceRegisterFrontendRoot(launcher,GetCurrentProcessId(),launcherGeneration,capability));
        /* A live process plus an authenticated frontend is not a worker
         * reservation.  Native backend registration is exclusive to the
         * process that claimed a prepared native reservation; the complete
         * reserved registration/rebind path is exercised by --native-worker. */
        CHECK(OpenNtBaseServiceRegisterNativeBackend(worker,child.dwProcessId,workerGeneration,
            capability)==ERROR_INVALID_STATE);
        CHECK(!snapshot_worker(service,&managementEpoch,&workerInfo,&workerInfoCount));
        CHECK(!workerInfoCount);
        CHECK(!OpenNtBaseServiceDisconnect(worker));worker=NULL;
        CHECK(!OpenNtBaseServiceDisconnect(launcher));launcher=NULL;
        CHECK(OpenNtBaseServiceIsEmpty(service) && OpenNtBaseServiceStop(service));
        CHECK(TerminateProcess(child.hProcess,0));
        CloseHandle(child.hProcess);CloseHandle(self);
        CloseHandle(capability);
        puts("PASS native backend registry: rejects unreserved backend registration");
        return 0;
    }
    if (argc==2 && !strcmp(argv[1],"--native-command")) {
        HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL),wrong=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE sender=NULL,execution=NULL,expected=NULL,io=NULL;
        DWORD request=0,transferred=0;
        BYTE payload[3]={'N','T','C'},actual[4]={0};
        BOOL (WINAPI *compare)(HANDLE,HANDLE)=(BOOL (WINAPI *)(HANDLE,HANDLE))
            GetProcAddress(GetModuleHandleW(L"kernelbase.dll"),"CompareObjectHandles");
        CHECK(capability && wrong && compare);
        CloseHandle(self);
        self=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_DUP_HANDLE|SYNCHRONIZE,FALSE,GetCurrentProcessId());
        CHECK(self && GetModuleFileNameA(NULL,command,MAX_PATH));
        { char executable[MAX_PATH];strcpy_s(executable,MAX_PATH,command);
          sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",executable); }
        CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&startup,&child));
        CloseHandle(child.hThread);
        CHECK(!OpenNtBaseServiceConnect(service,self,&launcher,&launcherGeneration));
        CHECK(!OpenNtBaseServiceConnect(service,child.hProcess,&later,&laterGeneration));
        CHECK(!OpenNtBaseServiceRegisterFrontendRoot(later,child.dwProcessId,laterGeneration,capability));
        {DWORD members[2]={child.dwProcessId,GetCurrentProcessId()};
            HANDLE retained=NULL;DWORD generation=0;
            CHECK(!OpenNtBaseServiceReportConsoleMembers(later,child.dwProcessId,
                laterGeneration,2,members));
            CHECK(!OpenNtBaseServiceRetainFrontendRoot(launcher,GetCurrentProcessId(),
                launcherGeneration,capability,&retained,&generation));
            CHECK(generation==laterGeneration);CloseHandle(retained);}
        CHECK(!OpenNtBaseServiceCreateNativeReservation(launcher,GetCurrentProcessId(),launcherGeneration,
            TEST_NATIVE_CUI_TYPE,&reservation));
        CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,NULL,NULL,&startup,&laterChild));
        CHECK(!OpenNtBaseServicePrepareWorker(launcher,GetCurrentProcessId(),launcherGeneration,reservation,laterChild.hProcess));
        CHECK(!OpenNtBaseServiceConnect(service,laterChild.hProcess,&worker,&workerGeneration));
        /* The copied command seam does not invent an I/O association. Admit
         * the same broker-owned route as production before taking a command;
         * admission alone still must not wake the presentation endpoint. */
        CHECK(!OpenNtBaseServiceRequestFrontend(launcher,GetCurrentProcessId(),
            launcherGeneration,capability));
        CHECK(queue_native_fixture(launcher,GetCurrentProcessId(),launcherGeneration+1,
            capability,native_payload)==ERROR_ACCESS_DENIED);
        CHECK(queue_native_fixture(launcher,GetCurrentProcessId(),launcherGeneration,
            wrong,native_payload)==ERROR_ACCESS_DENIED);
        CHECK(queue_native_fixture(launcher,GetCurrentProcessId(),launcherGeneration,
            capability,NULL)==ERROR_INVALID_PARAMETER);
        CHECK(fixture_queue_native_command(launcher,GetCurrentProcessId(),launcherGeneration,
            capability,NATIVE_LAUNCH_MAX_BYTES+1,native_payload)==ERROR_INVALID_PARAMETER);
        /* Delivery carries the admitted worker origin, not a launcher-local
         * root/Console locator. Both authentic references must alias. */
        CHECK(!OpenNtBaseServiceAcquireConsoleContext(worker,laterChild.dwProcessId,workerGeneration,
            capability,&expected));
        CHECK(!queue_native_fixture(launcher,GetCurrentProcessId(),launcherGeneration,
            capability,payload));
        ZeroMemory(payload,sizeof(payload)); /* Queue owns a copy, not this storage. */
        CHECK(queue_native_fixture(launcher,GetCurrentProcessId(),launcherGeneration,
            capability,native_payload)==ERROR_BUSY);
        CHECK(take_native_fixture(launcher,GetCurrentProcessId(),launcherGeneration,
            sizeof(actual),actual,&transferred,&sender,&execution,&io)==ERROR_ACCESS_DENIED && !transferred && !sender && !execution);
        CHECK(OpenNtBaseServiceFrontendRequestInstance(later,child.dwProcessId,laterGeneration,&later->frontend.key,&request,&sender)==ERROR_NOT_FOUND);
        CHECK(WaitForSingleObject(capability,0)==WAIT_TIMEOUT); /* Execution does not wake presentation. */
        CHECK(take_native_fixture(worker,laterChild.dwProcessId,workerGeneration,
            2,actual,&transferred,&sender,&execution,&io)==ERROR_INSUFFICIENT_BUFFER);
        CHECK(!transferred && !sender && !execution && !io && !test_native_request);
        CHECK(!take_native_fixture(worker,laterChild.dwProcessId,workerGeneration,
            sizeof(actual),actual,&transferred,&sender,&execution,&io));
        CHECK(transferred==3 && !memcmp(actual,native_payload,3));
        CHECK(GetProcessId(sender)==GetCurrentProcessId() && compare(execution,expected) && compare(io,capability));
        CHECK(!SetEvent(execution) && GetLastError()==ERROR_ACCESS_DENIED);
        CHECK(!OpenNtBaseServiceDisconnect(launcher));launcher=NULL;
        /* Delivered bytes/capabilities survive sender rundown; they do not
         * depend on a transport owned by the short-lived launcher. */
        CHECK(!memcmp(actual,native_payload,3) && GetProcessId(sender)==GetCurrentProcessId());
        CHECK(compare(execution,expected) && compare(io,capability));
        CloseHandle(sender);CloseHandle(execution);CloseHandle(io);
        CHECK(!complete_test_request(worker,laterChild.dwProcessId,workerGeneration));
        CHECK(take_native_fixture(worker,laterChild.dwProcessId,workerGeneration,
            sizeof(actual),actual,&transferred,&sender,&execution,&io)==ERROR_NOT_FOUND && !transferred && !sender && !execution);
        CHECK(WaitForSingleObject(capability,0)==WAIT_TIMEOUT);
        CHECK(!OpenNtBaseServiceConnect(service,self,&launcher,&launcherGeneration));
        {
            HANDLE retained=NULL;DWORD generation=0;
            CHECK(!OpenNtBaseServiceRetainFrontendRoot(launcher,GetCurrentProcessId(),
                launcherGeneration,capability,&retained,&generation));
            CHECK(generation==laterGeneration);CloseHandle(retained);
        }
        {HANDLE selected=NULL;CHECK(!OpenNtBaseServiceStartNativeWorker(launcher,GetCurrentProcessId(),launcherGeneration,TEST_NATIVE_CUI_TYPE,&selected));
         CHECK(GetProcessId(selected)==laterChild.dwProcessId);CloseHandle(selected);}
        CHECK(!queue_native_fixture(launcher,GetCurrentProcessId(),launcherGeneration,capability,native_payload));
        CHECK(!OpenNtBaseServiceDisconnect(launcher));launcher=NULL;
        CHECK(take_native_fixture(worker,laterChild.dwProcessId,workerGeneration,
            sizeof(actual),actual,&transferred,&sender,&execution,&io)==ERROR_NOT_FOUND);
        CHECK(!transferred && !sender && !execution && !io && !test_native_request);
        CHECK(!OpenNtBaseServiceConnect(service,self,&launcher,&launcherGeneration));
        {
            HANDLE retained=NULL;DWORD generation=0;
            CHECK(!OpenNtBaseServiceRetainFrontendRoot(launcher,GetCurrentProcessId(),
                launcherGeneration,capability,&retained,&generation));
            CHECK(generation==laterGeneration);CloseHandle(retained);
        }
        {HANDLE selected=NULL;CHECK(!OpenNtBaseServiceStartNativeWorker(launcher,GetCurrentProcessId(),launcherGeneration,TEST_NATIVE_CUI_TYPE,&selected));
         CHECK(GetProcessId(selected)==laterChild.dwProcessId);CloseHandle(selected);}
        CHECK(!queue_native_fixture(launcher,GetCurrentProcessId(),launcherGeneration,capability,native_payload));
        CHECK(!OpenNtBaseServiceDisconnect(later));later=NULL;
        CHECK(take_native_fixture(worker,laterChild.dwProcessId,workerGeneration,
            sizeof(actual),actual,&transferred,&sender,&execution,&io)==ERROR_NOT_FOUND);
        CHECK(!transferred && !sender && !execution && !io && !test_native_request);
        CHECK(queue_native_fixture(launcher,GetCurrentProcessId(),launcherGeneration,
            capability,native_payload)==ERROR_ACCESS_DENIED);
        CHECK(!OpenNtBaseServiceDisconnect(launcher));
        CHECK(!OpenNtBaseServiceDisconnect(worker));
        CHECK(!OpenNtBaseServiceIsEmpty(service)); /* RPC loss does not kill the worker. */
        CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
        CHECK(TerminateProcess(child.hProcess,0) && WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        CHECK(TerminateProcess(laterChild.hProcess,0) && WaitForSingleObject(laterChild.hProcess,5000)==WAIT_OBJECT_0);
        {DWORD deadline=GetTickCount()+5000;
            while(!OpenNtBaseServiceIsEmpty(service) && (LONG)(deadline-GetTickCount())>0)Sleep(10);}
        CHECK(OpenNtBaseServiceIsEmpty(service) && OpenNtBaseServiceStop(service));
        CloseHandle(laterChild.hProcess);CloseHandle(laterChild.hThread);
        CloseHandle(child.hProcess);CloseHandle(self);CloseHandle(capability);CloseHandle(wrong);CloseHandle(expected);
        puts("PASS native copied command: authenticated worker/root/sender, capacity/copy ownership, one pending command, no presentation wake, delivered/undelivered rundown");
        return 0;
    }
    if (argc==2 && !strcmp(argv[1],"--frontend-root")) {
        HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL),restricted=NULL;
        HANDLE different=CreateEventW(NULL,TRUE,FALSE,NULL),automatic=CreateEventW(NULL,FALSE,FALSE,NULL);
        HANDLE named,root=NULL,execution=NULL,execution_again=NULL;
        BOOL (WINAPI *compare)(HANDLE,HANDLE)=(BOOL (WINAPI *)(HANDLE,HANDLE))
            GetProcAddress(GetModuleHandleW(L"kernelbase.dll"),"CompareObjectHandles");
        DWORD rootGeneration=0,flags=0;
        char name[96];
        CHECK(capability && different && automatic && compare);
        sprintf_s(name,96,"Local\\ntvdm-frontend-fixture-%lu",GetCurrentProcessId());
        named=CreateEventA(NULL,TRUE,FALSE,name);CHECK(named);
        CHECK(DuplicateHandle(GetCurrentProcess(),capability,GetCurrentProcess(),
            &restricted,SYNCHRONIZE,FALSE,0));
        CHECK(GetModuleFileNameA(NULL,command,MAX_PATH));
        { char executable[MAX_PATH];strcpy_s(executable,MAX_PATH,command);
          sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",executable); }
        CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&startup,&child));
        CloseHandle(child.hThread);child.hThread=NULL;
        CHECK(OpenNtBaseServiceConnect(service,self,&launcher,&launcherGeneration)==ERROR_SUCCESS);
        CHECK(OpenNtBaseServiceConnect(service,child.hProcess,&later,&laterGeneration)==ERROR_SUCCESS);
        CHECK(OpenNtBaseServiceRegisterFrontendRoot(launcher,GetCurrentProcessId(),
            launcherGeneration+1,capability)==ERROR_ACCESS_DENIED);
        CHECK(OpenNtBaseServiceRegisterFrontendRoot(launcher,GetCurrentProcessId(),
            launcherGeneration,self)==ERROR_INVALID_PARAMETER);
        CHECK(OpenNtBaseServiceRegisterFrontendRoot(launcher,GetCurrentProcessId(),
            launcherGeneration,automatic)==ERROR_INVALID_PARAMETER);
        CHECK(OpenNtBaseServiceRegisterFrontendRoot(launcher,GetCurrentProcessId(),
            launcherGeneration,named)==ERROR_INVALID_PARAMETER);
        CHECK(OpenNtBaseServiceRegisterFrontendRoot(launcher,GetCurrentProcessId(),
            launcherGeneration,capability)==ERROR_SUCCESS);
        CHECK(OpenNtBaseServiceRegisterFrontendRoot(launcher,GetCurrentProcessId(),
            launcherGeneration,capability)==ERROR_ALREADY_EXISTS);
        CHECK(OpenNtBaseServiceRegisterFrontendRoot(later,child.dwProcessId,
            laterGeneration,capability)==ERROR_ALREADY_EXISTS);
        CHECK(OpenNtBaseServiceAcquireConsoleContext(launcher,GetCurrentProcessId(),
            launcherGeneration+1,restricted,&execution)==ERROR_ACCESS_DENIED && !execution);
        CHECK(OpenNtBaseServiceAcquireConsoleContext(launcher,GetCurrentProcessId(),
            launcherGeneration,different,&execution)==ERROR_ACCESS_DENIED && !execution);
        CHECK(OpenNtBaseServiceAcquireConsoleContext(launcher,GetCurrentProcessId(),
            launcherGeneration,restricted,&execution)==ERROR_SUCCESS && execution);
        CHECK(GetHandleInformation(execution,&flags) && !(flags&HANDLE_FLAG_INHERIT));
        CHECK(!SetEvent(execution) && GetLastError()==ERROR_ACCESS_DENIED);
        /* A frontend event is not execution authority; only the distinct
         * server-issued object can bind the pre-admission Console context. */
        CHECK(OpenNtBaseServiceBindConsoleContext(later,child.dwProcessId,laterGeneration,
            restricted)==ERROR_ACCESS_DENIED);
        CHECK(OpenNtBaseServiceBindConsoleContext(later,child.dwProcessId,laterGeneration+1,
            execution)==ERROR_ACCESS_DENIED);
        CHECK(OpenNtBaseServiceBindConsoleContext(later,child.dwProcessId,laterGeneration,
            execution)==ERROR_SUCCESS);
        CHECK(OpenNtBaseServiceBindConsoleContext(later,child.dwProcessId,laterGeneration,
            execution)==ERROR_SUCCESS);
        CHECK(OpenNtBaseServiceAcquireConsoleContext(later,child.dwProcessId,laterGeneration,
            restricted,&execution_again)==ERROR_SUCCESS && execution_again);
        CHECK(compare(execution,execution_again) && !compare(execution,restricted));
        /* The helper/request connection is not the association owner. */
        CHECK(OpenNtBaseServiceDisconnect(later)==ERROR_SUCCESS);later=NULL;
        CHECK(OpenNtBaseServiceConnect(service,child.hProcess,&later,&laterGeneration)==ERROR_SUCCESS);
        CHECK(OpenNtBaseServiceBindConsoleContext(later,child.dwProcessId,laterGeneration,
            execution_again)==ERROR_SUCCESS);
        CHECK(OpenNtBaseServiceRetainFrontendRoot(later,child.dwProcessId,laterGeneration+1,
            restricted,&root,&rootGeneration)==ERROR_ACCESS_DENIED && !root && !rootGeneration);
        CHECK(OpenNtBaseServiceRetainFrontendRoot(later,child.dwProcessId,laterGeneration,
            different,&root,&rootGeneration)==ERROR_ACCESS_DENIED && !root && !rootGeneration);
        CHECK(OpenNtBaseServiceRetainFrontendRoot(later,child.dwProcessId,laterGeneration,
            restricted,&root,&rootGeneration)==ERROR_SUCCESS);
        CHECK(GetProcessId(root)==GetCurrentProcessId() && rootGeneration==launcherGeneration);
        CHECK(GetHandleInformation(root,&flags) && !(flags&HANDLE_FLAG_INHERIT));
        CloseHandle(root);root=NULL;
        /* Retirement is an admission barrier even while the owner is alive.
         * A previously issued execution capability cannot bypass that barrier. */
        {
            OPENNT_BASE_WORKER_INFO *tree=NULL;uint32_t count=0,index;uint64_t epoch=0;
            OPENNT_BASE_MANAGEMENT_KEY key={0};
            CHECK(!OpenNtBaseServiceSnapshotCopy(service,&epoch,&tree,&count));
            for(index=0;index<count;++index)
                if(tree[index].key.category==MANAGEMENT_FRONTEND && tree[index].key.generation==launcherGeneration)key=tree[index].key;
            HeapFree(GetProcessHeap(),0,tree);
            CHECK(key.generation && !OpenNtBaseServiceCloseManagementNode(service,&key));
        }
        CHECK(WaitForSingleObject(self,0)==WAIT_TIMEOUT);
        CHECK(OpenNtBaseServiceBindConsoleContext(later,child.dwProcessId,laterGeneration,
            execution_again)==ERROR_PIPE_NOT_CONNECTED);
        CHECK(OpenNtBaseServiceDisconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
        CHECK(OpenNtBaseServiceBindConsoleContext(later,child.dwProcessId,laterGeneration,
            execution)==ERROR_ACCESS_DENIED);
        CHECK(OpenNtBaseServiceRetainFrontendRoot(later,child.dwProcessId,laterGeneration,
            restricted,&root,&rootGeneration)==ERROR_ACCESS_DENIED && !root && !rootGeneration);
        CHECK(OpenNtBaseServiceConnect(service,self,&launcher,&launcherGeneration)==ERROR_SUCCESS);
        CHECK(OpenNtBaseServiceRegisterFrontendRoot(later,child.dwProcessId,
            laterGeneration,different)==ERROR_SUCCESS);
        CloseHandle(execution_again);execution_again=NULL;
        CHECK(OpenNtBaseServiceAcquireConsoleContext(later,child.dwProcessId,laterGeneration,
            different,&execution_again)==ERROR_SUCCESS && execution_again);
        CHECK(TerminateProcess(child.hProcess,23));
        CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        CHECK(OpenNtBaseServiceBindConsoleContext(launcher,GetCurrentProcessId(),launcherGeneration,
            execution_again)==ERROR_PIPE_NOT_CONNECTED);
        CHECK(OpenNtBaseServiceRetainFrontendRoot(launcher,GetCurrentProcessId(),launcherGeneration,
            different,&root,&rootGeneration)==ERROR_PIPE_NOT_CONNECTED && !root && !rootGeneration);
        CHECK(OpenNtBaseServiceDisconnect(later)==ERROR_SUCCESS);
        CHECK(OpenNtBaseServiceDisconnect(launcher)==ERROR_SUCCESS);
        CHECK(OpenNtBaseServiceIsEmpty(service));
        CHECK(OpenNtBaseServiceStop(service));
        CloseHandle(child.hProcess);CloseHandle(self);
        CloseHandle(capability);CloseHandle(restricted);CloseHandle(different);
        CloseHandle(automatic);CloseHandle(named);
        CloseHandle(execution);CloseHandle(execution_again);
        puts("PASS frontend/execution contexts: distinct object authority, type, generation, helper rundown, root rundown/death");
        return 0;
    }
    /* Repeating after rundown proves the failed-start record is not reused. */
    CHECK(detached_reservation(service,self,BINARY_TYPE_DOS)==0);
    CHECK(detached_reservation(service,self,BINARY_TYPE_DOS)==0);
    CHECK(detached_reservation(service,self,BINARY_TYPE_SEPWOW)==0);
    CHECK(OpenNtBaseServiceConnect(service,self,&launcher,&launcherGeneration)==ERROR_SUCCESS);
    CHECK(!OpenNtBaseServiceIsEmpty(service));
    {
        HANDLE peer=(HANDLE)1;
        CHECK(OpenNtBaseServiceRetainCommandWorker(launcher,GetCurrentProcessId(),
            launcherGeneration+1,&peer)==ERROR_ACCESS_DENIED && peer==NULL);
        CHECK(OpenNtBaseServiceRetainCommandWorker(launcher,GetCurrentProcessId(),
            launcherGeneration,&peer)==ERROR_NOT_READY && peer==NULL);
    }
    /* Standard streams cross the standalone service as receipts.  Keep the
     * opposite pipe ends in this fixture so that the first worker delivery
     * can prove it got usable stream attachments rather than local HANDLE
     * numbers from the broker record. */
    CHECK(CreatePipe(&stdinRead,&stdinWrite,NULL,0));
    CHECK(CreatePipe(&stdoutRead,&stdoutWrite,NULL,0));
    CHECK(OpenNtBaseServiceAttachStream(launcher,GetCurrentProcessId(),launcherGeneration,
        BROKER_VDM_STDIN,stdinRead,&stdinReceipt)==ERROR_SUCCESS && stdinReceipt);
    CHECK(OpenNtBaseServiceAttachStream(launcher,GetCurrentProcessId(),launcherGeneration,
        BROKER_VDM_STDOUT,stdoutWrite,&stdoutReceipt)==ERROR_SUCCESS && stdoutReceipt);
    check.u.CheckVDM.CmdLine=cmd;check.u.CheckVDM.CmdLen=sizeof(cmd);
    check.u.CheckVDM.AppName=app;check.u.CheckVDM.AppLen=sizeof(app);
    check.u.CheckVDM.CurDirectory=directory;check.u.CheckVDM.CurDirectoryLen=sizeof(directory);
    check.u.CheckVDM.Env=environment;check.u.CheckVDM.EnvLen=sizeof(environment);
    check.u.CheckVDM.BinaryType=BINARY_TYPE_DOS;check.u.CheckVDM.CodePage=437;
    check.u.CheckVDM.CurDrive=2;check.u.CheckVDM.ConsoleHandle=OPENNT_BASE_CONSOLE_EXISTING;
    check.u.CheckVDM.StdIn=(HANDLE)(ULONG_PTR)stdinReceipt;
    check.u.CheckVDM.StdOut=(HANDLE)(ULONG_PTR)stdoutReceipt;
    check.u.CheckVDM.StdErr=(HANDLE)(ULONG_PTR)stdoutReceipt;
    CHECK(OpenNtBaseEncodeCheckCommand(&check,1,launcherGeneration,NULL,0,&wireBytes));
    wire=malloc(wireBytes);CHECK(wire && OpenNtBaseEncodeCheckCommand(&check,1,launcherGeneration,wire,wireBytes,&wireBytes));
    CHECK(OpenNtBaseServiceCheck(launcher,GetCurrentProcessId(),launcherGeneration,wire,wireBytes,NULL,0,&answerBytes,&parentEvent,&parentReceipt)==ERROR_INSUFFICIENT_BUFFER && answerBytes);
    answer=malloc(answerBytes);CHECK(answer && OpenNtBaseServiceCheck(launcher,GetCurrentProcessId(),launcherGeneration,wire,wireBytes,answer,answerBytes,&answerBytes,&parentEvent,&parentReceipt)==ERROR_SUCCESS);
    CHECK(OpenNtBaseApplyCheckReply(answer,answerBytes,launcherGeneration,1,&reply));
    CHECK(reply.ReturnValue==STATUS_SUCCESS && !reply.u.CheckVDM.iTask && reply.u.CheckVDM.VDMState==VDM_NOT_PRESENT);
    task=reply.u.CheckVDM.iTask;
    update.u.UpdateVDMEntry.EntryIndex=UPDATE_VDM_PROCESS_HANDLE;
    update.u.UpdateVDMEntry.BinaryType=BINARY_TYPE_DOS;
    update.u.UpdateVDMEntry.iTask=task;
    CHECK(OpenNtBaseEncodeUpdateCommand(
        &update,2,launcherGeneration,updateWire,sizeof(updateWire),&updateWireBytes));
    CHECK(OpenNtBaseServiceUpdate(launcher,GetCurrentProcessId(),launcherGeneration,
        updateWire,updateWireBytes,NULL,0,&updateAnswerBytes,&parentEvent,&parentReceipt)==ERROR_INSUFFICIENT_BUFFER && updateAnswerBytes);
    updateAnswer=malloc(updateAnswerBytes);CHECK(updateAnswer);
    /* Registration must fail without a reservation and export no parent wait. */
    CHECK(OpenNtBaseServiceUpdate(launcher,GetCurrentProcessId(),launcherGeneration,
        updateWire,updateWireBytes,updateAnswer,updateAnswerBytes,&updateAnswerBytes,
        &parentEvent,&parentReceipt)==ERROR_INVALID_PARAMETER);
    CHECK(!parentEvent && !parentReceipt);
    CHECK(OpenNtBaseServiceCreateReservation(launcher,GetCurrentProcessId(),launcherGeneration,
        task,&reservation)==ERROR_SUCCESS);
    CHECK(GetModuleFileNameA(NULL,command,MAX_PATH));
    strcat_s(command,sizeof(command)," --reservation-child");
    CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED,NULL,NULL,&startup,&child));
    CHECK(OpenNtBaseServicePrepareWorker(launcher,GetCurrentProcessId(),launcherGeneration,
        reservation,child.hProcess)==ERROR_SUCCESS);
    /* Match the original launcher ordering: Check publishes the record,
     * Update records its VDM process, then the worker connects and acquires.
     * This gives ExitVDM a real original ConsoleRecord and paired waits to
     * complete, rather than unit-testing a synthetic completion flag. */
    CHECK(OpenNtBaseServiceUpdate(
        launcher,GetCurrentProcessId(),launcherGeneration,updateWire,updateWireBytes,
        updateAnswer,updateAnswerBytes,&updateAnswerBytes,&parentEvent,&parentReceipt)==ERROR_SUCCESS);
    CHECK(parentEvent!=NULL && parentReceipt!=0);
    /* Update has consumed the launcher's source receipts.  Subsequent
     * independent Check calls must not replay those revoked source tokens. */
    check.u.CheckVDM.StdIn=NULL;
    check.u.CheckVDM.StdOut=NULL;
    check.u.CheckVDM.StdErr=NULL;
    if(argc==2 && !strcmp(argv[1],"--management-late-worker-close")) {
        HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL),close=NULL,shutdown=NULL;
        OPENNT_BASE_WORKER_INFO *tree=NULL;
        OPENNT_BASE_MANAGEMENT_KEY key={0};
        uint64_t epoch=0;
        uint32_t count=0,index;
        CHECK(capability);
        CHECK(!OpenNtBaseServiceRegisterFrontendRoot(launcher,GetCurrentProcessId(),
            launcherGeneration,capability));
        CHECK(!OpenNtBaseServiceRequestFrontend(launcher,GetCurrentProcessId(),
            launcherGeneration,capability));
        CHECK(!OpenNtBaseServiceSnapshotCopy(service,&epoch,&tree,&count));
        for(index=0;index<count;++index)
            if(tree[index].key.category==MANAGEMENT_FRONTEND)key=tree[index].key;
        CHECK(key.category==MANAGEMENT_FRONTEND);
        CHECK(!OpenNtBaseServiceCloseManagementNode(service,&key));
        /* Actual reservation claim after close acceptance, before quiescence. */
        CHECK(!OpenNtBaseServiceConnect(service,child.hProcess,&worker,&workerGeneration));
        CHECK(!fixture_connection_control(TRUE,worker,child.dwProcessId,workerGeneration,&close));
        CHECK(!fixture_connection_control(FALSE,worker,child.dwProcessId,workerGeneration,&shutdown));
        CHECK(WaitForSingleObject(close,0)==WAIT_TIMEOUT);
        CHECK(!OpenNtBaseServiceTerminateWorker(service,child.dwProcessId));
        CHECK(WaitForSingleObject(shutdown,0)==WAIT_TIMEOUT);
        /* The instruction has not fired yet, but the close decision already
         * forbids publishing another original task into this worker. */
        check.u.CheckVDM.ConsoleHandle=worker->console;
        CHECK(OpenNtBaseEncodeCheckCommand(&check,1,launcherGeneration,wire,wireBytes,&wireBytes));
        CHECK(OpenNtBaseServiceCheck(launcher,GetCurrentProcessId(),launcherGeneration,
            wire,wireBytes,answer,answerBytes,&answerBytes,&parentEvent,&parentReceipt)==ERROR_NOT_READY);
        CHECK(!OpenNtBaseServiceFrontendCloseQuiesced(launcher,GetCurrentProcessId(),launcherGeneration));
        CHECK(!OpenNtBaseServiceReconcileFrontends(service));
        CHECK(WaitForSingleObject(close,0)==WAIT_OBJECT_0);
        CHECK(WaitForSingleObject(shutdown,0)==WAIT_TIMEOUT);
        CHECK(TerminateProcess(child.hProcess,ERROR_CANCELLED));
        CHECK(WaitForSingleObject(child.hProcess,10000)==WAIT_OBJECT_0);
        CHECK(!OpenNtBaseServiceDisconnect(worker));
        CHECK(!OpenNtBaseServiceDisconnect(launcher));
        /* Process signalling precedes its registered service wait callback.
         * Stop requires that watch to retire; process exit alone is not it. */
        {
            ULONGLONG deadline=GetTickCount64()+10000;
            while(!OpenNtBaseServiceIsEmpty(service)) {
                ULONGLONG now=GetTickCount64();
                CHECK(now<deadline);
                (void)WaitForSingleObject(service->frontend_lifetime_changed,(DWORD)(deadline-now));
            }
        }
        CHECK(OpenNtBaseServiceStop(service));
        CloseHandle(close);CloseHandle(shutdown);CloseHandle(capability);
        CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
        CloseHandle(stdinRead);CloseHandle(stdinWrite);CloseHandle(stdoutRead);CloseHandle(stdoutWrite);
        HeapFree(GetProcessHeap(),0,tree);
        free(updateAnswer);free(answer);free(wire);
        puts("PASS late reservation claim joins Console-close quiescence barrier");
        return 0;
    }
    if (argc==2 && (!strcmp(argv[1],"--frontend-unclaimed-stop") ||
        !strcmp(argv[1],"--frontend-unclaimed-reconnect"))) {
        HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL);
        DWORD beforeStop=0,afterStop=0;
        CHECK(capability);
        CHECK(OpenNtBaseServiceRegisterFrontendRoot(launcher,GetCurrentProcessId(),
            launcherGeneration,capability)==ERROR_SUCCESS);
        CHECK(OpenNtBaseServiceRequestFrontend(launcher,GetCurrentProcessId(),
            launcherGeneration,capability)==ERROR_SUCCESS);
        /* Never connect/resume this prepared worker: no process-exit watch
         * exists to collect the cancelled frontend route. Rundown owns only
         * this unclaimed startup, not a running guest task. */
        CHECK(OpenNtBaseServiceDisconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
        CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        CHECK(OpenNtBaseServiceIsEmpty(service));
        CHECK(GetProcessHandleCount(GetCurrentProcess(),&beforeStop));
        if (!strcmp(argv[1],"--frontend-unclaimed-reconnect")) {
            OPENNT_BASE_CONNECTION *next=NULL;
            DWORD nextGeneration=0,afterReconnect=0;
            CHECK(OpenNtBaseServiceConnect(service,self,&next,&nextGeneration)==ERROR_SUCCESS);
            CHECK(OpenNtBaseServiceDisconnect(next)==ERROR_SUCCESS);
            CHECK(GetProcessHandleCount(GetCurrentProcess(),&afterReconnect));
            fprintf(stdout,"unclaimed frontend reconnect: handles before=%lu after=%lu\n",
                beforeStop,afterReconnect);
            CHECK(beforeStop==afterReconnect+1);
            beforeStop=afterReconnect;
        }
        CHECK(OpenNtBaseServiceStop(service));service=NULL;
        CHECK(GetProcessHandleCount(GetCurrentProcess(),&afterStop));
        fprintf(stdout,"unclaimed frontend stop: handles before=%lu after=%lu\n",beforeStop,afterStop);
        CloseHandle(capability);CloseHandle(child.hThread);CloseHandle(child.hProcess);
        CloseHandle(stdinRead);CloseHandle(stdinWrite);CloseHandle(stdoutRead);CloseHandle(stdoutWrite);
        CloseHandle(self);free(updateAnswer);free(answer);free(wire);
        /* Stop always closes the service's frontend_lifetime_changed event.
         * Only the no-reconnect path still owns the cancelled route's worker
         * reference: reconnect already proved release of that extra handle. */
        CHECK(beforeStop==afterStop+(!strcmp(argv[1],"--frontend-unclaimed-stop") ? 2 : 1));
        puts(!strcmp(argv[1],"--frontend-unclaimed-stop") ?
            "PASS: service stop releases the unclaimed cancelled frontend worker handle" :
            "PASS: new admission releases dead cancelled route before service stop");
        return 0;
    }
    CHECK(ResumeThread(child.hThread)!=(DWORD)-1);
    CHECK(OpenNtBaseServiceConnect(service,child.hProcess,&worker,&workerGeneration)==ERROR_SUCCESS);
    {
        HANDLE peer=NULL;
        DWORD flags=0;
        CHECK(OpenNtBaseServiceRetainCommandWorker(launcher,GetCurrentProcessId(),
            launcherGeneration,&peer)==ERROR_SUCCESS);
        CHECK(peer && GetProcessId(peer)==child.dwProcessId);
        CHECK(GetHandleInformation(peer,&flags) && !(flags&HANDLE_FLAG_INHERIT));
        CHECK(!TerminateProcess(peer,99) && GetLastError()==ERROR_ACCESS_DENIED);
        CloseHandle(peer);peer=NULL;
        CHECK(OpenNtBaseServiceRetainCommandWorker(worker,child.dwProcessId,
            workerGeneration,&peer)==ERROR_NOT_READY && peer==NULL);
    }
    CHECK(OpenNtBaseServiceWorkerReservation(worker,&claimed,&task,&console));
    if (argc==2 && (!strcmp(argv[1],"--frontend-delegated") ||
        !strcmp(argv[1],"--frontend-wait-root-loss") ||
        !strcmp(argv[1],"--frontend-wait-request-loss"))) {
        OPENNT_BASE_CONNECTION *rootConnection=NULL;
        PROCESS_INFORMATION rootProcess={0};
        HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL),other=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE pending=NULL,ui=NULL,ready=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE selected=NULL,delivered=NULL,peer=NULL,deliveredReady=NULL;
        DWORD rootGeneration=0,request=0,deliveredGeneration=0,count,usage_pending=99,usage_tasks=99;
        FRONTEND_WAIT_TEST duplicate={0};
        HANDLE duplicateThread=NULL;
        DWORD duplicateWait=WAIT_FAILED;
        char payload;
        CHECK(capability && other && ready);
        CHECK(GetModuleFileNameA(NULL,command,MAX_PATH));
        { char executable[MAX_PATH];strcpy_s(executable,MAX_PATH,command);
          sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",executable); }
        CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&startup,&rootProcess));
        CHECK(OpenNtBaseServiceConnect(service,rootProcess.hProcess,&rootConnection,&rootGeneration)==ERROR_SUCCESS);
        /* Use the actual caller-created-root admission. Console association
         * is established separately by the root's authenticated sample. */
        CHECK(!broker_frontend_admit(launcher,GetCurrentProcessId(),launcherGeneration,
            rootProcess.hProcess,capability,capability,capability,NULL));
        CHECK(!(OpenNtBaseServiceRegisterFrontendRoot)(rootConnection,rootProcess.dwProcessId,
            rootGeneration,capability));
        broker_frontend_clear_admission(launcher);
        {
            DWORD members[3]={rootProcess.dwProcessId,GetCurrentProcessId(),child.dwProcessId};
            CHECK(!OpenNtBaseServiceReportConsoleMembers(rootConnection,rootProcess.dwProcessId,
                rootGeneration,ARRAYSIZE(members),members));
        }
        CHECK(OpenNtBaseServiceFrontendUsage(launcher,GetCurrentProcessId(),launcherGeneration,
            &usage_pending,&usage_tasks)==ERROR_ACCESS_DENIED && usage_pending==99 && usage_tasks==99);
        CHECK(OpenNtBaseServiceFrontendUsage(rootConnection,rootProcess.dwProcessId,rootGeneration+1,
            &usage_pending,&usage_tasks)==ERROR_ACCESS_DENIED);
        CHECK(!OpenNtBaseServiceFrontendUsage(rootConnection,rootProcess.dwProcessId,rootGeneration,
            &usage_pending,&usage_tasks) && !usage_pending && !usage_tasks);
        CHECK(OpenNtBaseServiceFrontendRequestInstance(rootConnection,rootProcess.dwProcessId,
            rootGeneration,&rootConnection->frontend.key,&request,&selected)==ERROR_NOT_FOUND && !request && !selected);
        CHECK(WaitForSingleObject(capability,0)==WAIT_TIMEOUT);
        CHECK(OpenNtBaseServiceRequestFrontend(launcher,GetCurrentProcessId(),
            launcherGeneration,other)==ERROR_ACCESS_DENIED);
        CHECK(OpenNtBaseServiceRequestFrontend(launcher,GetCurrentProcessId(),
            launcherGeneration,capability)==ERROR_SUCCESS);
        CHECK(WaitForSingleObject(capability,0)==WAIT_TIMEOUT);
        CHECK(!OpenNtBaseServiceWorkerIoTransition(worker,child.dwProcessId,
            workerGeneration,WORKER_IO_ACQUIRE));
        CHECK(WaitForSingleObject(capability,0)==WAIT_OBJECT_0);
        CHECK(!OpenNtBaseServiceFrontendUsage(rootConnection,rootProcess.dwProcessId,rootGeneration,
            &usage_pending,&usage_tasks) && usage_pending && usage_tasks==1);
        {DWORD action=~0u;CHECK(!OpenNtBaseServiceRetireWorkerlessFrontend(rootConnection,
            rootProcess.dwProcessId,rootGeneration,&action) && action==OPENNT_FRONTEND_RETIRE_NONE);}
        if (strcmp(argv[1],"--frontend-delegated")) {
            FRONTEND_WAIT_TEST waiting={0};
            HANDLE waitingThread;
            DWORD outcome;
            waiting.connection=worker;waiting.pid=child.dwProcessId;waiting.generation=workerGeneration;
            waitingThread=CreateThread(NULL,0,frontend_wait,&waiting,0,NULL);CHECK(waitingThread);
            CHECK(WaitForSingleObject(waitingThread,100)==WAIT_TIMEOUT);
            if (!strcmp(argv[1],"--frontend-wait-root-loss")) {
                CHECK(OpenNtBaseServiceDisconnect(rootConnection)==ERROR_SUCCESS);rootConnection=NULL;
            } else {
                CHECK(OpenNtBaseServiceDisconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
            }
            outcome=WaitForSingleObject(waitingThread,5000);
            fprintf(stdout,"pending frontend cancellation: wait=%lu error=%lu\n",outcome,waiting.error);
            /* Both kinds of rundown revoke only the I/O route. Cleanup below
             * is a fixture action, never a product worker-termination result. */
            CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
            CHECK(TerminateProcess(child.hProcess,0));
            CHECK(TerminateProcess(rootProcess.hProcess,0));
            CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
            CHECK(WaitForSingleObject(rootProcess.hProcess,5000)==WAIT_OBJECT_0);
            CHECK(WaitForSingleObject(waitingThread,5000)==WAIT_OBJECT_0);
            CHECK(outcome==WAIT_OBJECT_0 && waiting.error==ERROR_PIPE_NOT_CONNECTED &&
                !waiting.pipe && !waiting.frontend && !waiting.ready && !waiting.frontend_generation);
            CloseHandle(waitingThread);
            CHECK(OpenNtBaseServiceDisconnect(worker)==ERROR_SUCCESS);
            if (launcher) CHECK(OpenNtBaseServiceDisconnect(launcher)==ERROR_SUCCESS);
            if (rootConnection) CHECK(OpenNtBaseServiceDisconnect(rootConnection)==ERROR_SUCCESS);
            CloseHandle(rootProcess.hThread);CloseHandle(rootProcess.hProcess);
            CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
            CloseHandle(capability);CloseHandle(other);CloseHandle(ready);
            puts("PASS: pending root/request rundown cancels worker wait without publishing handles");
            return 0;
        }
        CHECK(OpenNtBaseServiceFrontendRequestInstance(rootConnection,rootProcess.dwProcessId,
            rootGeneration,&rootConnection->frontend.key,&request,&selected)==ERROR_SUCCESS);
        CHECK(request==launcherGeneration && GetProcessId(selected)==child.dwProcessId);
        CloseHandle(selected);
        CHECK(frontend_pair(&pending,&ui)==0);
        CHECK(OpenNtBaseServiceAttachFrontendRequestInstance(rootConnection,rootProcess.dwProcessId,
            rootGeneration,&rootConnection->frontend.key,request+1,pending,ready)==ERROR_ACCESS_DENIED);
        CHECK(OpenNtBaseServiceAttachFrontendRequestInstance(rootConnection,rootProcess.dwProcessId,
            rootGeneration,&rootConnection->frontend.key,request,pending,ready)==ERROR_SUCCESS);
        CloseHandle(pending);
        CHECK(OpenNtBaseServiceRequestFrontend(launcher,GetCurrentProcessId(),
            launcherGeneration,capability)==ERROR_ALREADY_EXISTS);
        CHECK(OpenNtBaseServiceFrontendRequestInstance(rootConnection,rootProcess.dwProcessId,
            rootGeneration,&rootConnection->frontend.key,&request,&selected)==ERROR_NOT_FOUND && !request && !selected);
        CHECK(WaitForSingleObject(capability,0)==WAIT_TIMEOUT);
        /* The root owns I/O, independently of the submitting launcher. */
        CHECK(OpenNtBaseServiceTakeFrontend(worker,child.dwProcessId,workerGeneration,
            &delivered,&peer,&deliveredGeneration,&deliveredReady)==ERROR_SUCCESS);
        CHECK(!OpenNtBaseServiceFrontendUsage(rootConnection,rootProcess.dwProcessId,rootGeneration,
            &usage_pending,&usage_tasks) && !usage_pending && usage_tasks==1);
        {DWORD action=~0u;CHECK(!OpenNtBaseServiceRetireWorkerlessFrontend(rootConnection,
            rootProcess.dwProcessId,rootGeneration,&action) && action==OPENNT_FRONTEND_RETIRE_NONE);}
        {
            PCONSOLERECORD source;PDOSRECORD record;ULONG saved;
            for(source=DOSHead;source && source->SequenceNumber!=workerGeneration;source=source->Next){}
            CHECK(source && source->DOSRecord);record=source->DOSRecord;saved=record->VDMState;
            /* State-projection unit test only: not guest execution acceptance.
             * Actual original dispatch/record creation is exercised above. */
            record->VDMState=VDM_READY;
            CHECK(!OpenNtBaseServiceFrontendUsage(rootConnection,rootProcess.dwProcessId,rootGeneration,
                &usage_pending,&usage_tasks) && !usage_pending && !usage_tasks);
            record->VDMState=VDM_HAS_RETURNED_ERROR_CODE;
            CHECK(!OpenNtBaseServiceFrontendUsage(rootConnection,rootProcess.dwProcessId,rootGeneration,
                &usage_pending,&usage_tasks) && !usage_tasks);
            record->VDMState=VDM_BUSY;
            CHECK(!OpenNtBaseServiceFrontendUsage(rootConnection,rootProcess.dwProcessId,rootGeneration,
                &usage_pending,&usage_tasks) && usage_tasks==1);
            record->VDMState=saved;
        }
        CHECK(GetProcessId(peer)==rootProcess.dwProcessId && deliveredGeneration==rootGeneration);
        CHECK(WriteFile(ui,"R",1,&count,NULL) && count==1);
        CHECK(ReadFile(delivered,&payload,1,&count,NULL) && count==1 && payload=='R');
        CloseHandle(delivered);CloseHandle(peer);CloseHandle(deliveredReady);CloseHandle(ui);
        /* Delivery is one-shot. A second wait has no future capability to
         * await and must return the same terminal status as TakeFrontend. */
        duplicate.connection=worker;duplicate.pid=child.dwProcessId;duplicate.generation=workerGeneration;
        duplicateThread=CreateThread(NULL,0,frontend_wait,&duplicate,0,NULL);CHECK(duplicateThread);
        duplicateWait=WaitForSingleObject(duplicateThread,1000);
        fprintf(stdout,"duplicate frontend wait: wait=%lu error=%lu\n",duplicateWait,duplicate.error);
        CHECK(OpenNtBaseServiceDisconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
        CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
        CHECK(WaitForSingleObject(rootProcess.hProcess,0)==WAIT_TIMEOUT);
        CHECK(!OpenNtBaseServiceFrontendUsage(rootConnection,rootProcess.dwProcessId,rootGeneration,
            &usage_pending,&usage_tasks) && !usage_pending && usage_tasks==1);
        CHECK(OpenNtBaseServiceDisconnect(rootConnection)==ERROR_SUCCESS);
        CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
        CHECK(TerminateProcess(child.hProcess,0));
        CHECK(TerminateProcess(rootProcess.hProcess,0));
        CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        CHECK(WaitForSingleObject(rootProcess.hProcess,5000)==WAIT_OBJECT_0);
        CHECK(WaitForSingleObject(duplicateThread,5000)==WAIT_OBJECT_0);
        CloseHandle(duplicateThread);
        CHECK(OpenNtBaseServiceDisconnect(worker)==ERROR_SUCCESS);
        CloseHandle(rootProcess.hThread);CloseHandle(rootProcess.hProcess);
        CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
        CloseHandle(capability);CloseHandle(other);CloseHandle(ready);
        CHECK(duplicateWait==WAIT_OBJECT_0 && duplicate.error==ERROR_ALREADY_EXISTS &&
            !duplicate.pipe && !duplicate.frontend && !duplicate.ready && !duplicate.frontend_generation);
        puts("PASS: original command authorizes root channel; launcher/root rundown preserves worker");
        return 0;
    }
    {
        HANDLE pending=NULL,ui=NULL,delivered=NULL,peer=NULL,ready,deliveredReady=NULL;
        DWORD rootGeneration=0,count=0,flags=HANDLE_FLAG_INHERIT;
        char payload=0;
        FRONTEND_WAIT_TEST waiting={0};
        HANDLE waitingThread=NULL;
        HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL);
        CHECK(capability);
        /* Transport validation follows the same broker admission as the
         * production worker. Association alone cannot publish an endpoint. */
        CHECK(!OpenNtBaseServiceRegisterFrontendRoot(launcher,GetCurrentProcessId(),
            launcherGeneration,capability));
        CHECK(!OpenNtBaseServiceRequestFrontend(launcher,GetCurrentProcessId(),
            launcherGeneration,capability));
        CHECK(!OpenNtBaseServiceWorkerIoTransition(worker,child.dwProcessId,
            workerGeneration,WORKER_IO_ACQUIRE));
        wowFrontend=capability; /* Retain this root for the later WOW boundary checks. */
        ready=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(ready);
        CHECK(frontend_pair(&pending,&ui)==0);
        CHECK(OpenNtBaseServiceAttachFrontend(launcher,GetCurrentProcessId(),
            launcherGeneration+1,pending,ready)==ERROR_ACCESS_DENIED);
        CHECK(OpenNtBaseServiceAttachFrontend(launcher,GetCurrentProcessId(),
            launcherGeneration,self,ready)==ERROR_INVALID_PARAMETER);
        CHECK(OpenNtBaseServiceAttachFrontend(launcher,GetCurrentProcessId(),
            launcherGeneration,pending,self)==ERROR_INVALID_PARAMETER);
        if(argc==2 && (!strcmp(argv[1],"--frontend-wait") ||
            !strcmp(argv[1],"--frontend-wait-worker-loss"))) {
            waiting.connection=worker;waiting.pid=child.dwProcessId;waiting.generation=workerGeneration;
            waitingThread=CreateThread(NULL,0,frontend_wait,&waiting,0,NULL);CHECK(waitingThread);
            CHECK(WaitForSingleObject(waitingThread,100)==WAIT_TIMEOUT);
            if(!strcmp(argv[1],"--frontend-wait-worker-loss")) {
                CHECK(TerminateProcess(child.hProcess,23));
                CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
                CHECK(WaitForSingleObject(waitingThread,5000)==WAIT_OBJECT_0);
                CHECK(waiting.error==ERROR_ACCESS_DENIED && !waiting.pipe &&
                    !waiting.frontend && !waiting.ready && !waiting.frontend_generation);
                CloseHandle(waitingThread);CloseHandle(pending);CloseHandle(ui);CloseHandle(ready);
                CHECK(OpenNtBaseServiceDisconnect(worker)==ERROR_SUCCESS);worker=NULL;
                CHECK(OpenNtBaseServiceDisconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
                CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
                puts("PASS: waiting frontend delivery cancels on worker death without publishing handles");
                return 0;
            }
        }
        CHECK(OpenNtBaseServiceAttachFrontend(launcher,GetCurrentProcessId(),
            launcherGeneration,pending,ready)==ERROR_SUCCESS);
        CHECK(OpenNtBaseServiceAttachFrontend(launcher,GetCurrentProcessId(),
            launcherGeneration,pending,ready)==ERROR_ALREADY_EXISTS);
        CloseHandle(pending);
        if (argc==2 && !strcmp(argv[1],"--frontend-rundown")) {
            CHECK(OpenNtBaseServiceDisconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
            CHECK(!ReadFile(ui,&payload,1,&count,NULL) && GetLastError()==ERROR_BROKEN_PIPE);
            CHECK(OpenNtBaseServiceTakeFrontend(worker,child.dwProcessId,workerGeneration,
                &delivered,&peer,&rootGeneration,&deliveredReady)==ERROR_PIPE_NOT_CONNECTED && !delivered && !peer && !deliveredReady);
            CloseHandle(ui);CloseHandle(ready);
            CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
            CHECK(TerminateProcess(child.hProcess,0));
            CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
            CHECK(OpenNtBaseServiceDisconnect(worker)==ERROR_SUCCESS);worker=NULL;
            CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
            puts("PASS: launcher rundown closes I/O channel without terminating worker");
            return 0;
        }
        CHECK(OpenNtBaseServiceTakeFrontend(launcher,GetCurrentProcessId(),launcherGeneration,
            &delivered,&peer,&rootGeneration,&deliveredReady)==ERROR_ACCESS_DENIED && !delivered && !peer && !deliveredReady);
        CHECK(OpenNtBaseServiceTakeFrontend(worker,child.dwProcessId,workerGeneration+1,
            &delivered,&peer,&rootGeneration,&deliveredReady)==ERROR_ACCESS_DENIED);
        if(waitingThread) {
            CHECK(WaitForSingleObject(waitingThread,5000)==WAIT_OBJECT_0 && !waiting.error);
            CloseHandle(waitingThread);
            delivered=waiting.pipe;peer=waiting.frontend;rootGeneration=waiting.frontend_generation;
            deliveredReady=waiting.ready;
        } else {
            CHECK(OpenNtBaseServiceTakeFrontend(worker,child.dwProcessId,workerGeneration,
                &delivered,&peer,&rootGeneration,&deliveredReady)==ERROR_SUCCESS);
        }
        CHECK(WaitForSingleObject(deliveredReady,0)==WAIT_TIMEOUT);
        CHECK(!SetEvent(deliveredReady) && GetLastError()==ERROR_ACCESS_DENIED);
        CHECK(SetEvent(ready) && WaitForSingleObject(deliveredReady,0)==WAIT_OBJECT_0);
        CHECK(ResetEvent(ready) && WaitForSingleObject(deliveredReady,0)==WAIT_TIMEOUT);
        CHECK(GetHandleInformation(deliveredReady,&flags) && !(flags&HANDLE_FLAG_INHERIT));
        CHECK(GetProcessId(peer)==GetCurrentProcessId() && rootGeneration==launcherGeneration);
        CHECK(!TerminateProcess(peer,99) && GetLastError()==ERROR_ACCESS_DENIED);
        CHECK(GetHandleInformation(delivered,&flags) && !(flags&HANDLE_FLAG_INHERIT));
        CHECK(WriteFile(ui,"F",1,&count,NULL) && count==1);
        CHECK(ReadFile(delivered,&payload,1,&count,NULL) && count==1 && payload=='F');
        CHECK(WriteFile(delivered,"W",1,&count,NULL) && count==1);
        CHECK(ReadFile(ui,&payload,1,&count,NULL) && count==1 && payload=='W');
        CloseHandle(peer);CloseHandle(delivered);CloseHandle(deliveredReady);CloseHandle(ready);
        CHECK(OpenNtBaseServiceTakeFrontend(worker,child.dwProcessId,workerGeneration,
            &delivered,&peer,&rootGeneration,&deliveredReady)==ERROR_ALREADY_EXISTS && !delivered && !peer && !deliveredReady);
        CHECK(!ReadFile(ui,&payload,1,&count,NULL) && GetLastError()==ERROR_BROKEN_PIPE);
        CloseHandle(ui);
    }
    CHECK(claimed==reservation && task==reply.u.CheckVDM.iTask && console!=NULL);
    /* Check the production tree against authenticated worker registration. */
    CHECK(snapshot_worker(service,&managementEpoch,&workerInfo,&workerInfoCount)==ERROR_SUCCESS);
    CHECK(workerInfoCount==1 && workerInfo.sequence==workerGeneration &&
        workerInfo.started_filetime!=0 && !wcscmp(workerInfo.image,L"MEM.EXE"));
    {
        OPENNT_BASE_WORKER_INFO *copied=NULL;
        uint64_t copiedEpoch=0;
        uint32_t copiedCount=0;
        CHECK(!OpenNtBaseServiceSnapshotCopy(service,&copiedEpoch,&copied,&copiedCount));
        CHECK(copied && copiedEpoch==managementEpoch && copiedCount==2);
        CHECK(copied[0].key.category==MANAGEMENT_FRONTEND &&
            copied[0].key.generation==launcherGeneration && copied[0].depth==0);
        CHECK(copied[1].key.category==MANAGEMENT_WORKER &&
            copied[1].key.generation==workerGeneration && copied[1].depth==1 &&
            copied[1].parent.generation==launcherGeneration);
        CHECK(!memcmp(&copied[1],&workerInfo,sizeof(workerInfo)));
        {
            common_task_trace_node *trace=NULL;
            uint32_t trace_count=0,coverage=0;
            OPENNT_BASE_MANAGEMENT_KEY selector=copied[1].key;
            CHECK(!OpenNtBaseServiceTaskTrace(service,&selector,&coverage,&trace,&trace_count));
            CHECK(coverage&TASK_TRACE_GAP_OBSERVATION);
            CHECK(trace_count==1 && trace && trace[0].node && !trace[0].parent &&
                trace[0].relation==TASK_TRACE_DIRECT && trace[0].source==TASK_TRACE_SOURCE_RECORD &&
                !wcscmp(trace[0].image,L"MEM.EXE"));
            if(trace && trace_count==1)firstTraceIdentity=trace[0].node;
            HeapFree(GetProcessHeap(),0,trace);trace=NULL;
            ++selector.instance;
            CHECK(OpenNtBaseServiceTaskTrace(service,&selector,&coverage,&trace,&trace_count)==ERROR_INVALID_HANDLE);
            CHECK(!trace && !trace_count && !coverage);
            selector=copied[1].key;++selector.generation;
            CHECK(OpenNtBaseServiceTaskTrace(service,&selector,&coverage,&trace,&trace_count)==ERROR_NOT_FOUND);
            selector=copied[0].key;
            CHECK(OpenNtBaseServiceTaskTrace(service,&selector,&coverage,&trace,&trace_count)==ERROR_NOT_SUPPORTED);
            CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
        }
        {
            OPENNT_BASE_MANAGEMENT_KEY stale=copied[1].key;
            ++stale.instance;
            CHECK(OpenNtBaseServiceCloseManagementNode(service,&stale)==ERROR_INVALID_HANDLE);
            stale=copied[1].key;++stale.generation;
            CHECK(OpenNtBaseServiceCloseManagementNode(service,&stale)==ERROR_NOT_FOUND);
            CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
        }
        HeapFree(GetProcessHeap(),0,copied);
        copied=(OPENNT_BASE_WORKER_INFO *)(ULONG_PTR)1;
        copiedEpoch=1;copiedCount=1;
        CHECK(OpenNtBaseServiceSnapshotCopy(NULL,&copiedEpoch,&copied,&copiedCount)==ERROR_INVALID_PARAMETER);
        CHECK(!copied && !copiedEpoch && !copiedCount);
    }
    /* READY alone is not worker readiness: a resident COMMAND prompt has no
     * outstanding GetNextVDMCommand wait to receive an unrelated launch. */
    { BOOL recordExists=FALSE;
      CHECK(!BaseSrvDOSWorkerWaitPending(console,&recordExists) && recordExists); }
    get.u.GetNextVDMCommand.StartupInfo=&getStartup;
    get.u.GetNextVDMCommand.VDMState=ASKING_FOR_PIF|ASKING_FOR_DOS_BINARY;
    CHECK(OpenNtBaseEncodeGetCommand(
        &get,3,workerGeneration,getWire,sizeof(getWire),&getWireBytes));
    CHECK(OpenNtBaseServiceGet(worker,child.dwProcessId,workerGeneration,getWire,getWireBytes,
        &getAnswer,&wireBytes,&getWait,standard,&standardCount)==ERROR_SUCCESS);
    CHECK(getAnswer!=NULL && getWait==NULL && standardCount==0);
    OpenNtBaseServiceReleaseCommandReply(getAnswer);getAnswer=NULL;
    ZeroMemory(&get,sizeof(get));
    get.u.GetNextVDMCommand.StartupInfo=&getStartup;
    get.u.GetNextVDMCommand.VDMState=ASKING_FOR_FIRST_COMMAND|ASKING_FOR_DOS_BINARY;
    get.u.GetNextVDMCommand.CmdLine=getCmd;get.u.GetNextVDMCommand.CmdLen=sizeof(getCmd);
    get.u.GetNextVDMCommand.AppName=getApp;get.u.GetNextVDMCommand.AppLen=sizeof(getApp);
    get.u.GetNextVDMCommand.Env=getEnv;get.u.GetNextVDMCommand.EnvLen=sizeof(getEnv);
    get.u.GetNextVDMCommand.PifFile=getPif;get.u.GetNextVDMCommand.PifLen=sizeof(getPif);
    get.u.GetNextVDMCommand.CurDirectory=getDirectory;
    get.u.GetNextVDMCommand.CurDirectoryLen=sizeof(getDirectory);
    CHECK(OpenNtBaseEncodeGetCommand(
        &get,4,workerGeneration,getWire,sizeof(getWire),&getWireBytes));
    CHECK(OpenNtBaseServiceGet(worker,child.dwProcessId,workerGeneration,getWire,getWireBytes,
        &getAnswer,&wireBytes,&getWait,standard,&standardCount)==ERROR_SUCCESS);
    CHECK(getAnswer!=NULL && getWait==NULL && standardCount==3 &&
        standard[0]!=NULL && standard[1]!=NULL && standard[2]!=NULL);
    {
        uint64_t delivered=0,wrong=99;
        CHECK(OpenNtBaseApplyGetCommand(getAnswer,wireBytes,workerGeneration,4,&get,&delivered));
        CHECK(delivered!=0);
        CHECK(!OpenNtBaseApplyGetCommand(getAnswer,wireBytes,workerGeneration,5,&get,&wrong) && !wrong);
        wrong=99;
        CHECK(!OpenNtBaseApplyGetCommand(getAnswer,wireBytes-1,workerGeneration,4,&get,&wrong) && !wrong);
    }
    CHECK(WriteFile(standard[1],"S34\n",4,&bytes,NULL) && bytes==4);
    CHECK(ReadFile(stdoutRead,streamText,4,&bytes,NULL) && bytes==4 &&
        !memcmp(streamText,"S34\n",4));
    OpenNtBaseServiceReleaseCommandReply(getAnswer);getAnswer=NULL;
    ZeroMemory(&get,sizeof(get));
    get.u.GetNextVDMCommand.StartupInfo=&getStartup;
    /* Complete with a nonzero result and enter the original GetNext wait.
     * The later task's zero must not inherit this result (S8). */
    get.u.GetNextVDMCommand.VDMState=ASKING_FOR_DOS_BINARY;
    get.u.GetNextVDMCommand.ExitCode=7;
    CHECK(OpenNtBaseEncodeGetCommand(
        &get,5,workerGeneration,getWire,sizeof(getWire),&getWireBytes));
    CHECK(OpenNtBaseServiceGet(worker,child.dwProcessId,workerGeneration,getWire,getWireBytes,
        &getAnswer,&wireBytes,&getWait,standard,&standardCount)==ERROR_SUCCESS);
    CHECK(getAnswer!=NULL && getWait!=NULL && standardCount==0);
    OpenNtBaseServiceReleaseCommandReply(getAnswer);getAnswer=NULL;
    CHECK(WaitForSingleObject(getWait,0)==WAIT_TIMEOUT);
    { BOOL recordExists=FALSE;
      CHECK(BaseSrvDOSWorkerWaitPending(console,&recordExists) && recordExists); }
    CHECK(WaitForSingleObject(parentEvent,0)==WAIT_OBJECT_0);
    { HANDLE peer=NULL;
      CHECK(OpenNtBaseServiceRetainCommandWorker(launcher,GetCurrentProcessId(),
          launcherGeneration,&peer)==ERROR_NOT_READY && peer==NULL); }
    { DWORD exitCode=STILL_ACTIVE;
      HANDLE native=NULL;
      CHECK(OpenNtBaseServiceSelectNativeWorker(launcher,GetCurrentProcessId(),
          launcherGeneration,&native)==ERROR_INVALID_STATE && !native);
      CHECK(OpenNtBaseServiceExitCode(launcher,GetCurrentProcessId(),launcherGeneration,
          parentReceipt,&exitCode)==ERROR_SUCCESS && exitCode==7);
      CHECK(OpenNtBaseServiceSelectNativeWorker(launcher,GetCurrentProcessId(),
          launcherGeneration,&native)==ERROR_NOT_FOUND && !native); }
    /* Service API handles are borrowed receipt references; the RPC boundary
     * duplicates them for a remote caller. This in-process fixture must not
     * close them and later let receipt teardown close a reused handle value. */
    parentEvent=NULL;

    /* A same-Console launch may now use the original ready record: CheckDOS
     * signals the actual worker wait and the second-time Get consumes it. */
    CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED,NULL,NULL,&startup,&laterChild));
    CHECK(OpenNtBaseServiceConnect(service,laterChild.hProcess,&later,&laterGeneration)==ERROR_SUCCESS);
    {
        DWORD members[2]={laterChild.dwProcessId,child.dwProcessId};
        laterFrontend=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(laterFrontend);
        { DWORD rootError=OpenNtBaseServiceRegisterFrontendRoot(later,laterChild.dwProcessId,
              laterGeneration,laterFrontend);
          if(rootError)fprintf(stderr,"later root admission error=%lu\n",rootError);
          CHECK(rootError==ERROR_SUCCESS); }
        CHECK(OpenNtBaseServiceReportConsoleMembers(later,laterChild.dwProcessId,
            laterGeneration,2,members)==ERROR_SUCCESS);
    }
    check.u.CheckVDM.ConsoleHandle=OPENNT_BASE_CONSOLE_EXISTING;
    CHECK(OpenNtBaseEncodeCheckCommand(&check,6,laterGeneration,NULL,0,&wireBytes));
    free(wire);wire=malloc(wireBytes);CHECK(wire && OpenNtBaseEncodeCheckCommand(
        &check,6,laterGeneration,wire,wireBytes,&wireBytes));
    CHECK(OpenNtBaseServiceCheck(later,laterChild.dwProcessId,laterGeneration,
        wire,wireBytes,NULL,0,&answerBytes,&laterParentEvent,&laterParentReceipt)==ERROR_INSUFFICIENT_BUFFER && answerBytes);
    free(answer);answer=malloc(answerBytes);CHECK(answer && OpenNtBaseServiceCheck(
        later,laterChild.dwProcessId,laterGeneration,wire,wireBytes,answer,answerBytes,&answerBytes,
        &laterParentEvent,&laterParentReceipt)==ERROR_SUCCESS);
    CHECK(OpenNtBaseApplyCheckReply(answer,answerBytes,laterGeneration,6,&reply));
    CHECK(reply.ReturnValue==STATUS_SUCCESS && reply.u.CheckVDM.VDMState==VDM_PRESENT_AND_READY &&
        laterParentEvent!=NULL && laterParentReceipt!=0);
    CHECK(laterParentReceipt!=parentReceipt);
    {
        OPENNT_BASE_MANAGEMENT_KEY key={managementEpoch,MANAGEMENT_WORKER,workerGeneration,0};
        common_task_trace_node *trace=NULL;uint32_t trace_count=0,coverage=0;
        CHECK(!OpenNtBaseServiceTaskTrace(service,&key,&coverage,&trace,&trace_count));
        CHECK(firstTraceIdentity && trace_count==1 && trace && trace[0].node &&
            trace[0].node!=firstTraceIdentity && trace[0].relation==TASK_TRACE_DIRECT);
        /* Active Direct identity still changes on genuine record reuse.
         * The original record proves completion even without a guest
         * callback. That ended observation must not survive as history. */
        CHECK(trace[0].state==TASK_TRACE_LIVE);
        if(trace)HeapFree(GetProcessHeap(),0,trace);
    }
    {
        HANDLE pending=NULL,ui=NULL,ready=CreateEventW(NULL,TRUE,FALSE,NULL);
        CHECK(ready);
        CHECK(frontend_pair(&pending,&ui)==0);
        /* The worker's live endpoint belongs to the original root. A second
         * authenticated root cannot replace it merely by selecting the same
         * resident worker. Same-root duplicate rejection is checked above. */
        CHECK(OpenNtBaseServiceAttachFrontend(later,laterChild.dwProcessId,
            laterGeneration,pending,ready)==ERROR_ACCESS_DENIED);
        CloseHandle(pending);CloseHandle(ui);CloseHandle(ready);
    }
    CHECK(WaitForSingleObject(getWait,0)==WAIT_OBJECT_0);
    { HANDLE peer=NULL;
      CHECK(OpenNtBaseServiceRetainCommandWorker(later,laterChild.dwProcessId,
          laterGeneration,&peer)==ERROR_SUCCESS);
      CHECK(peer && GetProcessId(peer)==child.dwProcessId);
      CloseHandle(peer); }
    getWait=NULL;

    ZeroMemory(&get,sizeof(get));
    get.u.GetNextVDMCommand.StartupInfo=&getStartup;
    get.u.GetNextVDMCommand.VDMState=ASKING_FOR_SECOND_TIME|ASKING_FOR_DOS_BINARY;
    get.u.GetNextVDMCommand.CmdLine=getCmd;get.u.GetNextVDMCommand.CmdLen=sizeof(getCmd);
    get.u.GetNextVDMCommand.AppName=getApp;get.u.GetNextVDMCommand.AppLen=sizeof(getApp);
    get.u.GetNextVDMCommand.Env=getEnv;get.u.GetNextVDMCommand.EnvLen=sizeof(getEnv);
    get.u.GetNextVDMCommand.PifFile=getPif;get.u.GetNextVDMCommand.PifLen=sizeof(getPif);
    get.u.GetNextVDMCommand.CurDirectory=getDirectory;
    get.u.GetNextVDMCommand.CurDirectoryLen=sizeof(getDirectory);
    if (argc==2 && !strcmp(argv[1],"--reenter-pending-command")) {
        CHECK(OpenNtBaseServiceReenter(worker,child.dwProcessId,workerGeneration,
            INCREMENT_REENTER_COUNT)==ERROR_SUCCESS);
        CHECK(OpenNtBaseServiceReenter(worker,child.dwProcessId,workerGeneration,
            DECREMENT_REENTER_COUNT)==ERROR_SUCCESS);
    }
    CHECK(OpenNtBaseEncodeGetCommand(
        &get,7,workerGeneration,getWire,sizeof(getWire),&getWireBytes));
    CHECK(OpenNtBaseServiceGet(worker,child.dwProcessId,workerGeneration,getWire,getWireBytes,
        &getAnswer,&wireBytes,&getWait,standard,&standardCount)==ERROR_SUCCESS);
    CHECK(getAnswer!=NULL && getWait==NULL && standardCount==0);
    CHECK(OpenNtBaseApplyGetCommand(getAnswer,wireBytes,workerGeneration,7,&get,&direct));
    puts("PASS DOS Get replaces previous request on resident-worker reuse");
    CHECK(get.ReturnValue==STATUS_SUCCESS &&
        get.u.GetNextVDMCommand.CmdLen==sizeof(cmd) && !memcmp(getCmd,cmd,sizeof(cmd)));
    OpenNtBaseServiceReleaseCommandReply(getAnswer);getAnswer=NULL;
    if (argc==2 && (!strcmp(argv[1],"--reenter-before-return") ||
        !strcmp(argv[1],"--reenter-after-return") ||
        !strcmp(argv[1],"--reenter-nested-return") ||
        !strcmp(argv[1],"--reenter-pending-command") ||
        !strcmp(argv[1],"--reenter-before-increment"))) {
        BOOL startupOrder=!strcmp(argv[1],"--reenter-before-increment");
        BOOL queued=!strcmp(argv[1],"--reenter-pending-command");
        BOOL nested=!strcmp(argv[1],"--reenter-nested-return");
        BOOL early=strcmp(argv[1],"--reenter-after-return") && !startupOrder;
        DWORD wake,exitCode=STILL_ACTIVE;
        /* Same completed nested command, with the native parent finishing
         * either before or after cmdReturnExitCode requests its next command.
         * No sleeps: calls fix the ordering at the real service boundary. */
        if (nested) CHECK(OpenNtBaseServiceReenter(worker,child.dwProcessId,
            workerGeneration,INCREMENT_REENTER_COUNT)==ERROR_SUCCESS);
        if (!queued && !startupOrder) CHECK(OpenNtBaseServiceReenter(worker,
            child.dwProcessId,workerGeneration,INCREMENT_REENTER_COUNT)==ERROR_SUCCESS);
        if (early && !queued) CHECK(OpenNtBaseServiceReenter(worker,child.dwProcessId,
            workerGeneration,DECREMENT_REENTER_COUNT)==ERROR_SUCCESS);
        get.u.GetNextVDMCommand.VDMState=RETURN_ON_NO_COMMAND |
            (startupOrder ? NO_PARENT_TO_WAKE : 0);
        get.u.GetNextVDMCommand.ExitCode=29;
        CHECK(OpenNtBaseEncodeGetCommand(&get,8,workerGeneration,
            getWire,sizeof(getWire),&getWireBytes));
        CHECK(OpenNtBaseServiceGet(worker,child.dwProcessId,workerGeneration,
            getWire,getWireBytes,&getAnswer,&wireBytes,&getWait,standard,
            &standardCount)==ERROR_SUCCESS);
        CHECK(getAnswer && !standardCount);
        CHECK(OpenNtBaseApplyGetCommand(getAnswer,wireBytes,workerGeneration,8,&get,&direct));
        OpenNtBaseServiceReleaseCommandReply(getAnswer);getAnswer=NULL;
        if (!startupOrder) {
            CHECK(WaitForSingleObject(laterParentEvent,0)==WAIT_OBJECT_0);
            CHECK(OpenNtBaseServiceExitCode(later,laterChild.dwProcessId,laterGeneration,
                laterParentReceipt,&exitCode)==ERROR_SUCCESS && exitCode==29);
        }
        if (!early) {
            CHECK(getWait);
            CHECK(WaitForSingleObject(getWait,0)==WAIT_TIMEOUT);
            if (startupOrder) {
                CHECK(OpenNtBaseServiceReenter(worker,child.dwProcessId,
                    workerGeneration,INCREMENT_REENTER_COUNT)==ERROR_SUCCESS);
                CHECK(WaitForSingleObject(getWait,0)==WAIT_TIMEOUT);
            }
            CHECK(OpenNtBaseServiceReenter(worker,child.dwProcessId,
                workerGeneration,DECREMENT_REENTER_COUNT)==ERROR_SUCCESS);
        }
        wake=getWait ? WaitForSingleObject(getWait,0) :
            (get.ReturnValue==STATUS_NO_MEMORY ? WAIT_OBJECT_0 : WAIT_FAILED);
        fprintf(stdout,"reenter mode=%s wait=%lu expected=0\n",argv[1],wake);
        if (wake==WAIT_OBJECT_0) {
            if (getWait) {
                get.u.GetNextVDMCommand.VDMState=RETURN_ON_NO_COMMAND|ASKING_FOR_SECOND_TIME;
                get.u.GetNextVDMCommand.ExitCode=0;
                CHECK(OpenNtBaseEncodeGetCommand(&get,9,workerGeneration,
                    getWire,sizeof(getWire),&getWireBytes));
                CHECK(OpenNtBaseServiceGet(worker,child.dwProcessId,workerGeneration,
                    getWire,getWireBytes,&getAnswer,&wireBytes,&getWait,standard,
                    &standardCount)==ERROR_SUCCESS);
                CHECK(!getWait && getAnswer && !standardCount);
                CHECK(OpenNtBaseApplyGetCommand(getAnswer,wireBytes,workerGeneration,9,&get,&direct));
                CHECK(get.ReturnValue==STATUS_NO_MEMORY);
                OpenNtBaseServiceReleaseCommandReply(getAnswer);getAnswer=NULL;
            }
            /* The consumed completion cannot wake a later shell-out; nor
             * may a stale command-delivery event bypass its native wait. */
            get.u.GetNextVDMCommand.VDMState=RETURN_ON_NO_COMMAND|NO_PARENT_TO_WAKE;
            get.u.GetNextVDMCommand.ExitCode=0;
            CHECK(OpenNtBaseEncodeGetCommand(&get,10,workerGeneration,
                getWire,sizeof(getWire),&getWireBytes));
            CHECK(OpenNtBaseServiceGet(worker,child.dwProcessId,workerGeneration,
                getWire,getWireBytes,&getAnswer,&wireBytes,&getWait,standard,
                &standardCount)==ERROR_SUCCESS);
            CHECK(getAnswer && getWait && !standardCount);
            CHECK(WaitForSingleObject(getWait,0)==WAIT_TIMEOUT);
            OpenNtBaseServiceReleaseCommandReply(getAnswer);getAnswer=NULL;
        }
        /* Clean the fixture-owned suspended children even on the expected
         * red result; a missing wake must not strand test processes. */
        CHECK(TerminateProcess(child.hProcess,0));
        CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        CHECK(OpenNtBaseServiceDisconnect(worker)==ERROR_SUCCESS);worker=NULL;
        CHECK(OpenNtBaseServiceDisconnect(later)==ERROR_SUCCESS);later=NULL;
        CHECK(TerminateProcess(laterChild.hProcess,0));
        CHECK(WaitForSingleObject(laterChild.hProcess,5000)==WAIT_OBJECT_0);
        CHECK(OpenNtBaseServiceDisconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
        CloseHandle(laterChild.hThread);CloseHandle(laterChild.hProcess);
        CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
        free(updateAnswer);free(answer);free(wire);
        /* Process signalling precedes completion of its registered rundown. */
        { ULONGLONG deadline=GetTickCount64()+5000;
          while (!OpenNtBaseServiceIsEmpty(service) && GetTickCount64()<deadline) Sleep(1); }
        CHECK(OpenNtBaseServiceIsEmpty(service));
        CHECK(OpenNtBaseServiceStop(service));
        CHECK(wake==WAIT_OBJECT_0);
        puts("PASS: native completion wakes nested DOS return");
        return 0;
    }
    if (argc==2 && (!strcmp(argv[1],"--launcher-completed-rundown") ||
        !strcmp(argv[1],"--launcher-completed-uncollected") ||
        !strcmp(argv[1],"--completed-worker-loss") ||
        !strcmp(argv[1],"--completed-worker-exit"))) {
        DWORD exitCode=STILL_ACTIVE;
        DWORD collectedError=ERROR_IO_PENDING;
        BOOL collected=!strcmp(argv[1],"--launcher-completed-rundown");
        BOOL workerExit=!strcmp(argv[1],"--completed-worker-exit");
        BOOL workerLoss=!strcmp(argv[1],"--completed-worker-loss") || workerExit;
        BOOL recordExists=FALSE;
        if (collected) {
            HANDLE native=NULL;
            CHECK(OpenNtBaseServiceSelectNativeWorker(later,laterChild.dwProcessId,
                laterGeneration,&native)==ERROR_INVALID_STATE && !native);
        }
        /* Complete the second command through original GetNext before its
         * launcher dies. A late process notification/rundown must not treat
         * this retired pair as an unfinished task and kill the idle worker. */
        get.u.GetNextVDMCommand.VDMState=ASKING_FOR_DOS_BINARY;
        get.u.GetNextVDMCommand.ExitCode=29;
        CHECK(OpenNtBaseEncodeGetCommand(&get,8,workerGeneration,
            getWire,sizeof(getWire),&getWireBytes));
        CHECK(OpenNtBaseServiceGet(worker,child.dwProcessId,workerGeneration,getWire,getWireBytes,
            &getAnswer,&wireBytes,&getWait,standard,&standardCount)==ERROR_SUCCESS);
        CHECK(getAnswer && getWait && !standardCount);
        OpenNtBaseServiceReleaseCommandReply(getAnswer);getAnswer=NULL;
        CHECK(WaitForSingleObject(laterParentEvent,0)==WAIT_OBJECT_0);
        if (workerLoss) {
            ULONGLONG deadline=GetTickCount64()+5000;
            if (workerExit) {
                BOOL closeWait=FALSE;
                CHECK(!OpenNtBaseServiceExit(worker,child.dwProcessId,workerGeneration,FALSE,0,&closeWait));
                /* A late Console callback may submit the same completion again.
                 * It must not overwrite the saved nonzero parent result. */
                CHECK(laterParentReceipt && OpenNtBaseServiceExit(worker,child.dwProcessId,
                    workerGeneration,FALSE,0,&closeWait)==ERROR_INVALID_PARAMETER && !closeWait);
            }
            CHECK(TerminateProcess(child.hProcess,91));
            CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
            do {
                (void)BaseSrvDOSWorkerWaitPending(console,&recordExists);
                if (!recordExists) break;
                Sleep(1);
            } while (GetTickCount64()<deadline);
            CHECK(!recordExists);
            /* A different receipt must not consume the completed reply. */
            CHECK(OpenNtBaseServiceExitCode(later,laterChild.dwProcessId,laterGeneration,
                laterParentReceipt+2,&exitCode)==ERROR_SUCCESS && exitCode==0);
            collectedError=OpenNtBaseServiceExitCode(later,laterChild.dwProcessId,laterGeneration,
                laterParentReceipt,&exitCode);
            fprintf(stdout,"completed-before-worker-loss: query=%lu exit=%lu expected=29\n",collectedError,exitCode);
            {
                DWORD repeated=STILL_ACTIVE;
                CHECK(OpenNtBaseServiceExitCode(later,laterChild.dwProcessId,laterGeneration,
                    laterParentReceipt,&repeated)==ERROR_SUCCESS && repeated==0);
            }
        } else if (collected) {
            HANDLE native=NULL;
            CHECK(OpenNtBaseServiceExitCode(later,laterChild.dwProcessId,laterGeneration,
                laterParentReceipt+2,&exitCode)==ERROR_SUCCESS && exitCode==0);
            CHECK(OpenNtBaseServiceSelectNativeWorker(later,laterChild.dwProcessId,
                laterGeneration,&native)==ERROR_INVALID_STATE && !native);
            CHECK(OpenNtBaseServiceExitCode(later,laterChild.dwProcessId,laterGeneration,
                laterParentReceipt,&exitCode)==ERROR_SUCCESS && exitCode==29);
            /* Only collecting the exact completed DOS receipt permits native
             * selection. This fixture has no native worker to select. */
            CHECK(OpenNtBaseServiceSelectNativeWorker(later,laterChild.dwProcessId,
                laterGeneration,&native)==ERROR_NOT_FOUND && !native);
        }
        laterParentEvent=NULL; /* borrowed receipt, not ours to close */
        CHECK(TerminateProcess(laterChild.hProcess,71));
        CHECK(WaitForSingleObject(laterChild.hProcess,5000)==WAIT_OBJECT_0);
        CHECK(OpenNtBaseServiceDisconnect(later)==ERROR_SUCCESS);later=NULL;
        /* Disconnect is synchronous: observe its result, not a sleep-based
         * guess that the connection rundown has happened. */
        if (!workerLoss) {
            CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
            CHECK(WaitForSingleObject(getWait,0)==WAIT_TIMEOUT);
            CHECK(BaseSrvDOSWorkerWaitPending(console,&recordExists) && recordExists);
            puts(collected ?
            "PASS: completed command=29 collected=1; late launcher death/rundown preserves idle worker and original GetNext wait" :
            "PASS: completed command=29 collected=0; late launcher death/rundown preserves idle worker and original GetNext wait");
            CHECK(TerminateProcess(child.hProcess,0));
        }
        CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        CHECK(OpenNtBaseServiceDisconnect(worker)==ERROR_SUCCESS);worker=NULL;
        CHECK(OpenNtBaseServiceDisconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
        CloseHandle(laterChild.hThread);CloseHandle(laterChild.hProcess);
        CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
        free(updateAnswer);free(answer);free(wire);
        { ULONGLONG deadline=GetTickCount64()+5000;
          while (!OpenNtBaseServiceIsEmpty(service) && GetTickCount64()<deadline) Sleep(1); }
        CHECK(OpenNtBaseServiceIsEmpty(service));
        CHECK(OpenNtBaseServiceStop(service));
        if (workerLoss) {
            CHECK(collectedError==ERROR_SUCCESS && exitCode==29);
            puts("PASS: completed DOS exit code survives subsequent worker death before parent collection");
        }
        return 0;
    }
    if (argc==2 && (!strcmp(argv[1],"--management-terminate") ||
        !strcmp(argv[1],"--launcher-exit-survival") ||
        !strcmp(argv[1],"--launcher-disconnect-survival") ||
        !strcmp(argv[1],"--completion-rundown-race") ||
        !strcmp(argv[1],"--unfinished-worker-exit"))) {
        DWORD exitCode=STILL_ACTIVE;
        BOOL race=!strcmp(argv[1],"--completion-rundown-race");
        RUNDOWN_RACE_TEST competing={0};
        HANDLE rundownThread=NULL;
        /* The manager's positive path receives only the selected snapshot
         * identity.  The service resolves its retained watch and the normal
         * worker-exit callback must wake the waiting parent and remove the
         * original record before this fixture tears down its own processes. */
        if (!strcmp(argv[1],"--unfinished-worker-exit")) {
            BOOL closeWait=FALSE;
            CHECK(!OpenNtBaseServiceExit(worker,child.dwProcessId,workerGeneration,FALSE,0,&closeWait));
            CHECK(TerminateProcess(child.hProcess,91));
        } else if (strcmp(argv[1],"--management-terminate")) {
            HANDLE retainedEvent=NULL;
            CHECK(DuplicateHandle(GetCurrentProcess(),laterParentEvent,GetCurrentProcess(),
                &retainedEvent,SYNCHRONIZE,FALSE,0));
            /* ServiceDisconnect drains its borrowed receipt handle. Keep
             * a fixture-owned reference to observe the original completion. */
            laterParentEvent=retainedEvent;
            if (!strcmp(argv[1],"--launcher-exit-survival")) {
                CHECK(TerminateProcess(laterChild.hProcess,71));
                CHECK(WaitForSingleObject(laterChild.hProcess,5000)==WAIT_OBJECT_0);
            }
            if (race) {
                competing.connection=later;competing.error=ERROR_IO_PENDING;
                competing.ready=CreateEventW(NULL,TRUE,FALSE,NULL);
                competing.go=CreateEventW(NULL,TRUE,FALSE,NULL);
                CHECK(competing.ready && competing.go);
                rundownThread=CreateThread(NULL,0,competing_rundown,&competing,0,NULL);
                CHECK(rundownThread && WaitForSingleObject(competing.ready,5000)==WAIT_OBJECT_0);
            } else CHECK(OpenNtBaseServiceDisconnect(later)==ERROR_SUCCESS);
            later=NULL;
            CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
            CHECK(WaitForSingleObject(laterParentEvent,0)==WAIT_TIMEOUT);
            /* Complete the original DOS record after its submitter vanished:
             * nonzero task exit is not a worker failure. */
            get.u.GetNextVDMCommand.VDMState=ASKING_FOR_DOS_BINARY;
            get.u.GetNextVDMCommand.ExitCode=29;
            CHECK(OpenNtBaseEncodeGetCommand(&get,8,workerGeneration,
                getWire,sizeof(getWire),&getWireBytes));
            if (race) CHECK(SetEvent(competing.go));
            CHECK(OpenNtBaseServiceGet(worker,child.dwProcessId,workerGeneration,
                getWire,getWireBytes,&getAnswer,&wireBytes,&getWait,standard,
                &standardCount)==ERROR_SUCCESS);
            CHECK(getAnswer && getWait && !standardCount);
            OpenNtBaseServiceReleaseCommandReply(getAnswer);getAnswer=NULL;
            if (race) {
                DWORD threadCode;
                CHECK(WaitForSingleObject(rundownThread,5000)==WAIT_OBJECT_0);
                CHECK(GetExitCodeThread(rundownThread,&threadCode) && !threadCode && !competing.error);
                CloseHandle(rundownThread);CloseHandle(competing.go);CloseHandle(competing.ready);
            }
            CHECK(WaitForSingleObject(laterParentEvent,0)==WAIT_OBJECT_0);
            CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
            CHECK(TerminateProcess(child.hProcess,0)); /* fixture cleanup */
            CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        } else {
            NATIVE_CLOSE_TEST close={0};
            HANDLE close_thread;
            /* Emulate the worker-base carrier: NTSRV signals the generic
             * shutdown event, and the worker owns its normal process exit. */
            CHECK(!fixture_connection_control(FALSE,worker,child.dwProcessId,
                workerGeneration,&close.stop));
            close.process=child.hProcess;
            close.closed=CreateEventW(NULL,TRUE,FALSE,NULL);
            CHECK(close.closed);
            close_thread=CreateThread(NULL,0,acknowledge_native_close,&close,0,NULL);
            CHECK(close_thread);
            CHECK(OpenNtBaseServiceTerminateWorker(service,child.dwProcessId)==ERROR_SUCCESS);
            CHECK(WaitForSingleObject(close_thread,5000)==WAIT_OBJECT_0 &&
                GetExitCodeThread(close_thread,&exitCode) && !exitCode &&
                close.observed==WAIT_OBJECT_0 && WaitForSingleObject(close.closed,0)==WAIT_OBJECT_0);
            CloseHandle(close_thread);CloseHandle(close.closed);CloseHandle(close.stop);
        }
        { DWORD wait=WaitForSingleObject(laterParentEvent,5000);
          if (wait!=WAIT_OBJECT_0) fprintf(stderr,"pair completion wait=%lu error=%lu handle=%p\n",wait,GetLastError(),laterParentEvent);
          CHECK(wait==WAIT_OBJECT_0); }
        if (later) {
            DWORD result=OpenNtBaseServiceExitCode(later,laterChild.dwProcessId,laterGeneration,
                laterParentReceipt,&exitCode);
            if (!strcmp(argv[1],"--unfinished-worker-exit"))
                CHECK(result==ERROR_SUCCESS && exitCode==0);
            else CHECK(result==ERROR_PROCESS_ABORTED);
        }
        if (strcmp(argv[1],"--management-terminate") && strcmp(argv[1],"--unfinished-worker-exit")) CloseHandle(laterParentEvent);
        laterParentEvent=NULL;
        CHECK(OpenNtBaseServiceDisconnect(worker)==ERROR_SUCCESS);worker=NULL;
        { DWORD release=OpenNtBaseServiceReleaseReservation(launcher,GetCurrentProcessId(),
              launcherGeneration,reservation);
          /* Process-exit cleanup may already have released the reservation. */
          CHECK(release==ERROR_SUCCESS || release==ERROR_NOT_FOUND); }
        if (later) { CHECK(OpenNtBaseServiceDisconnect(later)==ERROR_SUCCESS);later=NULL; }
        CHECK(OpenNtBaseServiceDisconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
        CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        TerminateProcess(laterChild.hProcess,0);WaitForSingleObject(laterChild.hProcess,5000);
        CloseHandle(laterChild.hThread);CloseHandle(laterChild.hProcess);
        CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
        free(updateAnswer);free(answer);free(wire);
        /* Task completion now precedes fixture-induced worker termination.
         * Process signalling alone does not join the broker exit callback. */
        { ULONGLONG deadline=GetTickCount64()+5000;
          while (!OpenNtBaseServiceIsEmpty(service) && GetTickCount64()<deadline) Sleep(1); }
        CHECK(OpenNtBaseServiceIsEmpty(service));
        CHECK(OpenNtBaseServiceStop(service));
        if (race) puts("PASS: competing original task completion and launcher rundown preserve completion event and live worker");
        puts(!strcmp(argv[1],"--unfinished-worker-exit") ?
            "PASS: original ExitVDM completes the permanent shell; later worker loss cannot replace its result" :
            !strcmp(argv[1],"--management-terminate") ?
            "PASS: explicit management shutdown performs original worker-exit cleanup" :
            "PASS: launcher loss preserves worker; later nonzero DOS completion signals parent without worker failure");
        return 0;
    }
    /* The authenticated worker disappears before ExitVDM.  The retained OS
     * process-exit watch is the standalone source for the original CSR
     * disconnect cleanup: the queued parent must wake and the DOS record
     * must be removed.  A mere RPC-context disconnect is deliberately not
     * enough because resident COMMAND can be alive without that context. */
    /* Preserve the existing lifecycle fixture's independent abrupt-worker
     * stimulus; management termination has its own product-level fixture. */
    CHECK(TerminateProcess(child.hProcess,0));
    CHECK(WaitForSingleObject(laterParentEvent,5000)==WAIT_OBJECT_0);
    { DWORD exitCode=STILL_ACTIVE;
      CHECK(OpenNtBaseServiceExitCode(later,laterChild.dwProcessId,laterGeneration,
          laterParentReceipt,&exitCode)==ERROR_PROCESS_ABORTED); }
    laterParentEvent=NULL;
    parentEvent=NULL;
    CHECK(OpenNtBaseServiceDisconnect(worker)==ERROR_SUCCESS);worker=NULL;
    CHECK(OpenNtBaseServicePrepareWorker(launcher,GetCurrentProcessId(),launcherGeneration,
        reservation,child.hProcess)==ERROR_PROCESS_ABORTED);
    { DWORD release=OpenNtBaseServiceReleaseReservation(launcher,GetCurrentProcessId(),
          launcherGeneration,reservation);
      /* The worker-exit watch owns reservation teardown.  Depending on the
       * scheduling point, either this launcher call performs the final
       * release or the watch has already done so. */
      CHECK(release==ERROR_SUCCESS || release==ERROR_NOT_FOUND); }
    CHECK(OpenNtBaseServiceDisconnect(later)==ERROR_SUCCESS);later=NULL;
    CloseHandle(laterFrontend);laterFrontend=NULL;
    TerminateProcess(laterChild.hProcess,0);WaitForSingleObject(laterChild.hProcess,INFINITE);
    CloseHandle(laterChild.hThread);CloseHandle(laterChild.hProcess);laterChild.hThread=laterChild.hProcess=NULL;

    /* The worker learns WOW from its launcher reservation.  This retains the
     * original -1 Console sentinel for sequence publication and ExitVDM;
     * it is not inferred from a worker-supplied request bit. */
    CHECK(wowFrontend);
    CHECK(OpenNtBaseServiceRegisterFrontendRoot(launcher,GetCurrentProcessId(),
        launcherGeneration,wowFrontend)==ERROR_ALREADY_EXISTS);
    CHECK(OpenNtBaseServiceAcquireConsoleContext(launcher,GetCurrentProcessId(),
        launcherGeneration,wowFrontend,&wowContext)==ERROR_SUCCESS && wowContext);
    /* XP shared WOW is keyed by the caller's actual window station/desktop. */
    CHECK(GetUserObjectInformationA(GetProcessWindowStation(),UOI_NAME,
        stationName,sizeof(stationName),&desktopBytes));
    CHECK(GetUserObjectInformationA(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,
        desktopName,sizeof(desktopName),&desktopBytes));
    CHECK(sprintf_s(wowDesktop,sizeof(wowDesktop),"%s\\%s",stationName,desktopName)>0);
    check.u.CheckVDM.Desktop=wowDesktop;
    check.u.CheckVDM.DesktopLen=(ULONG)strlen(wowDesktop)+1;
    check.u.CheckVDM.BinaryType=BINARY_TYPE_WIN16;
    check.u.CheckVDM.ConsoleHandle=OPENNT_BASE_CONSOLE_EXISTING;
    CHECK(OpenNtBaseEncodeCheckCommand(&check,8,launcherGeneration,NULL,0,&wireBytes));
    free(wire);wire=malloc(wireBytes);CHECK(wire && OpenNtBaseEncodeCheckCommand(
        &check,8,launcherGeneration,wire,wireBytes,&wireBytes));
    CHECK(OpenNtBaseServiceCheck(launcher,GetCurrentProcessId(),launcherGeneration,
        wire,wireBytes,NULL,0,&answerBytes,&parentEvent,&parentReceipt)==ERROR_INSUFFICIENT_BUFFER && answerBytes);
    free(answer);answer=malloc(answerBytes);CHECK(answer && OpenNtBaseServiceCheck(
        launcher,GetCurrentProcessId(),launcherGeneration,wire,wireBytes,answer,answerBytes,
        &answerBytes,&parentEvent,&parentReceipt)==ERROR_SUCCESS);
    CHECK(OpenNtBaseApplyCheckReply(answer,answerBytes,launcherGeneration,8,&reply));
    CHECK(reply.ReturnValue==STATUS_SUCCESS && reply.u.CheckVDM.VDMState==VDM_NOT_PRESENT);
    wowTask=reply.u.CheckVDM.iTask;
    CHECK(OpenNtBaseServiceCreateReservation(launcher,GetCurrentProcessId(),launcherGeneration,
        wowTask,&wowReservation)==ERROR_SUCCESS);
    swprintf_s(wowWindowName,80,L"Local\\ntvdm-wow-fixture-%lu",GetCurrentProcessId());
    wowWindowReady=CreateEventW(NULL,TRUE,FALSE,wowWindowName);CHECK(wowWindowReady);
    { char image[MAX_PATH];
      CHECK(GetModuleFileNameA(NULL,image,sizeof(image)));
      CHECK(sprintf_s(command,sizeof(command),"\"%s\" --wow-window-child %lu",image,GetCurrentProcessId())>0); }
    CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED,NULL,NULL,&startup,&wowChild));
    CHECK(OpenNtBaseServicePrepareWorker(launcher,GetCurrentProcessId(),launcherGeneration,
        wowReservation,wowChild.hProcess)==ERROR_SUCCESS);
    ZeroMemory(&update,sizeof(update));
    update.u.UpdateVDMEntry.EntryIndex=UPDATE_VDM_PROCESS_HANDLE;
    update.u.UpdateVDMEntry.BinaryType=BINARY_TYPE_WIN16;
    update.u.UpdateVDMEntry.iTask=wowTask;
    CHECK(OpenNtBaseEncodeUpdateCommand(
        &update,9,launcherGeneration,updateWire,sizeof(updateWire),&updateWireBytes));
    CHECK(OpenNtBaseServiceUpdate(launcher,GetCurrentProcessId(),launcherGeneration,
        updateWire,updateWireBytes,NULL,0,&updateAnswerBytes,&parentEvent,&parentReceipt)==ERROR_INSUFFICIENT_BUFFER && updateAnswerBytes);
    free(updateAnswer);updateAnswer=malloc(updateAnswerBytes);CHECK(updateAnswer && OpenNtBaseServiceUpdate(
        launcher,GetCurrentProcessId(),launcherGeneration,updateWire,updateWireBytes,
        updateAnswer,updateAnswerBytes,&updateAnswerBytes,&parentEvent,&parentReceipt)==ERROR_SUCCESS);
    CHECK(ResumeThread(wowChild.hThread)!=(DWORD)-1);
    CHECK(WaitForSingleObject(wowWindowReady,5000)==WAIT_OBJECT_0);
    CloseHandle(wowWindowReady);wowWindowReady=NULL;
    swprintf_s(wowWindowName,80,L"ntvdm-wow-fixture-%lu",wowChild.dwProcessId);
    wowExecWindow=FindWindowExW(HWND_MESSAGE,NULL,L"STATIC",wowWindowName);CHECK(wowExecWindow);
    CHECK(OpenNtBaseServiceConnect(service,wowChild.hProcess,&wowWorker,&wowGeneration)==ERROR_SUCCESS);
    CHECK(!snapshot_worker(service,&managementEpoch,&workerInfo,&workerInfoCount));
    CHECK(workerInfoCount==1 && workerInfo.kind==1 && workerInfo.stack_depth==1 &&
        workerInfo.task==wowTask);
    CHECK(OpenNtBaseServiceWowStarted(launcher,GetCurrentProcessId(),launcherGeneration,
        wowTask)==ERROR_ACCESS_DENIED);
    CHECK(OpenNtBaseServiceWowStarted(wowWorker,wowChild.dwProcessId,wowGeneration+1,
        wowTask)==ERROR_ACCESS_DENIED);
    CHECK(OpenNtBaseServiceWowStarted(wowWorker,wowChild.dwProcessId,wowGeneration,
        wowTask)==ERROR_INVALID_STATE);
    CHECK(OpenNtBaseServiceWowStartup(launcher,GetCurrentProcessId(),launcherGeneration,
        parentReceipt+2,&wowStartup,&wowStarted)==ERROR_ACCESS_DENIED && !wowStartup && !wowStarted);
    CHECK(OpenNtBaseServiceWowStartup(wowWorker,wowChild.dwProcessId,wowGeneration,
        parentReceipt,&wowStartup,&wowStarted)==ERROR_ACCESS_DENIED && !wowStartup);
    if (argc==1) {
        CHECK(OpenNtBaseServiceWowStartup(launcher,GetCurrentProcessId(),launcherGeneration,
            parentReceipt,&wowStartup,&wowStarted)==ERROR_SUCCESS && wowStartup && !wowStarted);
        CHECK(WaitForSingleObject(wowStartup,0)==WAIT_TIMEOUT);
        CHECK(!SetEvent(wowStartup) && GetLastError()==ERROR_ACCESS_DENIED);
    }
    {
        HANDLE denied=NULL;
        /* Shared startup probes must preserve TakeFrontend's WOW fallback;
         * invalid peers still fail authentication before that disposition. */
        CHECK(OpenNtBaseServiceWorkerIoTransition(wowWorker,wowChild.dwProcessId,
            wowGeneration+1,WORKER_IO_ACQUIRE)==ERROR_ACCESS_DENIED);
        CHECK(OpenNtBaseServiceWorkerIoTransition(launcher,GetCurrentProcessId(),
            launcherGeneration,WORKER_IO_ACQUIRE)==ERROR_ACCESS_DENIED);
        CHECK(OpenNtBaseServiceWorkerIoTransition(wowWorker,wowChild.dwProcessId,
            wowGeneration,WORKER_IO_ACQUIRE)==ERROR_ACCESS_DENIED);
        /* Even a valid C-segment capability cannot turn a registered WOW
         * worker or its submitted WOW request into a character I/O member.
         * Original Get/Exit below must still work after these rejections. */
        CHECK(OpenNtBaseServiceAcquireConsoleContext(wowWorker,wowChild.dwProcessId,
            wowGeneration,wowFrontend,&denied)==ERROR_ACCESS_DENIED && !denied);
        CHECK(OpenNtBaseServiceAcquireConsoleContext(launcher,GetCurrentProcessId(),
            launcherGeneration,wowFrontend,&denied)==ERROR_ACCESS_DENIED && !denied);
        CHECK(OpenNtBaseServiceBindConsoleContext(wowWorker,wowChild.dwProcessId,
            wowGeneration,wowContext)==ERROR_ACCESS_DENIED);
        CHECK(OpenNtBaseServiceRequestFrontend(launcher,GetCurrentProcessId(),
            launcherGeneration,wowFrontend)==ERROR_NOT_READY);
        CHECK(OpenNtBaseServiceRegisterFrontendRoot(wowWorker,wowChild.dwProcessId,
            wowGeneration,wowFrontend)==ERROR_ACCESS_DENIED);
        puts("PASS WOW request/worker rejects valid character frontend/context without changing original WOW Get/Exit");
    }
    /* A registered WOW worker still cannot enroll another process's HWND. */
    CHECK(OpenNtBaseServiceRegisterWowExec(wowWorker,wowChild.dwProcessId,wowGeneration,
        (DWORD)(ULONG_PTR)GetDesktopWindow())==ERROR_ACCESS_DENIED);
    /* XP first binds the shared WOW Console through its task-keyed PIF request. */
    for(wowGetPhase=0;wowGetPhase<2;++wowGetPhase) {
    ZeroMemory(&get,sizeof(get));
    get.u.GetNextVDMCommand.StartupInfo=&getStartup;
    get.u.GetNextVDMCommand.VDMState=ASKING_FOR_WOW_BINARY | (wowGetPhase ? 0 : ASKING_FOR_PIF);
    get.u.GetNextVDMCommand.iTask=wowGetPhase ? 0 : wowTask;
    get.u.GetNextVDMCommand.Desktop=getDesktop;
    get.u.GetNextVDMCommand.DesktopLen=sizeof(getDesktop);
    get.u.GetNextVDMCommand.CmdLine=getCmd;get.u.GetNextVDMCommand.CmdLen=sizeof(getCmd);
    get.u.GetNextVDMCommand.AppName=getApp;get.u.GetNextVDMCommand.AppLen=sizeof(getApp);
    get.u.GetNextVDMCommand.Env=getEnv;get.u.GetNextVDMCommand.EnvLen=sizeof(getEnv);
    get.u.GetNextVDMCommand.PifFile=getPif;get.u.GetNextVDMCommand.PifLen=sizeof(getPif);
    get.u.GetNextVDMCommand.CurDirectory=getDirectory;get.u.GetNextVDMCommand.CurDirectoryLen=sizeof(getDirectory);
    CHECK(OpenNtBaseEncodeGetCommand(
        &get,10,wowGeneration,getWire,sizeof(getWire),&getWireBytes));
    CHECK(OpenNtBaseServiceGet(wowWorker,wowChild.dwProcessId,wowGeneration,getWire,getWireBytes,
        &getAnswer,&wireBytes,&getWait,standard,&standardCount)==ERROR_SUCCESS);
    CHECK(getAnswer!=NULL && getWait==NULL && standardCount==0);
    CHECK(OpenNtBaseApplyGetCommand(getAnswer,wireBytes,wowGeneration,10,&get,&direct));
    CHECK(get.ReturnValue==STATUS_SUCCESS);
    if(wowGetPhase) CHECK(
        get.u.GetNextVDMCommand.CmdLen==sizeof(cmd) && !memcmp(getCmd,cmd,sizeof(cmd)) &&
        get.u.GetNextVDMCommand.DesktopLen==strlen(wowDesktop)+1 && !strcmp(getDesktop,wowDesktop));
    OpenNtBaseServiceReleaseCommandReply(getAnswer);getAnswer=NULL;
    }
    CHECK(OpenNtBaseServiceRegisterWowExec(wowWorker,wowChild.dwProcessId,wowGeneration,
        (DWORD)(ULONG_PTR)wowExecWindow)==ERROR_SUCCESS);

    {
        OPENNT_BASE_WORKER_INFO *tree=NULL;
        uint32_t count=0,index,wowRows=0,taskRows=0;
        uint64_t epoch=0;
        CHECK(!OpenNtBaseServiceSnapshotCopy(service,&epoch,&tree,&count));
        for(index=0;index<count;++index) {
            if(tree[index].key.category==MANAGEMENT_WORKER && tree[index].key.generation==wowGeneration) {
                ++wowRows;CHECK(!tree[index].parent.category && tree[index].depth==0);
            }
            if(tree[index].key.category==MANAGEMENT_WOW_TASK && tree[index].key.generation==wowGeneration) {
                ++taskRows;CHECK(tree[index].parent.category==MANAGEMENT_WORKER &&
                    tree[index].parent.generation==wowGeneration && tree[index].key.object &&
                    tree[index].task==wowTask && !tree[index].process_id && !tree[index].actions &&
                    tree[index].image[0] && wcscmp(tree[index].image,L"<UNKNOWN>"));
                CHECK(OpenNtBaseServiceCloseManagementNode(service,&tree[index].key)==ERROR_NOT_SUPPORTED);
            }
        }
        CHECK(wowRows==1 && taskRows==1);
        HeapFree(GetProcessHeap(),0,tree);
    }
    {
        OPENNT_BASE_WORKER_INFO *tree=NULL;
        OPENNT_BASE_MANAGEMENT_KEY taskKey={0};
        uint32_t count=0,index;
        uint64_t epoch=0,ticket=0;
        /* A real WOW task must first authenticate its local original HTASK.
         * NTSRV owns only the opaque management key: close delivery never
         * exposes either htask16 or a private original record to NTMON. */
        CHECK(OpenNtBaseServiceBindWowTask(wowWorker,wowChild.dwProcessId,
            wowGeneration,wowTask,0x3344u,&ticket)==ERROR_SUCCESS && ticket);
        CHECK(OpenNtBaseServiceBindWowTask(wowWorker,wowChild.dwProcessId,
            wowGeneration,wowTask,0x3344u,&epoch)==ERROR_ALREADY_EXISTS && !epoch);
        CHECK(!OpenNtBaseServiceSnapshotCopy(service,&epoch,&tree,&count));
        for(index=0;index<count;++index) {
            if(tree[index].key.category==MANAGEMENT_WOW_TASK &&
                tree[index].key.generation==wowGeneration && tree[index].task==wowTask) {
                taskKey=tree[index].key;
                CHECK(taskKey.object==ticket && tree[index].actions==MANAGEMENT_CAN_CLOSE);
            }
        }
        CHECK(taskKey.object==ticket);
        HeapFree(GetProcessHeap(),0,tree);tree=NULL;
        CHECK(OpenNtBaseServiceCloseManagementNode(service,&taskKey)==ERROR_SUCCESS);
        /* Repeated user intent is idempotent: one local delivery only. */
        CHECK(OpenNtBaseServiceCloseManagementNode(service,&taskKey)==ERROR_SUCCESS);
        CHECK(OpenNtBaseServiceTakeWowTaskClose(wowWorker,wowChild.dwProcessId,
            wowGeneration,&epoch)==ERROR_SUCCESS && epoch==ticket);
        CHECK(OpenNtBaseServiceTakeWowTaskClose(wowWorker,wowChild.dwProcessId,
            wowGeneration,&epoch)==ERROR_NOT_FOUND && !epoch);
        /* A selected original entry can fail without spinning the manual
         * event or faking termination; a later explicit operator close is
         * allowed on the same authenticated task row. */
        CHECK(OpenNtBaseServiceFailWowTaskClose(wowWorker,wowChild.dwProcessId,
            wowGeneration,ticket)==ERROR_SUCCESS);
        CHECK(OpenNtBaseServiceCloseManagementNode(service,&taskKey)==ERROR_SUCCESS);
        CHECK(OpenNtBaseServiceTakeWowTaskClose(wowWorker,wowChild.dwProcessId,
            wowGeneration,&epoch)==ERROR_SUCCESS && epoch==ticket);
        CHECK(OpenNtBaseServiceRetireWowTask(wowWorker,wowChild.dwProcessId,
            wowGeneration,ticket)==ERROR_SUCCESS);
        CHECK(OpenNtBaseServiceCloseManagementNode(service,&taskKey)==ERROR_NOT_SUPPORTED);
        puts("PASS WOW task close binds opaque management identity, delivers once, retries only on later intent and retires safely");
    }
    if (wowStartup) {
        /* Test-only identity fault: same task number, different original
         * parent receipt must not notify this launcher. No product mutation. */
        HANDLE original;
        CHECK(BaseSrvFindSharedWowBySequence(wowGeneration) && BaseSrvFindSharedWowBySequence(wowGeneration)->pWOWRecord && BaseSrvFindSharedWowBySequence(wowGeneration)->pWOWRecord->iTask==wowTask);
        original=BaseSrvFindSharedWowBySequence(wowGeneration)->pWOWRecord->hWaitForParentServer;
        BaseSrvFindSharedWowBySequence(wowGeneration)->pWOWRecord->hWaitForParentServer=(HANDLE)(ULONG_PTR)(parentReceipt+2);
        CHECK(OpenNtBaseServiceWowStarted(wowWorker,wowChild.dwProcessId,wowGeneration,
            wowTask)==ERROR_SUCCESS);
        CHECK(WaitForSingleObject(wowStartup,0)==WAIT_TIMEOUT);
        BaseSrvFindSharedWowBySequence(wowGeneration)->pWOWRecord->hWaitForParentServer=original;
    }
    CHECK(OpenNtBaseServiceWowStarted(wowWorker,wowChild.dwProcessId,wowGeneration,
        wowTask)==ERROR_SUCCESS);
    if (wowStartup) CHECK(WaitForSingleObject(wowStartup,0)==WAIT_OBJECT_0);
    CHECK(WaitForSingleObject(parentEvent,0)==WAIT_TIMEOUT);
    if (wowStartup) CloseHandle(wowStartup);
    wowStartup=NULL;
    {
        ULONG first = wowTask ^ 0x40000000u, second = wowTask ^ 0x20000000u;
        uint64_t firstTicket = 0, secondTicket = 0;
        BOOL closeWait = FALSE;
        CHECK(!OpenNtBaseServiceBindWowTask(wowWorker, wowChild.dwProcessId,
            wowGeneration, first, 0x3345, &firstTicket) && firstTicket);
        CHECK(!OpenNtBaseServiceBindWowTask(wowWorker, wowChild.dwProcessId,
            wowGeneration, second, 0x3346, &secondTicket) && secondTicket);
        CHECK(OpenNtBaseServiceExit(wowWorker, wowChild.dwProcessId, wowGeneration + 1,
            TRUE, second, &closeWait) == ERROR_ACCESS_DENIED && !closeWait);
        /* Labels alone are not original WOW tasks; XP rejects their ExitVDM. */
        CHECK(OpenNtBaseServiceExit(wowWorker, wowChild.dwProcessId, wowGeneration,
            TRUE, first, &closeWait) == ERROR_NOT_FOUND && !closeWait);
        CHECK(!OpenNtBaseServiceRetireWowTask(wowWorker, wowChild.dwProcessId,
            wowGeneration, firstTicket));
        CHECK(!OpenNtBaseServiceRetireWowTask(wowWorker, wowChild.dwProcessId,
            wowGeneration, secondTicket));
        CHECK(WaitForSingleObject(parentEvent, 0) == WAIT_TIMEOUT);
        puts("PASS rejected ExitVDM preserves both observed WOW tickets and parent wait");
    }
    { BOOL closeWowWait=FALSE;
      uint64_t originalTicket=0;
      CHECK(!OpenNtBaseServiceBindWowTask(wowWorker,wowChild.dwProcessId,
          wowGeneration,wowTask,0x3347,&originalTicket) && originalTicket);
      CHECK(OpenNtBaseServiceExit(wowWorker,wowChild.dwProcessId,wowGeneration,TRUE,wowTask,
          &closeWowWait)==ERROR_SUCCESS && !closeWowWait);
      CHECK(OpenNtBaseServiceRetireWowTask(wowWorker,wowChild.dwProcessId,
          wowGeneration,originalTicket)==ERROR_NOT_FOUND); }
    CHECK(OpenNtBaseServiceWowStartup(launcher,GetCurrentProcessId(),launcherGeneration,
        parentReceipt,&wowStartup,&wowStarted)==ERROR_SUCCESS && wowStarted);
    CHECK(WaitForSingleObject(wowStartup,0)==WAIT_OBJECT_0);
    CHECK(WaitForSingleObject(parentEvent,0)==WAIT_OBJECT_0);
    CloseHandle(wowStartup);wowStartup=NULL;
    CHECK(OpenNtBaseServiceWowStarted(wowWorker,wowChild.dwProcessId,wowGeneration,
        wowTask)==ERROR_INVALID_STATE);
    puts("PASS WOW startup authentication, wait-only notification and immediate-completion latch");
    {
        DWORD oldReceipt=parentReceipt;
        ULONG oldTask=wowTask;
        BOOL closeWowWait=FALSE;
        /* Reuse the original BaseSrvFindSharedWowBySequence(wowGeneration) with another Check, not a second
         * worker or a fixture-authored task record. */
        CHECK(OpenNtBaseEncodeCheckCommand(&check,11,launcherGeneration,NULL,0,&wireBytes));
        free(wire);wire=malloc(wireBytes);
        CHECK(wire && OpenNtBaseEncodeCheckCommand(&check,11,launcherGeneration,
            wire,wireBytes,&wireBytes));
        CHECK(OpenNtBaseServiceCheck(launcher,GetCurrentProcessId(),launcherGeneration,
            wire,wireBytes,answer,answerBytes,&answerBytes,&parentEvent,&parentReceipt)==ERROR_SUCCESS);
        CHECK(OpenNtBaseApplyCheckReply(answer,answerBytes,launcherGeneration,11,&reply));
        CHECK(reply.ReturnValue==STATUS_SUCCESS && reply.u.CheckVDM.VDMState==VDM_PRESENT_AND_READY);
        wowTask=reply.u.CheckVDM.iTask;
        CHECK(wowTask!=oldTask && parentReceipt!=oldReceipt);
        CHECK(OpenNtBaseServiceWowStartup(launcher,GetCurrentProcessId(),launcherGeneration,
            oldReceipt,&wowStartup,&wowStarted)==ERROR_ACCESS_DENIED && !wowStartup);
        CHECK(OpenNtBaseServiceWowStartup(launcher,GetCurrentProcessId(),launcherGeneration,
            parentReceipt,&wowStartup,&wowStarted)==ERROR_SUCCESS && !wowStarted);
        CHECK(WaitForSingleObject(wowStartup,0)==WAIT_TIMEOUT);
        CHECK(OpenNtBaseServiceGet(wowWorker,wowChild.dwProcessId,wowGeneration,getWire,getWireBytes,
            &getAnswer,&wireBytes,&getWait,standard,&standardCount)==ERROR_SUCCESS);
        CHECK(getAnswer && !getWait && !standardCount);
        OpenNtBaseServiceReleaseCommandReply(getAnswer);getAnswer=NULL;
        CHECK(OpenNtBaseServiceWowStarted(wowWorker,wowChild.dwProcessId,wowGeneration,
            wowTask)==ERROR_SUCCESS);
        CHECK(WaitForSingleObject(wowStartup,0)==WAIT_OBJECT_0);
        CHECK(WaitForSingleObject(parentEvent,0)==WAIT_TIMEOUT);
        CloseHandle(wowStartup);wowStartup=NULL;
        CHECK(OpenNtBaseServiceExit(wowWorker,wowChild.dwProcessId,wowGeneration,TRUE,wowTask,
            &closeWowWait)==ERROR_SUCCESS && !closeWowWait);
        CHECK(WaitForSingleObject(parentEvent,0)==WAIT_OBJECT_0);
        puts("PASS reused WOW gets a fresh receipt/latch; stale startup identity rejected");
        puts("PASS reused WOW receipt mismatch, retired task and worker reuse checked");
    }
    /* Original failed-exec removes a dispatched task without InitTask. Its
     * zero WOW completion must not become a positive startup receipt. */
    { BOOL closeWowWait=FALSE;
    CHECK(OpenNtBaseEncodeCheckCommand(&check,12,launcherGeneration,NULL,0,&wireBytes));
    free(wire);wire=malloc(wireBytes);
    CHECK(wire && OpenNtBaseEncodeCheckCommand(&check,12,launcherGeneration,wire,wireBytes,&wireBytes));
    CHECK(OpenNtBaseServiceCheck(launcher,GetCurrentProcessId(),launcherGeneration,
        wire,wireBytes,answer,answerBytes,&answerBytes,&parentEvent,&parentReceipt)==ERROR_SUCCESS);
    CHECK(OpenNtBaseApplyCheckReply(answer,answerBytes,launcherGeneration,12,&reply));
    CHECK(reply.ReturnValue==STATUS_SUCCESS && reply.u.CheckVDM.VDMState==VDM_PRESENT_AND_READY);
    wowTask=reply.u.CheckVDM.iTask;
    CHECK(OpenNtBaseServiceGet(wowWorker,wowChild.dwProcessId,wowGeneration,getWire,getWireBytes,
        &getAnswer,&wireBytes,&getWait,standard,&standardCount)==ERROR_SUCCESS);
    CHECK(getAnswer && !getWait && !standardCount);
    OpenNtBaseServiceReleaseCommandReply(getAnswer);getAnswer=NULL;
    CHECK(OpenNtBaseServiceExit(wowWorker,wowChild.dwProcessId,wowGeneration,TRUE,wowTask,
        &closeWowWait)==ERROR_SUCCESS && !closeWowWait);
    CHECK(WaitForSingleObject(parentEvent,0)==WAIT_OBJECT_0);
    CHECK(OpenNtBaseServiceWowStartup(launcher,GetCurrentProcessId(),launcherGeneration,
        parentReceipt,&wowStartup,&wowStarted)==ERROR_SUCCESS && !wowStarted);
    CHECK(WaitForSingleObject(wowStartup,0)==WAIT_TIMEOUT);
    CHECK(OpenNtBaseServiceWowStarted(wowWorker,wowChild.dwProcessId,wowGeneration,
        wowTask)==ERROR_INVALID_STATE);
    CloseHandle(wowStartup);wowStartup=NULL;
    puts("PASS failed WOW completion has no startup acknowledgement; late report rejected");
    }
    {
        HANDLE shutdown=NULL;
        PSHAREDWOWRECORD original_head=BaseSrvFindSharedWowBySequence(wowGeneration);
        CHECK(original_head && original_head->SequenceNumber==wowGeneration);
        CHECK(!fixture_connection_control(FALSE,wowWorker,wowChild.dwProcessId,wowGeneration,&shutdown));
        CHECK(!OpenNtBaseServiceTerminateWorker(service,wowChild.dwProcessId));
        CHECK(WaitForSingleObject(shutdown,0)==WAIT_OBJECT_0);
        CHECK(OpenNtBaseEncodeCheckCommand(&check,13,launcherGeneration,NULL,0,&wireBytes));
        free(wire);wire=malloc(wireBytes);
        CHECK(wire && OpenNtBaseEncodeCheckCommand(&check,13,launcherGeneration,wire,wireBytes,&wireBytes));
        CHECK(OpenNtBaseServiceCheck(launcher,GetCurrentProcessId(),launcherGeneration,
            wire,wireBytes,answer,answerBytes,&answerBytes,&parentEvent,&parentReceipt)==ERROR_NOT_READY);
        CHECK(BaseSrvFindSharedWowBySequence(wowGeneration)==original_head && !BaseSrvFindSharedWowBySequence(wowGeneration)->pWOWRecord);
        CloseHandle(shutdown);
        puts("PASS closing original WOW head rejects new task without publishing a record");
    }
    CHECK(OpenNtBaseServiceDisconnect(wowWorker)==ERROR_SUCCESS);wowWorker=NULL;
    CloseHandle(wowContext);CloseHandle(wowFrontend);wowContext=wowFrontend=NULL;
    CHECK(OpenNtBaseServiceReleaseReservation(launcher,GetCurrentProcessId(),launcherGeneration,wowReservation)==ERROR_SUCCESS);
    TerminateProcess(wowChild.hProcess,0);WaitForSingleObject(wowChild.hProcess,INFINITE);
    CloseHandle(wowChild.hThread);CloseHandle(wowChild.hProcess);wowChild.hThread=wowChild.hProcess=NULL;
    Sleep(100);
    /* Launcher dies after Check/Prepare but before worker Connect. Exercise
     * the same Disconnect entry used by real RPC rundown, including original
     * UndoCreation and termination of the still-suspended, unclaimed child. */
    CHECK(OpenNtBaseEncodeCheckCommand(&check,8,launcherGeneration,NULL,0,&wireBytes));
    free(wire);wire=malloc(wireBytes);
    CHECK(wire && OpenNtBaseEncodeCheckCommand(&check,8,launcherGeneration,wire,wireBytes,&wireBytes));
    CHECK(OpenNtBaseServiceCheck(launcher,GetCurrentProcessId(),launcherGeneration,
        wire,wireBytes,answer,answerBytes,&answerBytes,&parentEvent,&parentReceipt)==ERROR_SUCCESS);
    CHECK(OpenNtBaseApplyCheckReply(answer,answerBytes,launcherGeneration,8,&reply));
    CHECK(reply.ReturnValue==STATUS_SUCCESS && reply.u.CheckVDM.VDMState==VDM_NOT_PRESENT);
    CHECK(OpenNtBaseServiceCreateReservation(launcher,GetCurrentProcessId(),launcherGeneration,
        reply.u.CheckVDM.iTask,&wowReservation)==ERROR_SUCCESS);
    CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED,NULL,NULL,&startup,&wowChild));
    CHECK(OpenNtBaseServicePrepareWorker(launcher,GetCurrentProcessId(),launcherGeneration,
        wowReservation,wowChild.hProcess)==ERROR_SUCCESS);
    CHECK(OpenNtBaseServiceDisconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
    CHECK(WaitForSingleObject(wowChild.hProcess,5000)==WAIT_OBJECT_0);
    CloseHandle(wowChild.hThread);CloseHandle(wowChild.hProcess);
    wowChild.hThread=wowChild.hProcess=NULL;
    CHECK(OpenNtBaseServiceIsEmpty(service));
    CHECK(OpenNtBaseServiceStop(service));service=NULL;
    WaitForSingleObject(child.hProcess,INFINITE);
    CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
    if (laterChild.hThread) CloseHandle(laterChild.hThread);
    if (laterChild.hProcess) CloseHandle(laterChild.hProcess);
    free(updateAnswer);free(answer);free(wire);
    puts("PASS: original Check/Update/Get/ExitVDM lifecycle completes through authenticated worker binding");
    return 0;
}
