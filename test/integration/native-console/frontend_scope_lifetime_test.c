#include "common/base-srv/frontend_client_interface.h"
#include "frontend-base/channel_internal.h"
#include "common/protocol/frontend_instance_interface.h"
static const common_frontend_key fixture_frontend={7,11};
/* Unit resource-lifetime test of the production root pump. Broker discovery
 * and channel transport are substitutes; real threads/events exercise joining.
 * This does not replace authenticated RPC or real guest Console tests. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "common/base-srv/launcher_interface.h"
#include "ntcon-exe/console_channel.h"
#include "ntcon-exe/session_service.h"
#include "common/protocol/command_environment_interface.h"
#include "common/protocol/frontend_lifecycle_interface.h"

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %u error %lu: %s\n", \
    (unsigned)__LINE__,GetLastError(),#x); ExitProcess(1); } } while (0)
#define COUNT 34
typedef struct { HANDLE thread,release; DWORD index; } fixture_channel;
static fixture_channel *channels[COUNT];
static HANDLE notification,ready,retirement_state;
static CRITICAL_SECTION lock;
static DWORD pending,created,disconnects;
static BOOL disconnect_pending;
static HANDLE disconnect_seen;
static LONG stopped;
static DWORD registrations,retains,bindings,retain_error=ERROR_ACCESS_DENIED;
static ULONG_PTR observed_capability;
static HANDLE expected_execution;
static frontend_base_service fixture_service;
static BOOL retirement_mode;
static BOOL native_mode;
static DWORD native_error;
static DWORD completion_calls,completion_error;
static HANDLE diagnostic_target;
static HANDLE failed_broker;
static DWORD submit_error,submit_calls;
static volatile LONG usage_pending,park_calls,broker_shutdown;
static HANDLE usage_seen,park_seen;
static BOOL fault_mode;
static HANDLE fault_seen,quiesced_seen,restore_seen;
static DWORD fault_reports,fault_report_error,restore_error,restore_calls;
const frontend_base_ops ntcon_exe_frontend_console_ops={ntcon_exe_frontend_retire_console,ntcon_exe_frontend_prepare_requests};
HANDLE ntcon_exe_frontend_session_ready(ntcon_exe_frontend_session *value){CHECK(value);return ready;}
DWORD common_base_srv_client_start_frontend(uint64_t window,BOOL borrowed,HANDLE *root,
    HANDLE *capability,HANDLE *restored)
{
    (void)window;CHECK(borrowed);
    *restored=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(*restored);
    notification=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(notification);++registrations;
    CHECK(DuplicateHandle(GetCurrentProcess(),notification,GetCurrentProcess(),capability,SYNCHRONIZE,TRUE,0));
    CHECK(DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),root,SYNCHRONIZE,FALSE,0));
    retirement_state=CreateEventW(NULL,FALSE,FALSE,NULL);CHECK(retirement_state);
    return ntcon_exe_frontend_service_start_process(&fixture_frontend,notification,retirement_state,&fixture_service);
}
DWORD common_base_srv_client_frontend_notice(const common_frontend_key *key,enum common_protocol_frontend_notice action)
{
    CHECK(key && key->instance==fixture_frontend.instance && key->generation==fixture_frontend.generation);
    switch(action) {
    case COMMON_PROTOCOL_FE_NOTICE_READY: CHECK(retirement_mode);return ERROR_SUCCESS;
    case COMMON_PROTOCOL_FE_NOTICE_QUIESCED: CHECK(fault_mode && restore_calls==1);CHECK(SetEvent(quiesced_seen));return 0;
    case COMMON_PROTOCOL_FE_NOTICE_CLOSE: CHECK(fault_mode);++fault_reports;CHECK(SetEvent(fault_seen));return fault_report_error;
    case COMMON_PROTOCOL_FE_NOTICE_DETACHED: break;
    default: CHECK(FALSE);return ERROR_INVALID_STATE;
    }
    CHECK(created && !channels[created-1]);
    CHECK(InterlockedCompareExchange(&stopped,0,0)==(LONG)created);
    ++disconnects;CHECK(SetEvent(disconnect_seen));return ERROR_SUCCESS;
}
DWORD common_base_srv_client_wait_frontend_console_restored(void)
{ ++completion_calls;return completion_error; }
/* This fixture exercises scope/channel lifetime, not native presentation. */
struct ntcon_exe_frontend_session { fixture_channel *channel; };
DWORD ntcon_exe_frontend_session_create(ntcon_exe_frontend_session **out)
{ *out=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(**out));return *out ? 0 : ERROR_NOT_ENOUGH_MEMORY; }
DWORD ntcon_exe_frontend_session_retire(ntcon_exe_frontend_session *value,BOOL park)
{
    CHECK(value);
    if(park){CHECK(retirement_mode);InterlockedIncrement(&park_calls);CHECK(SetEvent(park_seen));return 0;}
    CHECK(fault_mode);++restore_calls;CHECK(SetEvent(restore_seen));return restore_error;
}
DWORD common_base_srv_client_broker_process(HANDLE *server)
{
    if(native_mode && diagnostic_target){
        DWORD flags;
        CHECK(!GetHandleInformation(diagnostic_target,&flags) && GetLastError()==ERROR_INVALID_HANDLE);
        diagnostic_target=NULL;
    }
    return DuplicateHandle(GetCurrentProcess(),failed_broker ? failed_broker : GetCurrentProcess(),GetCurrentProcess(),server,
        SYNCHRONIZE,FALSE,0) ? ERROR_SUCCESS : GetLastError();
}
DWORD common_base_srv_client_retire_workerless_frontend(const common_frontend_key *key,DWORD *retired)
{CHECK(key && key->instance==fixture_frontend.instance && key->generation==fixture_frontend.generation);
    *retired=(DWORD)InterlockedCompareExchange(&broker_shutdown,0,0);
    if(retirement_mode) {
        CHECK(SetEvent(usage_seen));
        if(!*retired && !InterlockedCompareExchange(&usage_pending,0,0) &&
            !InterlockedCompareExchange(&park_calls,0,0))
            *retired=COMMON_PROTOCOL_FRONTEND_RETIRE_PARK;
    }
    return ERROR_SUCCESS;
}
DWORD ntcon_exe_frontend_session_destroy(ntcon_exe_frontend_session *value) { if(value)HeapFree(GetProcessHeap(),0,value);return 0; }
DWORD common_base_srv_client_submit_native_request(DWORD op,HANDLE capability,VDM_NATIVE *start,HANDLE *out,HANDLE *receipt,DWORD *request)
{
    CHECK(op==COMMON_CODEC_NATIVE_REQUEST_LAUNCH && capability && !common_codec_native_launch_validate(start));*out=*receipt=NULL;*request=0;
    if(!native_mode)return ERROR_NOT_SUPPORTED;
    ++submit_calls;
    if(submit_error)return submit_error;
    /* Deliberately not a completed process. Scope must close diagnostics and
     * use the broker receipt/result rather than wait on this reference. */
    *out=diagnostic_target=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(*out);
    *receipt=CreateEventW(NULL,TRUE,TRUE,NULL);CHECK(*receipt);
    *request=41;return ERROR_SUCCESS;
}
DWORD common_base_srv_client_finish_native_request(DWORD request,DWORD *exit_code,DWORD *completed)
{
    CHECK(native_mode && request==41);
    *completed=native_error!=ERROR_PROCESS_ABORTED;
    *exit_code=*completed ? 37 : 0;
    return native_error;
}
DWORD common_base_srv_client_start_native_worker(DWORD native_type,HANDLE *worker)
{
    *worker=NULL;
    if(!common_protocol_native_launch_type_is_valid(native_type))return ERROR_INVALID_PARAMETER;
    if(!native_mode)return ERROR_NOT_SUPPORTED;
    CHECK(DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),worker,SYNCHRONIZE,FALSE,0));
    return ERROR_SUCCESS;
}
DWORD common_base_srv_client_request_frontend(HANDLE capability)
{ (void)capability;CHECK(native_mode);return ERROR_SUCCESS; }

