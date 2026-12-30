int ntsrv_exe_test_frontend_chains(void);
int ntsrv_exe_test_frontend_instances(void);
#include <service_internal.h>
#include "join_fixture.h"
#include "common/protocol/frontend_lifecycle_interface.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

DWORD ntsrv_exe_test_connection_control(BOOL,ntsrv_exe_base_connection *,DWORD,DWORD,HANDLE *);

/* Test-only entry to the actual private copied queue/take implementation.
 * Real RPC authentication/startup remains covered by cross-process fixtures. */
DWORD ntsrv_exe_test_frontend_notification_denied(ntsrv_exe_base_connection *,DWORD,DWORD,DWORD,BOOL,BOOL *);
int ntsrv_exe_test_io_authority(void);
int ntsrv_exe_test_route_cancellation(void);
int ntsrv_exe_test_prepared_native_root_loss(void);
int ntsrv_exe_test_parent_resume_origin(void);
int ntsrv_exe_test_shared_worker_residency(void);
int ntsrv_exe_test_management_gui(void);
int ntsrv_exe_test_borrowed_console_identity_loss(void);
int ntsrv_exe_test_native_command_distinct_context(void);
static const WCHAR ntsrv_exe_test_native_payload[]=L"NTC";
#define NTSRV_EXE_TEST_NATIVE_CUI_TYPE (sizeof(void *)==8 ? \
    COMMON_PROTOCOL_NATIVE_LAUNCH_WIN64_CUI : COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI)
static DWORD ntsrv_exe_test_native_request;
static DWORD ntsrv_exe_test_queue_native_fixture(ntsrv_exe_base_connection *connection,DWORD pid,
    DWORD generation,HANDLE capability,PCWSTR command)
{
    common_codec_run16_native_start payload={L"fixture.exe",command,L".",L""};
    VDM_NATIVE view;
    DWORD error=common_codec_native_launch_view(&view,&payload);
    if(error)return error;
    return ntsrv_exe_service_queue_native_command(connection,pid,generation,
        COMMON_CODEC_NATIVE_REQUEST_LAUNCH,capability,&view);
}
static DWORD ntsrv_exe_test_take_native_fixture(ntsrv_exe_base_connection *connection,DWORD pid,
    DWORD generation,VDM_NATIVE *start,HANDLE *sender,HANDLE *execution,HANDLE *frontend)
{
    DWORD caller_generation=0;
    return ntsrv_exe_service_take_native_command(connection,pid,generation,start,
        sender,execution,frontend,&ntsrv_exe_test_native_request,&caller_generation);
}
#include "common/protocol/frontend_protocol_interface.h"
#define NTSRV_EXE_TEST_COMPLETE_TEST_REQUEST(a,b,c) \
    ntsrv_exe_base_service_complete_native_request(a,b,c,ntsrv_exe_test_native_request,37,0,0)

#define NTSRV_EXE_TEST_CHECK(value) do { if (!(value)) { fprintf(stderr,"FAIL %d\\n",__LINE__);return 1; } } while (0)

/* A signalled process does not imply completion of its registered wait.
 * The worker exit callback removes the watch and wakes frontend_changed
 * under this lock. Join one worker or drain all watches before shutdown. */
static BOOL ntsrv_exe_test_wait_retirement(ntsrv_exe_base_service *service,DWORD generation)
{
    ULONGLONG deadline=GetTickCount64()+5000;
    BOOL retired;
    EnterCriticalSection(&service->lock);
    for(;;) {
        retired=generation ? !ntsrv_exe_service_find_worker_watch(service,generation)
                           : IsListEmpty(&service->worker_watches);
        ULONGLONG now=GetTickCount64();
        if(retired || now>=deadline)break;
        if(!SleepConditionVariableCS(&service->frontend_changed,&service->lock,(DWORD)(deadline-now))
            && GetLastError()!=ERROR_TIMEOUT)break;
    }
    LeaveCriticalSection(&service->lock);
    return retired;
}

/* This in-process fixture is the trusted service producer, not an RPC client.
 * Seed the same exact-object admission used by StartFrontend. Keep real
 * ungranted registration coverage in the broker bootstrap RPC fixture. */
static DWORD ntsrv_exe_test_register_admitted(ntsrv_exe_base_connection *root,DWORD pid,DWORD generation,HANDLE capability)
{
    common_frontend_key key;
    HANDLE changed=NULL;
    DWORD error=ntsrv_exe_base_service_register_frontend_root(root,pid,generation,capability,&key,&changed);
    NTSRV_EXE_TEST_CHECK(error ? !changed : changed && key.instance==root->frontend.key.instance);
    if(changed)CloseHandle(changed);
    return error;
}
static DWORD ntsrv_exe_test_register_root(ntsrv_exe_base_connection *root,DWORD pid,
    DWORD generation,HANDLE capability)
{
    HANDLE process=NULL;
    DWORD error=ntsrv_exe_base_service_retain_peer(root,pid,generation,&process);
    if(error)return error;
    error=ntsrv_exe_broker_frontend_admit(root,pid,generation,process,capability,capability,NULL);
    if(!error) {
        error=ntsrv_exe_test_register_admitted(root,pid,generation,capability);
        ntsrv_exe_broker_frontend_clear_admission(root);
    }
    CloseHandle(process);
    return error;
}
#define ntsrv_exe_base_service_register_frontend_root(a,b,c,d) ntsrv_exe_test_register_root(a,b,c,d)

static int ntsrv_exe_test_frontend_pair(HANDLE *server,HANDLE *client)
{
    char name[96];
    sprintf_s(name,sizeof(name),"\\\\.\\pipe\\ntvdm-frontend-test-%lu",GetCurrentProcessId());
    /* Both ends belong to this fixture.  Let the host create the ordinary
     * same-token pipe ACL; a hand-built descriptor has no owner and can be
     * denied by the restricted runner despite its NULL DACL. */
    *server=CreateNamedPipeA(name,PIPE_ACCESS_DUPLEX|FILE_FLAG_FIRST_PIPE_INSTANCE,
        PIPE_TYPE_BYTE|PIPE_WAIT,1,1024,1024,0,NULL);
    NTSRV_EXE_TEST_CHECK(*server!=INVALID_HANDLE_VALUE);
    /* The pipe endpoint needs byte read/write only.  GENERIC_* also asks this
     * restricted test token for metadata rights which the pipe DACL need not
     * grant, turning an otherwise valid in-process frontend pair into ACCESS_DENIED. */
    *client=CreateFileA(name,FILE_READ_DATA|FILE_WRITE_DATA,0,NULL,OPEN_EXISTING,0,NULL);
    NTSRV_EXE_TEST_CHECK(*client!=INVALID_HANDLE_VALUE);
    NTSRV_EXE_TEST_CHECK(ConnectNamedPipe(*server,NULL) || GetLastError()==ERROR_PIPE_CONNECTED);
    return 0;
}

typedef struct ntsrv_exe_test_frontend_wait_state {
    ntsrv_exe_base_connection *connection;
    DWORD pid,generation,error,frontend_generation;
    HANDLE pipe,frontend,ready;
} ntsrv_exe_test_frontend_wait_state;
static DWORD WINAPI ntsrv_exe_test_frontend_wait(void *context)
{
    ntsrv_exe_test_frontend_wait_state *test=context;
    test->error=ntsrv_exe_base_service_wait_frontend(test->connection,test->pid,test->generation,
        &test->pipe,&test->frontend,&test->frontend_generation,&test->ready);
    return 0;
}

typedef struct ntsrv_exe_test_rundown_race {
    ntsrv_exe_base_connection *connection;
    HANDLE ready,go;
    DWORD error;
} ntsrv_exe_test_rundown_race;
static DWORD WINAPI ntsrv_exe_test_competing_rundown(void *context)
{
    ntsrv_exe_test_rundown_race *test=context;
    if (!SetEvent(test->ready) || WaitForSingleObject(test->go,5000)!=WAIT_OBJECT_0)
        return ERROR_TIMEOUT;
    test->error=ntsrv_exe_base_service_disconnect(test->connection);
    return 0;
}

typedef struct ntsrv_exe_test_native_close {
    HANDLE stop,closed,process;
    DWORD observed;
} ntsrv_exe_test_native_close;

static DWORD WINAPI ntsrv_exe_test_acknowledge_native_close(void *context)
{
    ntsrv_exe_test_native_close *test=context;
    test->observed=WaitForSingleObject(test->stop,5000);
    if(test->observed!=WAIT_OBJECT_0)return ERROR_TIMEOUT;
    if(!TerminateProcess(test->process,ERROR_CANCELLED))return GetLastError();
    return SetEvent(test->closed) ? ERROR_SUCCESS : GetLastError();
}

typedef struct ntsrv_exe_test_frontend_close {
    ntsrv_exe_base_connection *root;
    HANDLE changed,process;
    DWORD pid,generation;
} ntsrv_exe_test_frontend_close;
static DWORD WINAPI ntsrv_exe_test_acknowledge_frontend_close(void *context)
{
    ntsrv_exe_test_frontend_close *test=context;
    DWORD closing=0,error;
    if(WaitForSingleObject(test->changed,5000)!=WAIT_OBJECT_0)return ERROR_TIMEOUT;
    error=ntsrv_exe_base_service_retire_workerless_frontend(test->root,test->pid,test->generation,&closing);
    if(error || closing!=COMMON_PROTOCOL_FRONTEND_RETIRE_RETURN_CONSOLE)return error ? error : ERROR_INVALID_STATE;
    error=ntsrv_exe_base_service_frontend_close_quiesced(test->root,test->pid,test->generation);
    if(error)return error;
    error=ntsrv_exe_base_service_reconcile_frontends(test->root->service);
    if(error)return error;
    error=ntsrv_exe_base_service_retire_workerless_frontend(test->root,test->pid,test->generation,&closing);
    if(error || closing!=COMMON_PROTOCOL_FRONTEND_RETIRE_FINAL_CLOSE)return error ? error : ERROR_INVALID_STATE;
    return TerminateProcess(test->process,ERROR_CANCELLED) ? ERROR_SUCCESS : GetLastError();
}

static int ntsrv_exe_test_management_frontend_close(void)
{
    ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();
    ntsrv_exe_base_connection *root=NULL;
    PROCESS_INFORMATION child={0};STARTUPINFOA startup={sizeof(startup)};
    HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL),changed=NULL,thread;
    char image[MAX_PATH],command[MAX_PATH+32];
    DWORD generation=0,exit=ERROR_GEN_FAILURE;
    ntsrv_exe_base_worker_info *tree=NULL;
    uint64_t epoch=0;uint32_t count=0;
    ntsrv_exe_test_frontend_close actor={0};
    NTSRV_EXE_TEST_CHECK(service && capability && GetModuleFileNameA(NULL,image,MAX_PATH));
    sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",image);
    NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|DETACHED_PROCESS,
        NULL,NULL,&startup,&child));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,child.hProcess,&root,&generation));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_register_frontend_root(root,child.dwProcessId,generation,capability));
    /* Borrow the same clock source for a second row to force a timestamp
     * tie. Only the snapshot sees this row, never registration or close. */
    {
        ntsrv_exe_base_connection tie={0};
        tie.service=service;tie.frontend.owner=&tie;
        tie.process.SequenceNumber=generation+1;
        tie.process.ProcessHandle=child.hProcess;
        tie.frontend.capability=capability;
        tie.frontend.closing=TRUE;
        EnterCriticalSection(&service->lock);
        InsertTailList(&service->connections,&tie.service_link);
        DWORD error=ntsrv_exe_base_service_snapshot_copy(service,&epoch,&tree,&count);
        RemoveEntryList(&tie.service_link);
        LeaveCriticalSection(&service->lock);
        NTSRV_EXE_TEST_CHECK(!error && count==2 && tree[0].started_filetime &&
            tree[0].started_filetime==tree[1].started_filetime &&
            tree[0].key.generation==generation && tree[1].key.generation==generation+1 &&
            tree[1].display_state==COMMON_PROTOCOL_MANAGEMENT_CLOSING);
        free(tree);tree=NULL;
    }
    NTSRV_EXE_TEST_CHECK(DuplicateHandle(GetCurrentProcess(),root->frontend.state_changed,GetCurrentProcess(),&changed,SYNCHRONIZE,FALSE,0));
    while(WaitForSingleObject(changed,0)==WAIT_OBJECT_0) {}
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_snapshot_copy(service,&epoch,&tree,&count) && count==1);
    NTSRV_EXE_TEST_CHECK(tree[0].key.category==COMMON_PROTOCOL_MANAGEMENT_FRONTEND && tree[0].actions==COMMON_PROTOCOL_MANAGEMENT_CAN_CLOSE);
    {
        ntsrv_exe_base_management_key stale=tree[0].key;
        ++stale.generation;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_close_management_node(service,&stale)==ERROR_NOT_FOUND);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(changed,0)==WAIT_TIMEOUT);
    }
    actor.root=root;actor.changed=changed;actor.process=child.hProcess;
    actor.pid=child.dwProcessId;actor.generation=generation;
    thread=CreateThread(NULL,0,ntsrv_exe_test_acknowledge_frontend_close,&actor,0,NULL);NTSRV_EXE_TEST_CHECK(thread);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_close_management_node(service,&tree[0].key));
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0 && GetExitCodeThread(thread,&exit) && !exit);
    /* Accepted RPC no longer supplies a process-exit wait for the observer. */
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,10000)==WAIT_OBJECT_0);
    free(tree);tree=NULL;
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_snapshot_copy(service,&epoch,&tree,&count) && !count && !tree);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(root));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_is_empty(service) && ntsrv_exe_base_service_stop(service));
    CloseHandle(thread);CloseHandle(changed);CloseHandle(capability);
    CloseHandle(child.hThread);CloseHandle(child.hProcess);
    puts("PASS management frontend: stale selector has no wake, authoritative closing instruction, wait outside lock, actual exit");
    return 0;
}

typedef struct ntsrv_exe_test_frontend_completion_call {
    ntsrv_exe_base_connection *caller;
    DWORD pid,generation,error;
    HANDLE done;
} ntsrv_exe_test_frontend_completion_call;

static DWORD WINAPI ntsrv_exe_test_call_frontend_completion(void *context)
{
    ntsrv_exe_test_frontend_completion_call *call=context;
    call->error=ntsrv_exe_base_service_wait_frontend_console_restored(call->caller,
        call->pid,call->generation);
    SetEvent(call->done);
    return call->error;
}

/* Production service policy with real events/threads. The test supplies the
 * authenticated lease relationship; it does not replace the completion path. */
static int ntsrv_exe_test_frontend_completion_barrier(void)
{
    ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();
    ntsrv_exe_base_connection *root=NULL,*caller=NULL;
    PROCESS_INFORMATION child={0};STARTUPINFOA startup={sizeof(startup)};
    HANDLE self=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,GetCurrentProcessId());
    HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL),thread;
    DWORD root_generation=0,generation=0;
    char image[MAX_PATH],command[MAX_PATH+32];ntsrv_exe_test_frontend_completion_call call={0};
    NTSRV_EXE_TEST_CHECK(service && self && capability && GetModuleFileNameA(NULL,image,MAX_PATH));
    sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",image);
    NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|DETACHED_PROCESS,
        NULL,NULL,&startup,&child));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,self,&caller,&generation));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,child.hProcess,&root,&root_generation));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_register_frontend_root(root,child.dwProcessId,root_generation,capability));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wait_frontend_console_restored(caller,GetCurrentProcessId(),generation+1)==ERROR_ACCESS_DENIED);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_wait_frontend_console_restored(caller,GetCurrentProcessId(),generation));
    root->frontend.native.creator_generation=generation;
    root->frontend.native.restored=CreateEventW(NULL,TRUE,FALSE,NULL);
    NTSRV_EXE_TEST_CHECK(root->frontend.state_changed && root->frontend.native.restored);
    NTSRV_EXE_TEST_CHECK(ResetEvent(root->frontend.state_changed));
    caller->retained_frontend_root=root->frontend.key.instance;
    /* A nested participant neither waits for nor retires the outer lease. */
    root->retained_frontend_root=root->frontend.key.instance;
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_wait_frontend_console_restored(root,child.dwProcessId,root_generation));
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(root->frontend.state_changed,0)==WAIT_TIMEOUT);
    call.caller=caller;call.pid=GetCurrentProcessId();call.generation=generation;
    call.done=CreateEventW(NULL,TRUE,FALSE,NULL);NTSRV_EXE_TEST_CHECK(call.done);
    thread=CreateThread(NULL,0,ntsrv_exe_test_call_frontend_completion,&call,0,NULL);NTSRV_EXE_TEST_CHECK(thread);
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(root->frontend.state_changed,5000)==WAIT_OBJECT_0);
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(call.done,0)==WAIT_TIMEOUT);
    EnterCriticalSection(&service->lock);
    root->frontend.close_draining=root->frontend.native.close_return_required=TRUE;
    root->frontend.close_requested=TRUE;
    LeaveCriticalSection(&service->lock);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_console_restored(root,child.dwProcessId,root_generation)==ERROR_INVALID_STATE);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_close_quiesced(root,child.dwProcessId,root_generation));
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(call.done,0)==WAIT_TIMEOUT);
    {
        DWORD action=MAXDWORD;
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_retire_workerless_frontend(root,child.dwProcessId,root_generation,&action));
        NTSRV_EXE_TEST_CHECK(action==COMMON_PROTOCOL_FRONTEND_RETIRE_NONE);
    }
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_close_quiesced(root,child.dwProcessId,root_generation));
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(call.done,0)==WAIT_TIMEOUT);
    EnterCriticalSection(&service->lock);
    root->frontend.close_draining=root->frontend.native.close_return_required=FALSE;
    root->frontend.closing=TRUE;
    LeaveCriticalSection(&service->lock);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_console_restored(root,child.dwProcessId,root_generation));
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(call.done,5000)==WAIT_OBJECT_0 && !call.error);
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(root));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_wait_frontend_console_restored(caller,GetCurrentProcessId(),generation));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(caller));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_stop(service));
    NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,0));
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
    CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
    CloseHandle(capability);CloseHandle(thread);CloseHandle(call.done);
    puts("PASS service-owned request completion: nested no-op, prepare not final, final ack survives root rundown");
    return 0;
}

static BOOL ntsrv_exe_test_authority_process(PROCESS_INFORMATION *process);

/* Only the identity survives a service stop. Never resume this process or
 * register a wait on it that needs real process death to finish the case. */
static BOOL ntsrv_exe_test_borrow_identity(PROCESS_INFORMATION *identity,PROCESS_INFORMATION *peer)
{
    if(!identity->hProcess && !ntsrv_exe_test_authority_process(identity))return FALSE;
    *peer=*identity;
    return WaitForSingleObject(peer->hProcess,0)==WAIT_TIMEOUT;
}

/* The service owns one close transaction.  A lifecycle sweep during the
 * acknowledgement barrier must not translate it into ordinary worker-close;
 * elapsed time cannot advance it; acknowledgement and real worker exit do. */
static int ntsrv_exe_test_management_frontend_close_ordering(unsigned phase,unsigned competing,
    PROCESS_INFORMATION *identity)
{
    BOOL preparing=competing==6;
    BOOL worker_console=competing==5;
    BOOL self_exit=competing>=3;
    ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();
    ntsrv_exe_base_connection *root=NULL,*worker=NULL;
    PROCESS_INFORMATION root_child={0},worker_child={0};
    BOOL real_exit=phase==1 || (!phase && !competing);
    HANDLE exited=NULL;
    ntsrv_exe_base_worker_watch watch={0};
    HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL);
    DWORD root_generation=0,worker_generation=0,action=0;
    ntsrv_exe_base_worker_info *tree=NULL;ntsrv_exe_base_management_key key={0},worker_key={0};
    uint64_t epoch=0;uint32_t count=0,index;
    ULONGLONG before;
    NTSRV_EXE_TEST_CHECK(service && capability);
    if(real_exit) {
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_authority_process(&root_child));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_authority_process(&worker_child));
    } else {
        root_child.hProcess=GetCurrentProcess();
        root_child.dwProcessId=GetCurrentProcessId();
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_borrow_identity(identity,&worker_child));
    }
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,root_child.hProcess,&root,&root_generation));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,worker_child.hProcess,&worker,&worker_generation));
    worker->native_worker=TRUE;worker->registered_worker=!preparing;
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_register_frontend_root(root,root_child.dwProcessId,root_generation,capability));
    watch.process=worker->process;watch.service=service;watch.kind=NTSRV_EXE_BASE_WORKER_NATIVE;
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_service_bind_frontend_watch(&watch,&root->frontend));
    watch.shutdown=CreateEventW(NULL,TRUE,FALSE,NULL);
    watch.console_close=CreateEventW(NULL,TRUE,FALSE,NULL);
    watch.wow_task_close=CreateEventW(NULL,TRUE,FALSE,NULL);
    NTSRV_EXE_TEST_CHECK(watch.shutdown && watch.console_close && watch.wow_task_close);
    EnterCriticalSection(&service->lock);InsertTailList(&service->worker_watches,&watch.link);
    LeaveCriticalSection(&service->lock);
    if(preparing) {
        HANDLE shutdown=NULL,console_close=NULL,task_close=NULL,saved=watch.console_close;
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connection_controls(root,root_child.dwProcessId,
            root_generation,&shutdown,&console_close,&task_close) && !shutdown && !console_close && !task_close);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_connection_controls(worker,worker_child.dwProcessId,
            worker_generation+1,&shutdown,&console_close,&task_close)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(!shutdown && !console_close && !task_close);
        watch.console_close=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_connection_controls(worker,worker_child.dwProcessId,
            worker_generation,&shutdown,&console_close,&task_close)==ERROR_INVALID_HANDLE);
        NTSRV_EXE_TEST_CHECK(!shutdown && !console_close && !task_close); /* Roll back the first duplicate. */
        watch.console_close=saved;
        watch.wow=TRUE;
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connection_controls(worker,worker_child.dwProcessId,
            worker_generation,&shutdown,&console_close,&task_close) && shutdown && !console_close && task_close);
        NTSRV_EXE_TEST_CHECK(!SetEvent(shutdown) && GetLastError()==ERROR_ACCESS_DENIED);
        CloseHandle(shutdown);CloseHandle(task_close);shutdown=task_close=NULL;watch.wow=FALSE;
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connection_controls(worker,worker_child.dwProcessId,
            worker_generation,&shutdown,&console_close,&task_close) && shutdown && console_close && !task_close);
        NTSRV_EXE_TEST_CHECK(!SetEvent(console_close) && GetLastError()==ERROR_ACCESS_DENIED);
        CloseHandle(shutdown);CloseHandle(console_close);
        puts("PASS atomic connection controls: identity, role, wait-only rights and partial rollback");
    }
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_snapshot_copy(service,&epoch,&tree,&count));
    for(index=0;index<count;++index)
        if(tree[index].key.category==COMMON_PROTOCOL_MANAGEMENT_FRONTEND)key=tree[index].key;
        else if(tree[index].key.category==COMMON_PROTOCOL_MANAGEMENT_WORKER)worker_key=tree[index].key;
    NTSRV_EXE_TEST_CHECK(key.category==COMMON_PROTOCOL_MANAGEMENT_FRONTEND);
    if(self_exit) {
        competing=preparing ? 1 : worker_console ? 0 : competing-2;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_request_participant_exit(root,root_child.dwProcessId,root_generation+1,COMMON_PROTOCOL_EXIT_PARTICIPANT)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_request_participant_exit(worker,worker_child.dwProcessId,worker_generation+1,COMMON_PROTOCOL_EXIT_CONSOLE)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_request_participant_exit(worker,worker_child.dwProcessId,worker_generation,MAXDWORD)==ERROR_INVALID_PARAMETER);
        watch.wow=TRUE;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_request_participant_exit(worker,worker_child.dwProcessId,worker_generation,COMMON_PROTOCOL_EXIT_CONSOLE)==ERROR_NOT_SUPPORTED);
        watch.wow=FALSE;watch.native_gui_launcher=TRUE;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_request_participant_exit(worker,worker_child.dwProcessId,worker_generation,COMMON_PROTOCOL_EXIT_CONSOLE)==ERROR_NOT_SUPPORTED);
        ntsrv_exe_frontend_association *saved_association=watch.frontend_association;
        watch.native_gui_launcher=FALSE;watch.frontend_root_generation=0;watch.frontend_association=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_request_participant_exit(worker,worker_child.dwProcessId,worker_generation,COMMON_PROTOCOL_EXIT_CONSOLE)==ERROR_NOT_READY);
        watch.frontend_root_generation=root_generation;watch.frontend_association=saved_association;
        NTSRV_EXE_TEST_CHECK(!root->frontend.close_requested);
        NTSRV_EXE_TEST_CHECK(watch.close_kind==NTSRV_EXE_WORKER_CLOSE_NONE);
    }
    if(competing==1) {
        NTSRV_EXE_TEST_CHECK(!(self_exit ? ntsrv_exe_base_service_request_participant_exit(worker,worker_child.dwProcessId,worker_generation,COMMON_PROTOCOL_EXIT_PARTICIPANT) :
            ntsrv_exe_base_service_close_management_node(service,&worker_key)));
        NTSRV_EXE_TEST_CHECK(watch.close_kind==NTSRV_EXE_WORKER_CLOSE_WORKER);
        if(preparing) {
            HANDLE late_receiver=NULL;
            NTSRV_EXE_TEST_CHECK(!worker->registered_worker);
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_connection_control(FALSE,worker,worker_child.dwProcessId,
                worker_generation,&late_receiver));
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(late_receiver,0)==WAIT_OBJECT_0);
            CloseHandle(late_receiver);
        }
    }
    before=GetTickCount64();
    NTSRV_EXE_TEST_CHECK(!(worker_console ? ntsrv_exe_base_service_request_participant_exit(worker,worker_child.dwProcessId,worker_generation,COMMON_PROTOCOL_EXIT_CONSOLE) :
        self_exit ? ntsrv_exe_base_service_request_participant_exit(root,root_child.dwProcessId,root_generation,COMMON_PROTOCOL_EXIT_PARTICIPANT) :
        ntsrv_exe_base_service_close_management_node(service,&key)));
    if(competing==2) {
        NTSRV_EXE_TEST_CHECK(!(self_exit ? ntsrv_exe_base_service_request_participant_exit(worker,worker_child.dwProcessId,worker_generation,COMMON_PROTOCOL_EXIT_PARTICIPANT) :
            ntsrv_exe_base_service_close_management_node(service,&worker_key)));
        NTSRV_EXE_TEST_CHECK(watch.close_kind==NTSRV_EXE_WORKER_CLOSE_CONSOLE);
    }
    NTSRV_EXE_TEST_CHECK(GetTickCount64()-before<1000); /* No requester-held lifetime wait. */
    if(worker_console)
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_request_participant_exit(worker,worker_child.dwProcessId,worker_generation,COMMON_PROTOCOL_EXIT_CONSOLE));
    if(self_exit) {
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_request_participant_exit(worker,worker_child.dwProcessId,worker_generation,COMMON_PROTOCOL_EXIT_PARTICIPANT));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_request_participant_exit(root,root_child.dwProcessId,root_generation,COMMON_PROTOCOL_EXIT_PARTICIPANT));
    }
    NTSRV_EXE_TEST_CHECK(root->frontend.close_requested);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_close_management_node(service,&key));
    NTSRV_EXE_TEST_CHECK(root->frontend.close_requested); /* Duplicate preserves the same transaction. */
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
    NTSRV_EXE_TEST_CHECK(root->frontend.close_draining);
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(watch.console_close,0)==WAIT_TIMEOUT);
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(watch.shutdown,0)==(competing==1 ? WAIT_OBJECT_0 : WAIT_TIMEOUT));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_retire_workerless_frontend(root,root_child.dwProcessId,root_generation,&action));
    NTSRV_EXE_TEST_CHECK(action==COMMON_PROTOCOL_FRONTEND_RETIRE_RETURN_CONSOLE);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_console_restored(root,root_child.dwProcessId,root_generation)==ERROR_INVALID_STATE);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_close_quiesced(root,root_child.dwProcessId,root_generation+1)==ERROR_ACCESS_DENIED);
    if(phase==2) {
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
        NTSRV_EXE_TEST_CHECK(root->frontend.close_requested && root->frontend.close_draining);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(watch.console_close,0)==WAIT_TIMEOUT);
    }
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_close_quiesced(root,root_child.dwProcessId,root_generation));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_close_quiesced(root,root_child.dwProcessId,root_generation));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(watch.console_close,0)==(competing==1 ? WAIT_TIMEOUT : WAIT_OBJECT_0));
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(watch.shutdown,0)==(competing==1 ? WAIT_OBJECT_0 : WAIT_TIMEOUT));
    if(phase==1) {
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
        NTSRV_EXE_TEST_CHECK(root->frontend.close_requested && root->frontend.close_draining);
        NTSRV_EXE_TEST_CHECK(TerminateProcess(root_child.hProcess,ERROR_CANCELLED));
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(root_child.hProcess,5000)==WAIT_OBJECT_0);
        /* Real context rundown removes the root, unlike merely marking its
         * process dead. The retained worker must not receive a new close kind. */
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(root));root=NULL;
        if(competing==2)NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_close_management_node(service,&worker_key));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(watch.shutdown,0)==WAIT_TIMEOUT);
    }
    if(real_exit) {
        NTSRV_EXE_TEST_CHECK(TerminateProcess(worker_child.hProcess,ERROR_CANCELLED));
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(worker_child.hProcess,5000)==WAIT_OBJECT_0);
    } else {
        /* Identity and access checks are complete. Only the manually linked
         * watch's wait state participates in the final drain. */
        exited=CreateEventW(NULL,TRUE,TRUE,NULL);
        NTSRV_EXE_TEST_CHECK(exited);
        EnterCriticalSection(&service->lock);
        watch.process.ProcessHandle=exited;
        LeaveCriticalSection(&service->lock);
    }
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
    if(root)NTSRV_EXE_TEST_CHECK(!root->frontend.close_draining && root->frontend.closing);
    if(phase!=1) {
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_retire_workerless_frontend(root,root_child.dwProcessId,root_generation,&action));
        NTSRV_EXE_TEST_CHECK(action==COMMON_PROTOCOL_FRONTEND_RETIRE_FINAL_CLOSE);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_close_quiesced(root,root_child.dwProcessId,root_generation));
        if(real_exit) {
            NTSRV_EXE_TEST_CHECK(TerminateProcess(root_child.hProcess,ERROR_CANCELLED));
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(root_child.hProcess,5000)==WAIT_OBJECT_0);
        }
    }
    if(root)NTSRV_EXE_TEST_CHECK(root->frontend.close_requested);
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(watch.shutdown,0)==(competing==1 ? WAIT_OBJECT_0 : WAIT_TIMEOUT));
    EnterCriticalSection(&service->lock);RemoveEntryList(&watch.link);ntsrv_exe_service_release_frontend_association(watch.frontend_association);watch.frontend_association=NULL;LeaveCriticalSection(&service->lock);
    CloseHandle(watch.shutdown);CloseHandle(watch.console_close);CloseHandle(watch.wow_task_close);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(worker));
    if(root)NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(root));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_stop(service));
    free(tree);CloseHandle(capability);
    if(real_exit){CloseHandle(worker_child.hProcess);CloseHandle(root_child.hProcess);}
    else CloseHandle(exited);
    puts("PASS accepted close outlives caller; event-driven phases, participant loss and Console-close only");
    return 0;
}

/* A named release event keeps the real native target and its ordinary child
 * alive after the Direct receipt completes. Neither the child nor its exit
 * is fabricated as another broker task; Windows owns that internal chain. */
static int ntsrv_exe_test_reservation_wait_child(const char *release_name)
{
    HANDLE release=OpenEventA(SYNCHRONIZE,FALSE,release_name);
    DWORD result;
    if(!release)return 2;
    result=WaitForSingleObject(release,15000);
    CloseHandle(release);
    return result==WAIT_OBJECT_0 ? 0 : 3;
}

static int ntsrv_exe_test_reservation_descendant(const char *release_name)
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

static int ntsrv_exe_test_detached_reservation(ntsrv_exe_base_service *service,HANDLE self,ULONG binary)
{
    ntsrv_exe_base_connection *connection=NULL;
    BASE_API_MSG request={0},reply={0};
    DWORD generation=0,error;
    uint32_t receipt=0;
    HANDLE event=NULL;
    uint64_t reservation=0;
    VDM_CHECK wire;
    VDM_CHECK_RESULT answer={0};
    char app[]="MEM.EXE",cmd[]="MEM.EXE\r\n",directory[]="C:\\",environment[]="X=Y\0";
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_connect(service,self,&connection,&generation)==ERROR_SUCCESS);
    /* A fresh connection has no WOW worker authority, even for clearing HWND. */
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_wow_exec(connection,GetCurrentProcessId(),generation,0)==ERROR_ACCESS_DENIED);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_wow_exec(connection,GetCurrentProcessId(),generation+1,
        (DWORD)(ULONG_PTR)GetDesktopWindow())==ERROR_ACCESS_DENIED);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_wow_exec(connection,GetCurrentProcessId(),generation,
        (DWORD)(ULONG_PTR)GetDesktopWindow())==ERROR_ACCESS_DENIED);
    request.u.CheckVDM.BinaryType=binary;
    request.u.CheckVDM.ConsoleHandle=NULL;
    request.u.CheckVDM.CodePage=437;
    request.u.CheckVDM.AppName=app;request.u.CheckVDM.AppLen=sizeof(app);
    request.u.CheckVDM.CmdLine=cmd;request.u.CheckVDM.CmdLen=sizeof(cmd);
    request.u.CheckVDM.CurDirectory=directory;request.u.CheckVDM.CurDirectoryLen=sizeof(directory);
    request.u.CheckVDM.Env=environment;request.u.CheckVDM.EnvLen=sizeof(environment);
    common_base_srv_encode_check_command(&request.u.CheckVDM,&wire);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_check(connection,GetCurrentProcessId(),generation,
        &wire,NULL,&answer,&event,&receipt)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(common_base_srv_apply_check_reply(&answer,&reply.u.CheckVDM));
    NTSRV_EXE_TEST_CHECK(answer.status==STATUS_SUCCESS && reply.u.CheckVDM.iTask &&
        reply.u.CheckVDM.VDMState==VDM_NOT_PRESENT);
    error=ntsrv_exe_base_service_create_reservation(connection,GetCurrentProcessId(),generation,
        reply.u.CheckVDM.iTask,&reservation);
    fprintf(stderr,"detached CheckDOS task=%lu reservation-error=%lu\n",reply.u.CheckVDM.iTask,error);
    NTSRV_EXE_TEST_CHECK(error==ERROR_SUCCESS && reservation);
    {
        PROCESS_INFORMATION child={0};
        STARTUPINFOA startup={sizeof(startup)};
        char child_command[MAX_PATH+32];
        HANDLE selected=NULL;
        ntsrv_exe_base_connection *worker_connection=NULL;
        DWORD worker_generation=0;
        NTSRV_EXE_TEST_CHECK(GetModuleFileNameA(NULL,child_command,MAX_PATH));
        strcat_s(child_command,sizeof(child_command)," --reservation-child");
        NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,child_command,NULL,NULL,FALSE,CREATE_SUSPENDED|DETACHED_PROCESS,NULL,NULL,&startup,&child));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_prepare_worker(connection,GetCurrentProcessId(),generation,reservation,child.hProcess));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_retain_command_worker(connection,GetCurrentProcessId(),generation,&selected)==ERROR_NOT_READY && !selected);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_update(connection,GetCurrentProcessId(),generation,
            binary,reply.u.CheckVDM.iTask,0,&event,&receipt));
        /* Original new-Console Update waits on the process, not a pair event. */
        NTSRV_EXE_TEST_CHECK(!event && !receipt);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_retain_command_worker(connection,GetCurrentProcessId(),generation,&selected));
        NTSRV_EXE_TEST_CHECK(GetProcessId(selected)==child.dwProcessId);CloseHandle(selected);selected=NULL;
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,child.hProcess,&worker_connection,&worker_generation));
        NTSRV_EXE_TEST_CHECK(DOSHead && DOSHead->task==reply.u.CheckVDM.iTask &&
            DOSHead->SequenceNumber==worker_generation);
        {
            BASE_API_MSG get={0}; STARTUPINFOA startup_info={sizeof(startup_info)};
            VDM_GET get_wire; VDM_GET_RESULT get_reply={0}; HANDLE wait=NULL,streams[3]={0};
            ULONG stream_count=0;
            get.u.GetNextVDMCommand.StartupInfo=&startup_info;
            get.u.GetNextVDMCommand.iTask=reply.u.CheckVDM.iTask;
            get.u.GetNextVDMCommand.VDMState=ASKING_FOR_PIF |
                (binary==BINARY_TYPE_SEPWOW ? ASKING_FOR_SEPWOW_BINARY : ASKING_FOR_DOS_BINARY);
            NTSRV_EXE_TEST_CHECK(common_base_srv_encode_get_command(&get,&get_wire));
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_get(worker_connection,child.dwProcessId,worker_generation+1,
                &get_wire,&get_reply,&wait,streams,&stream_count)==ERROR_ACCESS_DENIED);
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_get(worker_connection,child.dwProcessId,worker_generation,
                &get_wire,&get_reply,&wait,streams,&stream_count));
            NTSRV_EXE_TEST_CHECK(!wait && !stream_count);
            common_base_srv_release_get_command(&get_reply);
        }
        if(binary==BINARY_TYPE_SEPWOW) {
            BASE_API_MSG get={0};STARTUPINFOA info={sizeof(info)};
            compat_server_base_resource_scope resources;
            HANDLE completion=CreateEventW(NULL,TRUE,FALSE,NULL),ready=NULL,wait=NULL,streams[3]={0};
            DWORD completion_receipt=0;BOOL started=TRUE;
            char command_text[256],app_text[256],env_text[256],directory_text[256];
            VDM_GET input;VDM_GET_RESULT output={0};ULONG count=0;
            NTSRV_EXE_TEST_CHECK(completion && !worker_connection->separate_wow_delivered);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wow_started(worker_connection,child.dwProcessId,worker_generation,0)==ERROR_ACCESS_DENIED);
            /* Model only the service's startup admission receipt; exercise
             * actual typed receipt ownership and original command dispatch. */
            EnterCriticalSection(&connection->service->lock);
            ntsrv_exe_service_resources_init(&resources,connection,COMPAT_BASE_BROKER_VDM_PARENT_WAIT,FALSE);
            NTSRV_EXE_TEST_CHECK(compat_server_base_deliver_scoped_wait(&resources,completion,&completion_receipt)==STATUS_SUCCESS);
            LeaveCriticalSection(&connection->service->lock);
            CloseHandle(completion);connection->parent_receipt=completion_receipt;
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_wow_startup(connection,GetCurrentProcessId(),generation,
                completion_receipt,&ready,&started) && !started);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wow_startup(connection,GetCurrentProcessId(),generation,
                completion_receipt+1,&wait,&started)==ERROR_ACCESS_DENIED && !wait);
            get.u.GetNextVDMCommand.StartupInfo=&info;
            get.u.GetNextVDMCommand.VDMState=ASKING_FOR_SEPWOW_BINARY;
            get.u.GetNextVDMCommand.CmdLine=command_text;get.u.GetNextVDMCommand.CmdLen=sizeof(command_text);
            get.u.GetNextVDMCommand.AppName=app_text;get.u.GetNextVDMCommand.AppLen=sizeof(app_text);
            get.u.GetNextVDMCommand.Env=env_text;get.u.GetNextVDMCommand.EnvLen=sizeof(env_text);
            get.u.GetNextVDMCommand.CurDirectory=directory_text;get.u.GetNextVDMCommand.CurDirectoryLen=sizeof(directory_text);
            NTSRV_EXE_TEST_CHECK(common_base_srv_encode_get_command(&get,&input));
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_get(worker_connection,child.dwProcessId,worker_generation,
                &input,&output,&wait,streams,&count));
            NTSRV_EXE_TEST_CHECK(!wait && !count && worker_connection->separate_wow_delivered);
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(ready,0)==WAIT_TIMEOUT);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wow_started(worker_connection,child.dwProcessId,worker_generation,1)==ERROR_ACCESS_DENIED);
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_wow_started(worker_connection,child.dwProcessId,worker_generation,0));
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(ready,0)==WAIT_OBJECT_0);
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_wow_started(worker_connection,child.dwProcessId,worker_generation,0));
            CloseHandle(ready);common_base_srv_release_get_command(&output);
        }
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(worker_connection));
        NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,17));NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        error=ntsrv_exe_base_service_retain_command_worker(connection,GetCurrentProcessId(),generation,&selected);
        /* The registered wait may already have reclaimed the reservation. */
        NTSRV_EXE_TEST_CHECK((error==ERROR_PROCESS_ABORTED || error==ERROR_NOT_FOUND || error==ERROR_NOT_READY) && !selected);
        CloseHandle(child.hThread);CloseHandle(child.hProcess);
        puts("PASS new-Console original process completion authorizes only the registered live worker");
    }
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(connection)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_wait_retirement(service,0));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_is_empty(service));
    return 0;
}

static int ntsrv_exe_test_frontend_console_identity(void)
{
    ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();
    ntsrv_exe_base_connection *root=NULL,*launcher=NULL;
    HANDLE self=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,
        FALSE,GetCurrentProcessId());
    HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL),retained=NULL;
    STARTUPINFOA startup={sizeof(startup)};
    PROCESS_INFORMATION child={0};
    char image[MAX_PATH],command[MAX_PATH+32];
    DWORD root_generation=0,launcher_generation=0,verified_generation=0;
    DWORD member=GetCurrentProcessId(),duplicates[2]={member,member},missing=0;
    NTSRV_EXE_TEST_CHECK(service && self && capability);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,self,&root,&root_generation));
    NTSRV_EXE_TEST_CHECK(GetModuleFileNameA(NULL,image,MAX_PATH));
    sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",image);
    NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,DETACHED_PROCESS,
        NULL,NULL,&startup,&child));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,child.hProcess,&launcher,&launcher_generation));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_report_console_members(launcher,child.dwProcessId,launcher_generation,
        1,&member)==ERROR_ACCESS_DENIED);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_report_console_members(root,member,root_generation,
        1,&member)==ERROR_ACCESS_DENIED);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_register_frontend_root(root,member,root_generation,capability));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_report_console_members(root,member,root_generation,
        0,&member)==ERROR_INVALID_PARAMETER);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_report_console_members(root,member,root_generation,
        2,duplicates)==ERROR_INVALID_DATA);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_report_console_members(root,member,root_generation,
        1,&missing)!=ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_report_console_members(root,member,root_generation+1,
        1,&member)==ERROR_ACCESS_DENIED);
    /* A new root can see a live DOS worker and a second worker whose
     * retained execution sample names that same process object. */
    PROCESS_INFORMATION peer={0};
    ntsrv_exe_base_connection *other=NULL;
    DWORD generation,members[]={member,child.dwProcessId};
    sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",image);
    NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,DETACHED_PROCESS,NULL,NULL,&startup,&peer));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,peer.hProcess,&other,&generation));
    EnterCriticalSection(&service->lock);
    launcher->registered_worker=other->registered_worker=TRUE;
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_service_allocate_console(service,&launcher->console));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_service_allocate_console(service,&other->console));
    ntsrv_exe_base_connection sample={0};
    sample.console_member_processes=&child.hProcess;
    sample.console_member_count=1;
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_service_copy_execution_console_members(other,&sample));
    HANDLE original=root->console;
    for(unsigned order=0;order<2;order++){
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_report_console_members(root,member,root_generation,2,members)==ERROR_RETRY);
        NTSRV_EXE_TEST_CHECK(root->console==original && !root->console_member_count && !root->console_member_processes);
        if(!order){
            RemoveEntryList(&other->service_link);
            InsertHeadList(&service->connections,&other->service_link);
        }
    }
    other->console=launcher->console;
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_report_console_members(root,member,root_generation,2,members));
    NTSRV_EXE_TEST_CHECK(root->console==launcher->console);
    other->registered_worker=FALSE;
    root->console=NULL;
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_service_bind_existing_console(root) && root->console==launcher->console);
    ntsrv_exe_service_release_console_identities(root);
    root->console=original;
    launcher->registered_worker=FALSE;
    launcher->console=NULL;
    LeaveCriticalSection(&service->lock);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(other));
    NTSRV_EXE_TEST_CHECK(TerminateProcess(peer.hProcess,0));
    CloseHandle(peer.hThread);CloseHandle(peer.hProcess);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_report_console_members(root,member,root_generation,1,&member));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_report_console_members(root,member,root_generation,
        1,&member)==ERROR_ALREADY_EXISTS);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_join_frontend(launcher,child.dwProcessId,launcher_generation,
        capability,NULL,&retained,&verified_generation));
    NTSRV_EXE_TEST_CHECK(retained && GetProcessId(retained)==member && verified_generation==root_generation);
    CloseHandle(retained);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(launcher));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(root));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_stop(service));
    NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,0));
    CloseHandle(child.hThread);CloseHandle(child.hProcess);
    CloseHandle(capability);CloseHandle(self);
    puts("PASS: only an authenticated frontend root publishes a live, self-containing Console identity");
    return 0;
}

/* Broker retirement is independent of borrowed/dedicated presentation and
 * of LeaseReady. Only an authenticated, bounded startup owner may defer it. */
typedef struct ntsrv_exe_test_native_command_wait_state {
    ntsrv_exe_base_connection *connection;
    DWORD pid,generation,error,request,caller_generation;
    HANDLE started,channel,caller,execution,frontend;
} ntsrv_exe_test_native_command_wait_state;
static DWORD WINAPI ntsrv_exe_test_native_command_wait(void *context)
{
    ntsrv_exe_test_native_command_wait_state *test=context;
    VDM_NATIVE start={0};
    SetEvent(test->started);
    test->error=ntsrv_exe_base_service_get_next_native_command(test->connection,test->pid,test->generation,
        &start,&test->caller,&test->execution,&test->frontend,&test->request,&test->caller_generation);
    common_codec_native_launch_free(&start);
    return test->error;
}
static void WINAPI ntsrv_exe_test_frontend_notification_cleanup(void *context);
static BOOL ntsrv_exe_test_authority_process(PROCESS_INFORMATION *process)
{
    STARTUPINFOA startup={sizeof(startup)};
    char image[MAX_PATH],command[MAX_PATH+32];
    DWORD length=GetModuleFileNameA(NULL,image,MAX_PATH);
    if(!length || length>=MAX_PATH || sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",image)<=0)return FALSE;
    if(!CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|DETACHED_PROCESS,
        NULL,NULL,&startup,process))return FALSE;
    CloseHandle(process->hThread);
    process->hThread=NULL;
    return TRUE;
}