DWORD common_base_srv_client_frontend_join_candidate(const common_frontend_key *key,DWORD *nonce,DWORD *pid)
{CHECK(key && key->instance==fixture_frontend.instance && key->generation==fixture_frontend.generation);*nonce=*pid=0;return ERROR_NOT_FOUND;}
DWORD common_base_srv_client_frontend_join_decision(const common_frontend_key *key,DWORD nonce,BOOL same)
{CHECK(key && key->instance==fixture_frontend.instance && key->generation==fixture_frontend.generation);(void)nonce;(void)same;return ERROR_INVALID_STATE;}
DWORD common_base_srv_client_join_frontend(HANDLE value,HANDLE execution,HANDLE *root,DWORD *generation)
{
    if(execution){++bindings;if(execution!=expected_execution)return ERROR_ACCESS_DENIED;}
    observed_capability=(ULONG_PTR)value;
    ++retains;*root=NULL;*generation=0;
    if (retain_error) return retain_error;
    if (!DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),
        root,SYNCHRONIZE,FALSE,0)) return GetLastError();
    *generation=1;
    return ERROR_SUCCESS;
}
DWORD common_base_srv_client_frontend_request(const common_frontend_key *key,DWORD *request,HANDLE *worker)
{CHECK(key && key->instance==fixture_frontend.instance && key->generation==fixture_frontend.generation);
    DWORD error=ERROR_NOT_FOUND;
    if(fault_mode){ResetEvent(notification);return ERROR_PIPE_NOT_CONNECTED;}
    EnterCriticalSection(&lock);
    if(disconnect_pending) {
        CHECK(!pending);disconnect_pending=FALSE;*request=0;*worker=NULL;
        error=ERROR_SUCCESS;
    } else if (pending) {
        *request=pending;pending=0;
        error=DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),
            GetCurrentProcess(),worker,SYNCHRONIZE,FALSE,0) ? 0 : GetLastError();
    } else ResetEvent(notification);
    LeaveCriticalSection(&lock);
    return error;
}
static DWORD WINAPI channel_main(void *value)
{
    fixture_channel *channel=value;
    return WaitForSingleObject(channel->release,INFINITE)==WAIT_OBJECT_0 ? 0 : 1;
}
DWORD frontend_base_channel_open(frontend_base_service *base,DWORD request,HANDLE worker)
{
    fixture_channel *channel;
    CHECK(base->context && !base->reader && !((ntcon_exe_frontend_session *)base->context)->channel);
    CloseHandle(worker);
    CHECK(request && created<COUNT);
    channel=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*channel));
    CHECK(channel);
    channel->index=created;
    channel->release=CreateEventW(NULL,TRUE,FALSE,NULL);
    CHECK(channel->release);
    channel->thread=CreateThread(NULL,0,channel_main,channel,0,NULL);
    CHECK(channel->thread);
    channels[created++]=channel;
    ((ntcon_exe_frontend_session *)base->context)->channel=channel;
    base->reader=channel->thread;
    CHECK(SetEvent(ready));
    return 0;
}
DWORD frontend_base_channel_close(frontend_base_service *base)
{
    fixture_channel *channel=((ntcon_exe_frontend_session *)base->context)->channel;
    if(!channel)return ERROR_SUCCESS;
    CHECK(channel->thread==base->reader);
    CHECK(SetEvent(channel->release));
    CHECK(WaitForSingleObject(channel->thread,5000)==WAIT_OBJECT_0);
    CloseHandle(channel->thread);CloseHandle(channel->release);
    channels[channel->index]=NULL;
    HeapFree(GetProcessHeap(),0,channel);
    ((ntcon_exe_frontend_session *)base->context)->channel=NULL;base->reader=NULL;
    InterlockedIncrement(&stopped);
    return ERROR_SUCCESS;
}
static void submit(DWORD id)
{
    EnterCriticalSection(&lock);
    CHECK(!pending);pending=id;
    CHECK(SetEvent(notification));
    LeaveCriticalSection(&lock);
    CHECK(WaitForSingleObject(ready,5000)==WAIT_OBJECT_0);
}
static void service_controls_retirement(void)
{
    frontend_base_service service={0};
    HANDLE creator=CreateEventW(NULL,TRUE,TRUE,NULL);
    usage_seen=CreateEventW(NULL,TRUE,FALSE,NULL);
    park_seen=CreateEventW(NULL,TRUE,FALSE,NULL);
    retirement_state=CreateEventW(NULL,FALSE,FALSE,NULL);
    CHECK(creator && usage_seen && park_seen && retirement_state);
    retirement_mode=TRUE;usage_pending=1;
    CHECK(!ntcon_exe_frontend_service_start_process(&fixture_frontend,notification,retirement_state,&service));
    CHECK(SetEvent(retirement_state));
    CHECK(WaitForSingleObject(usage_seen,5000)==WAIT_OBJECT_0);
    CHECK(WaitForSingleObject(service.thread,0)==WAIT_TIMEOUT);
    CHECK(!restore_calls && !park_calls);
    InterlockedExchange(&usage_pending,0);CHECK(SetEvent(retirement_state));
    CHECK(WaitForSingleObject(park_seen,5000)==WAIT_OBJECT_0);
    CHECK(WaitForSingleObject(service.thread,0)==WAIT_TIMEOUT);
    CHECK(park_calls==1 && !restore_calls);
    /* A stale pending admission must never veto the broker's close order. */
    InterlockedExchange(&usage_pending,1);InterlockedExchange(&broker_shutdown,1);
    CHECK(SetEvent(retirement_state));
    CHECK(WaitForSingleObject(service.thread,5000)==WAIT_OBJECT_0);
    CHECK(!restore_calls && park_calls==1);
    ntcon_exe_frontend_service_close(&service);
    retirement_mode=FALSE;CloseHandle(retirement_state);retirement_state=NULL;
    CloseHandle(usage_seen);CloseHandle(park_seen);CloseHandle(creator);
    puts("PASS completed lease parks without self-retirement; broker shutdown overrides stale pending usage");
}
static void service_controls_fault(void)
{
    DWORD scenario;
    for(scenario=0;scenario<4;++scenario) {
        frontend_base_service service={0};
        DWORD result;
        failed_broker=CreateEventW(NULL,TRUE,FALSE,NULL);
        retirement_state=CreateEventW(NULL,FALSE,FALSE,NULL);
        fault_seen=CreateEventW(NULL,TRUE,FALSE,NULL);
        quiesced_seen=CreateEventW(NULL,TRUE,FALSE,NULL);
        restore_seen=CreateEventW(NULL,TRUE,FALSE,NULL);
        CHECK(failed_broker && retirement_state && fault_seen && quiesced_seen && restore_seen);
        fault_mode=TRUE;fault_reports=restore_calls=0;
        fault_report_error=scenario==2 ? ERROR_ACCESS_DENIED : 0;
        restore_error=scenario==3 ? ERROR_WRITE_FAULT : 0;
        InterlockedExchange(&broker_shutdown,0);
        CHECK(ResetEvent(notification));
        CHECK(!ntcon_exe_frontend_service_start_process(&fixture_frontend,notification,retirement_state,&service));
        CHECK(SetEvent(notification));
        CHECK(WaitForSingleObject(fault_seen,5000)==WAIT_OBJECT_0);
        CHECK(WaitForSingleObject(service.thread,50)==WAIT_TIMEOUT);
        CHECK(fault_reports==1 && !restore_calls);
        if(scenario==0 || scenario==3) {
            InterlockedExchange(&broker_shutdown,COMMON_PROTOCOL_FRONTEND_RETIRE_RETURN_CONSOLE);
            CHECK(SetEvent(retirement_state));
            CHECK(WaitForSingleObject(restore_seen,5000)==WAIT_OBJECT_0);
            if(!scenario) {
                CHECK(WaitForSingleObject(quiesced_seen,5000)==WAIT_OBJECT_0);
                CHECK(WaitForSingleObject(service.thread,50)==WAIT_TIMEOUT);
                InterlockedExchange(&broker_shutdown,COMMON_PROTOCOL_FRONTEND_RETIRE_FINAL_CLOSE);
                CHECK(SetEvent(retirement_state));
            } else {
                CHECK(WaitForSingleObject(service.thread,50)==WAIT_TIMEOUT);
                CHECK(WaitForSingleObject(quiesced_seen,0)==WAIT_TIMEOUT);
            }
        }
        if(scenario)CHECK(SetEvent(failed_broker));
        CHECK(WaitForSingleObject(service.thread,5000)==WAIT_OBJECT_0);
        CHECK(GetExitCodeThread(service.thread,&result));
        CHECK(result==(scenario ? ERROR_INVALID_HANDLE : ERROR_PIPE_NOT_CONNECTED));
        CHECK(fault_reports==1); /* No replay/reconnect after failure. */
        CHECK(!ntcon_exe_frontend_service_close(&service));
        CloseHandle(failed_broker);failed_broker=NULL;
        CloseHandle(retirement_state);retirement_state=NULL;
        CloseHandle(fault_seen);CloseHandle(quiesced_seen);CloseHandle(restore_seen);
    }
    fault_mode=FALSE;InterlockedExchange(&broker_shutdown,0);
    puts("PASS frontend fault reports once; no local retirement; service orders return/final close; service loss exits; failed report/restore never acknowledges success");
}
static DWORD join(common_base_srv_launch_scope *scope,BOOL gui)
{
    DWORD result;
    *scope=(common_base_srv_launch_scope){0};
    result=common_base_srv_launcher_attach(scope,FALSE,NULL,NULL,!gui,FALSE);
    if(result){
        DWORD calls=completion_calls;
        BOOL release=scope->attached;
        CHECK(!common_base_srv_launcher_finish(scope) && completion_calls==calls+(DWORD)release);
    }
    return result;
}
int main(void)
{
    common_base_srv_launch_scope scope,inner;
    HANDLE execution;
    char frontend_text[32],execution_text[32],retained_text[32];
    DWORD i;
    CHECK(SetEnvironmentVariableW(L"NTVDM_FRONTEND_CAPABILITY",NULL));
    CHECK(SetEnvironmentVariableW(L"NTVDM_EXECUTION_CONSOLE",NULL));
    {
        const char *invalid[]={"0","-1","12junk","10000000000000000"};
        for(i=0;i<ARRAYSIZE(invalid);++i) {
            CHECK(SetEnvironmentVariableA("NTVDM_FRONTEND_CAPABILITY",invalid[i]));
            CHECK(join(&inner,TRUE)==ERROR_INVALID_DATA && !inner.attached);
        }
        CHECK(SetEnvironmentVariableA("NTVDM_FRONTEND_CAPABILITY","123456789abcdef0"));
#ifdef _WIN64
        CHECK(join(&inner,TRUE)==ERROR_ACCESS_DENIED && !inner.attached);
        CHECK(observed_capability==(ULONG_PTR)UINT64_C(0x123456789abcdef0));
#else
        CHECK(join(&inner,TRUE)==ERROR_INVALID_DATA && !inner.attached);
#endif
        retains=0;
        CHECK(SetEnvironmentVariableA("NTVDM_FRONTEND_CAPABILITY",NULL));
    }
    CHECK(SetEnvironmentVariableA("NTVDM_EXECUTION_CONSOLE","1"));
    CHECK(join(&inner,FALSE)==ERROR_INVALID_DATA && !inner.attached && !registrations);
    CHECK(SetEnvironmentVariableA("NTVDM_EXECUTION_CONSOLE",NULL));
    InitializeCriticalSection(&lock);
    ready=CreateEventW(NULL,FALSE,FALSE,NULL);CHECK(ready);
    disconnect_seen=CreateEventW(NULL,FALSE,FALSE,NULL);CHECK(disconnect_seen);
    CHECK(join(&scope,FALSE)==0);
    CHECK(scope.attached && scope.capability && scope.owned);
    CHECK(registrations==1);
    CHECK(!GetEnvironmentVariableA("NTVDM_FRONTEND_CAPABILITY",frontend_text,sizeof(frontend_text)) &&
        GetLastError()==ERROR_ENVVAR_NOT_FOUND);
    sprintf_s(frontend_text,sizeof(frontend_text),"%llx",(unsigned long long)(ULONG_PTR)scope.capability);
    CHECK(SetEnvironmentVariableA("NTVDM_FRONTEND_CAPABILITY",frontend_text));
    CHECK(join(&inner,FALSE)==ERROR_ACCESS_DENIED && !inner.attached);
    CHECK(registrations==1 && retains==1 && !bindings);
    retain_error=ERROR_PIPE_NOT_CONNECTED;
    CHECK(join(&inner,FALSE)==ERROR_PIPE_NOT_CONNECTED && !inner.attached && registrations==1);
    retain_error=ERROR_SUCCESS;
    CHECK(join(&inner,FALSE)==0 && inner.attached && inner.capability==scope.capability);
    CHECK(!common_base_srv_launcher_finish(&inner));
    CHECK(registrations==1 && !created && !stopped && !bindings);
    execution=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(execution);
    sprintf_s(execution_text,sizeof(execution_text),"%lx",(unsigned long)(ULONG_PTR)execution);
    CHECK(SetEnvironmentVariableA("NTVDM_EXECUTION_CONSOLE",execution_text));
    CHECK(join(&inner,FALSE)==ERROR_ACCESS_DENIED && !inner.attached);
    CHECK(registrations==1 && bindings==1);
    expected_execution=execution;
    CHECK(join(&inner,FALSE)==0 && inner.attached && inner.capability==scope.capability);
    CHECK(!common_base_srv_launcher_finish(&inner));
    CHECK(registrations==1 && bindings==2 && !created && !stopped);
    {
        HANDLE saved=GetStdHandle(STD_OUTPUT_HANDLE),endpoint=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE read_pipe,write_pipe;
        CHECK(endpoint && SetStdHandle(STD_OUTPUT_HANDLE,endpoint));
        CHECK(SetEnvironmentVariableA(COMMON_PROTOCOL_CONSOLE_COMMAND_STREAMS_ENV,"2"));
        CHECK(join(&inner,FALSE)==0 && inner.attached && inner.capability==scope.capability);
        CHECK(inner.nested && inner.mask==2);
        CHECK(!GetEnvironmentVariableA(COMMON_PROTOCOL_CONSOLE_COMMAND_STREAMS_ENV,retained_text,sizeof(retained_text)) && GetLastError()==ERROR_ENVVAR_NOT_FOUND);
        CHECK(!common_base_srv_launcher_finish(&inner));
        CHECK(CreatePipe(&read_pipe,&write_pipe,NULL,0) && SetStdHandle(STD_OUTPUT_HANDLE,write_pipe));
        CHECK(SetEnvironmentVariableA(COMMON_PROTOCOL_CONSOLE_COMMAND_STREAMS_ENV,"2"));
        CHECK(join(&inner,FALSE)==ERROR_INVALID_HANDLE && !inner.attached);
        CHECK(SetEnvironmentVariableA(COMMON_PROTOCOL_CONSOLE_COMMAND_STREAMS_ENV,"0"));
        CHECK(join(&inner,FALSE)==0 && inner.mask==0);
        CHECK(!common_base_srv_launcher_finish(&inner));
        CHECK(SetEnvironmentVariableA(COMMON_PROTOCOL_CONSOLE_COMMAND_STREAMS_ENV,"8"));
        CHECK(join(&inner,FALSE)==ERROR_INVALID_DATA && !inner.attached);
        CHECK(SetStdHandle(STD_OUTPUT_HANDLE,saved));
        CloseHandle(endpoint);CloseHandle(read_pipe);CloseHandle(write_pipe);
        puts("PASS one-hop stream roles consumed; actual pipes cannot be reclassified as Console endpoints");
    }
    CHECK(GetEnvironmentVariableA("NTVDM_EXECUTION_CONSOLE",retained_text,sizeof(retained_text)) &&
        !strcmp(retained_text,execution_text));
    CHECK(GetEnvironmentVariableA("NTVDM_FRONTEND_CAPABILITY",retained_text,sizeof(retained_text)) &&
        !strcmp(retained_text,frontend_text));
    CHECK(SetEnvironmentVariableA("NTVDM_EXECUTION_CONSOLE","not-a-handle"));
    CHECK(join(&inner,FALSE)==ERROR_INVALID_DATA && !inner.attached && registrations==1);
    CHECK(SetEnvironmentVariableA("NTVDM_EXECUTION_CONSOLE",NULL));
    CloseHandle(execution);
    puts("PASS inner joins without frontend ownership; orphan, invalid and disconnected capabilities never promote to root");
    {
        static const DWORD errors[]={0,ERROR_WRITE_FAULT,ERROR_PROCESS_ABORTED};
        DWORD case_index,result,before,after;
        CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
        native_mode=TRUE;
        submit_error=ERROR_NOT_READY;submit_calls=0;
        CHECK(common_base_srv_launcher_native(&scope,NULL,L"cmd",COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,TRUE)==ERROR_NOT_READY);
        CHECK(submit_calls==1);submit_error=0;
        for(case_index=0;case_index<ARRAYSIZE(errors);++case_index) {
            native_error=errors[case_index];
            result=common_base_srv_launcher_native(&scope,NULL,L"cmd",COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,TRUE);
            CHECK(result==(native_error ? native_error : 37u) && !diagnostic_target);
            CHECK(submit_calls==case_index+2);
            {
                common_base_srv_launch_scope lease={0};
                CHECK(!common_base_srv_launcher_attach(&lease,TRUE,scope.capability,NULL,TRUE,FALSE));
                DWORD calls=completion_calls;
                completion_error=case_index ? ERROR_TIMEOUT : ERROR_SUCCESS;
                CHECK(common_base_srv_launcher_finish(&lease)==completion_error);
                CHECK(completion_calls==calls+1);
                completion_error=0;
            }
        }
        native_mode=FALSE;
        CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && after==before);
        puts("PASS native receipt alone distinguishes target completion/final-I/O failure/unfinished failure; diagnostic reference closed before wait; no leaked handles");
        {
            HANDLE receipt=CreateEventW(NULL,TRUE,FALSE,NULL);
            failed_broker=CreateEventW(NULL,TRUE,TRUE,NULL);
            CHECK(receipt && failed_broker);
            CHECK(common_base_srv_launcher_wait(NULL,receipt)==ERROR_INVALID_HANDLE);
            CHECK(SetEvent(receipt));
            CHECK(common_base_srv_launcher_wait(NULL,receipt)==ERROR_INVALID_HANDLE);
            CloseHandle(receipt);CloseHandle(failed_broker);failed_broker=NULL;
            puts("PASS submission never retries; service death returns original error without any worker/frontend wait");
        }
    }
    for (i=0;i<COUNT;++i) {
        submit(i+1);
        CHECK(channels[i] && WaitForSingleObject(channels[i]->thread,0)==WAIT_TIMEOUT);
        CHECK(InterlockedCompareExchange(&stopped,0,0)==(LONG)i);
        if(i+1==COUNT)break; /* Keep the final physical lease alive. */
        /* NTSRV, not an EOF or a new claimant, orders disposal. The
         * acknowledgment may only follow joining and freeing this lease. */
        EnterCriticalSection(&lock);
        CHECK(!pending && !disconnect_pending);disconnect_pending=TRUE;
        CHECK(SetEvent(notification));LeaveCriticalSection(&lock);
        CHECK(WaitForSingleObject(disconnect_seen,5000)==WAIT_OBJECT_0);
        CHECK(!channels[i] && disconnects==i+1);
    }
    CHECK(SetEnvironmentVariableA("NTVDM_FRONTEND_CAPABILITY",NULL));
    CHECK(!common_base_srv_launcher_finish(&scope));
    CHECK(channels[COUNT-1] && WaitForSingleObject(channels[COUNT-1]->thread,0)==WAIT_TIMEOUT);
    CHECK(!ntcon_exe_frontend_service_close(&fixture_service));
    CloseHandle(retirement_state);retirement_state=NULL;
    CHECK(stopped==COUNT);
    for (i=0;i<COUNT;++i) CHECK(!channels[i]);
    service_controls_retirement();
    service_controls_fault();
    CloseHandle(notification);CloseHandle(ready);CloseHandle(disconnect_seen);DeleteCriticalSection(&lock);
    puts("PASS completed channels reclaimed; live channel preserved; final join complete");
    return 0;
}