static int ntsrv_exe_test_authority_phases(PROCESS_INFORMATION child,HANDLE *pending)
{
    DWORD phase;
    for(phase=0;phase<6;++phase) {
        DWORD borrowed=phase%2;
        ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();
        ntsrv_exe_base_connection *launcher=NULL,*root=NULL;
        HANDLE self=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,GetCurrentProcessId());
        HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE restored=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE startup_result=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE worker_cleanup=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE selected=NULL,selected_cap=NULL,selected_restored=NULL,shutdown=NULL;
        DWORD launcher_generation=0,root_generation=0,create=0,closing=0;
        DWORD members[2];
        NTSRV_EXE_TEST_CHECK(service && self && capability && restored && startup_result);
        NTSRV_EXE_TEST_CHECK(worker_cleanup && ntsrv_exe_base_service_configure_empty_notify(service,
            ntsrv_exe_test_frontend_notification_cleanup,worker_cleanup));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,self,&launcher,&launcher_generation));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_acquire_frontend_root(launcher,GetCurrentProcessId(),launcher_generation,
            phase>=4 ? 0 : 1234,&create,&selected,&selected_cap,&selected_restored) && create);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,child.hProcess,&root,&root_generation));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_broker_frontend_admit(launcher,GetCurrentProcessId(),launcher_generation,
            child.hProcess,capability,restored,startup_result));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_startup_result(root,child.dwProcessId,root_generation,
            capability,0)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(startup_result,0)==WAIT_TIMEOUT);
        if(!phase) {
            /* A genuine admitted frontend can report AttachConsole failure
             * before registration. It cannot fabricate a successful lease. */
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_startup_result(root,child.dwProcessId,root_generation,
                capability,ERROR_INVALID_HANDLE));
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(startup_result,0)==WAIT_OBJECT_0);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_startup_result(root,child.dwProcessId,root_generation,
                capability,ERROR_INVALID_HANDLE)==ERROR_ALREADY_EXISTS);
            ntsrv_exe_broker_frontend_clear_admission(launcher);
            NTSRV_EXE_TEST_CHECK(ResetEvent(startup_result));
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_broker_frontend_admit(launcher,GetCurrentProcessId(),launcher_generation,
                child.hProcess,capability,restored,startup_result));
        }
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_register_admitted(root,child.dwProcessId,root_generation,capability));
        /* NTCON samples its attached Console before it leases the root.  The
         * broker must receive that self-containing, authenticated identity
         * before it can arm borrowed-root lifetime waits. */
        members[0]=child.dwProcessId;
        members[1]=GetCurrentProcessId();
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_report_console_members(root,child.dwProcessId,root_generation,2,members));
        /* A host can expose a different HWND after the authenticated NTCON
         * attaches (for example a pseudoconsole message-only HWND).  The
         * creator reservation, not that presentation observation, admits it. */
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_register_frontend_lease(root,child.dwProcessId,root_generation,
            phase>=4 ? 0 : 4321,GetCurrentProcessId(),borrowed,restored));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_startup_result(launcher,GetCurrentProcessId(),launcher_generation,
            capability,0)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_startup_result(root,child.dwProcessId,root_generation,
            restored,0)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_startup_result(root,child.dwProcessId,root_generation+1,
            capability,0)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(startup_result,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_startup_result(root,child.dwProcessId,root_generation,
            capability,0));
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(startup_result,0)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_startup_result(root,child.dwProcessId,root_generation,
            capability,0)==ERROR_ALREADY_EXISTS);
        ntsrv_exe_broker_frontend_clear_admission(launcher);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_startup_result(root,child.dwProcessId,root_generation,
            capability,0)==ERROR_ACCESS_DENIED);
        CloseHandle(startup_result);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_connection_control(FALSE,root,child.dwProcessId,root_generation,&shutdown)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(!shutdown);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_retire_workerless_frontend(root,child.dwProcessId,root_generation,&closing) && !closing);
        if(phase>=2) {
            ntsrv_exe_base_connection *worker=NULL;
            PROCESS_INFORMATION backend={0};
            DWORD worker_generation=0,retained_generation=0;
            uint64_t reservation=0;
            HANDLE retained=NULL;
            HANDLE command_wait=NULL;
            ntsrv_exe_test_native_command_wait_state waiting={0};
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_join_frontend(launcher,GetCurrentProcessId(),launcher_generation,
                capability,NULL,&retained,&retained_generation));CloseHandle(retained);
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_create_native_reservation(launcher,GetCurrentProcessId(),launcher_generation,
                NTSRV_EXE_TEST_NATIVE_CUI_TYPE,&reservation));
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_authority_process(&backend));
            *pending=backend.hProcess;
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_prepare_worker(launcher,GetCurrentProcessId(),launcher_generation,reservation,backend.hProcess));
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,backend.hProcess,&worker,&worker_generation));
            {
                /* Admission keeps the root available; reconciliation alone
                 * cannot turn a live participant into an expired lease. */
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_retire_workerless_frontend(root,child.dwProcessId,root_generation,&closing) && !closing);
            }
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_connection_control(FALSE,worker,backend.dwProcessId,worker_generation+1,&shutdown)==ERROR_ACCESS_DENIED);
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_connection_control(FALSE,worker,backend.dwProcessId,worker_generation,&shutdown));
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(shutdown,0)==WAIT_TIMEOUT);
            NTSRV_EXE_TEST_CHECK(!SetEvent(shutdown) && GetLastError()==ERROR_ACCESS_DENIED);
            if(phase>=4) {
                NTSRV_EXE_TEST_CHECK(TerminateProcess(backend.hProcess,0));
                NTSRV_EXE_TEST_CHECK(WaitForSingleObject(backend.hProcess,5000)==WAIT_OBJECT_0);
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(worker));worker=NULL;
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_retire_workerless_frontend(root,child.dwProcessId,root_generation,&closing) && !closing);
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(root));root=NULL;
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(launcher));launcher=NULL;
                CloseHandle(shutdown);
                NTSRV_EXE_TEST_CHECK(WaitForSingleObject(worker_cleanup,5000)==WAIT_OBJECT_0);
                goto authority_finish;
            }
            waiting.connection=worker;waiting.pid=backend.dwProcessId;waiting.generation=worker_generation;
            waiting.started=CreateEventW(NULL,TRUE,FALSE,NULL);NTSRV_EXE_TEST_CHECK(waiting.started);
            command_wait=CreateThread(NULL,0,ntsrv_exe_test_native_command_wait,&waiting,0,NULL);NTSRV_EXE_TEST_CHECK(command_wait);
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(waiting.started,5000)==WAIT_OBJECT_0);
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(command_wait,0)==WAIT_TIMEOUT);
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(root));root=NULL;
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(shutdown,0)==WAIT_TIMEOUT); /* Not worker policy. */
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(shutdown,0)==WAIT_TIMEOUT);
            {
                HANDLE close=NULL;
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_connection_control(TRUE,worker,backend.dwProcessId,worker_generation,&close));
                NTSRV_EXE_TEST_CHECK(WaitForSingleObject(close,0)==WAIT_OBJECT_0);CloseHandle(close);
            }
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(command_wait,5000)==WAIT_OBJECT_0);
            NTSRV_EXE_TEST_CHECK(waiting.error==ERROR_CANCELLED && !waiting.request && !waiting.channel &&
                !waiting.caller && !waiting.execution && !waiting.frontend);
            CloseHandle(command_wait);CloseHandle(waiting.started);
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(backend.hProcess,0)==WAIT_TIMEOUT); /* Instruction, not tree kill. */
            NTSRV_EXE_TEST_CHECK(TerminateProcess(backend.hProcess,0));
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(worker));
            CloseHandle(shutdown);
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(launcher));launcher=NULL;
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(worker_cleanup,5000)==WAIT_OBJECT_0);
        } else {
        /* With no launcher or worker, park the live frontend. Only an actual
         * lifecycle transition, not a synthetic expiry, may retire it. */
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(launcher));launcher=NULL;
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_retire_workerless_frontend(root,child.dwProcessId,root_generation,&closing) &&
            closing==COMMON_PROTOCOL_FRONTEND_RETIRE_PARK);
        {
            HANDLE state_changed=NULL;
            NTSRV_EXE_TEST_CHECK(DuplicateHandle(GetCurrentProcess(),root->frontend.state_changed,GetCurrentProcess(),&state_changed,SYNCHRONIZE,FALSE,0));
            while(WaitForSingleObject(state_changed,0)==WAIT_OBJECT_0) {}
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(state_changed,0)==WAIT_TIMEOUT);
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_retire_workerless_frontend(root,child.dwProcessId,root_generation,&closing) &&
                closing==COMMON_PROTOCOL_FRONTEND_RETIRE_PARK);
            CloseHandle(state_changed);
        }
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_retire_workerless_frontend(root,child.dwProcessId,root_generation,&closing) &&
            closing==COMMON_PROTOCOL_FRONTEND_RETIRE_PARK);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_is_empty(service));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(root));root=NULL;
        }
authority_finish:
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_is_empty(service) && ntsrv_exe_base_service_stop(service));
        CloseHandle(worker_cleanup);
        if(*pending){CloseHandle(*pending);*pending=NULL;}
        CloseHandle(capability);CloseHandle(restored);CloseHandle(self);
    }
    return 0;
}

static int ntsrv_exe_test_frontend_authority(void)
{
    /* Only the suspended root's identity survives a complete service stop.
     * Backend deaths remain real and an assertion failure releases both. */
    PROCESS_INFORMATION child={0};
    HANDLE pending=NULL;
    int result;
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_authority_process(&child));
    result=ntsrv_exe_test_authority_phases(child,&pending);
    if(pending) {
        TerminateProcess(pending,0);
        WaitForSingleObject(pending,5000);
        CloseHandle(pending);
    }
    if(!TerminateProcess(child.hProcess,0) || WaitForSingleObject(child.hProcess,5000)!=WAIT_OBJECT_0)result=1;
    CloseHandle(child.hProcess);
    if(result)return result;
    puts("PASS: authenticated startup, worker loss and explicit root retirement; live workerless roots park without expiry");
    return 0;
}

typedef struct ntsrv_exe_test_frontend_join_wait_state {
    ntsrv_exe_base_connection *caller;
    DWORD generation,error,create;
    HANDLE process,capability,restored;
} ntsrv_exe_test_frontend_join_wait_state;

static DWORD WINAPI ntsrv_exe_test_frontend_join_wait(void *context)
{
    ntsrv_exe_test_frontend_join_wait_state *test=context;
    test->error=ntsrv_exe_base_service_acquire_frontend_root(test->caller,
        GetCurrentProcessId(),test->generation,1234,&test->create,
        &test->process,&test->capability,&test->restored);
    return test->error;
}

static void WINAPI ntsrv_exe_test_frontend_notification_cleanup(void *context)
{
    SetEvent((HANDLE)context);
}

/* Execute the NTCON empty-join / empty-channel interleaving through the
 * production service. Event publication, not a timer, positions the join. */
static int ntsrv_exe_test_frontend_notification(BOOL baseline)
{
    DWORD phase;
    for(phase=0;phase<(baseline ? 1u : 7u);++phase) {
    BOOL overlap=phase==2 || phase==3;
    ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();
    ntsrv_exe_base_connection *launcher=NULL,*root=NULL;
    HANDLE self=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,
        FALSE,GetCurrentProcessId());
    HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL);
    HANDLE restored=CreateEventW(NULL,TRUE,FALSE,NULL);
    HANDLE startup_result=CreateEventW(NULL,TRUE,FALSE,NULL),thread,worker=NULL;
    HANDLE worker_cleanup=CreateEventW(NULL,TRUE,FALSE,NULL);
    HANDLE selected=NULL,selected_cap=NULL,selected_restored=NULL;
    PROCESS_INFORMATION child={0};STARTUPINFOA startup={sizeof(startup)};
    PROCESS_INFORMATION backend={0};
    ntsrv_exe_base_connection *backend_connection=NULL;
    DWORD backend_generation=0,verified_generation=0;
    uint64_t reservation=0;
    HANDLE retained=NULL,server=NULL,client=NULL,ready=NULL;
    ntsrv_exe_test_frontend_join_wait_state waiting={0};
    char image[MAX_PATH],command[MAX_PATH+32];
    DWORD generation=0,root_generation=0,create=0,nonce=0,candidate=0,request=0;
    DWORD notification,join_result,after_decision,after_completion;
    NTSRV_EXE_TEST_CHECK(service && self && capability && restored && startup_result);
    NTSRV_EXE_TEST_CHECK(worker_cleanup && ntsrv_exe_base_service_configure_empty_notify(service,
        ntsrv_exe_test_frontend_notification_cleanup,worker_cleanup));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,self,&launcher,&generation));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_acquire_frontend_root(launcher,GetCurrentProcessId(),generation,
        1234,&create,&selected,&selected_cap,&selected_restored) && create);
    NTSRV_EXE_TEST_CHECK(GetModuleFileNameA(NULL,image,MAX_PATH));
    sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",image);
    NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|DETACHED_PROCESS,
        NULL,NULL,&startup,&child));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,child.hProcess,&root,&root_generation));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_broker_frontend_admit(launcher,GetCurrentProcessId(),generation,
        child.hProcess,capability,restored,startup_result));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_register_admitted(root,child.dwProcessId,root_generation,capability));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_register_frontend_lease(root,child.dwProcessId,root_generation,
        1234,GetCurrentProcessId(),TRUE,restored));
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_startup_result(root,child.dwProcessId,root_generation,capability,0));
    ntsrv_exe_broker_frontend_clear_admission(launcher);
    if(overlap) {
        DWORD members[2]={child.dwProcessId,GetCurrentProcessId()};
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_report_console_members(root,child.dwProcessId,root_generation,2,members));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_join_frontend(launcher,GetCurrentProcessId(),generation,
            capability,NULL,&retained,&verified_generation));
        NTSRV_EXE_TEST_CHECK(verified_generation==root_generation);CloseHandle(retained);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_create_native_reservation(launcher,GetCurrentProcessId(),generation,
            NTSRV_EXE_TEST_NATIVE_CUI_TYPE,&reservation));
        NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|DETACHED_PROCESS,
            NULL,NULL,&startup,&backend));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_prepare_worker(launcher,GetCurrentProcessId(),generation,reservation,backend.hProcess));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,backend.hProcess,&backend_connection,&backend_generation));
    }
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_join_candidate(root,child.dwProcessId,root_generation,
        &nonce,&candidate)==ERROR_NOT_FOUND);
    waiting.caller=launcher;waiting.generation=generation;
    thread=CreateThread(NULL,0,ntsrv_exe_test_frontend_join_wait,&waiting,0,NULL);NTSRV_EXE_TEST_CHECK(thread);
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(capability,5000)==WAIT_OBJECT_0);
    if(overlap) {
        DWORD channel_error=ntsrv_exe_base_service_request_frontend(launcher,GetCurrentProcessId(),generation,capability);
        fprintf(stderr,"overlap RequestFrontend=%lu\n",channel_error);
        NTSRV_EXE_TEST_CHECK(!channel_error);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_request_instance(root,child.dwProcessId,root_generation,&root->frontend.key,&request,&worker));
        NTSRV_EXE_TEST_CHECK(request==generation && GetProcessId(worker)==backend.dwProcessId);
        CloseHandle(worker);worker=NULL;
    } else NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_request_instance(root,child.dwProcessId,root_generation,&root->frontend.key,
        &request,&worker)==ERROR_NOT_FOUND && !worker);
    notification=WaitForSingleObject(capability,0);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_join_candidate(root,child.dwProcessId,root_generation,
        &nonce,&candidate) && candidate==GetCurrentProcessId());
    if(phase>=4) {
        /* Root loss must wake this authenticated admission, not strand it on
         * a departed root's join. The caller may reserve a replacement, but
         * receives no old process/event capabilities. */
        if(phase==4){NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(root));root=NULL;}
        else {
            BOOL closing=FALSE;
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_frontend_notification_denied(root,child.dwProcessId,
                root_generation,nonce,phase==6,&closing)==ERROR_ACCESS_DENIED && closing);
            /* Notification Set/Reset failure may not grant this broken root
             * or strand the acquisition on its condition-variable wait. */
        }
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_CHECK(!waiting.error && waiting.create && !waiting.process &&
            !waiting.capability && !waiting.restored);
        ntsrv_exe_broker_frontend_clear_admission(launcher);
        after_decision=after_completion=WAIT_TIMEOUT;
        join_result=waiting.error;
        goto notification_cleanup;
    }
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_join_decision(root,child.dwProcessId,
        root_generation,nonce+1,FALSE)==ERROR_ACCESS_DENIED);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_join_decision(root,child.dwProcessId,root_generation,nonce,phase==1));
    after_decision=WaitForSingleObject(capability,0);
    if(phase==1) {
        /* A granted join cannot proceed until the prior lease is returned.
         * It must wait on the existing condition variable, not spin the pump. */
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(thread,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_join_candidate(root,child.dwProcessId,
            root_generation,&nonce,&candidate)==ERROR_NOT_FOUND);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_lease_ready(root,child.dwProcessId,root_generation));
    }
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
    join_result=waiting.error;
    if(overlap) {
        if(phase==2) {
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_frontend_pair(&server,&client));
            ready=CreateEventW(NULL,TRUE,FALSE,NULL);NTSRV_EXE_TEST_CHECK(ready);
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_attach_frontend_request_instance(root,child.dwProcessId,root_generation,&root->frontend.key,
                request,client,ready));
            CloseHandle(server);CloseHandle(client);CloseHandle(ready);
        } else {
            /* A worker can die before attachment. Its real watch removes the
             * route; the frontend then consumes the stale caller marker. */
            NTSRV_EXE_TEST_CHECK(TerminateProcess(backend.hProcess,0));
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(backend.hProcess,5000)==WAIT_OBJECT_0);
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(worker_cleanup,5000)==WAIT_OBJECT_0);
        }
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_request_instance(root,child.dwProcessId,root_generation,&root->frontend.key,
            &request,&worker)==ERROR_NOT_FOUND && !worker);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(backend_connection));
        if(phase==2)NTSRV_EXE_TEST_CHECK(TerminateProcess(backend.hProcess,0));
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(backend.hProcess,5000)==WAIT_OBJECT_0);
        CloseHandle(backend.hThread);CloseHandle(backend.hProcess);
    }
    after_completion=WaitForSingleObject(capability,0);
    if(phase==1) {
        NTSRV_EXE_TEST_CHECK(!join_result && !waiting.create && waiting.process && waiting.capability &&
            waiting.restored && GetProcessId(waiting.process)==child.dwProcessId);
        CloseHandle(waiting.process);CloseHandle(waiting.capability);
        CloseHandle(waiting.restored);
    }
notification_cleanup:
    CloseHandle(thread);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(launcher));
    if(root)NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(root));
    if(overlap)NTSRV_EXE_TEST_CHECK(WaitForSingleObject(worker_cleanup,5000)==WAIT_OBJECT_0);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_stop(service));
    NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,0));
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
    CloseHandle(child.hThread);CloseHandle(child.hProcess);
    CloseHandle(startup_result);CloseHandle(capability);
    CloseHandle(restored);CloseHandle(self);
    CloseHandle(worker_cleanup);
    if(phase!=1 && phase<4)NTSRV_EXE_TEST_CHECK(join_result==ERROR_ACCESS_DENIED && !waiting.create && !waiting.process &&
        !waiting.capability && !waiting.restored);
    printf("frontend notification after empty-channel check: %lu; baseline=%u\n",
        notification,(unsigned)baseline);
    NTSRV_EXE_TEST_CHECK(notification==(baseline ? WAIT_TIMEOUT : WAIT_OBJECT_0));
    if(!baseline)NTSRV_EXE_TEST_CHECK(after_decision==(overlap ? WAIT_OBJECT_0 : WAIT_TIMEOUT) &&
        after_completion==WAIT_TIMEOUT);
    puts(baseline ? "PASS: S9 lost-wakeup interleaving reproduced" :
        "PASS: pending frontend join survives empty-channel check");
    }
    return 0;
}

/* Native peer for XP's real WOWEXEC window identity and reuse check. */
static int ntsrv_exe_test_wow_window_child(DWORD parent)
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
static DWORD ntsrv_exe_test_snapshot_worker(ntsrv_exe_base_service *service,uint64_t *epoch,
    ntsrv_exe_base_worker_info *worker,uint32_t *count)
{
    ntsrv_exe_base_worker_info *tree=NULL;
    uint32_t rows=0;
    DWORD error=ntsrv_exe_base_service_snapshot_copy(service,epoch,&tree,&rows);
    *count=0;ZeroMemory(worker,sizeof(*worker));
    if(!error)for(uint32_t i=0;i<rows;++i)if(tree[i].key.category==COMMON_PROTOCOL_MANAGEMENT_WORKER) {
        if(!*count)*worker=tree[i];
        ++*count;
    }
    if(tree)free(tree);
    return error;
}
static int ntsrv_exe_test_scenario(int argc,char **argv,PROCESS_INFORMATION *identity)
{
    BOOL waiting_frontend=argc==2 && !strcmp(argv[1],"--frontend-wait");
    ULONGLONG phase=GetTickCount64();
    uint64_t direct;
    ntsrv_exe_base_service *service=NULL;
    ntsrv_exe_base_connection *launcher=NULL,*worker=NULL,*later=NULL,*wowWorker=NULL;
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
    BASE_API_MSG check={0},reply={0},get={0};
    char wowDesktop[512],getDesktop[512],stationName[128],desktopName[128];
    DWORD desktopBytes;
    unsigned wowGetPhase;
    HANDLE wowWindowReady=NULL;
    WCHAR wowWindowName[80];
    HWND wowExecWindow;
    char cmd[]="MEM.EXE\r\n",app[]="MEM.EXE",directory[]="C:\\",environment[]="X=Y\0\0";
    char getCmd[128]={0},getApp[128]={0},getEnv[128]={0},getPif[MAX_PATH]={0},getDirectory[MAX_PATH]={0};
    VDM_CHECK wire;
    VDM_CHECK_RESULT answer={0};
    VDM_GET getWire;
    VDM_GET_RESULT getAnswer={0};
    HANDLE parentEvent=NULL,laterParentEvent=NULL,getWait=NULL,standard[3]={NULL,NULL,NULL};
    HANDLE stdinRead=NULL,stdinWrite=NULL,stdoutRead=NULL,stdoutWrite=NULL;
    DWORD bytes=0;
    char streamText[16]={0};
    uint32_t parentReceipt=0,laterParentReceipt=0;
    uint64_t managementEpoch=0,firstTraceIdentity=0;
    ntsrv_exe_base_worker_info workerInfo={0};
    uint32_t workerInfoCount=0;
    ULONG standardCount=0;
    STARTUPINFOA getStartup={sizeof(getStartup)};
    if(argc==3 && !strcmp(argv[1],"--wow-window-child"))
        return ntsrv_exe_test_wow_window_child(strtoul(argv[2],NULL,10));
    if(argc==2 && !strcmp(argv[1],"--frontend-chains"))return ntsrv_exe_test_frontend_chains();
    if(argc==2 && !strcmp(argv[1],"--frontend-instances"))return ntsrv_exe_test_frontend_instances();
    if(argc==2 && !strcmp(argv[1],"--io-authority"))return ntsrv_exe_test_io_authority();
    if(argc==2 && !strcmp(argv[1],"--route-cancellation"))return ntsrv_exe_test_route_cancellation();
    if(argc==2 && !strcmp(argv[1],"--prepared-native-root-loss"))return ntsrv_exe_test_prepared_native_root_loss();
    if(argc==2 && !strcmp(argv[1],"--parent-resume-origin"))return ntsrv_exe_test_parent_resume_origin();
    if(argc==2 && !strcmp(argv[1],"--management-gui"))return ntsrv_exe_test_management_gui();
    if(argc==2 && !strcmp(argv[1],"--native-command-distinct-context"))return ntsrv_exe_test_native_command_distinct_context();
    if(argc==2 && !strcmp(argv[1],"--frontend-completion-barrier"))return ntsrv_exe_test_frontend_completion_barrier();
    if(argc==2 && !strcmp(argv[1],"--management-frontend-close"))return ntsrv_exe_test_management_frontend_close();
    if(argc==2 && !strncmp(argv[1],"--",2)) {
        static const struct { const char *name; unsigned phase,competing; } modes[]={
            {"management-frontend-close-order",0,0},
            {"management-frontend-close-root-loss",1,0},
            {"management-frontend-prepare-pending",2,0},
            {"management-worker-then-console",0,1},
            {"management-console-then-worker",1,2},
            {"worker-exit-then-console",0,3},
            {"console-then-worker-exit",2,4},
            {"worker-console-exit",2,5},
            {"preparing-worker-exit",0,6},
        };
        for(unsigned j=0;j<ARRAYSIZE(modes);j++)
            if(!strcmp(argv[1]+2,modes[j].name))
                return ntsrv_exe_test_management_frontend_close_ordering(modes[j].phase,modes[j].competing,identity);
    }
    if(argc==2 && !strcmp(argv[1],"--shared-worker-residency"))return ntsrv_exe_test_shared_worker_residency();
    if(argc==3 && !strcmp(argv[1],"--reservation-wait-child"))
        return ntsrv_exe_test_reservation_wait_child(argv[2]);
    if(argc==3 && !strcmp(argv[1],"--reservation-descendant"))
        return ntsrv_exe_test_reservation_descendant(argv[2]);
    if(argc==2 && !strcmp(argv[1],"--console-identity"))
        return ntsrv_exe_test_frontend_console_identity();
    if(argc==2 && !strcmp(argv[1],"--borrowed-console-identity-loss"))
        return ntsrv_exe_test_borrowed_console_identity_loss();
    if(argc==2 && !strcmp(argv[1],"--frontend-authority"))
        return ntsrv_exe_test_frontend_authority();
    if(argc==2 && !strcmp(argv[1],"--frontend-notification-baseline"))
        return ntsrv_exe_test_frontend_notification(TRUE);
    if(argc==2 && !strcmp(argv[1],"--frontend-notification"))
        return ntsrv_exe_test_frontend_notification(FALSE);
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
            "--completion-rundown-race",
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
    service=ntsrv_exe_base_service_start();
    NTSRV_EXE_TEST_CHECK(self && service!=NULL);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_is_empty(service));
    {
        ntsrv_exe_base_worker_info *empty=(ntsrv_exe_base_worker_info *)(ULONG_PTR)1;
        uint64_t emptyEpoch=0;
        uint32_t emptyCount=1;
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_snapshot_copy(service,&emptyEpoch,&empty,&emptyCount));
        NTSRV_EXE_TEST_CHECK(emptyEpoch && !empty && !emptyCount);
    }
    if(argc==2 && !strcmp(argv[1],"--native-worker")) {
        uint64_t duplicate=0;
        ntsrv_exe_base_connection *initial_root=NULL;
        PROCESS_INFORMATION initial_process={0};
        HANDLE initial_capability=CreateEventW(NULL,TRUE,FALSE,NULL),retained_root=NULL;
        DWORD initial_generation=0,retained_generation=0;
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,self,&launcher,&launcherGeneration));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_create_native_reservation(launcher,GetCurrentProcessId(),
            launcherGeneration+1,NTSRV_EXE_TEST_NATIVE_CUI_TYPE,&reservation)==ERROR_ACCESS_DENIED && !reservation);
        NTSRV_EXE_TEST_CHECK(initial_capability && GetModuleFileNameA(NULL,command,MAX_PATH));
        {char executable[MAX_PATH];strcpy_s(executable,MAX_PATH,command);
            sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",executable);}
        NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|DETACHED_PROCESS,
            NULL,NULL,&startup,&initial_process));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,initial_process.hProcess,
            &initial_root,&initial_generation));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_register_frontend_root(initial_root,initial_process.dwProcessId,
            initial_generation,initial_capability));
        {DWORD members[2]={initial_process.dwProcessId,GetCurrentProcessId()};
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_report_console_members(initial_root,initial_process.dwProcessId,
                initial_generation,2,members));}
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_join_frontend(launcher,GetCurrentProcessId(),
            launcherGeneration,initial_capability,NULL,&retained_root,&retained_generation));
        NTSRV_EXE_TEST_CHECK(retained_generation==initial_generation);CloseHandle(retained_root);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_create_native_reservation(launcher,GetCurrentProcessId(),
            launcherGeneration,NTSRV_EXE_TEST_NATIVE_CUI_TYPE,&reservation) && reservation);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_create_native_reservation(launcher,GetCurrentProcessId(),
            launcherGeneration,NTSRV_EXE_TEST_NATIVE_CUI_TYPE,&duplicate)==ERROR_INVALID_STATE && !duplicate);
        /* Reservation policy belongs to NTSRV, not a remote launcher API.
         * Retain the former wire fixture's release/reuse/stale assertions. */
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_create_native_reservation(launcher,GetCurrentProcessId(),
            launcherGeneration,NTSRV_EXE_TEST_NATIVE_CUI_TYPE,NULL)==ERROR_INVALID_PARAMETER);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_release_reservation(launcher,GetCurrentProcessId(),launcherGeneration,reservation));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_create_native_reservation(launcher,GetCurrentProcessId(),
            launcherGeneration,NTSRV_EXE_TEST_NATIVE_CUI_TYPE,&duplicate) && duplicate && duplicate!=reservation);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_release_reservation(launcher,GetCurrentProcessId(),
            launcherGeneration,reservation)==ERROR_NOT_FOUND);
        reservation=duplicate;
        NTSRV_EXE_TEST_CHECK(GetModuleFileNameA(NULL,command,MAX_PATH));
        {char executable[MAX_PATH];strcpy_s(executable,MAX_PATH,command);
            sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",executable);}
        NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|DETACHED_PROCESS,
            NULL,NULL,&startup,&child));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_prepare_worker(launcher,GetCurrentProcessId(),launcherGeneration,
            reservation,child.hProcess));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,child.hProcess,&worker,&workerGeneration));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_worker_reservation(worker,&claimed,&task,&console));
        NTSRV_EXE_TEST_CHECK(claimed==reservation && !task && console && !DOSHead && !BaseSrvFindSharedWowBySequence(wowGeneration));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_snapshot_worker(service,&managementEpoch,&workerInfo,&workerInfoCount));
        NTSRV_EXE_TEST_CHECK(workerInfoCount==1 && workerInfo.kind==2 && workerInfo.key.generation==workerGeneration &&
            workerInfo.process_id==child.dwProcessId && workerInfo.state);
        /* Cancellation before backend registration has its own isolated
         * preparing-worker-exit case; do not close this admission fixture. */
        NTSRV_EXE_TEST_CHECK(!worker->registered_worker);
        {
            HANDLE capability=NULL,foreign=CreateEventW(NULL,TRUE,FALSE,NULL);
            HANDLE ready=CreateEventW(NULL,TRUE,FALSE,NULL),server=NULL,client=NULL;
            HANDLE selected=NULL,taken=NULL,frontend=NULL,input_ready=NULL,retained=NULL;
            HANDLE participant_release=NULL;
            ntsrv_exe_base_connection *root=NULL;
            DWORD request=0,frontend_generation=0,root_generation=0,old_generation;
            HANDLE shutdown=NULL;
            char participant_name[96],participant_command[MAX_PATH+192];
            /* GUI-only carrier registration has no private shutdown events:
             * every close request comes through its worker watch. */
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_native_backend(worker,child.dwProcessId,
                workerGeneration+1,NULL)==ERROR_ACCESS_DENIED);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_native_backend(worker,child.dwProcessId,
                workerGeneration,NULL)==ERROR_SUCCESS);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_native_backend(worker,child.dwProcessId,
                workerGeneration,NULL)==ERROR_INVALID_STATE);
            NTSRV_EXE_TEST_CHECK(DuplicateHandle(GetCurrentProcess(),initial_capability,GetCurrentProcess(),
                &capability,0,FALSE,DUPLICATE_SAME_ACCESS));
            NTSRV_EXE_TEST_CHECK(capability && foreign && ready);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_worker_frontend_capability(launcher,GetCurrentProcessId(),
                launcherGeneration,&retained)==ERROR_ACCESS_DENIED && !retained);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_worker_frontend_capability(worker,child.dwProcessId,
                workerGeneration,&retained)==ERROR_NOT_FOUND && !retained);
            sprintf_s(participant_name,sizeof(participant_name),
                "Local\\ntvdm-native-participant-%lu",GetCurrentProcessId());
            participant_release=CreateEventA(NULL,TRUE,FALSE,participant_name);
            NTSRV_EXE_TEST_CHECK(participant_release);
            {
                char executable[MAX_PATH];
                NTSRV_EXE_TEST_CHECK(GetModuleFileNameA(NULL,executable,MAX_PATH));
                sprintf_s(participant_command,sizeof(participant_command),
                    "\"%s\" --reservation-descendant %s",executable,participant_name);
            }
            NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,participant_command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
                NULL,NULL,&startup,&laterChild));
            /* Reservation, launcher and route belong to one authenticated
             * root. The native target is a distinct process, not a replacement
             * frontend invented after the launcher retained its initial root. */
            root=initial_root;root_generation=initial_generation;
            {DWORD member=GetCurrentProcessId();
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_report_console_members(launcher,GetCurrentProcessId(),
                    launcherGeneration,1,&member)==ERROR_ACCESS_DENIED);}
            /* The authenticated root explicitly selects its existing worker;
             * merely connecting did not grant command access. */
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_retain_command_worker(root,initial_process.dwProcessId,
                root_generation,&selected)==ERROR_NOT_READY && !selected);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_select_native_worker(root,initial_process.dwProcessId,
                root_generation+1,&selected)==ERROR_ACCESS_DENIED && !selected);
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_select_native_worker(root,initial_process.dwProcessId,root_generation,&selected));
            NTSRV_EXE_TEST_CHECK(GetProcessId(selected)==child.dwProcessId);CloseHandle(selected);selected=NULL;
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_retain_command_worker(root,initial_process.dwProcessId,root_generation,&selected));
            NTSRV_EXE_TEST_CHECK(GetProcessId(selected)==child.dwProcessId);CloseHandle(selected);selected=NULL;
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_create_native_reservation(root,initial_process.dwProcessId,
                root_generation,NTSRV_EXE_TEST_NATIVE_CUI_TYPE,&duplicate)==ERROR_INVALID_STATE && !duplicate);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_frontend_root(root,initial_process.dwProcessId,
                root_generation,capability)==ERROR_ALREADY_EXISTS);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_request_frontend(launcher,GetCurrentProcessId(),launcherGeneration,foreign)==ERROR_ACCESS_DENIED);
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_request_frontend(launcher,GetCurrentProcessId(),launcherGeneration,capability));
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_request_instance(root,initial_process.dwProcessId,
                root_generation,&root->frontend.key,&request,&selected)==ERROR_NOT_FOUND);
            NTSRV_EXE_TEST_CHECK(!request && !selected);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_worker_io_transition(worker,child.dwProcessId,
                workerGeneration,COMMON_PROTOCOL_WORKER_IO_ACQUIRE)==ERROR_ACCESS_DENIED);
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_frontend_pair(&server,&client));
            {
                HANDLE sender=NULL,execution=NULL,io_capability=NULL;
                VDM_NATIVE actual={0};DWORD completed_request=0;
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_queue_native_fixture(launcher,GetCurrentProcessId(),
                    launcherGeneration+1,capability,ntsrv_exe_test_native_payload)==ERROR_ACCESS_DENIED);
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_queue_native_fixture(launcher,GetCurrentProcessId(),
                    launcherGeneration,foreign,ntsrv_exe_test_native_payload)==ERROR_ACCESS_DENIED);
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_queue_native_fixture(launcher,GetCurrentProcessId(),
                    launcherGeneration,capability,NULL)==ERROR_INVALID_PARAMETER);
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_queue_native_fixture(launcher,GetCurrentProcessId(),
                    launcherGeneration,capability,ntsrv_exe_test_native_payload));
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_queue_native_fixture(launcher,GetCurrentProcessId(),
                    launcherGeneration,capability,ntsrv_exe_test_native_payload)==ERROR_BUSY);
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_take_native_fixture(root,initial_process.dwProcessId,root_generation,
                    &actual,&sender,&execution,&io_capability)==ERROR_ACCESS_DENIED);
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_take_native_fixture(worker,child.dwProcessId,workerGeneration+1,
                    &actual,&sender,&execution,&io_capability)==ERROR_ACCESS_DENIED);
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_take_native_fixture(worker,child.dwProcessId,workerGeneration,
                    NULL,&sender,&execution,&io_capability)==ERROR_INVALID_PARAMETER);
                NTSRV_EXE_TEST_CHECK(!actual.fields[1].data && !sender && !execution && !io_capability && !ntsrv_exe_test_native_request);
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_take_native_fixture(worker,child.dwProcessId,workerGeneration,
                    &actual,&sender,&execution,&io_capability));
                NTSRV_EXE_TEST_CHECK(!common_codec_native_launch_validate(&actual) && !wcscmp(actual.fields[1].data,ntsrv_exe_test_native_payload));
                common_codec_native_launch_free(&actual);
                NTSRV_EXE_TEST_CHECK(execution && io_capability && GetProcessId(sender)==GetCurrentProcessId());
                completed_request=ntsrv_exe_test_native_request;
                /* The worker, not a launcher-supplied number, binds its
                 * actual CreateProcess target to the direct WIN32RECORD. */
                {HANDLE completion=CreateEventW(NULL,TRUE,FALSE,NULL);
                    NTSRV_EXE_TEST_CHECK(completion);
                    if(sizeof(void *)==8) {
                        WCHAR wrong_image[MAX_PATH],wrong_line[MAX_PATH+32];
                        STARTUPINFOW wrong_start={sizeof(wrong_start)};
                        PROCESS_INFORMATION wrong_target={0};DWORD rejected;
                        NTSRV_EXE_TEST_CHECK(GetSystemWow64DirectoryW(wrong_image,MAX_PATH));
                        NTSRV_EXE_TEST_CHECK(!wcscat_s(wrong_image,MAX_PATH,L"\\cmd.exe"));
                        NTSRV_EXE_TEST_CHECK(swprintf_s(wrong_line,ARRAYSIZE(wrong_line),L"\"%ls\" /d /c exit",wrong_image)>0);
                        NTSRV_EXE_TEST_CHECK(CreateProcessW(wrong_image,wrong_line,NULL,NULL,FALSE,
                            CREATE_SUSPENDED|CREATE_NO_WINDOW,NULL,NULL,&wrong_start,&wrong_target));
                        rejected=ntsrv_exe_base_service_bind_native_target(worker,child.dwProcessId,workerGeneration,
                            ntsrv_exe_test_native_request,wrong_target.hProcess,completion);
                        NTSRV_EXE_TEST_CHECK(TerminateProcess(wrong_target.hProcess,ERROR_CANCELLED));
                        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(wrong_target.hProcess,10000)==WAIT_OBJECT_0);
                        CloseHandle(wrong_target.hThread);CloseHandle(wrong_target.hProcess);
                        NTSRV_EXE_TEST_CHECK(rejected==ERROR_ACCESS_DENIED);
                        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(completion,0)==WAIT_TIMEOUT);
                    }
                    {DWORD bind_error=ntsrv_exe_base_service_bind_native_target(worker,child.dwProcessId,workerGeneration,
                        ntsrv_exe_test_native_request,laterChild.hProcess,completion);
                        if(bind_error)fprintf(stderr,"native target binding error=%lu\n",bind_error);
                        NTSRV_EXE_TEST_CHECK(!bind_error);
                    }
                    CloseHandle(completion);
                }
                /* Bind precedes resume; it publishes only the admitted Direct
                 * target identity, never a sampled Console participant. */
                NTSRV_EXE_TEST_CHECK(ResumeThread(laterChild.hThread)!=(DWORD)-1);
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_snapshot_worker(service,&managementEpoch,&workerInfo,&workerInfoCount));
                NTSRV_EXE_TEST_CHECK(workerInfoCount==1 && workerInfo.kind==
                    (sizeof(void *)==8 ? COMMON_PROTOCOL_MANAGEMENT_KIND_WIN64 : COMMON_PROTOCOL_MANAGEMENT_KIND_WIN32) &&
                    workerInfo.stack_depth==1 &&
                    workerInfo.task==ntsrv_exe_test_native_request && workerInfo.image[0]);
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_join_frontend(worker,child.dwProcessId,workerGeneration,
                    io_capability,NULL,&retained,&frontend_generation));
                NTSRV_EXE_TEST_CHECK(frontend_generation==root_generation && GetProcessId(retained)==initial_process.dwProcessId);
                CloseHandle(retained);retained=NULL;
                CloseHandle(sender);CloseHandle(execution);CloseHandle(io_capability);
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_take_native_fixture(worker,child.dwProcessId,workerGeneration,
                    &actual,&sender,&execution,&io_capability)==ERROR_NOT_FOUND);
                NTSRV_EXE_TEST_CHECK(!actual.fields[1].data && !sender && !execution && !io_capability);
                /* A no-command result clears the request. Keep the prior ID for
                 * the subsequent completion proof. */
                ntsrv_exe_test_native_request=completed_request;
            }
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_worker_io_transition(worker,child.dwProcessId,
                workerGeneration,COMMON_PROTOCOL_WORKER_IO_ACQUIRE));
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_request_instance(root,initial_process.dwProcessId,
                root_generation,&root->frontend.key,&request,&selected));
            NTSRV_EXE_TEST_CHECK(request==launcherGeneration && GetProcessId(selected)==child.dwProcessId);
            CloseHandle(selected);selected=NULL;
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_attach_frontend_request_instance(root,initial_process.dwProcessId,root_generation,&root->frontend.key,
                request,client,ready));
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_take_frontend(worker,child.dwProcessId,workerGeneration+1,
                &taken,&frontend,&frontend_generation,&input_ready)==ERROR_ACCESS_DENIED);
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_take_frontend(worker,child.dwProcessId,workerGeneration,
                &taken,&frontend,&frontend_generation,&input_ready));
            NTSRV_EXE_TEST_CHECK(taken && input_ready && GetProcessId(frontend)==initial_process.dwProcessId && frontend_generation==root_generation);
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_worker_frontend_capability(worker,child.dwProcessId,workerGeneration,&retained));
            CloseHandle(retained);CloseHandle(taken);CloseHandle(frontend);CloseHandle(input_ready);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_take_frontend(worker,child.dwProcessId,workerGeneration,
                &taken,&frontend,&frontend_generation,&input_ready)==ERROR_ALREADY_EXISTS);
            NTSRV_EXE_TEST_CHECK(!taken && !frontend && !input_ready && !frontend_generation);
            {
                DWORD pending=0,tasks=0;
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_usage(root,initial_process.dwProcessId,root_generation,&pending,&tasks));
                NTSRV_EXE_TEST_CHECK(pending==1 && !tasks);
                {DWORD action=~0u;NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_retire_workerless_frontend(root,
                    initial_process.dwProcessId,root_generation,&action) && action==COMMON_PROTOCOL_FRONTEND_RETIRE_NONE);}
                NTSRV_EXE_TEST_CHECK(NTSRV_EXE_TEST_COMPLETE_TEST_REQUEST(launcher,GetCurrentProcessId(),launcherGeneration)==ERROR_ACCESS_DENIED);
                NTSRV_EXE_TEST_CHECK(NTSRV_EXE_TEST_COMPLETE_TEST_REQUEST(worker,child.dwProcessId,workerGeneration+1)==ERROR_ACCESS_DENIED);
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_complete_native_request(worker,child.dwProcessId,workerGeneration,
                    ntsrv_exe_test_native_request,37,0,~COMMON_PROTOCOL_NATIVE_COMPLETION_CONSOLE_EMPTY)==ERROR_INVALID_DATA);
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_complete_native_request(worker,child.dwProcessId,workerGeneration,
                    ntsrv_exe_test_native_request,37,ERROR_WRITE_FAULT,0));
                NTSRV_EXE_TEST_CHECK(NTSRV_EXE_TEST_COMPLETE_TEST_REQUEST(worker,child.dwProcessId,workerGeneration)==ERROR_INVALID_STATE);
                {DWORD exit_code=0,target_completed=FALSE;
                    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_finish_native_request(launcher,GetCurrentProcessId(),launcherGeneration,
                        ntsrv_exe_test_native_request,&exit_code,&target_completed)==ERROR_WRITE_FAULT);
                    NTSRV_EXE_TEST_CHECK(exit_code==37 && target_completed);
                    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_finish_native_request(launcher,GetCurrentProcessId(),launcherGeneration,
                        ntsrv_exe_test_native_request,&exit_code,&target_completed)==ERROR_NOT_FOUND);
                    NTSRV_EXE_TEST_CHECK(!exit_code && !target_completed);}
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_snapshot_worker(service,&managementEpoch,&workerInfo,&workerInfoCount));
                /* The still-live native process is not a broker task after
                 * its Direct receipt completes. Windows owns its lifetime. */
                NTSRV_EXE_TEST_CHECK(workerInfoCount==1 && workerInfo.state && !workerInfo.stack_depth &&
                    !workerInfo.task && !wcscmp(workerInfo.image,L"<EMPTY>"));
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_usage(root,initial_process.dwProcessId,root_generation,&pending,&tasks));
                NTSRV_EXE_TEST_CHECK(!pending && !tasks);
            }
            /* Root loss is a broker retirement decision, not permission for
             * the old resident worker to switch to a different root. */
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_register_native_backend(worker,child.dwProcessId,workerGeneration,
                capability));
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_snapshot_worker(service,&managementEpoch,&workerInfo,&workerInfoCount));
            /* Re-registering presentation does not turn an ordinary attached
             * native process into a broker Direct task. */
            NTSRV_EXE_TEST_CHECK(workerInfoCount==1 && workerInfo.kind==2 && !workerInfo.stack_depth &&
                workerInfo.process_id==child.dwProcessId && workerInfo.key.generation==workerGeneration);
            old_generation=root_generation;
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_queue_native_fixture(launcher,GetCurrentProcessId(),
                launcherGeneration,capability,ntsrv_exe_test_native_payload));
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_connection_control(FALSE,worker,child.dwProcessId,
                workerGeneration,&shutdown));
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(shutdown,0)==WAIT_TIMEOUT);
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(root));root=NULL;initial_root=NULL;
            {
                ntsrv_exe_base_worker_info *tree=NULL;
                uint32_t count=0;uint64_t epoch=0;
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_snapshot_copy(service,&epoch,&tree,&count) && count==3);
                NTSRV_EXE_TEST_CHECK(tree[0].key.category==COMMON_PROTOCOL_MANAGEMENT_FRONTEND &&
                    tree[0].key.generation==old_generation && tree[0].display_state==COMMON_PROTOCOL_MANAGEMENT_MISSING &&
                    !tree[0].actions && tree[0].process_id==initial_process.dwProcessId);
                NTSRV_EXE_TEST_CHECK(tree[1].key.category==COMMON_PROTOCOL_MANAGEMENT_WORKER && tree[1].depth==1 &&
                    tree[1].key.generation==workerGeneration && tree[1].parent.generation==old_generation);
                NTSRV_EXE_TEST_CHECK(tree[2].key.category==COMMON_PROTOCOL_MANAGEMENT_NATIVE_TASK && !tree[2].depth &&
                    tree[2].process_id==laterChild.dwProcessId && !tree[2].actions);
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_close_management_node(service,&tree[0].key)==ERROR_NOT_FOUND);
                free(tree);
            }
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(shutdown,0)==WAIT_TIMEOUT);
            {
                HANDLE close=NULL;
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_connection_control(TRUE,worker,child.dwProcessId,workerGeneration,&close));
                NTSRV_EXE_TEST_CHECK(WaitForSingleObject(close,0)==WAIT_OBJECT_0);CloseHandle(close);
            }
            {
                HANDLE sender=NULL,execution=NULL,io_capability=NULL;
                VDM_NATIVE actual={0};
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_take_native_fixture(worker,child.dwProcessId,workerGeneration,
                    &actual,&sender,&execution,&io_capability)==ERROR_NOT_FOUND);
                NTSRV_EXE_TEST_CHECK(!actual.fields[1].data && !sender && !execution && !io_capability);
            }
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_worker_frontend_capability(worker,child.dwProcessId,
                workerGeneration,&retained)==ERROR_NOT_FOUND && !retained);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_take_frontend(worker,child.dwProcessId,workerGeneration,
                &taken,&frontend,&frontend_generation,&input_ready)==ERROR_NOT_READY);
            NTSRV_EXE_TEST_CHECK(!taken && !frontend && !input_ready && !frontend_generation);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_request_frontend(launcher,GetCurrentProcessId(),
                launcherGeneration,capability)==ERROR_ACCESS_DENIED);
            CloseHandle(capability);capability=CreateEventW(NULL,TRUE,FALSE,NULL);
            NTSRV_EXE_TEST_CHECK(capability && !ntsrv_exe_base_service_connect(service,initial_process.hProcess,&root,&root_generation));
            NTSRV_EXE_TEST_CHECK(root_generation!=old_generation);
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_register_frontend_root(root,initial_process.dwProcessId,root_generation,capability));
            {DWORD members[2]={initial_process.dwProcessId,GetCurrentProcessId()};
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_report_console_members(root,initial_process.dwProcessId,
                    root_generation,2,members));}
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_native_backend(worker,child.dwProcessId,workerGeneration,
                capability)==ERROR_PIPE_NOT_CONNECTED);
            {
                ntsrv_exe_base_worker_info *tree=NULL;
                uint32_t count=0;uint64_t epoch=0;
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_snapshot_copy(service,&epoch,&tree,&count) && count==4);
                NTSRV_EXE_TEST_CHECK(tree[0].key.generation==root_generation && tree[0].depth==0);
                NTSRV_EXE_TEST_CHECK(tree[1].key.generation==old_generation && tree[1].display_state==COMMON_PROTOCOL_MANAGEMENT_MISSING);
                NTSRV_EXE_TEST_CHECK(tree[2].key.generation==workerGeneration && tree[2].parent.generation==old_generation);
                NTSRV_EXE_TEST_CHECK(tree[3].key.category==COMMON_PROTOCOL_MANAGEMENT_NATIVE_TASK &&
                    tree[3].process_id==laterChild.dwProcessId && !tree[3].actions);
                free(tree);
            }
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_request_frontend(launcher,GetCurrentProcessId(),
                launcherGeneration,capability)==ERROR_ACCESS_DENIED);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_attach_frontend_request_instance(root,initial_process.dwProcessId,old_generation,&root->frontend.key,
                request,client,ready)==ERROR_ACCESS_DENIED);
            {VDM_NATIVE actual={0};DWORD caller_generation=0,command_request=0;
                HANDLE sender=NULL,execution=NULL,io_capability=NULL;
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_get_next_native_command(worker,child.dwProcessId,workerGeneration,
                    &actual,&sender,&execution,&io_capability,
                    &command_request,&caller_generation)==ERROR_CANCELLED);
                NTSRV_EXE_TEST_CHECK(!actual.fields[1].data && !sender && !execution && !io_capability &&
                    !command_request && !caller_generation);}
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(root));root=NULL;
            CloseHandle(shutdown);shutdown=NULL;
            NTSRV_EXE_TEST_CHECK(SetEvent(participant_release));
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(laterChild.hProcess,5000)==WAIT_OBJECT_0);
            /* No Job observer is admitted: exit does not complete an invented
             * Win32Record or change the already READY resident worker. */
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_snapshot_worker(service,&managementEpoch,&workerInfo,&workerInfoCount));
            NTSRV_EXE_TEST_CHECK(workerInfoCount==1 && workerInfo.state && !workerInfo.stack_depth &&
                !workerInfo.task);
            CloseHandle(laterChild.hThread);CloseHandle(laterChild.hProcess);
            CloseHandle(participant_release);participant_release=NULL;
            CloseHandle(client);CloseHandle(server);CloseHandle(ready);CloseHandle(foreign);CloseHandle(capability);
            /* The full management-close acknowledgement is exercised by a
             * real worker-base client; this registry fixture only verifies
             * native admission and root binding. */
            NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,ERROR_CANCELLED));
            NTSRV_EXE_TEST_CHECK(!DOSHead && !BaseSrvFindSharedWowBySequence(wowGeneration));
        }
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(launcher));launcher=NULL;
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(worker));worker=NULL;
        NTSRV_EXE_TEST_CHECK(!initial_root);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_wait_retirement(service,0));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_snapshot_worker(service,&managementEpoch,&workerInfo,&workerInfoCount));
        NTSRV_EXE_TEST_CHECK(!workerInfoCount && !DOSHead && !BaseSrvFindSharedWowBySequence(wowGeneration) && ntsrv_exe_base_service_is_empty(service));
        {
            ntsrv_exe_base_worker_info *tree=NULL;uint32_t count=0;uint64_t epoch=0;
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_snapshot_copy(service,&epoch,&tree,&count) && !count && !tree);
        }
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_stop(service));
        NTSRV_EXE_TEST_CHECK(TerminateProcess(initial_process.hProcess,0));
        CloseHandle(initial_process.hThread);CloseHandle(initial_process.hProcess);
        CloseHandle(initial_capability);
        CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
        puts("PASS independent native worker: reservation/authentication, same-root copied command and negative capabilities, no guest record, broker root-loss retirement, actual process rundown");
        return 0;
    }
    if(argc==2 && !strcmp(argv[1],"--native-backend")) {
        HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL);
        NTSRV_EXE_TEST_CHECK(capability);
        NTSRV_EXE_TEST_CHECK(GetModuleFileNameA(NULL,command,MAX_PATH));
        {char executable[MAX_PATH];strcpy_s(executable,MAX_PATH,command);
            sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",executable);}
        NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,DETACHED_PROCESS,NULL,NULL,&startup,&child));
        CloseHandle(child.hThread);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,self,&launcher,&launcherGeneration));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,child.hProcess,&worker,&workerGeneration));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_register_frontend_root(launcher,GetCurrentProcessId(),launcherGeneration,capability));
        /* A live process plus an authenticated frontend is not a worker
         * reservation.  Native backend registration is exclusive to the
         * process that claimed a prepared native reservation; the complete
         * reserved registration/rebind path is exercised by --native-worker. */
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_native_backend(worker,child.dwProcessId,workerGeneration,
            capability)==ERROR_INVALID_STATE);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_snapshot_worker(service,&managementEpoch,&workerInfo,&workerInfoCount));
        NTSRV_EXE_TEST_CHECK(!workerInfoCount);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(worker));worker=NULL;
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(launcher));launcher=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_is_empty(service) && ntsrv_exe_base_service_stop(service));
        NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,0));
        CloseHandle(child.hProcess);CloseHandle(self);
        CloseHandle(capability);
        puts("PASS native backend registry: rejects unreserved backend registration");
        return 0;
    }
    if (argc==2 && !strcmp(argv[1],"--native-command")) {
        HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL),wrong=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE sender=NULL,execution=NULL,expected=NULL,io=NULL;
        DWORD request=0;
        WCHAR payload[]=L"NTC";
        VDM_NATIVE actual={0};
        BOOL (WINAPI *compare)(HANDLE,HANDLE)=(BOOL (WINAPI *)(HANDLE,HANDLE))
            GetProcAddress(GetModuleHandleW(L"kernelbase.dll"),"CompareObjectHandles");
        NTSRV_EXE_TEST_CHECK(capability && wrong && compare);
        CloseHandle(self);
        self=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_DUP_HANDLE|SYNCHRONIZE,FALSE,GetCurrentProcessId());
        NTSRV_EXE_TEST_CHECK(self && GetModuleFileNameA(NULL,command,MAX_PATH));
        { char executable[MAX_PATH];strcpy_s(executable,MAX_PATH,command);
          sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",executable); }
        NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,DETACHED_PROCESS,NULL,NULL,&startup,&child));
        CloseHandle(child.hThread);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,self,&launcher,&launcherGeneration));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,child.hProcess,&later,&laterGeneration));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_register_frontend_root(later,child.dwProcessId,laterGeneration,capability));
        {DWORD members[2]={child.dwProcessId,GetCurrentProcessId()};
            HANDLE retained=NULL;DWORD generation=0;
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_report_console_members(later,child.dwProcessId,
                laterGeneration,2,members));
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_join_frontend(launcher,GetCurrentProcessId(),
                launcherGeneration,capability,NULL,&retained,&generation));
            NTSRV_EXE_TEST_CHECK(generation==laterGeneration);CloseHandle(retained);}
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_create_native_reservation(launcher,GetCurrentProcessId(),launcherGeneration,
            NTSRV_EXE_TEST_NATIVE_CUI_TYPE,&reservation));
        NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|DETACHED_PROCESS,NULL,NULL,&startup,&laterChild));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_prepare_worker(launcher,GetCurrentProcessId(),launcherGeneration,reservation,laterChild.hProcess));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,laterChild.hProcess,&worker,&workerGeneration));
        /* The copied command seam does not invent an I/O association. Admit
         * the same broker-owned route as production before taking a command;
         * admission alone still must not wake the presentation endpoint. */
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_request_frontend(launcher,GetCurrentProcessId(),
            launcherGeneration,capability));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_queue_native_fixture(launcher,GetCurrentProcessId(),launcherGeneration+1,
            capability,ntsrv_exe_test_native_payload)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_queue_native_fixture(launcher,GetCurrentProcessId(),launcherGeneration,
            wrong,ntsrv_exe_test_native_payload)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_queue_native_fixture(launcher,GetCurrentProcessId(),launcherGeneration,
            capability,NULL)==ERROR_INVALID_PARAMETER);
        {
            common_codec_run16_native_start launch={L"fixture.exe",payload,L".",L""};
            VDM_NATIVE bad;
            HANDLE target=NULL,receipt=NULL;
            NTSRV_EXE_TEST_CHECK(!common_codec_native_launch_view(&bad,&launch));
            bad.fields[3].size=COMMON_CODEC_NATIVE_LAUNCH_MAX_BYTES;
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_submit_native_request(launcher,GetCurrentProcessId(),launcherGeneration,
                COMMON_CODEC_NATIVE_REQUEST_LAUNCH,NULL,&bad,&target,&receipt,&request)==ERROR_INVALID_DATA);
            NTSRV_EXE_TEST_CHECK(!target && !receipt && !request);
        }
        /* Delivery carries the admitted worker origin, not a launcher-local
         * root/Console locator. Both authentic references must alias. */
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_acquire_console_context(worker,laterChild.dwProcessId,workerGeneration,
            capability,&expected));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_queue_native_fixture(launcher,GetCurrentProcessId(),launcherGeneration,
            capability,payload));
        ZeroMemory(payload,sizeof(payload)); /* Queue owns a copy, not this storage. */
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_queue_native_fixture(launcher,GetCurrentProcessId(),launcherGeneration,
            capability,ntsrv_exe_test_native_payload)==ERROR_BUSY);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_take_native_fixture(launcher,GetCurrentProcessId(),launcherGeneration,
            &actual,&sender,&execution,&io)==ERROR_ACCESS_DENIED && !actual.fields[1].data && !sender && !execution);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_request_instance(later,child.dwProcessId,laterGeneration,&later->frontend.key,&request,&sender)==ERROR_NOT_FOUND);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(capability,0)==WAIT_TIMEOUT); /* Execution does not wake presentation. */
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_take_native_fixture(worker,laterChild.dwProcessId,workerGeneration,
            NULL,&sender,&execution,&io)==ERROR_INVALID_PARAMETER);
        NTSRV_EXE_TEST_CHECK(!actual.fields[1].data && !sender && !execution && !io && !ntsrv_exe_test_native_request);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_take_native_fixture(worker,laterChild.dwProcessId,workerGeneration,
            &actual,&sender,&execution,&io));
        NTSRV_EXE_TEST_CHECK(!common_codec_native_launch_validate(&actual) && !wcscmp(actual.fields[1].data,ntsrv_exe_test_native_payload));
        NTSRV_EXE_TEST_CHECK(GetProcessId(sender)==GetCurrentProcessId() && compare(execution,expected) && compare(io,capability));
        NTSRV_EXE_TEST_CHECK(!SetEvent(execution) && GetLastError()==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(launcher));launcher=NULL;
        /* Delivered bytes/capabilities survive sender rundown; they do not
         * depend on a transport owned by the short-lived launcher. */
        NTSRV_EXE_TEST_CHECK(!wcscmp(actual.fields[1].data,ntsrv_exe_test_native_payload) && GetProcessId(sender)==GetCurrentProcessId());
        common_codec_native_launch_free(&actual);
        NTSRV_EXE_TEST_CHECK(compare(execution,expected) && compare(io,capability));
        CloseHandle(sender);CloseHandle(execution);CloseHandle(io);
        NTSRV_EXE_TEST_CHECK(!NTSRV_EXE_TEST_COMPLETE_TEST_REQUEST(worker,laterChild.dwProcessId,workerGeneration));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_take_native_fixture(worker,laterChild.dwProcessId,workerGeneration,
            &actual,&sender,&execution,&io)==ERROR_NOT_FOUND && !actual.fields[1].data && !sender && !execution);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(capability,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,self,&launcher,&launcherGeneration));
        {
            HANDLE retained=NULL;DWORD generation=0;
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_join_frontend(launcher,GetCurrentProcessId(),
                launcherGeneration,capability,NULL,&retained,&generation));
            NTSRV_EXE_TEST_CHECK(generation==laterGeneration);CloseHandle(retained);
        }
        {HANDLE selected=NULL;NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_start_native_worker(launcher,GetCurrentProcessId(),launcherGeneration,NTSRV_EXE_TEST_NATIVE_CUI_TYPE,&selected));
         NTSRV_EXE_TEST_CHECK(GetProcessId(selected)==laterChild.dwProcessId);CloseHandle(selected);}
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_queue_native_fixture(launcher,GetCurrentProcessId(),launcherGeneration,capability,ntsrv_exe_test_native_payload));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(launcher));launcher=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_take_native_fixture(worker,laterChild.dwProcessId,workerGeneration,
            &actual,&sender,&execution,&io)==ERROR_NOT_FOUND);
        NTSRV_EXE_TEST_CHECK(!actual.fields[1].data && !sender && !execution && !io && !ntsrv_exe_test_native_request);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,self,&launcher,&launcherGeneration));
        {
            HANDLE retained=NULL;DWORD generation=0;
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_join_frontend(launcher,GetCurrentProcessId(),
                launcherGeneration,capability,NULL,&retained,&generation));
            NTSRV_EXE_TEST_CHECK(generation==laterGeneration);CloseHandle(retained);
        }
        {HANDLE selected=NULL;NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_start_native_worker(launcher,GetCurrentProcessId(),launcherGeneration,NTSRV_EXE_TEST_NATIVE_CUI_TYPE,&selected));
         NTSRV_EXE_TEST_CHECK(GetProcessId(selected)==laterChild.dwProcessId);CloseHandle(selected);}
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_queue_native_fixture(launcher,GetCurrentProcessId(),launcherGeneration,capability,ntsrv_exe_test_native_payload));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(later));later=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_take_native_fixture(worker,laterChild.dwProcessId,workerGeneration,
            &actual,&sender,&execution,&io)==ERROR_NOT_FOUND);
        NTSRV_EXE_TEST_CHECK(!actual.fields[1].data && !sender && !execution && !io && !ntsrv_exe_test_native_request);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_queue_native_fixture(launcher,GetCurrentProcessId(),launcherGeneration,
            capability,ntsrv_exe_test_native_payload)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(launcher));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(worker));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_is_empty(service)); /* RPC loss does not kill the worker. */
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,0) && WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_CHECK(TerminateProcess(laterChild.hProcess,0) && WaitForSingleObject(laterChild.hProcess,5000)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_wait_retirement(service,0));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_is_empty(service) && ntsrv_exe_base_service_stop(service));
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
        NTSRV_EXE_TEST_CHECK(capability && different && automatic && compare);
        sprintf_s(name,96,"Local\\ntvdm-frontend-fixture-%lu",GetCurrentProcessId());
        named=CreateEventA(NULL,TRUE,FALSE,name);NTSRV_EXE_TEST_CHECK(named);
        NTSRV_EXE_TEST_CHECK(DuplicateHandle(GetCurrentProcess(),capability,GetCurrentProcess(),
            &restricted,SYNCHRONIZE,FALSE,0));
        NTSRV_EXE_TEST_CHECK(GetModuleFileNameA(NULL,command,MAX_PATH));
        { char executable[MAX_PATH];strcpy_s(executable,MAX_PATH,command);
          sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",executable); }
        NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,DETACHED_PROCESS,NULL,NULL,&startup,&child));
        CloseHandle(child.hThread);child.hThread=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_connect(service,self,&launcher,&launcherGeneration)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_connect(service,child.hProcess,&later,&laterGeneration)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_frontend_root(launcher,GetCurrentProcessId(),
            launcherGeneration+1,capability)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_frontend_root(launcher,GetCurrentProcessId(),
            launcherGeneration,self)==ERROR_INVALID_PARAMETER);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_frontend_root(launcher,GetCurrentProcessId(),
            launcherGeneration,automatic)==ERROR_INVALID_PARAMETER);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_frontend_root(launcher,GetCurrentProcessId(),
            launcherGeneration,named)==ERROR_INVALID_PARAMETER);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_frontend_root(launcher,GetCurrentProcessId(),
            launcherGeneration,capability)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_frontend_root(launcher,GetCurrentProcessId(),
            launcherGeneration,capability)==ERROR_ALREADY_EXISTS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_frontend_root(later,child.dwProcessId,
            laterGeneration,capability)==ERROR_ALREADY_EXISTS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_acquire_console_context(launcher,GetCurrentProcessId(),
            launcherGeneration+1,restricted,&execution)==ERROR_ACCESS_DENIED && !execution);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_acquire_console_context(launcher,GetCurrentProcessId(),
            launcherGeneration,different,&execution)==ERROR_ACCESS_DENIED && !execution);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_acquire_console_context(launcher,GetCurrentProcessId(),
            launcherGeneration,restricted,&execution)==ERROR_SUCCESS && execution);
        NTSRV_EXE_TEST_CHECK(GetHandleInformation(execution,&flags) && !(flags&HANDLE_FLAG_INHERIT));
        NTSRV_EXE_TEST_CHECK(!SetEvent(execution) && GetLastError()==ERROR_ACCESS_DENIED);
        /* A frontend event is not execution authority; only the distinct
         * server-issued object can bind the pre-admission Console context. */
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_join(later,child.dwProcessId,laterGeneration,restricted,restricted)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_join(later,child.dwProcessId,laterGeneration+1,restricted,execution)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_join(later,child.dwProcessId,laterGeneration,restricted,execution)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_join(later,child.dwProcessId,laterGeneration,restricted,execution)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_acquire_console_context(later,child.dwProcessId,laterGeneration,
            restricted,&execution_again)==ERROR_SUCCESS && execution_again);
        NTSRV_EXE_TEST_CHECK(compare(execution,execution_again) && !compare(execution,restricted));
        /* The helper/request connection is not the association owner. */
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(later)==ERROR_SUCCESS);later=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_connect(service,child.hProcess,&later,&laterGeneration)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_join(later,child.dwProcessId,laterGeneration,restricted,execution_again)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_join_frontend(later,child.dwProcessId,laterGeneration+1,
            restricted,NULL,&root,&rootGeneration)==ERROR_ACCESS_DENIED && !root && !rootGeneration);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_join_frontend(later,child.dwProcessId,laterGeneration,
            different,NULL,&root,&rootGeneration)==ERROR_ACCESS_DENIED && !root && !rootGeneration);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_join_frontend(later,child.dwProcessId,laterGeneration,
            restricted,NULL,&root,&rootGeneration)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(GetProcessId(root)==GetCurrentProcessId() && rootGeneration==launcherGeneration);
        NTSRV_EXE_TEST_CHECK(GetHandleInformation(root,&flags) && !(flags&HANDLE_FLAG_INHERIT));
        CloseHandle(root);root=NULL;
        /* Retirement is an admission barrier even while the owner is alive.
         * A previously issued execution capability cannot bypass that barrier. */
        {
            ntsrv_exe_base_worker_info *tree=NULL;uint32_t count=0,index;uint64_t epoch=0;
            ntsrv_exe_base_management_key key={0};
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_snapshot_copy(service,&epoch,&tree,&count));
            for(index=0;index<count;++index)
                if(tree[index].key.category==COMMON_PROTOCOL_MANAGEMENT_FRONTEND && tree[index].key.generation==launcherGeneration)key=tree[index].key;
            free(tree);
            NTSRV_EXE_TEST_CHECK(key.generation && !ntsrv_exe_base_service_close_management_node(service,&key));
        }
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(self,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_join(later,child.dwProcessId,laterGeneration,restricted,execution_again)==ERROR_PIPE_NOT_CONNECTED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_join(later,child.dwProcessId,laterGeneration,restricted,execution)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_join_frontend(later,child.dwProcessId,laterGeneration,
            restricted,NULL,&root,&rootGeneration)==ERROR_ACCESS_DENIED && !root && !rootGeneration);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_connect(service,self,&launcher,&launcherGeneration)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_frontend_root(later,child.dwProcessId,
            laterGeneration,different)==ERROR_SUCCESS);
        CloseHandle(execution_again);execution_again=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_acquire_console_context(later,child.dwProcessId,laterGeneration,
            different,&execution_again)==ERROR_SUCCESS && execution_again);
        NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,23));
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_join(launcher,GetCurrentProcessId(),launcherGeneration,different,execution_again)==ERROR_PIPE_NOT_CONNECTED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_join_frontend(launcher,GetCurrentProcessId(),launcherGeneration,
            different,NULL,&root,&rootGeneration)==ERROR_PIPE_NOT_CONNECTED && !root && !rootGeneration);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(later)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(launcher)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_is_empty(service));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_stop(service));
        CloseHandle(child.hProcess);CloseHandle(self);
        CloseHandle(capability);CloseHandle(restricted);CloseHandle(different);
        CloseHandle(automatic);CloseHandle(named);
        CloseHandle(execution);CloseHandle(execution_again);
        puts("PASS frontend/execution contexts: distinct object authority, type, generation, helper rundown, root rundown/death");
        return 0;
    }
    /* The default lifecycle owns this independent, fully drained prefix.
     * Repeat DOS after rundown to prove the failed-start record is not reused. */
    if(argc==1) {
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_detached_reservation(service,self,BINARY_TYPE_DOS)==0);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_detached_reservation(service,self,BINARY_TYPE_DOS)==0);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_detached_reservation(service,self,BINARY_TYPE_SEPWOW)==0);
    }
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_connect(service,self,&launcher,&launcherGeneration)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_is_empty(service));
    {
        HANDLE peer=(HANDLE)1;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_retain_command_worker(launcher,GetCurrentProcessId(),
            launcherGeneration+1,&peer)==ERROR_ACCESS_DENIED && peer==NULL);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_retain_command_worker(launcher,GetCurrentProcessId(),
            launcherGeneration,&peer)==ERROR_NOT_READY && peer==NULL);
    }
    /* Standard streams cross the standalone service as receipts.  Keep the
     * opposite pipe ends in this fixture so that the first worker delivery
     * can prove it got usable stream attachments rather than local HANDLE
     * numbers from the broker record. */
    NTSRV_EXE_TEST_CHECK(CreatePipe(&stdinRead,&stdinWrite,NULL,0));
    NTSRV_EXE_TEST_CHECK(CreatePipe(&stdoutRead,&stdoutWrite,NULL,0));
    check.u.CheckVDM.CmdLine=cmd;check.u.CheckVDM.CmdLen=sizeof(cmd);
    check.u.CheckVDM.AppName=app;check.u.CheckVDM.AppLen=sizeof(app);
    check.u.CheckVDM.CurDirectory=directory;check.u.CheckVDM.CurDirectoryLen=sizeof(directory);
    check.u.CheckVDM.Env=environment;check.u.CheckVDM.EnvLen=sizeof(environment);
    check.u.CheckVDM.BinaryType=BINARY_TYPE_DOS;check.u.CheckVDM.CodePage=437;
    check.u.CheckVDM.CurDrive=2;check.u.CheckVDM.ConsoleHandle=COMMON_BASE_SRV_CONSOLE_EXISTING;
    HANDLE attached[]={stdinRead,stdoutWrite,stdoutWrite};
    common_base_srv_encode_check_command(&check.u.CheckVDM,&wire);
    /* A bad second attachment rolls back the first before dispatch. */
    {
        HANDLE reader,bad[]={NULL,INVALID_HANDLE_VALUE,NULL};
        NTSRV_EXE_TEST_CHECK(CreatePipe(&reader,&bad[0],NULL,0));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_check(launcher,GetCurrentProcessId(),launcherGeneration,
            &wire,bad,&answer,&parentEvent,&parentReceipt)==ERROR_INVALID_HANDLE);
        NTSRV_EXE_TEST_CHECK(CloseHandle(bad[0]));
        NTSRV_EXE_TEST_CHECK(!PeekNamedPipe(reader,NULL,0,NULL,NULL,NULL) && GetLastError()==ERROR_BROKEN_PIPE);
        CloseHandle(reader);
    }
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_check(launcher,GetCurrentProcessId(),launcherGeneration,&wire,attached,&answer,&parentEvent,&parentReceipt)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(common_base_srv_apply_check_reply(&answer,&reply.u.CheckVDM));
    NTSRV_EXE_TEST_CHECK(answer.status==STATUS_SUCCESS && !reply.u.CheckVDM.iTask && reply.u.CheckVDM.VDMState==VDM_NOT_PRESENT);
    task=reply.u.CheckVDM.iTask;
    /* Registration must fail without a reservation and export no parent wait. */
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_update(launcher,GetCurrentProcessId(),launcherGeneration,
        BINARY_TYPE_DOS,task,0,
        &parentEvent,&parentReceipt)==ERROR_INVALID_PARAMETER);
    NTSRV_EXE_TEST_CHECK(!parentEvent && !parentReceipt);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_create_reservation(launcher,GetCurrentProcessId(),launcherGeneration,
        task,&reservation)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(GetModuleFileNameA(NULL,command,MAX_PATH));
    strcat_s(command,sizeof(command)," --reservation-child");
    NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|DETACHED_PROCESS,NULL,NULL,&startup,&child));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_prepare_worker(launcher,GetCurrentProcessId(),launcherGeneration,
        reservation,child.hProcess)==ERROR_SUCCESS);
    /* Match the original launcher ordering: Check publishes the record,
     * Update records its VDM process, then the worker connects and acquires.
     * This gives ExitVDM a real original ConsoleRecord and paired waits to
     * complete, rather than unit-testing a synthetic completion flag. */
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_update(launcher,GetCurrentProcessId(),launcherGeneration,
        BINARY_TYPE_DOS,task,0,&parentEvent,&parentReceipt));
    NTSRV_EXE_TEST_CHECK(parentEvent!=NULL && parentReceipt!=0);
    /* Update has consumed the launcher's source receipts.  Subsequent
     * independent Check calls must not replay those revoked source tokens. */
    if(argc==2 && !strcmp(argv[1],"--management-late-worker-close")) {
        HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL),close=NULL,shutdown=NULL;
        ntsrv_exe_base_worker_info *tree=NULL;
        ntsrv_exe_base_management_key key={0};
        uint64_t epoch=0;
        uint32_t count=0,index;
        NTSRV_EXE_TEST_CHECK(capability);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_register_frontend_root(launcher,GetCurrentProcessId(),
            launcherGeneration,capability));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_request_frontend(launcher,GetCurrentProcessId(),
            launcherGeneration,capability));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_snapshot_copy(service,&epoch,&tree,&count));
        for(index=0;index<count;++index)
            if(tree[index].key.category==COMMON_PROTOCOL_MANAGEMENT_FRONTEND)key=tree[index].key;
        NTSRV_EXE_TEST_CHECK(key.category==COMMON_PROTOCOL_MANAGEMENT_FRONTEND);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_close_management_node(service,&key));
        /* Actual reservation claim after close acceptance, before quiescence. */
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_connect(service,child.hProcess,&worker,&workerGeneration));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_connection_control(TRUE,worker,child.dwProcessId,workerGeneration,&close));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_connection_control(FALSE,worker,child.dwProcessId,workerGeneration,&shutdown));
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(close,0)==WAIT_TIMEOUT);
        ntsrv_exe_base_management_key closeKey={epoch,COMMON_PROTOCOL_MANAGEMENT_WORKER,workerGeneration,0};
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_close_management_node(service,&closeKey));
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(shutdown,0)==WAIT_TIMEOUT);
        /* The instruction has not fired yet, but the close decision already
         * forbids publishing another original task into this worker. */
        check.u.CheckVDM.ConsoleHandle=worker->console;
        common_base_srv_encode_check_command(&check.u.CheckVDM,&wire);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_check(launcher,GetCurrentProcessId(),launcherGeneration,
            &wire,NULL,&answer,&parentEvent,&parentReceipt)==ERROR_NOT_READY);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_close_quiesced(launcher,GetCurrentProcessId(),launcherGeneration));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(close,0)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(shutdown,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,ERROR_CANCELLED));
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,10000)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(worker));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_disconnect(launcher));
        /* Process signalling precedes its registered service wait callback.
         * Stop requires that watch to retire; process exit alone is not it. */
        {
            ULONGLONG deadline=GetTickCount64()+10000;
            while(!ntsrv_exe_base_service_is_empty(service)) {
                ULONGLONG now=GetTickCount64();
                NTSRV_EXE_TEST_CHECK(now<deadline);
                (void)WaitForSingleObject(service->frontend_lifetime_changed,(DWORD)(deadline-now));
            }
        }
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_stop(service));
        CloseHandle(close);CloseHandle(shutdown);CloseHandle(capability);
        CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
        CloseHandle(stdinRead);CloseHandle(stdinWrite);CloseHandle(stdoutRead);CloseHandle(stdoutWrite);
        free(tree);
        puts("PASS late reservation claim joins Console-close quiescence barrier");
        return 0;
    }
    if (argc==2 && (!strcmp(argv[1],"--frontend-unclaimed-stop") ||
        !strcmp(argv[1],"--frontend-unclaimed-reconnect"))) {
        HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL);
        DWORD beforeStop=0,afterStop=0;
        NTSRV_EXE_TEST_CHECK(capability);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_frontend_root(launcher,GetCurrentProcessId(),
            launcherGeneration,capability)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_request_frontend(launcher,GetCurrentProcessId(),
            launcherGeneration,capability)==ERROR_SUCCESS);
        /* Never connect/resume this prepared worker: no process-exit watch
         * exists to collect the cancelled frontend route. Rundown owns only
         * this unclaimed startup, not a running guest task. */
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_is_empty(service));
        NTSRV_EXE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&beforeStop));
        if (!strcmp(argv[1],"--frontend-unclaimed-reconnect")) {
            ntsrv_exe_base_connection *next=NULL;
            DWORD nextGeneration=0,afterReconnect=0;
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_connect(service,self,&next,&nextGeneration)==ERROR_SUCCESS);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(next)==ERROR_SUCCESS);
            NTSRV_EXE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&afterReconnect));
            fprintf(stdout,"unclaimed frontend reconnect: handles before=%lu after=%lu\n",
                beforeStop,afterReconnect);
            NTSRV_EXE_TEST_CHECK(beforeStop==afterReconnect+1);
            beforeStop=afterReconnect;
        }
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_stop(service));service=NULL;
        NTSRV_EXE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&afterStop));
        fprintf(stdout,"unclaimed frontend stop: handles before=%lu after=%lu\n",beforeStop,afterStop);
        CloseHandle(capability);CloseHandle(child.hThread);CloseHandle(child.hProcess);
        CloseHandle(stdinRead);CloseHandle(stdinWrite);CloseHandle(stdoutRead);CloseHandle(stdoutWrite);
        CloseHandle(self);
        /* Stop always closes the service's frontend_lifetime_changed event.
         * Only the no-reconnect path still owns the cancelled route's worker
         * reference: reconnect already proved release of that extra handle. */
        NTSRV_EXE_TEST_CHECK(beforeStop==afterStop+(!strcmp(argv[1],"--frontend-unclaimed-stop") ? 2 : 1));
        puts(!strcmp(argv[1],"--frontend-unclaimed-stop") ?
            "PASS: service stop releases the unclaimed cancelled frontend worker handle" :
            "PASS: new admission releases dead cancelled route before service stop");
        return 0;
    }
    NTSRV_EXE_TEST_CHECK(ResumeThread(child.hThread)!=(DWORD)-1);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_connect(service,child.hProcess,&worker,&workerGeneration)==ERROR_SUCCESS);
    {
        HANDLE peer=NULL;
        DWORD flags=0;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_retain_command_worker(launcher,GetCurrentProcessId(),
            launcherGeneration,&peer)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(peer && GetProcessId(peer)==child.dwProcessId);
        NTSRV_EXE_TEST_CHECK(GetHandleInformation(peer,&flags) && !(flags&HANDLE_FLAG_INHERIT));
        NTSRV_EXE_TEST_CHECK(!TerminateProcess(peer,99) && GetLastError()==ERROR_ACCESS_DENIED);
        CloseHandle(peer);peer=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_retain_command_worker(worker,child.dwProcessId,
            workerGeneration,&peer)==ERROR_NOT_READY && peer==NULL);
    }
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_worker_reservation(worker,&claimed,&task,&console));
    if (argc==2 && (!strcmp(argv[1],"--frontend-delegated") ||
        !strcmp(argv[1],"--frontend-wait-root-loss") ||
        !strcmp(argv[1],"--frontend-wait-request-loss"))) {
        ntsrv_exe_base_connection *rootConnection=NULL;
        PROCESS_INFORMATION rootProcess={0};
        HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL),other=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE pending=NULL,ui=NULL,ready=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE selected=NULL,delivered=NULL,peer=NULL,deliveredReady=NULL;
        DWORD rootGeneration=0,request=0,deliveredGeneration=0,count,usage_pending=99,usage_tasks=99;
        ntsrv_exe_test_frontend_wait_state duplicate={0};
        HANDLE duplicateThread=NULL;
        DWORD duplicateWait=WAIT_FAILED;
        char payload;
        NTSRV_EXE_TEST_CHECK(capability && other && ready);
        NTSRV_EXE_TEST_CHECK(GetModuleFileNameA(NULL,command,MAX_PATH));
        { char executable[MAX_PATH];strcpy_s(executable,MAX_PATH,command);
          sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",executable); }
        NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,DETACHED_PROCESS,NULL,NULL,&startup,&rootProcess));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_connect(service,rootProcess.hProcess,&rootConnection,&rootGeneration)==ERROR_SUCCESS);
        /* Use the actual caller-created-root admission. Console association
         * is established separately by the root's authenticated sample. */
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_broker_frontend_admit(launcher,GetCurrentProcessId(),launcherGeneration,
            rootProcess.hProcess,capability,capability,NULL));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_register_admitted(rootConnection,rootProcess.dwProcessId,
            rootGeneration,capability));
        ntsrv_exe_broker_frontend_clear_admission(launcher);
        {
            DWORD members[3]={rootProcess.dwProcessId,GetCurrentProcessId(),child.dwProcessId};
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_report_console_members(rootConnection,rootProcess.dwProcessId,
                rootGeneration,ARRAYSIZE(members),members));
        }
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_usage(launcher,GetCurrentProcessId(),launcherGeneration,
            &usage_pending,&usage_tasks)==ERROR_ACCESS_DENIED && usage_pending==99 && usage_tasks==99);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_usage(rootConnection,rootProcess.dwProcessId,rootGeneration+1,
            &usage_pending,&usage_tasks)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_usage(rootConnection,rootProcess.dwProcessId,rootGeneration,
            &usage_pending,&usage_tasks) && !usage_pending && !usage_tasks);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_request_instance(rootConnection,rootProcess.dwProcessId,
            rootGeneration,&rootConnection->frontend.key,&request,&selected)==ERROR_NOT_FOUND && !request && !selected);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(capability,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_request_frontend(launcher,GetCurrentProcessId(),
            launcherGeneration,other)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_request_frontend(launcher,GetCurrentProcessId(),
            launcherGeneration,capability)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(capability,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_worker_io_transition(worker,child.dwProcessId,
            workerGeneration,COMMON_PROTOCOL_WORKER_IO_ACQUIRE));
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(capability,0)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_usage(rootConnection,rootProcess.dwProcessId,rootGeneration,
            &usage_pending,&usage_tasks) && usage_pending && usage_tasks==1);
        {DWORD action=~0u;NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_retire_workerless_frontend(rootConnection,
            rootProcess.dwProcessId,rootGeneration,&action) && action==COMMON_PROTOCOL_FRONTEND_RETIRE_NONE);}
        if (strcmp(argv[1],"--frontend-delegated")) {
            ntsrv_exe_test_frontend_wait_state waiting={0};
            HANDLE waitingThread;
            DWORD outcome;
            waiting.connection=worker;waiting.pid=child.dwProcessId;waiting.generation=workerGeneration;
            waitingThread=CreateThread(NULL,0,ntsrv_exe_test_frontend_wait,&waiting,0,NULL);NTSRV_EXE_TEST_CHECK(waitingThread);
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(waitingThread,100)==WAIT_TIMEOUT);
            if (!strcmp(argv[1],"--frontend-wait-root-loss")) {
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(rootConnection)==ERROR_SUCCESS);rootConnection=NULL;
            } else {
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
            }
            outcome=WaitForSingleObject(waitingThread,5000);
            fprintf(stdout,"pending frontend cancellation: wait=%lu error=%lu\n",outcome,waiting.error);
            /* Both kinds of rundown revoke only the I/O route. Cleanup below
             * is a fixture action, never a product worker-termination result. */
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
            NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,0));
            NTSRV_EXE_TEST_CHECK(TerminateProcess(rootProcess.hProcess,0));
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(rootProcess.hProcess,5000)==WAIT_OBJECT_0);
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(waitingThread,5000)==WAIT_OBJECT_0);
            NTSRV_EXE_TEST_CHECK(outcome==WAIT_OBJECT_0 && waiting.error==ERROR_PIPE_NOT_CONNECTED &&
                !waiting.pipe && !waiting.frontend && !waiting.ready && !waiting.frontend_generation);
            CloseHandle(waitingThread);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(worker)==ERROR_SUCCESS);
            if (launcher) NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(launcher)==ERROR_SUCCESS);
            if (rootConnection) NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(rootConnection)==ERROR_SUCCESS);
            CloseHandle(rootProcess.hThread);CloseHandle(rootProcess.hProcess);
            CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
            CloseHandle(capability);CloseHandle(other);CloseHandle(ready);
            puts("PASS: pending root/request rundown cancels worker wait without publishing handles");
            return 0;
        }
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_request_instance(rootConnection,rootProcess.dwProcessId,
            rootGeneration,&rootConnection->frontend.key,&request,&selected)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(request==launcherGeneration && GetProcessId(selected)==child.dwProcessId);
        CloseHandle(selected);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_frontend_pair(&pending,&ui)==0);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_attach_frontend_request_instance(rootConnection,rootProcess.dwProcessId,
            rootGeneration,&rootConnection->frontend.key,request+1,pending,ready)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_attach_frontend_request_instance(rootConnection,rootProcess.dwProcessId,
            rootGeneration,&rootConnection->frontend.key,request,pending,ready)==ERROR_SUCCESS);
        CloseHandle(pending);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_request_frontend(launcher,GetCurrentProcessId(),
            launcherGeneration,capability)==ERROR_ALREADY_EXISTS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_frontend_request_instance(rootConnection,rootProcess.dwProcessId,
            rootGeneration,&rootConnection->frontend.key,&request,&selected)==ERROR_NOT_FOUND && !request && !selected);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(capability,0)==WAIT_TIMEOUT);
        /* The root owns I/O, independently of the submitting launcher. */
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_take_frontend(worker,child.dwProcessId,workerGeneration,
            &delivered,&peer,&deliveredGeneration,&deliveredReady)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_usage(rootConnection,rootProcess.dwProcessId,rootGeneration,
            &usage_pending,&usage_tasks) && !usage_pending && usage_tasks==1);
        {DWORD action=~0u;NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_retire_workerless_frontend(rootConnection,
            rootProcess.dwProcessId,rootGeneration,&action) && action==COMMON_PROTOCOL_FRONTEND_RETIRE_NONE);}
        {
            PCONSOLERECORD source;PDOSRECORD record;ULONG saved;
            for(source=DOSHead;source && source->SequenceNumber!=workerGeneration;source=source->Next){}
            NTSRV_EXE_TEST_CHECK(source && source->DOSRecord);record=source->DOSRecord;saved=record->VDMState;
            /* State-projection unit test only: not guest execution acceptance.
             * Actual original dispatch/record creation is exercised above. */
            record->VDMState=VDM_READY;
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_usage(rootConnection,rootProcess.dwProcessId,rootGeneration,
                &usage_pending,&usage_tasks) && !usage_pending && !usage_tasks);
            record->VDMState=VDM_HAS_RETURNED_ERROR_CODE;
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_usage(rootConnection,rootProcess.dwProcessId,rootGeneration,
                &usage_pending,&usage_tasks) && !usage_tasks);
            record->VDMState=VDM_BUSY;
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_usage(rootConnection,rootProcess.dwProcessId,rootGeneration,
                &usage_pending,&usage_tasks) && usage_tasks==1);
            record->VDMState=saved;
        }
        NTSRV_EXE_TEST_CHECK(GetProcessId(peer)==rootProcess.dwProcessId && deliveredGeneration==rootGeneration);
        NTSRV_EXE_TEST_CHECK(WriteFile(ui,"R",1,&count,NULL) && count==1);
        NTSRV_EXE_TEST_CHECK(ReadFile(delivered,&payload,1,&count,NULL) && count==1 && payload=='R');
        CloseHandle(delivered);CloseHandle(peer);CloseHandle(deliveredReady);CloseHandle(ui);
        /* Delivery is one-shot. A second wait has no future capability to
         * await and must return the same terminal status as TakeFrontend. */
        duplicate.connection=worker;duplicate.pid=child.dwProcessId;duplicate.generation=workerGeneration;
        duplicateThread=CreateThread(NULL,0,ntsrv_exe_test_frontend_wait,&duplicate,0,NULL);NTSRV_EXE_TEST_CHECK(duplicateThread);
        duplicateWait=WaitForSingleObject(duplicateThread,1000);
        fprintf(stdout,"duplicate frontend wait: wait=%lu error=%lu\n",duplicateWait,duplicate.error);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(rootProcess.hProcess,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_frontend_usage(rootConnection,rootProcess.dwProcessId,rootGeneration,
            &usage_pending,&usage_tasks) && !usage_pending && usage_tasks==1);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(rootConnection)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,0));
        NTSRV_EXE_TEST_CHECK(TerminateProcess(rootProcess.hProcess,0));
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(rootProcess.hProcess,5000)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(duplicateThread,5000)==WAIT_OBJECT_0);
        CloseHandle(duplicateThread);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(worker)==ERROR_SUCCESS);
        CloseHandle(rootProcess.hThread);CloseHandle(rootProcess.hProcess);
        CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
        CloseHandle(capability);CloseHandle(other);CloseHandle(ready);
        NTSRV_EXE_TEST_CHECK(duplicateWait==WAIT_OBJECT_0 && duplicate.error==ERROR_ALREADY_EXISTS &&
            !duplicate.pipe && !duplicate.frontend && !duplicate.ready && !duplicate.frontend_generation);
        puts("PASS: original command authorizes root channel; launcher/root rundown preserves worker");
        return 0;
    }
    {
        HANDLE pending=NULL,ui=NULL,delivered=NULL,peer=NULL,ready,deliveredReady=NULL;
        DWORD rootGeneration=0,count=0,flags=HANDLE_FLAG_INHERIT;
        char payload=0;
        ntsrv_exe_test_frontend_wait_state waiting={0};
        HANDLE waitingThread=NULL;
        HANDLE capability=CreateEventW(NULL,TRUE,FALSE,NULL);
        NTSRV_EXE_TEST_CHECK(capability);
        /* Transport validation follows the same broker admission as the
         * production worker. Association alone cannot publish an endpoint. */
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_register_frontend_root(launcher,GetCurrentProcessId(),
            launcherGeneration,capability));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_request_frontend(launcher,GetCurrentProcessId(),
            launcherGeneration,capability));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_worker_io_transition(worker,child.dwProcessId,
            workerGeneration,COMMON_PROTOCOL_WORKER_IO_ACQUIRE));
        wowFrontend=capability; /* Retain this root for the later WOW boundary checks. */
        ready=CreateEventW(NULL,TRUE,FALSE,NULL);NTSRV_EXE_TEST_CHECK(ready);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_frontend_pair(&pending,&ui)==0);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_attach_frontend(launcher,GetCurrentProcessId(),
            launcherGeneration+1,pending,ready)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_attach_frontend(launcher,GetCurrentProcessId(),
            launcherGeneration,self,ready)==ERROR_INVALID_PARAMETER);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_attach_frontend(launcher,GetCurrentProcessId(),
            launcherGeneration,pending,self)==ERROR_INVALID_PARAMETER);
        if(argc==2 && (!strcmp(argv[1],"--frontend-wait") ||
            !strcmp(argv[1],"--frontend-wait-worker-loss"))) {
            waiting.connection=worker;waiting.pid=child.dwProcessId;waiting.generation=workerGeneration;
            waitingThread=CreateThread(NULL,0,ntsrv_exe_test_frontend_wait,&waiting,0,NULL);NTSRV_EXE_TEST_CHECK(waitingThread);
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(waitingThread,100)==WAIT_TIMEOUT);
            if(!strcmp(argv[1],"--frontend-wait-worker-loss")) {
                NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,23));
                NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
                NTSRV_EXE_TEST_CHECK(WaitForSingleObject(waitingThread,5000)==WAIT_OBJECT_0);
                NTSRV_EXE_TEST_CHECK(waiting.error==ERROR_ACCESS_DENIED && !waiting.pipe &&
                    !waiting.frontend && !waiting.ready && !waiting.frontend_generation);
                CloseHandle(waitingThread);CloseHandle(pending);CloseHandle(ui);CloseHandle(ready);
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(worker)==ERROR_SUCCESS);worker=NULL;
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
                CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
                puts("PASS: waiting frontend delivery cancels on worker death without publishing handles");
                return 0;
            }
        }
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_attach_frontend(launcher,GetCurrentProcessId(),
            launcherGeneration,pending,ready)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_attach_frontend(launcher,GetCurrentProcessId(),
            launcherGeneration,pending,ready)==ERROR_ALREADY_EXISTS);
        CloseHandle(pending);
        if (argc==2 && !strcmp(argv[1],"--frontend-rundown")) {
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
            NTSRV_EXE_TEST_CHECK(!ReadFile(ui,&payload,1,&count,NULL) && GetLastError()==ERROR_BROKEN_PIPE);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_take_frontend(worker,child.dwProcessId,workerGeneration,
                &delivered,&peer,&rootGeneration,&deliveredReady)==ERROR_PIPE_NOT_CONNECTED && !delivered && !peer && !deliveredReady);
            CloseHandle(ui);CloseHandle(ready);
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
            NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,0));
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(worker)==ERROR_SUCCESS);worker=NULL;
            CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
            puts("PASS: launcher rundown closes I/O channel without terminating worker");
            return 0;
        }
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_take_frontend(launcher,GetCurrentProcessId(),launcherGeneration,
            &delivered,&peer,&rootGeneration,&deliveredReady)==ERROR_ACCESS_DENIED && !delivered && !peer && !deliveredReady);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_take_frontend(worker,child.dwProcessId,workerGeneration+1,
            &delivered,&peer,&rootGeneration,&deliveredReady)==ERROR_ACCESS_DENIED);
        if(waitingThread) {
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(waitingThread,5000)==WAIT_OBJECT_0 && !waiting.error);
            CloseHandle(waitingThread);
            delivered=waiting.pipe;peer=waiting.frontend;rootGeneration=waiting.frontend_generation;
            deliveredReady=waiting.ready;
        } else {
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_take_frontend(worker,child.dwProcessId,workerGeneration,
                &delivered,&peer,&rootGeneration,&deliveredReady)==ERROR_SUCCESS);
        }
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(deliveredReady,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_CHECK(!SetEvent(deliveredReady) && GetLastError()==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(SetEvent(ready) && WaitForSingleObject(deliveredReady,0)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_CHECK(ResetEvent(ready) && WaitForSingleObject(deliveredReady,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_CHECK(GetHandleInformation(deliveredReady,&flags) && !(flags&HANDLE_FLAG_INHERIT));
        NTSRV_EXE_TEST_CHECK(GetProcessId(peer)==GetCurrentProcessId() && rootGeneration==launcherGeneration);
        NTSRV_EXE_TEST_CHECK(!TerminateProcess(peer,99) && GetLastError()==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(GetHandleInformation(delivered,&flags) && !(flags&HANDLE_FLAG_INHERIT));
        NTSRV_EXE_TEST_CHECK(WriteFile(ui,"F",1,&count,NULL) && count==1);
        NTSRV_EXE_TEST_CHECK(ReadFile(delivered,&payload,1,&count,NULL) && count==1 && payload=='F');
        NTSRV_EXE_TEST_CHECK(WriteFile(delivered,"W",1,&count,NULL) && count==1);
        NTSRV_EXE_TEST_CHECK(ReadFile(ui,&payload,1,&count,NULL) && count==1 && payload=='W');
        CloseHandle(peer);CloseHandle(delivered);CloseHandle(deliveredReady);CloseHandle(ready);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_take_frontend(worker,child.dwProcessId,workerGeneration,
            &delivered,&peer,&rootGeneration,&deliveredReady)==ERROR_ALREADY_EXISTS && !delivered && !peer && !deliveredReady);
        NTSRV_EXE_TEST_CHECK(!ReadFile(ui,&payload,1,&count,NULL) && GetLastError()==ERROR_BROKEN_PIPE);
        CloseHandle(ui);
    }
    NTSRV_EXE_TEST_CHECK(claimed==reservation && task==reply.u.CheckVDM.iTask && console!=NULL);
    /* Check the production tree against authenticated worker registration. */
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_snapshot_worker(service,&managementEpoch,&workerInfo,&workerInfoCount)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(workerInfoCount==1 && workerInfo.key.generation==workerGeneration &&
        workerInfo.started_filetime!=0 && !wcscmp(workerInfo.image,L"MEM.EXE"));
    {
        ntsrv_exe_base_worker_info *copied=NULL;
        uint64_t copiedEpoch=0;
        uint32_t copiedCount=0;
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_snapshot_copy(service,&copiedEpoch,&copied,&copiedCount));
        NTSRV_EXE_TEST_CHECK(copied && copiedEpoch==managementEpoch && copiedCount==2);
        NTSRV_EXE_TEST_CHECK(copied[0].key.category==COMMON_PROTOCOL_MANAGEMENT_FRONTEND &&
            copied[0].key.generation==launcherGeneration && copied[0].depth==0);
        NTSRV_EXE_TEST_CHECK(copied[1].key.category==COMMON_PROTOCOL_MANAGEMENT_WORKER &&
            copied[1].key.generation==workerGeneration && copied[1].depth==1 &&
            copied[1].parent.generation==launcherGeneration);
        NTSRV_EXE_TEST_CHECK(!memcmp(&copied[1],&workerInfo,sizeof(workerInfo)));
        {
            common_protocol_task_trace_node *trace=NULL;
            uint32_t trace_count=0,coverage=0;
            ntsrv_exe_base_management_key selector=copied[1].key;
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_task_trace(service,&selector,&coverage,&trace,&trace_count));
            NTSRV_EXE_TEST_CHECK(coverage&COMMON_PROTOCOL_TASK_TRACE_GAP_OBSERVATION);
            NTSRV_EXE_TEST_CHECK(trace_count==1 && trace && trace[0].node && !trace[0].parent &&
                trace[0].relation==COMMON_PROTOCOL_TASK_TRACE_DIRECT && trace[0].source==COMMON_PROTOCOL_TASK_TRACE_SOURCE_RECORD &&
                !wcscmp(trace[0].image,L"MEM.EXE"));
            if(trace && trace_count==1)firstTraceIdentity=trace[0].node;
            free(trace);trace=NULL;
            ++selector.instance;
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_task_trace(service,&selector,&coverage,&trace,&trace_count)==ERROR_INVALID_HANDLE);
            NTSRV_EXE_TEST_CHECK(!trace && !trace_count && !coverage);
            selector=copied[1].key;++selector.generation;
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_task_trace(service,&selector,&coverage,&trace,&trace_count)==ERROR_NOT_FOUND);
            selector=copied[0].key;
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_task_trace(service,&selector,&coverage,&trace,&trace_count)==ERROR_NOT_SUPPORTED);
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
        }
        {
            ntsrv_exe_base_management_key stale=copied[1].key;
            ++stale.instance;
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_close_management_node(service,&stale)==ERROR_INVALID_HANDLE);
            stale=copied[1].key;++stale.generation;
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_close_management_node(service,&stale)==ERROR_NOT_FOUND);
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
        }
        free(copied);
        copied=(ntsrv_exe_base_worker_info *)(ULONG_PTR)1;
        copiedEpoch=1;copiedCount=1;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_snapshot_copy(NULL,&copiedEpoch,&copied,&copiedCount)==ERROR_INVALID_PARAMETER);
        NTSRV_EXE_TEST_CHECK(!copied && !copiedEpoch && !copiedCount);
    }
    /* READY alone is not worker readiness: a resident COMMAND prompt has no
     * outstanding GetNextVDMCommand wait to receive an unrelated launch. */
    { BOOL recordExists=FALSE;
      NTSRV_EXE_TEST_CHECK(!BaseSrvDOSWorkerWaitPending(console,&recordExists) && recordExists); }
    get.u.GetNextVDMCommand.StartupInfo=&getStartup;
    get.u.GetNextVDMCommand.VDMState=ASKING_FOR_PIF|ASKING_FOR_DOS_BINARY;
    NTSRV_EXE_TEST_CHECK(common_base_srv_encode_get_command(&get,&getWire));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_get(worker,child.dwProcessId,workerGeneration,&getWire,&getAnswer,&getWait,standard,&standardCount)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(getWait==NULL && standardCount==0);
    common_base_srv_release_get_command(&getAnswer);
    ZeroMemory(&get,sizeof(get));
    get.u.GetNextVDMCommand.StartupInfo=&getStartup;
    get.u.GetNextVDMCommand.VDMState=ASKING_FOR_FIRST_COMMAND|ASKING_FOR_DOS_BINARY;
    get.u.GetNextVDMCommand.CmdLine=getCmd;get.u.GetNextVDMCommand.CmdLen=sizeof(getCmd);
    get.u.GetNextVDMCommand.AppName=getApp;get.u.GetNextVDMCommand.AppLen=sizeof(getApp);
    get.u.GetNextVDMCommand.Env=getEnv;get.u.GetNextVDMCommand.EnvLen=sizeof(getEnv);
    get.u.GetNextVDMCommand.PifFile=getPif;get.u.GetNextVDMCommand.PifLen=sizeof(getPif);
    get.u.GetNextVDMCommand.CurDirectory=getDirectory;
    get.u.GetNextVDMCommand.CurDirectoryLen=sizeof(getDirectory);
    NTSRV_EXE_TEST_CHECK(common_base_srv_encode_get_command(&get,&getWire));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_get(worker,child.dwProcessId,workerGeneration,&getWire,&getAnswer,&getWait,standard,&standardCount)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(getWait==NULL && standardCount==3 &&
        standard[0]!=NULL && standard[1]!=NULL && standard[2]!=NULL);
    {
        uint64_t delivered=0,wrong=99;
        VDM_GET_RESULT invalid=getAnswer;
        invalid.fields[0].size=sizeof(getCmd)+1;
        NTSRV_EXE_TEST_CHECK(!common_base_srv_apply_get_command(&invalid,&get,&wrong) && !wrong);
        wrong=99;
        invalid=getAnswer;
        invalid.fields[0].data=NULL;
        NTSRV_EXE_TEST_CHECK(!common_base_srv_apply_get_command(&invalid,&get,&wrong) && !wrong);
        NTSRV_EXE_TEST_CHECK(common_base_srv_apply_get_command(&getAnswer,&get,&delivered));
        NTSRV_EXE_TEST_CHECK(delivered!=0);
    }
    NTSRV_EXE_TEST_CHECK(WriteFile(standard[1],"S34\n",4,&bytes,NULL) && bytes==4);
    NTSRV_EXE_TEST_CHECK(ReadFile(stdoutRead,streamText,4,&bytes,NULL) && bytes==4 &&
        !memcmp(streamText,"S34\n",4));
    common_base_srv_release_get_command(&getAnswer);
    ZeroMemory(&get,sizeof(get));
    get.u.GetNextVDMCommand.StartupInfo=&getStartup;
    /* Complete with a nonzero result and enter the original GetNext wait.
     * The later task's zero must not inherit this result (S8). */
    get.u.GetNextVDMCommand.VDMState=ASKING_FOR_DOS_BINARY;
    get.u.GetNextVDMCommand.ExitCode=7;
    NTSRV_EXE_TEST_CHECK(common_base_srv_encode_get_command(&get,&getWire));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_get(worker,child.dwProcessId,workerGeneration,&getWire,&getAnswer,&getWait,standard,&standardCount)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(getWait!=NULL && standardCount==0);
    common_base_srv_release_get_command(&getAnswer);
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(getWait,0)==WAIT_TIMEOUT);
    { BOOL recordExists=FALSE;
      NTSRV_EXE_TEST_CHECK(BaseSrvDOSWorkerWaitPending(console,&recordExists) && recordExists); }
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(parentEvent,0)==WAIT_OBJECT_0);
    { HANDLE peer=NULL;
      NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_retain_command_worker(launcher,GetCurrentProcessId(),
          launcherGeneration,&peer)==ERROR_NOT_READY && peer==NULL); }
    { DWORD exitCode=STILL_ACTIVE;
      HANDLE native=NULL;
      NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_select_native_worker(launcher,GetCurrentProcessId(),
          launcherGeneration,&native)==ERROR_INVALID_STATE && !native);
      NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_exit_code(launcher,GetCurrentProcessId(),launcherGeneration,
          parentReceipt,&exitCode)==ERROR_SUCCESS && exitCode==7);
      NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_select_native_worker(launcher,GetCurrentProcessId(),
          launcherGeneration,&native)==ERROR_NOT_FOUND && !native); }
    /* Service API handles are borrowed receipt references; the RPC boundary
     * duplicates them for a remote caller. This in-process fixture must not
     * close them and later let receipt teardown close a reused handle value. */
    parentEvent=NULL;

    /* A same-Console launch may now use the original ready record: CheckDOS
     * signals the actual worker wait and the second-time Get consumes it. */
    BOOL reenter=argc==2 && !strncmp(argv[1],"--reenter-",10);
    if(reenter) {
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_borrow_identity(identity,&laterChild));
    } else {
        NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|DETACHED_PROCESS,NULL,NULL,&startup,&laterChild));
    }
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_connect(service,laterChild.hProcess,&later,&laterGeneration)==ERROR_SUCCESS);
    {
        DWORD members[2]={laterChild.dwProcessId,child.dwProcessId};
        laterFrontend=CreateEventW(NULL,TRUE,FALSE,NULL);NTSRV_EXE_TEST_CHECK(laterFrontend);
        { DWORD rootError=ntsrv_exe_base_service_register_frontend_root(later,laterChild.dwProcessId,
              laterGeneration,laterFrontend);
          if(rootError)fprintf(stderr,"later root admission error=%lu\n",rootError);
          NTSRV_EXE_TEST_CHECK(rootError==ERROR_SUCCESS); }
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_report_console_members(later,laterChild.dwProcessId,
            laterGeneration,2,members)==ERROR_SUCCESS);
    }
    check.u.CheckVDM.ConsoleHandle=COMMON_BASE_SRV_CONSOLE_EXISTING;
    common_base_srv_encode_check_command(&check.u.CheckVDM,&wire);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_check(later,laterChild.dwProcessId,laterGeneration,&wire,NULL,&answer,
        &laterParentEvent,&laterParentReceipt)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(common_base_srv_apply_check_reply(&answer,&reply.u.CheckVDM));
    NTSRV_EXE_TEST_CHECK(answer.status==STATUS_SUCCESS && reply.u.CheckVDM.VDMState==VDM_PRESENT_AND_READY &&
        laterParentEvent!=NULL && laterParentReceipt!=0);
    NTSRV_EXE_TEST_CHECK(laterParentReceipt!=parentReceipt);
    {
        ntsrv_exe_base_management_key key={managementEpoch,COMMON_PROTOCOL_MANAGEMENT_WORKER,workerGeneration,0};
        common_protocol_task_trace_node *trace=NULL;uint32_t trace_count=0,coverage=0;
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_task_trace(service,&key,&coverage,&trace,&trace_count));
        NTSRV_EXE_TEST_CHECK(firstTraceIdentity && trace_count==1 && trace && trace[0].node &&
            trace[0].node!=firstTraceIdentity && trace[0].relation==COMMON_PROTOCOL_TASK_TRACE_DIRECT);
        /* Active Direct identity still changes on genuine record reuse.
         * The original record proves completion even without a guest
         * callback. That ended observation must not survive as history. */
        NTSRV_EXE_TEST_CHECK(trace[0].state==COMMON_PROTOCOL_TASK_TRACE_LIVE);
        if(trace)free(trace);
    }
    {
        HANDLE pending=NULL,ui=NULL,ready=CreateEventW(NULL,TRUE,FALSE,NULL);
        NTSRV_EXE_TEST_CHECK(ready);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_frontend_pair(&pending,&ui)==0);
        /* The worker's live endpoint belongs to the original root. A second
         * authenticated root cannot replace it merely by selecting the same
         * resident worker. Same-root duplicate rejection is checked above. */
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_attach_frontend(later,laterChild.dwProcessId,
            laterGeneration,pending,ready)==ERROR_ACCESS_DENIED);
        CloseHandle(pending);CloseHandle(ui);CloseHandle(ready);
    }
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(getWait,0)==WAIT_OBJECT_0);
    { HANDLE peer=NULL;
      NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_retain_command_worker(later,laterChild.dwProcessId,
          laterGeneration,&peer)==ERROR_SUCCESS);
      NTSRV_EXE_TEST_CHECK(peer && GetProcessId(peer)==child.dwProcessId);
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
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_reenter(worker,child.dwProcessId,workerGeneration,
            INCREMENT_REENTER_COUNT)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_reenter(worker,child.dwProcessId,workerGeneration,
            DECREMENT_REENTER_COUNT)==ERROR_SUCCESS);
    }
    NTSRV_EXE_TEST_CHECK(common_base_srv_encode_get_command(&get,&getWire));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_get(worker,child.dwProcessId,workerGeneration,&getWire,&getAnswer,&getWait,standard,&standardCount)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(getWait==NULL && standardCount==0);
    NTSRV_EXE_TEST_CHECK(common_base_srv_apply_get_command(&getAnswer,&get,&direct));
    puts("PASS DOS Get replaces previous request on resident-worker reuse");
    NTSRV_EXE_TEST_CHECK(get.ReturnValue==STATUS_SUCCESS &&
        get.u.GetNextVDMCommand.CmdLen==sizeof(cmd) && !memcmp(getCmd,cmd,sizeof(cmd)));
    common_base_srv_release_get_command(&getAnswer);
    if(reenter) {
        BOOL startupOrder=!strcmp(argv[1],"--reenter-before-increment");
        BOOL queued=!strcmp(argv[1],"--reenter-pending-command");
        BOOL nested=!strcmp(argv[1],"--reenter-nested-return");
        BOOL early=strcmp(argv[1],"--reenter-after-return") && !startupOrder;
        DWORD wake,exitCode=STILL_ACTIVE;
        /* Same completed nested command, with the native parent finishing
         * either before or after cmdReturnExitCode requests its next command.
         * No sleeps: calls fix the ordering at the real service boundary. */
        if (nested) NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_reenter(worker,child.dwProcessId,
            workerGeneration,INCREMENT_REENTER_COUNT)==ERROR_SUCCESS);
        if (!queued && !startupOrder) NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_reenter(worker,
            child.dwProcessId,workerGeneration,INCREMENT_REENTER_COUNT)==ERROR_SUCCESS);
        if (early && !queued) NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_reenter(worker,child.dwProcessId,
            workerGeneration,DECREMENT_REENTER_COUNT)==ERROR_SUCCESS);
        get.u.GetNextVDMCommand.VDMState=RETURN_ON_NO_COMMAND |
            (startupOrder ? NO_PARENT_TO_WAKE : 0);
        get.u.GetNextVDMCommand.ExitCode=29;
        NTSRV_EXE_TEST_CHECK(common_base_srv_encode_get_command(&get,&getWire));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_get(worker,child.dwProcessId,workerGeneration,
            &getWire,&getAnswer,&getWait,standard,
            &standardCount)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(!standardCount);
        NTSRV_EXE_TEST_CHECK(common_base_srv_apply_get_command(&getAnswer,&get,&direct));
        common_base_srv_release_get_command(&getAnswer);
        if (!startupOrder) {
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(laterParentEvent,0)==WAIT_OBJECT_0);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_exit_code(later,laterChild.dwProcessId,laterGeneration,
                laterParentReceipt,&exitCode)==ERROR_SUCCESS && exitCode==29);
        }
        if (!early) {
            NTSRV_EXE_TEST_CHECK(getWait);
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(getWait,0)==WAIT_TIMEOUT);
            if (startupOrder) {
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_reenter(worker,child.dwProcessId,
                    workerGeneration,INCREMENT_REENTER_COUNT)==ERROR_SUCCESS);
                NTSRV_EXE_TEST_CHECK(WaitForSingleObject(getWait,0)==WAIT_TIMEOUT);
            }
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_reenter(worker,child.dwProcessId,
                workerGeneration,DECREMENT_REENTER_COUNT)==ERROR_SUCCESS);
        }
        wake=getWait ? WaitForSingleObject(getWait,0) :
            (get.ReturnValue==STATUS_NO_MEMORY ? WAIT_OBJECT_0 : WAIT_FAILED);
        fprintf(stdout,"reenter mode=%s wait=%lu expected=0\n",argv[1],wake);
        if (wake==WAIT_OBJECT_0) {
            if (getWait) {
                get.u.GetNextVDMCommand.VDMState=RETURN_ON_NO_COMMAND|ASKING_FOR_SECOND_TIME;
                get.u.GetNextVDMCommand.ExitCode=0;
                NTSRV_EXE_TEST_CHECK(common_base_srv_encode_get_command(&get,&getWire));
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_get(worker,child.dwProcessId,workerGeneration,
                    &getWire,&getAnswer,&getWait,standard,
                    &standardCount)==ERROR_SUCCESS);
                NTSRV_EXE_TEST_CHECK(!getWait && !standardCount);
                NTSRV_EXE_TEST_CHECK(common_base_srv_apply_get_command(&getAnswer,&get,&direct));
                NTSRV_EXE_TEST_CHECK(get.ReturnValue==STATUS_NO_MEMORY);
                common_base_srv_release_get_command(&getAnswer);
            }
            /* The consumed completion cannot wake a later shell-out; nor
             * may a stale command-delivery event bypass its native wait. */
            get.u.GetNextVDMCommand.VDMState=RETURN_ON_NO_COMMAND|NO_PARENT_TO_WAKE;
            get.u.GetNextVDMCommand.ExitCode=0;
            NTSRV_EXE_TEST_CHECK(common_base_srv_encode_get_command(&get,&getWire));
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_get(worker,child.dwProcessId,workerGeneration,
                &getWire,&getAnswer,&getWait,standard,
                &standardCount)==ERROR_SUCCESS);
            NTSRV_EXE_TEST_CHECK(getWait && !standardCount);
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(getWait,0)==WAIT_TIMEOUT);
            common_base_srv_release_get_command(&getAnswer);
        }
        /* Worker death drives real rundown. The later launcher only supplies
         * a different authenticated PID and disconnects while still alive. */
        NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,0));
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(worker)==ERROR_SUCCESS);worker=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(later)==ERROR_SUCCESS);later=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
        CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
        /* Process signalling precedes completion of its registered rundown. */
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_wait_retirement(service,0));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_is_empty(service));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_stop(service));
        NTSRV_EXE_TEST_CHECK(wake==WAIT_OBJECT_0);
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
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_select_native_worker(later,laterChild.dwProcessId,
                laterGeneration,&native)==ERROR_INVALID_STATE && !native);
        }
        /* Complete the second command through original GetNext before its
         * launcher dies. A late process notification/rundown must not treat
         * this retired pair as an unfinished task and kill the idle worker. */
        get.u.GetNextVDMCommand.VDMState=ASKING_FOR_DOS_BINARY;
        get.u.GetNextVDMCommand.ExitCode=29;
        NTSRV_EXE_TEST_CHECK(common_base_srv_encode_get_command(&get,&getWire));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_get(worker,child.dwProcessId,workerGeneration,&getWire,&getAnswer,&getWait,standard,&standardCount)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(getWait && !standardCount);
        common_base_srv_release_get_command(&getAnswer);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(laterParentEvent,0)==WAIT_OBJECT_0);
        if (workerLoss) {
            if (workerExit) {
                BOOL closeWait=FALSE;
                NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_exit(worker,child.dwProcessId,workerGeneration,FALSE,0,&closeWait));
                /* A late Console callback may submit the same completion again.
                 * It must not overwrite the saved nonzero parent result. */
                NTSRV_EXE_TEST_CHECK(laterParentReceipt && ntsrv_exe_base_service_exit(worker,child.dwProcessId,
                    workerGeneration,FALSE,0,&closeWait)==ERROR_INVALID_PARAMETER && !closeWait);
            }
            NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,91));
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
            (void)BaseSrvDOSWorkerWaitPending(console,&recordExists);
            if(recordExists) {
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_wait_retirement(service,workerGeneration));
                (void)BaseSrvDOSWorkerWaitPending(console,&recordExists);
            }
            NTSRV_EXE_TEST_CHECK(!recordExists);
            /* A different receipt must not consume the completed reply. */
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_exit_code(later,laterChild.dwProcessId,laterGeneration,
                laterParentReceipt+2,&exitCode)==ERROR_SUCCESS && exitCode==0);
            collectedError=ntsrv_exe_base_service_exit_code(later,laterChild.dwProcessId,laterGeneration,
                laterParentReceipt,&exitCode);
            fprintf(stdout,"completed-before-worker-loss: query=%lu exit=%lu expected=29\n",collectedError,exitCode);
            {
                DWORD repeated=STILL_ACTIVE;
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_exit_code(later,laterChild.dwProcessId,laterGeneration,
                    laterParentReceipt,&repeated)==ERROR_SUCCESS && repeated==0);
            }
        } else if (collected) {
            HANDLE native=NULL;
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_exit_code(later,laterChild.dwProcessId,laterGeneration,
                laterParentReceipt+2,&exitCode)==ERROR_SUCCESS && exitCode==0);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_select_native_worker(later,laterChild.dwProcessId,
                laterGeneration,&native)==ERROR_INVALID_STATE && !native);
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_exit_code(later,laterChild.dwProcessId,laterGeneration,
                laterParentReceipt,&exitCode)==ERROR_SUCCESS && exitCode==29);
            /* Only collecting the exact completed DOS receipt permits native
             * selection. This fixture has no native worker to select. */
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_select_native_worker(later,laterChild.dwProcessId,
                laterGeneration,&native)==ERROR_NOT_FOUND && !native);
        }
        laterParentEvent=NULL; /* borrowed receipt, not ours to close */
        NTSRV_EXE_TEST_CHECK(TerminateProcess(laterChild.hProcess,71));
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(laterChild.hProcess,5000)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(later)==ERROR_SUCCESS);later=NULL;
        /* Disconnect is synchronous: observe its result, not a sleep-based
         * guess that the connection rundown has happened. */
        if (!workerLoss) {
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(getWait,0)==WAIT_TIMEOUT);
            NTSRV_EXE_TEST_CHECK(BaseSrvDOSWorkerWaitPending(console,&recordExists) && recordExists);
            puts(collected ?
            "PASS: completed command=29 collected=1; late launcher death/rundown preserves idle worker and original GetNext wait" :
            "PASS: completed command=29 collected=0; late launcher death/rundown preserves idle worker and original GetNext wait");
            NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,0));
        }
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(worker)==ERROR_SUCCESS);worker=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
        CloseHandle(laterChild.hThread);CloseHandle(laterChild.hProcess);
        CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_wait_retirement(service,0));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_is_empty(service));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_stop(service));
        if (workerLoss) {
            NTSRV_EXE_TEST_CHECK(collectedError==ERROR_SUCCESS && exitCode==29);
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
        ntsrv_exe_test_rundown_race competing={0};
        HANDLE rundownThread=NULL;
        /* The manager's positive path receives only the selected snapshot
         * identity.  The service resolves its retained watch and the normal
         * worker-exit callback must wake the waiting parent and remove the
         * original record before this fixture tears down its own processes. */
        if (!strcmp(argv[1],"--unfinished-worker-exit")) {
            BOOL closeWait=FALSE;
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_exit(worker,child.dwProcessId,workerGeneration,FALSE,0,&closeWait));
            NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,91));
        } else if (strcmp(argv[1],"--management-terminate")) {
            HANDLE retainedEvent=NULL;
            NTSRV_EXE_TEST_CHECK(DuplicateHandle(GetCurrentProcess(),laterParentEvent,GetCurrentProcess(),
                &retainedEvent,SYNCHRONIZE,FALSE,0));
            /* ServiceDisconnect drains its borrowed receipt handle. Keep
             * a fixture-owned reference to observe the original completion. */
            laterParentEvent=retainedEvent;
            if (!strcmp(argv[1],"--launcher-exit-survival")) {
                NTSRV_EXE_TEST_CHECK(TerminateProcess(laterChild.hProcess,71));
                NTSRV_EXE_TEST_CHECK(WaitForSingleObject(laterChild.hProcess,5000)==WAIT_OBJECT_0);
            }
            if (race) {
                competing.connection=later;competing.error=ERROR_IO_PENDING;
                competing.ready=CreateEventW(NULL,TRUE,FALSE,NULL);
                competing.go=CreateEventW(NULL,TRUE,FALSE,NULL);
                NTSRV_EXE_TEST_CHECK(competing.ready && competing.go);
                rundownThread=CreateThread(NULL,0,ntsrv_exe_test_competing_rundown,&competing,0,NULL);
                NTSRV_EXE_TEST_CHECK(rundownThread && WaitForSingleObject(competing.ready,5000)==WAIT_OBJECT_0);
            } else NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(later)==ERROR_SUCCESS);
            later=NULL;
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(laterParentEvent,0)==WAIT_TIMEOUT);
            /* Complete the original DOS record after its submitter vanished:
             * nonzero task exit is not a worker failure. */
            get.u.GetNextVDMCommand.VDMState=ASKING_FOR_DOS_BINARY;
            get.u.GetNextVDMCommand.ExitCode=29;
            NTSRV_EXE_TEST_CHECK(common_base_srv_encode_get_command(&get,&getWire));
            if (race) NTSRV_EXE_TEST_CHECK(SetEvent(competing.go));
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_get(worker,child.dwProcessId,workerGeneration,
                &getWire,&getAnswer,&getWait,standard,
                &standardCount)==ERROR_SUCCESS);
            NTSRV_EXE_TEST_CHECK(getWait && !standardCount);
            common_base_srv_release_get_command(&getAnswer);
            if (race) {
                DWORD threadCode;
                NTSRV_EXE_TEST_CHECK(WaitForSingleObject(rundownThread,5000)==WAIT_OBJECT_0);
                NTSRV_EXE_TEST_CHECK(GetExitCodeThread(rundownThread,&threadCode) && !threadCode && !competing.error);
                CloseHandle(rundownThread);CloseHandle(competing.go);CloseHandle(competing.ready);
            }
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(laterParentEvent,0)==WAIT_OBJECT_0);
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
            NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,0)); /* fixture cleanup */
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        } else {
            ntsrv_exe_test_native_close close={0};
            HANDLE close_thread;
            /* Emulate the worker-base carrier: NTSRV signals the generic
             * shutdown event, and the worker owns its normal process exit. */
            NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_connection_control(FALSE,worker,child.dwProcessId,
                workerGeneration,&close.stop));
            close.process=child.hProcess;
            close.closed=CreateEventW(NULL,TRUE,FALSE,NULL);
            NTSRV_EXE_TEST_CHECK(close.closed);
            close_thread=CreateThread(NULL,0,ntsrv_exe_test_acknowledge_native_close,&close,0,NULL);
            NTSRV_EXE_TEST_CHECK(close_thread);
            ntsrv_exe_base_management_key closeKey={managementEpoch,COMMON_PROTOCOL_MANAGEMENT_WORKER,workerGeneration,0};
            NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_close_management_node(service,&closeKey)==ERROR_SUCCESS);
            NTSRV_EXE_TEST_CHECK(WaitForSingleObject(close_thread,5000)==WAIT_OBJECT_0 &&
                GetExitCodeThread(close_thread,&exitCode) && !exitCode &&
                close.observed==WAIT_OBJECT_0 && WaitForSingleObject(close.closed,0)==WAIT_OBJECT_0);
            CloseHandle(close_thread);CloseHandle(close.closed);CloseHandle(close.stop);
        }
        { DWORD wait=WaitForSingleObject(laterParentEvent,5000);
          if (wait!=WAIT_OBJECT_0) fprintf(stderr,"pair completion wait=%lu error=%lu handle=%p\n",wait,GetLastError(),laterParentEvent);
          NTSRV_EXE_TEST_CHECK(wait==WAIT_OBJECT_0); }
        if (later) {
            DWORD result=ntsrv_exe_base_service_exit_code(later,laterChild.dwProcessId,laterGeneration,
                laterParentReceipt,&exitCode);
            if (!strcmp(argv[1],"--unfinished-worker-exit"))
                NTSRV_EXE_TEST_CHECK(result==ERROR_SUCCESS && exitCode==0);
            else NTSRV_EXE_TEST_CHECK(result==ERROR_PROCESS_ABORTED);
        }
        if (strcmp(argv[1],"--management-terminate") && strcmp(argv[1],"--unfinished-worker-exit")) CloseHandle(laterParentEvent);
        laterParentEvent=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(worker)==ERROR_SUCCESS);worker=NULL;
        { DWORD release=ntsrv_exe_base_service_release_reservation(launcher,GetCurrentProcessId(),
              launcherGeneration,reservation);
          /* Process-exit cleanup may already have released the reservation. */
          NTSRV_EXE_TEST_CHECK(release==ERROR_SUCCESS || release==ERROR_NOT_FOUND); }
        if (later) { NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(later)==ERROR_SUCCESS);later=NULL; }
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        TerminateProcess(laterChild.hProcess,0);WaitForSingleObject(laterChild.hProcess,5000);
        CloseHandle(laterChild.hThread);CloseHandle(laterChild.hProcess);
        CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_wait_retirement(service,0));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_is_empty(service));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_stop(service));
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
    NTSRV_EXE_TEST_CHECK(TerminateProcess(child.hProcess,0));
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(laterParentEvent,5000)==WAIT_OBJECT_0);
    { DWORD exitCode=STILL_ACTIVE;
      NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_exit_code(later,laterChild.dwProcessId,laterGeneration,
          laterParentReceipt,&exitCode)==ERROR_PROCESS_ABORTED); }
    laterParentEvent=NULL;
    parentEvent=NULL;
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(worker)==ERROR_SUCCESS);worker=NULL;
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_prepare_worker(launcher,GetCurrentProcessId(),launcherGeneration,
        reservation,child.hProcess)==ERROR_PROCESS_ABORTED);
    { DWORD release=ntsrv_exe_base_service_release_reservation(launcher,GetCurrentProcessId(),
          launcherGeneration,reservation);
      /* The worker-exit watch owns reservation teardown.  Depending on the
       * scheduling point, either this launcher call performs the final
       * release or the watch has already done so. */
      NTSRV_EXE_TEST_CHECK(release==ERROR_SUCCESS || release==ERROR_NOT_FOUND); }
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(later)==ERROR_SUCCESS);later=NULL;
    CloseHandle(laterFrontend);laterFrontend=NULL;
    TerminateProcess(laterChild.hProcess,0);WaitForSingleObject(laterChild.hProcess,INFINITE);
    CloseHandle(laterChild.hThread);CloseHandle(laterChild.hProcess);laterChild.hThread=laterChild.hProcess=NULL;

    /* The waiting frontend already reaches WOW without a prior startup
     * query. Keep the two witnesses separate in this one live service. */
    if(waiting_frontend) {
        printf("scenario=--frontend-wait ms=%llu\n",GetTickCount64()-phase);
        phase=GetTickCount64();
    }
    /* The worker learns WOW from its launcher reservation.  This retains the
     * original -1 Console sentinel for sequence publication and ExitVDM;
     * it is not inferred from a worker-supplied request bit. */
    NTSRV_EXE_TEST_CHECK(wowFrontend);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_frontend_root(launcher,GetCurrentProcessId(),
        launcherGeneration,wowFrontend)==ERROR_ALREADY_EXISTS);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_acquire_console_context(launcher,GetCurrentProcessId(),
        launcherGeneration,wowFrontend,&wowContext)==ERROR_SUCCESS && wowContext);
    /* XP shared WOW is keyed by the caller's actual window station/desktop. */
    NTSRV_EXE_TEST_CHECK(GetUserObjectInformationA(GetProcessWindowStation(),UOI_NAME,
        stationName,sizeof(stationName),&desktopBytes));
    NTSRV_EXE_TEST_CHECK(GetUserObjectInformationA(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,
        desktopName,sizeof(desktopName),&desktopBytes));
    NTSRV_EXE_TEST_CHECK(sprintf_s(wowDesktop,sizeof(wowDesktop),"%s\\%s",stationName,desktopName)>0);
    check.u.CheckVDM.Desktop=wowDesktop;
    check.u.CheckVDM.DesktopLen=(ULONG)strlen(wowDesktop)+1;
    check.u.CheckVDM.BinaryType=BINARY_TYPE_WIN16;
    check.u.CheckVDM.ConsoleHandle=COMMON_BASE_SRV_CONSOLE_EXISTING;
    common_base_srv_encode_check_command(&check.u.CheckVDM,&wire);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_check(launcher,GetCurrentProcessId(),launcherGeneration,&wire,NULL,&answer,&parentEvent,&parentReceipt)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(common_base_srv_apply_check_reply(&answer,&reply.u.CheckVDM));
    NTSRV_EXE_TEST_CHECK(answer.status==STATUS_SUCCESS && reply.u.CheckVDM.VDMState==VDM_NOT_PRESENT);
    wowTask=reply.u.CheckVDM.iTask;
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_create_reservation(launcher,GetCurrentProcessId(),launcherGeneration,
        wowTask,&wowReservation)==ERROR_SUCCESS);
    swprintf_s(wowWindowName,80,L"Local\\ntvdm-wow-fixture-%lu",GetCurrentProcessId());
    wowWindowReady=CreateEventW(NULL,TRUE,FALSE,wowWindowName);NTSRV_EXE_TEST_CHECK(wowWindowReady);
    { char image[MAX_PATH];
      NTSRV_EXE_TEST_CHECK(GetModuleFileNameA(NULL,image,sizeof(image)));
      NTSRV_EXE_TEST_CHECK(sprintf_s(command,sizeof(command),"\"%s\" --wow-window-child %lu",image,GetCurrentProcessId())>0); }
    NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,NULL,NULL,&startup,&wowChild));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_prepare_worker(launcher,GetCurrentProcessId(),launcherGeneration,
        wowReservation,wowChild.hProcess)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_update(launcher,GetCurrentProcessId(),launcherGeneration,
        BINARY_TYPE_WIN16,wowTask,0,&parentEvent,&parentReceipt));
    NTSRV_EXE_TEST_CHECK(ResumeThread(wowChild.hThread)!=(DWORD)-1);
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(wowWindowReady,5000)==WAIT_OBJECT_0);
    CloseHandle(wowWindowReady);wowWindowReady=NULL;
    swprintf_s(wowWindowName,80,L"ntvdm-wow-fixture-%lu",wowChild.dwProcessId);
    wowExecWindow=FindWindowExW(HWND_MESSAGE,NULL,L"STATIC",wowWindowName);NTSRV_EXE_TEST_CHECK(wowExecWindow);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_connect(service,wowChild.hProcess,&wowWorker,&wowGeneration)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_snapshot_worker(service,&managementEpoch,&workerInfo,&workerInfoCount));
    NTSRV_EXE_TEST_CHECK(workerInfoCount==1 && workerInfo.kind==1 && workerInfo.stack_depth==1 &&
        workerInfo.task==wowTask);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wow_started(launcher,GetCurrentProcessId(),launcherGeneration,
        wowTask)==ERROR_ACCESS_DENIED);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wow_started(wowWorker,wowChild.dwProcessId,wowGeneration+1,
        wowTask)==ERROR_ACCESS_DENIED);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wow_started(wowWorker,wowChild.dwProcessId,wowGeneration,
        wowTask)==ERROR_INVALID_STATE);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wow_startup(launcher,GetCurrentProcessId(),launcherGeneration,
        parentReceipt+2,&wowStartup,&wowStarted)==ERROR_ACCESS_DENIED && !wowStartup && !wowStarted);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wow_startup(wowWorker,wowChild.dwProcessId,wowGeneration,
        parentReceipt,&wowStartup,&wowStarted)==ERROR_ACCESS_DENIED && !wowStartup);
    if (argc==1) {
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wow_startup(launcher,GetCurrentProcessId(),launcherGeneration,
            parentReceipt,&wowStartup,&wowStarted)==ERROR_SUCCESS && wowStartup && !wowStarted);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(wowStartup,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_CHECK(!SetEvent(wowStartup) && GetLastError()==ERROR_ACCESS_DENIED);
    }
    {
        HANDLE denied=NULL;
        /* Shared startup probes must preserve TakeFrontend's WOW fallback;
         * invalid peers still fail authentication before that disposition. */
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_worker_io_transition(wowWorker,wowChild.dwProcessId,
            wowGeneration+1,COMMON_PROTOCOL_WORKER_IO_ACQUIRE)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_worker_io_transition(launcher,GetCurrentProcessId(),
            launcherGeneration,COMMON_PROTOCOL_WORKER_IO_ACQUIRE)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_worker_io_transition(wowWorker,wowChild.dwProcessId,
            wowGeneration,COMMON_PROTOCOL_WORKER_IO_ACQUIRE)==ERROR_ACCESS_DENIED);
        /* Even a valid C-segment capability cannot turn a registered WOW
         * worker or its submitted WOW request into a character I/O member.
         * Original Get/Exit below must still work after these rejections. */
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_acquire_console_context(wowWorker,wowChild.dwProcessId,
            wowGeneration,wowFrontend,&denied)==ERROR_ACCESS_DENIED && !denied);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_acquire_console_context(launcher,GetCurrentProcessId(),
            launcherGeneration,wowFrontend,&denied)==ERROR_ACCESS_DENIED && !denied);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_join(wowWorker,wowChild.dwProcessId,
            wowGeneration,wowFrontend,wowContext)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_request_frontend(launcher,GetCurrentProcessId(),
            launcherGeneration,wowFrontend)==ERROR_NOT_READY);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_frontend_root(wowWorker,wowChild.dwProcessId,
            wowGeneration,wowFrontend)==ERROR_ACCESS_DENIED);
        puts("PASS WOW request/worker rejects valid character frontend/context without changing original WOW Get/Exit");
    }
    /* A registered WOW worker still cannot enroll another process's HWND. */
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_wow_exec(wowWorker,wowChild.dwProcessId,wowGeneration,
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
    NTSRV_EXE_TEST_CHECK(common_base_srv_encode_get_command(&get,&getWire));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_get(wowWorker,wowChild.dwProcessId,wowGeneration,&getWire,&getAnswer,&getWait,standard,&standardCount)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(getWait==NULL && standardCount==0);
    NTSRV_EXE_TEST_CHECK(common_base_srv_apply_get_command(&getAnswer,&get,&direct));
    NTSRV_EXE_TEST_CHECK(get.ReturnValue==STATUS_SUCCESS);
    if(wowGetPhase) NTSRV_EXE_TEST_CHECK(
        get.u.GetNextVDMCommand.CmdLen==sizeof(cmd) && !memcmp(getCmd,cmd,sizeof(cmd)) &&
        get.u.GetNextVDMCommand.DesktopLen==strlen(wowDesktop)+1 && !strcmp(getDesktop,wowDesktop));
    common_base_srv_release_get_command(&getAnswer);
    }
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_register_wow_exec(wowWorker,wowChild.dwProcessId,wowGeneration,
        (DWORD)(ULONG_PTR)wowExecWindow)==ERROR_SUCCESS);

    {
        ntsrv_exe_base_worker_info *tree=NULL;
        uint32_t count=0,index,wowRows=0,taskRows=0;
        uint64_t epoch=0;
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_snapshot_copy(service,&epoch,&tree,&count));
        for(index=0;index<count;++index) {
            if(tree[index].key.category==COMMON_PROTOCOL_MANAGEMENT_WORKER && tree[index].key.generation==wowGeneration) {
                ++wowRows;NTSRV_EXE_TEST_CHECK(!tree[index].parent.category && tree[index].depth==0);
            }
            if(tree[index].key.category==COMMON_PROTOCOL_MANAGEMENT_WOW_TASK && tree[index].key.generation==wowGeneration) {
                ++taskRows;NTSRV_EXE_TEST_CHECK(tree[index].parent.category==COMMON_PROTOCOL_MANAGEMENT_WORKER &&
                    tree[index].parent.generation==wowGeneration && tree[index].key.object &&
                    tree[index].task==wowTask && !tree[index].process_id && !tree[index].actions &&
                    tree[index].image[0] && wcscmp(tree[index].image,L"<UNKNOWN>"));
                NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_close_management_node(service,&tree[index].key)==ERROR_NOT_SUPPORTED);
            }
        }
        NTSRV_EXE_TEST_CHECK(wowRows==1 && taskRows==1);
        free(tree);
    }
    {
        ntsrv_exe_base_worker_info *tree=NULL;
        ntsrv_exe_base_management_key taskKey={0};
        uint32_t count=0,index;
        uint64_t epoch=0,ticket=0;
        /* A real WOW task must first authenticate its local original HTASK.
         * NTSRV owns only the opaque management key: close delivery never
         * exposes either htask16 or a private original record to NTMON. */
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_bind_wow_task(wowWorker,wowChild.dwProcessId,
            wowGeneration,wowTask,0x3344u,&ticket)==ERROR_SUCCESS && ticket);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_bind_wow_task(wowWorker,wowChild.dwProcessId,
            wowGeneration,wowTask,0x3344u,&epoch)==ERROR_ALREADY_EXISTS && !epoch);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_snapshot_copy(service,&epoch,&tree,&count));
        for(index=0;index<count;++index) {
            if(tree[index].key.category==COMMON_PROTOCOL_MANAGEMENT_WOW_TASK &&
                tree[index].key.generation==wowGeneration && tree[index].task==wowTask) {
                taskKey=tree[index].key;
                NTSRV_EXE_TEST_CHECK(taskKey.object==ticket && tree[index].actions==COMMON_PROTOCOL_MANAGEMENT_CAN_CLOSE);
            }
        }
        NTSRV_EXE_TEST_CHECK(taskKey.object==ticket);
        free(tree);tree=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_close_management_node(service,&taskKey)==ERROR_SUCCESS);
        /* Repeated user intent is idempotent: one local delivery only. */
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_close_management_node(service,&taskKey)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_take_wow_task_close(wowWorker,wowChild.dwProcessId,
            wowGeneration,&epoch)==ERROR_SUCCESS && epoch==ticket);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_take_wow_task_close(wowWorker,wowChild.dwProcessId,
            wowGeneration,&epoch)==ERROR_NOT_FOUND && !epoch);
        /* A selected original entry can fail without spinning the manual
         * event or faking termination; a later explicit operator close is
         * allowed on the same authenticated task row. */
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_fail_wow_task_close(wowWorker,wowChild.dwProcessId,
            wowGeneration,ticket)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_close_management_node(service,&taskKey)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_take_wow_task_close(wowWorker,wowChild.dwProcessId,
            wowGeneration,&epoch)==ERROR_SUCCESS && epoch==ticket);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_retire_wow_task(wowWorker,wowChild.dwProcessId,
            wowGeneration,ticket)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_close_management_node(service,&taskKey)==ERROR_NOT_SUPPORTED);
        puts("PASS WOW task close binds opaque management identity, delivers once, retries only on later intent and retires safely");
    }
    if (wowStartup) {
        /* Test-only identity fault: same task number, different original
         * parent receipt must not notify this launcher. No product mutation. */
        HANDLE original;
        NTSRV_EXE_TEST_CHECK(BaseSrvFindSharedWowBySequence(wowGeneration) && BaseSrvFindSharedWowBySequence(wowGeneration)->pWOWRecord && BaseSrvFindSharedWowBySequence(wowGeneration)->pWOWRecord->iTask==wowTask);
        original=BaseSrvFindSharedWowBySequence(wowGeneration)->pWOWRecord->hWaitForParentServer;
        BaseSrvFindSharedWowBySequence(wowGeneration)->pWOWRecord->hWaitForParentServer=(HANDLE)(ULONG_PTR)(parentReceipt+2);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wow_started(wowWorker,wowChild.dwProcessId,wowGeneration,
            wowTask)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(wowStartup,0)==WAIT_TIMEOUT);
        BaseSrvFindSharedWowBySequence(wowGeneration)->pWOWRecord->hWaitForParentServer=original;
    }
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wow_started(wowWorker,wowChild.dwProcessId,wowGeneration,
        wowTask)==ERROR_SUCCESS);
    if (wowStartup) NTSRV_EXE_TEST_CHECK(WaitForSingleObject(wowStartup,0)==WAIT_OBJECT_0);
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(parentEvent,0)==WAIT_TIMEOUT);
    if (wowStartup) CloseHandle(wowStartup);
    wowStartup=NULL;
    {
        ULONG first = wowTask ^ 0x40000000u, second = wowTask ^ 0x20000000u;
        uint64_t firstTicket = 0, secondTicket = 0;
        BOOL closeWait = FALSE;
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_bind_wow_task(wowWorker, wowChild.dwProcessId,
            wowGeneration, first, 0x3345, &firstTicket) && firstTicket);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_bind_wow_task(wowWorker, wowChild.dwProcessId,
            wowGeneration, second, 0x3346, &secondTicket) && secondTicket);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_exit(wowWorker, wowChild.dwProcessId, wowGeneration + 1,
            TRUE, second, &closeWait) == ERROR_ACCESS_DENIED && !closeWait);
        /* Labels alone are not original WOW tasks; XP rejects their ExitVDM. */
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_exit(wowWorker, wowChild.dwProcessId, wowGeneration,
            TRUE, first, &closeWait) == ERROR_NOT_FOUND && !closeWait);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_retire_wow_task(wowWorker, wowChild.dwProcessId,
            wowGeneration, firstTicket));
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_retire_wow_task(wowWorker, wowChild.dwProcessId,
            wowGeneration, secondTicket));
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(parentEvent, 0) == WAIT_TIMEOUT);
        puts("PASS rejected ExitVDM preserves both observed WOW tickets and parent wait");
    }
    { BOOL closeWowWait=FALSE;
      uint64_t originalTicket=0;
      NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_bind_wow_task(wowWorker,wowChild.dwProcessId,
          wowGeneration,wowTask,0x3347,&originalTicket) && originalTicket);
      NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_exit(wowWorker,wowChild.dwProcessId,wowGeneration,TRUE,wowTask,
          &closeWowWait)==ERROR_SUCCESS && !closeWowWait);
      NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_retire_wow_task(wowWorker,wowChild.dwProcessId,
          wowGeneration,originalTicket)==ERROR_NOT_FOUND); }
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wow_startup(launcher,GetCurrentProcessId(),launcherGeneration,
        parentReceipt,&wowStartup,&wowStarted)==ERROR_SUCCESS && wowStarted);
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(wowStartup,0)==WAIT_OBJECT_0);
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(parentEvent,0)==WAIT_OBJECT_0);
    CloseHandle(wowStartup);wowStartup=NULL;
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wow_started(wowWorker,wowChild.dwProcessId,wowGeneration,
        wowTask)==ERROR_INVALID_STATE);
    puts("PASS WOW startup authentication, wait-only notification and immediate-completion latch");
    {
        DWORD oldReceipt=parentReceipt;
        ULONG oldTask=wowTask;
        BOOL closeWowWait=FALSE;
        /* Reuse the original BaseSrvFindSharedWowBySequence(wowGeneration) with another Check, not a second
         * worker or a fixture-authored task record. */
        common_base_srv_encode_check_command(&check.u.CheckVDM,&wire);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_check(launcher,GetCurrentProcessId(),launcherGeneration,
            &wire,NULL,&answer,&parentEvent,&parentReceipt)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(common_base_srv_apply_check_reply(&answer,&reply.u.CheckVDM));
        NTSRV_EXE_TEST_CHECK(answer.status==STATUS_SUCCESS && reply.u.CheckVDM.VDMState==VDM_PRESENT_AND_READY);
        wowTask=reply.u.CheckVDM.iTask;
        NTSRV_EXE_TEST_CHECK(wowTask!=oldTask && parentReceipt!=oldReceipt);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wow_startup(launcher,GetCurrentProcessId(),launcherGeneration,
            oldReceipt,&wowStartup,&wowStarted)==ERROR_ACCESS_DENIED && !wowStartup);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wow_startup(launcher,GetCurrentProcessId(),launcherGeneration,
            parentReceipt,&wowStartup,&wowStarted)==ERROR_SUCCESS && !wowStarted);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(wowStartup,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_get(wowWorker,wowChild.dwProcessId,wowGeneration,&getWire,&getAnswer,&getWait,standard,&standardCount)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(!getWait && !standardCount);
        common_base_srv_release_get_command(&getAnswer);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wow_started(wowWorker,wowChild.dwProcessId,wowGeneration,
            wowTask)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(wowStartup,0)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(parentEvent,0)==WAIT_TIMEOUT);
        CloseHandle(wowStartup);wowStartup=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_exit(wowWorker,wowChild.dwProcessId,wowGeneration,TRUE,wowTask,
            &closeWowWait)==ERROR_SUCCESS && !closeWowWait);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(parentEvent,0)==WAIT_OBJECT_0);
        puts("PASS reused WOW gets a fresh receipt/latch; stale startup identity rejected");
        puts("PASS reused WOW receipt mismatch, retired task and worker reuse checked");
    }
    /* Original failed-exec removes a dispatched task without InitTask. Its
     * zero WOW completion must not become a positive startup receipt. */
    { BOOL closeWowWait=FALSE;
    common_base_srv_encode_check_command(&check.u.CheckVDM,&wire);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_check(launcher,GetCurrentProcessId(),launcherGeneration,
        &wire,NULL,&answer,&parentEvent,&parentReceipt)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(common_base_srv_apply_check_reply(&answer,&reply.u.CheckVDM));
    NTSRV_EXE_TEST_CHECK(answer.status==STATUS_SUCCESS && reply.u.CheckVDM.VDMState==VDM_PRESENT_AND_READY);
    wowTask=reply.u.CheckVDM.iTask;
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_get(wowWorker,wowChild.dwProcessId,wowGeneration,&getWire,&getAnswer,&getWait,standard,&standardCount)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(!getWait && !standardCount);
    common_base_srv_release_get_command(&getAnswer);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_exit(wowWorker,wowChild.dwProcessId,wowGeneration,TRUE,wowTask,
        &closeWowWait)==ERROR_SUCCESS && !closeWowWait);
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(parentEvent,0)==WAIT_OBJECT_0);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wow_startup(launcher,GetCurrentProcessId(),launcherGeneration,
        parentReceipt,&wowStartup,&wowStarted)==ERROR_SUCCESS && !wowStarted);
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(wowStartup,0)==WAIT_TIMEOUT);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_wow_started(wowWorker,wowChild.dwProcessId,wowGeneration,
        wowTask)==ERROR_INVALID_STATE);
    CloseHandle(wowStartup);wowStartup=NULL;
    puts("PASS failed WOW completion has no startup acknowledgement; late report rejected");
    }
    {
        HANDLE shutdown=NULL;
        PSHAREDWOWRECORD original_head=BaseSrvFindSharedWowBySequence(wowGeneration);
        NTSRV_EXE_TEST_CHECK(original_head && original_head->SequenceNumber==wowGeneration);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_test_connection_control(FALSE,wowWorker,wowChild.dwProcessId,wowGeneration,&shutdown));
        ntsrv_exe_base_management_key closeKey={managementEpoch,COMMON_PROTOCOL_MANAGEMENT_WORKER,wowGeneration,0};
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_service_close_management_node(service,&closeKey));
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(shutdown,0)==WAIT_OBJECT_0);
        common_base_srv_encode_check_command(&check.u.CheckVDM,&wire);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_check(launcher,GetCurrentProcessId(),launcherGeneration,
            &wire,NULL,&answer,&parentEvent,&parentReceipt)==ERROR_NOT_READY);
        NTSRV_EXE_TEST_CHECK(BaseSrvFindSharedWowBySequence(wowGeneration)==original_head && !BaseSrvFindSharedWowBySequence(wowGeneration)->pWOWRecord);
        CloseHandle(shutdown);
        puts("PASS closing original WOW head rejects new task without publishing a record");
    }
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(wowWorker)==ERROR_SUCCESS);wowWorker=NULL;
    CloseHandle(wowContext);CloseHandle(wowFrontend);wowContext=wowFrontend=NULL;
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_release_reservation(launcher,GetCurrentProcessId(),launcherGeneration,wowReservation)==ERROR_SUCCESS);
    TerminateProcess(wowChild.hProcess,0);WaitForSingleObject(wowChild.hProcess,INFINITE);
    CloseHandle(wowChild.hThread);CloseHandle(wowChild.hProcess);wowChild.hThread=wowChild.hProcess=NULL;
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_test_wait_retirement(service,wowGeneration));
    /* Launcher dies after Check/Prepare but before worker Connect. Exercise
     * the same Disconnect entry used by real RPC rundown, including original
     * UndoCreation and termination of the still-suspended, unclaimed child. */
    common_base_srv_encode_check_command(&check.u.CheckVDM,&wire);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_check(launcher,GetCurrentProcessId(),launcherGeneration,
        &wire,NULL,&answer,&parentEvent,&parentReceipt)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(common_base_srv_apply_check_reply(&answer,&reply.u.CheckVDM));
    NTSRV_EXE_TEST_CHECK(answer.status==STATUS_SUCCESS && reply.u.CheckVDM.VDMState==VDM_NOT_PRESENT);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_create_reservation(launcher,GetCurrentProcessId(),launcherGeneration,
        reply.u.CheckVDM.iTask,&wowReservation)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,NULL,NULL,&startup,&wowChild));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_prepare_worker(launcher,GetCurrentProcessId(),launcherGeneration,
        wowReservation,wowChild.hProcess)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_disconnect(launcher)==ERROR_SUCCESS);launcher=NULL;
    NTSRV_EXE_TEST_CHECK(WaitForSingleObject(wowChild.hProcess,5000)==WAIT_OBJECT_0);
    CloseHandle(wowChild.hThread);CloseHandle(wowChild.hProcess);
    wowChild.hThread=wowChild.hProcess=NULL;
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_is_empty(service));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_service_stop(service));service=NULL;
    WaitForSingleObject(child.hProcess,INFINITE);
    CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(self);
    if (laterChild.hThread) CloseHandle(laterChild.hThread);
    if (laterChild.hProcess) CloseHandle(laterChild.hProcess);
    puts("PASS: original Check/Update/Get/ExitVDM lifecycle completes through authenticated worker binding");
    if(waiting_frontend)printf("scenario=--wow-start-late-query ms=%llu\n",GetTickCount64()-phase);
    return 0;
}

int main(int argc,char **argv)
{
    PROCESS_INFORMATION identity={0};
    int result=0;
    if(argc<3 || strcmp(argv[1],"--batch"))result=ntsrv_exe_test_scenario(argc,argv,&identity);
    else for(int i=2;i<argc;i++) {
        char *args[]={argv[0],argv[i],NULL};
        ULONGLONG tick=GetTickCount64();
        ntsrv_exe_test_native_request=0;
        result=ntsrv_exe_test_scenario(2,args,&identity);
        if(result) {
            fprintf(stderr,"FAILED %s\n",argv[i]);
            break;
        }
        printf("scenario=%s ms=%llu\n",argv[i],GetTickCount64()-tick);
    }
    if(identity.hProcess) {
        if(!TerminateProcess(identity.hProcess,0) || WaitForSingleObject(identity.hProcess,5000)!=WAIT_OBJECT_0)result=1;
        CloseHandle(identity.hProcess);
    }
    return result;
}
