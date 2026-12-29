#include "ntvwm-exe/execution.h"
#include "common/protocol/frontend_protocol_interface.h"
#include "common/codec/native_launch_interface.h"
#include "common/native-hook/installer_interface.h"
#include <stdio.h>

static FILE *ntvwm_exe_test_log_file;
static volatile LONG ntvwm_exe_test_checks,ntvwm_exe_test_failures,ntvwm_exe_test_completed_resume_count,ntvwm_exe_test_completed_direct_count,ntvwm_exe_test_completed_cleanup_count;
static unsigned ntvwm_exe_test_serial;
static DWORD ntvwm_exe_test_completion_error,ntvwm_exe_test_observed_broker_fault;
static volatile LONG ntvwm_exe_test_checkpoint,ntvwm_exe_test_drains,ntvwm_exe_test_target_bindings;
static BOOL ntvwm_exe_test_reject_target,ntvwm_exe_test_gui_launch;
static HANDLE ntvwm_exe_test_rejected_target;
static DWORD ntvwm_exe_test_completed_exit,ntvwm_exe_test_completed_io_error,ntvwm_exe_test_completed_io_flags;
typedef struct ntvwm_exe_test_startup_observation {
    HANDLE ready,target,receipt;
    DWORD request,status;
    LONG ntvwm_exe_test_drains;
} ntvwm_exe_test_startup_observation;
static ntvwm_exe_test_startup_observation ntvwm_exe_test_observations[1024];
#define NTVWM_EXE_TEST_CHECK(x) do {InterlockedIncrement(&ntvwm_exe_test_checks);if(!(x)){InterlockedIncrement(&ntvwm_exe_test_failures);fprintf(ntvwm_exe_test_log_file,"FAIL %d %s\n",__LINE__,#x);}} while(0)

BOOL ntvwm_exe_console_quiescent(DWORD completed_target,BOOL *occupied)
{ *occupied=FALSE; (void)completed_target;return FALSE; } /* No carrier in this fixture. */
void ntvwm_exe_worker_fault(ntvwm_exe_carrier_t *context,DWORD error)
{ (void)context;ntvwm_exe_test_observed_broker_fault=error; }
DWORD ntvwm_exe_complete_next_command(DWORD request,DWORD exit_code)
{ (void)exit_code;if(!request)InterlockedIncrement(&ntvwm_exe_test_completed_resume_count);else InterlockedIncrement(&ntvwm_exe_test_completed_cleanup_count);return ntvwm_exe_test_completion_error; }
DWORD common_base_srv_client_complete_native_request(DWORD request,DWORD exit_code,DWORD io_error,DWORD io_flags)
{
    if(!request)return ERROR_INVALID_PARAMETER;
    if(request>=100){
        NTVWM_EXE_TEST_CHECK(InterlockedExchange(&ntvwm_exe_test_checkpoint,0)==(LONG)request);
        NTVWM_EXE_TEST_CHECK(exit_code==73 && !io_error && !io_flags);
        InterlockedIncrement(&ntvwm_exe_test_completed_direct_count);
        return 0;
    }
    ntvwm_exe_test_completed_exit=exit_code;ntvwm_exe_test_completed_io_error=io_error;ntvwm_exe_test_completed_io_flags=io_flags;
    InterlockedIncrement(&ntvwm_exe_test_completed_direct_count);return ntvwm_exe_test_completion_error;
}
/* The worker owns startup and cleanup. Its unit test needs no product
 * installation. Real nested shell launches exercise the DLL in L1. */
DWORD common_native_hook_context_paths(common_native_hook_context *context)
{
    ZeroMemory(context,sizeof(*context));
    return ERROR_SUCCESS;
}
DWORD common_native_hook_install(HANDLE target,const common_native_hook_context *context,DWORD mode)
{
    NTVWM_EXE_TEST_CHECK(target && mode==COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT);
    NTVWM_EXE_TEST_CHECK(!!context->frontend==!ntvwm_exe_test_gui_launch && !!context->execution==!ntvwm_exe_test_gui_launch);
    return ERROR_SUCCESS;
}
DWORD common_base_srv_client_bind_native_target(DWORD request,HANDLE target,HANDLE receipt)
{
    InterlockedIncrement(&ntvwm_exe_test_target_bindings);
    if(ntvwm_exe_test_reject_target) {
        NTVWM_EXE_TEST_CHECK(DuplicateHandle(GetCurrentProcess(),target,GetCurrentProcess(),
            &ntvwm_exe_test_rejected_target,SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,0));
        return ERROR_ACCESS_DENIED;
    }
    return request && target && receipt ? ERROR_SUCCESS : ERROR_INVALID_PARAMETER;
}

/* Substitute the authenticated RPC carrier only. Observations are local typed
 * handles, not old control headers or trusted sender-local handle numbers. */
DWORD common_base_srv_client_native_startup_result(DWORD generation,DWORD request,DWORD status,HANDLE target,HANDLE receipt)
{
    ntvwm_exe_test_startup_observation *result;
    NTVWM_EXE_TEST_CHECK(generation && generation<ARRAYSIZE(ntvwm_exe_test_observations));
    if(!generation || generation>=ARRAYSIZE(ntvwm_exe_test_observations))return ERROR_INVALID_PARAMETER;
    result=&ntvwm_exe_test_observations[generation];
    NTVWM_EXE_TEST_CHECK(result->ready && result->request==request);
    NTVWM_EXE_TEST_CHECK(WaitForSingleObject(result->ready,0)==WAIT_TIMEOUT);
    if(status || !request)NTVWM_EXE_TEST_CHECK(!target && !receipt);
    else {
        NTVWM_EXE_TEST_CHECK(target && receipt);
        if(!DuplicateHandle(GetCurrentProcess(),target,GetCurrentProcess(),&result->target,
                SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,0) ||
            !DuplicateHandle(GetCurrentProcess(),receipt,GetCurrentProcess(),&result->receipt,
                SYNCHRONIZE,FALSE,0))return GetLastError();
    }
    if(status)fprintf(ntvwm_exe_test_log_file,"startup generation=%lu status=%lu\n",generation,status);
    result->ntvwm_exe_test_drains=InterlockedCompareExchange(&ntvwm_exe_test_drains,0,0);
    result->status=status;
    return SetEvent(result->ready) ? ERROR_SUCCESS : GetLastError();
}
static void ntvwm_exe_test_dispose_observation(unsigned id)
{
    ntvwm_exe_test_startup_observation *result=&ntvwm_exe_test_observations[id];
    if(result->target)CloseHandle(result->target);
    if(result->receipt)CloseHandle(result->receipt);
    if(result->ready)CloseHandle(result->ready);
    ZeroMemory(result,sizeof(*result));
}
static ntvwm_exe_test_startup_observation *ntvwm_exe_test_collect(unsigned id)
{
    NTVWM_EXE_TEST_CHECK(id && id<ARRAYSIZE(ntvwm_exe_test_observations));
    if(!id || id>=ARRAYSIZE(ntvwm_exe_test_observations))return NULL;
    NTVWM_EXE_TEST_CHECK(WaitForSingleObject(ntvwm_exe_test_observations[id].ready,5000)==WAIT_OBJECT_0);
    return &ntvwm_exe_test_observations[id];
}
static unsigned ntvwm_exe_test_submit_kind(ntvwm_exe_executions *owner,const VDM_NATIVE *payload,
    DWORD access,DWORD preflight_error,DWORD request_id,BOOL gui)
{
    ntvwm_exe_next_command command={0};DWORD error;unsigned id=++ntvwm_exe_test_serial;
    NTVWM_EXE_TEST_CHECK(id<ARRAYSIZE(ntvwm_exe_test_observations));if(id>=ARRAYSIZE(ntvwm_exe_test_observations))return 0;
    ntvwm_exe_test_observations[id].ready=CreateEventW(NULL,TRUE,FALSE,NULL);
    ntvwm_exe_test_observations[id].request=request_id;
    NTVWM_EXE_TEST_CHECK(ntvwm_exe_test_observations[id].ready!=NULL);
    command.request=request_id;command.caller_generation=id;
    if(payload) {
        if(!payload->fields[0].data) {
            command.start.fields[0].data=_wcsdup(L"x");
            command.start.fields[0].size=payload->fields[0].size;
        } else {
            error=common_codec_native_launch_copy(&command.start,payload);NTVWM_EXE_TEST_CHECK(!error);
            if(error){ntvwm_exe_test_dispose_observation(id);return 0;}
        }
    }
    if(!gui) {
        command.frontend=CreateEventW(NULL,TRUE,FALSE,NULL);
        command.execution=CreateEventW(NULL,TRUE,FALSE,NULL);
        NTVWM_EXE_TEST_CHECK(command.frontend && command.execution);
    }
    NTVWM_EXE_TEST_CHECK(DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),
        &command.sender,access,FALSE,0));
    if(!ntvwm_exe_test_observations[id].ready || (!gui && (!command.frontend || !command.execution)) || !command.sender) {
        ntvwm_exe_dispose_next_command(&command);ntvwm_exe_test_dispose_observation(id);return 0;
    }
    if(gui) {
        ntvwm_exe_test_gui_launch=TRUE;
        error=ntvwm_exe_launch_gui(&command);
        ntvwm_exe_test_gui_launch=FALSE;
        NTVWM_EXE_TEST_CHECK(WaitForSingleObject(ntvwm_exe_test_observations[id].ready,0)==WAIT_OBJECT_0);
    } else error=ntvwm_exe_execution_start(owner,&command,preflight_error);
    NTVWM_EXE_TEST_CHECK(!error);
    if(error){ntvwm_exe_dispose_next_command(&command);ntvwm_exe_test_dispose_observation(id);return 0;}
    NTVWM_EXE_TEST_CHECK(!command.start.fields[0].data && !command.start.fields[0].size && !command.sender && !command.execution &&
        !command.frontend && !command.request && !command.caller_generation);
    return id;
}
static unsigned ntvwm_exe_test_submit(ntvwm_exe_executions *owner,const VDM_NATIVE *payload,
    DWORD access,DWORD preflight_error,DWORD request_id)
{ return ntvwm_exe_test_submit_kind(owner,payload,access,preflight_error,request_id,FALSE); }
#define NTVWM_EXE_TEST_SENDER_ACCESS (SYNCHRONIZE|PROCESS_DUP_HANDLE|PROCESS_QUERY_LIMITED_INFORMATION)
static DWORD ntvwm_exe_test_make_target_packet(const WCHAR *argument,HANDLE input,VDM_NATIVE *payload)
{
    WCHAR image[MAX_PATH],command[MAX_PATH+200],directory[MAX_PATH],*environment;
    common_codec_run16_native_start start={0};DWORD error;
    NTVWM_EXE_TEST_CHECK(GetModuleFileNameW(NULL,image,MAX_PATH));NTVWM_EXE_TEST_CHECK(GetCurrentDirectoryW(MAX_PATH,directory));
    swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" %ls",image,argument);
    environment=GetEnvironmentStringsW();NTVWM_EXE_TEST_CHECK(environment!=NULL);
    start.application=image;start.command=command;start.directory=directory;
    start.environment=environment;start.console_mask=input ? 6 : 7;start.standard[0]=input;
    VDM_NATIVE view;
    error=common_codec_native_launch_view(&view,&start);
    if(!error)error=common_codec_native_launch_copy(payload,&view);
    NTVWM_EXE_TEST_CHECK(!error);
    if(environment)FreeEnvironmentStringsW(environment);return error;
}
static SIZE_T ntvwm_exe_test_busy_heap_bytes(void)
{
    PROCESS_HEAP_ENTRY entry={0};SIZE_T bytes=0;
    NTVWM_EXE_TEST_CHECK(HeapLock(GetProcessHeap()));
    while(HeapWalk(GetProcessHeap(),&entry))if(entry.wFlags&PROCESS_HEAP_ENTRY_BUSY)bytes+=entry.cbData;
    NTVWM_EXE_TEST_CHECK(GetLastError()==ERROR_NO_MORE_ITEMS);NTVWM_EXE_TEST_CHECK(HeapUnlock(GetProcessHeap()));return bytes;
}
struct ntvwm_exe_native_membership {
    DWORD begin_error,end_error;
    LONG entered,released,resumed;
    BOOL pair;
    HANDLE all_entered;
};
DWORD ntvwm_exe_begin_io(ntvwm_exe_carrier_t *c,HANDLE stop)
{
    NTVWM_EXE_TEST_CHECK(!ntvwm_exe_test_gui_launch);
    if(!c)return ERROR_INVALID_PARAMETER;
    LONG n=InterlockedIncrement(&c->entered);
    if(c->all_entered) {
        if(n==16)SetEvent(c->all_entered);
        return WaitForSingleObject(stop,INFINITE)==WAIT_OBJECT_0 ? ERROR_OPERATION_ABORTED : GetLastError();
    }
    NTVWM_EXE_TEST_CHECK(WaitForSingleObject(stop,0)==WAIT_TIMEOUT);
    return c->begin_error;
}
void ntvwm_exe_release_launch(ntvwm_exe_carrier_t *c)
{ NTVWM_EXE_TEST_CHECK(!ntvwm_exe_test_gui_launch && c && (c->pair ? c->entered>0 : c->entered==1));InterlockedIncrement(&c->released); }
DWORD ntvwm_exe_end_io(ntvwm_exe_carrier_t *c,DWORD request,BOOL occupied)
{
    NTVWM_EXE_TEST_CHECK(!occupied);
    if(request>=100){
        NTVWM_EXE_TEST_CHECK(InterlockedCompareExchange(&ntvwm_exe_test_checkpoint,(LONG)request,0)==0);
        SwitchToThread();
    }else NTVWM_EXE_TEST_CHECK(!ntvwm_exe_test_gui_launch && request && c->released==1);
    InterlockedIncrement(&ntvwm_exe_test_drains);
    return c->end_error;
}
static void ntvwm_exe_test_adjacent_completions(void)
{
    ntvwm_exe_executions g;
    ntvwm_exe_carrier_t route={.pair=TRUE};
    VDM_NATIVE v={0};
    LONG before=ntvwm_exe_test_completed_direct_count;
    NTVWM_EXE_TEST_CHECK(!ntvwm_exe_executions_open(&g,&route));if(!g.idle)return;
    if(!ntvwm_exe_test_make_target_packet(L"--completed-target",NULL,&v)){
        unsigned a=ntvwm_exe_test_submit(&g,&v,NTVWM_EXE_TEST_SENDER_ACCESS,0,100),b=ntvwm_exe_test_submit(&g,&v,NTVWM_EXE_TEST_SENDER_ACCESS,0,101);
        NTVWM_EXE_TEST_CHECK(a && b && !ntvwm_exe_executions_wait_idle(&g));
        NTVWM_EXE_TEST_CHECK(!ntvwm_exe_test_checkpoint && ntvwm_exe_test_completed_direct_count==before+2 && route.entered==2 && route.released==2);
        if(a)ntvwm_exe_test_dispose_observation(a);
        if(b)ntvwm_exe_test_dispose_observation(b);
        common_codec_native_launch_free(&v);
    }
    ntvwm_exe_executions_close(&g);
}
DWORD ntvwm_exe_resume_io(ntvwm_exe_carrier_t *c,HANDLE stop)
{
    NTVWM_EXE_TEST_CHECK(!ntvwm_exe_test_gui_launch && !c->entered && !c->released);
    InterlockedIncrement(&c->resumed);
    DWORD error=ntvwm_exe_begin_io(c,stop);
    if(error)return error;
    ntvwm_exe_release_launch(c);
    return c->end_error;
}
static void ntvwm_exe_test_invalid_arguments_do_not_allocate(void)
{
    ntvwm_exe_executions group,*owner=&group;ntvwm_exe_next_command command={0};SIZE_T before,after;unsigned i;
    NTVWM_EXE_TEST_CHECK(!ntvwm_exe_executions_open(owner,NULL));if(!owner->idle)return;
    before=ntvwm_exe_test_busy_heap_bytes();
    for(i=0;i<32;++i) {
        NTVWM_EXE_TEST_CHECK(ntvwm_exe_execution_start(NULL,&command,0)==ERROR_INVALID_PARAMETER);
        NTVWM_EXE_TEST_CHECK(ntvwm_exe_execution_start(owner,NULL,0)==ERROR_INVALID_PARAMETER);
        NTVWM_EXE_TEST_CHECK(ntvwm_exe_execution_start(NULL,NULL,0)==ERROR_INVALID_PARAMETER);
    }
    after=ntvwm_exe_test_busy_heap_bytes();NTVWM_EXE_TEST_CHECK(before==after);
    NTVWM_EXE_TEST_CHECK(WaitForSingleObject(owner->idle,0)==WAIT_OBJECT_0);ntvwm_exe_executions_close(owner);
}
static void ntvwm_exe_test_launch_packet_boundaries(void)
{
    common_codec_run16_native_start start={0};VDM_NATIVE view;
    WCHAR *environment;
    DWORD count=(COMMON_CODEC_NATIVE_LAUNCH_MAX_BYTES-64u)/sizeof(WCHAR)-5,i;
    environment=HeapAlloc(GetProcessHeap(),0,(count+1)*sizeof(WCHAR));
    NTVWM_EXE_TEST_CHECK(environment!=NULL);if(!environment)return;
    for(i=0;i<count+1;++i)environment[i]=L'A';
    environment[1]=L'=';environment[count-2]=environment[count-1]=0;
    start.command=L"x";start.directory=L".";start.environment=environment;
    NTVWM_EXE_TEST_CHECK(!common_codec_native_launch_view(&view,&start));
    NTVWM_EXE_TEST_CHECK(view.fields[3].size==count && count>65536);
    NTVWM_EXE_TEST_CHECK(!common_codec_native_launch_validate(&view));
    NTVWM_EXE_TEST_CHECK(common_codec_native_launch_validate(NULL)==ERROR_INVALID_DATA);
    view.fields[3].size=count+1;
    NTVWM_EXE_TEST_CHECK(common_codec_native_launch_validate(&view)==ERROR_INVALID_DATA);
    view.fields[3].size=MAXDWORD;
    NTVWM_EXE_TEST_CHECK(common_codec_native_launch_validate(&view)==ERROR_INVALID_DATA);
    environment[count-2]=L'A';environment[count]=0;
    NTVWM_EXE_TEST_CHECK(common_codec_native_launch_view(&view,&start)==ERROR_INVALID_PARAMETER);
    HeapFree(GetProcessHeap(),0,environment);
}
static void ntvwm_exe_test_malformed_commands(void)
{
    ntvwm_exe_executions group,*owner=&group;VDM_NATIVE invalid={0};unsigned i,id;
    DWORD lengths[]={COMMON_CODEC_NATIVE_LAUNCH_MAX_BYTES+1,MAXDWORD};
    NTVWM_EXE_TEST_CHECK(!ntvwm_exe_executions_open(owner,NULL));if(!owner->idle)return;
    for(i=0;i<14;++i) {
        DWORD baseline,current;ntvwm_exe_test_startup_observation *result;
        NTVWM_EXE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&baseline));
        invalid.fields[0].size=i<12 ? 1 : lengths[i-12];
        id=ntvwm_exe_test_submit(owner,&invalid,NTVWM_EXE_TEST_SENDER_ACCESS,0,1);
        if(!id)continue;
        result=ntvwm_exe_test_collect(id);NTVWM_EXE_TEST_CHECK(result && result->status==ERROR_INVALID_DATA && !result->target && !result->receipt);
        NTVWM_EXE_TEST_CHECK(!ntvwm_exe_executions_wait_idle(owner));ntvwm_exe_test_dispose_observation(id);
        NTVWM_EXE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&current) && current==baseline);
    }
    ntvwm_exe_executions_close(owner);
}
static void ntvwm_exe_test_resume_barrier(DWORD binding,DWORD begin_error,DWORD end_error)
{
    ntvwm_exe_executions group;
    ntvwm_exe_carrier_t state={begin_error,end_error};
    LONG before=ntvwm_exe_test_completed_resume_count;
    DWORD expected=binding ? binding : begin_error ? begin_error : end_error;
    NTVWM_EXE_TEST_CHECK(!ntvwm_exe_executions_open(&group,&state));if(!group.idle)return;
    unsigned id=ntvwm_exe_test_submit(&group,NULL,NTVWM_EXE_TEST_SENDER_ACCESS,binding,0);
    if(id) {
        ntvwm_exe_test_startup_observation *result=ntvwm_exe_test_collect(id);
        NTVWM_EXE_TEST_CHECK(result && result->status==expected);
        NTVWM_EXE_TEST_CHECK(!result->target && !result->receipt);
    }
    ntvwm_exe_executions_close(&group);
    NTVWM_EXE_TEST_CHECK(ntvwm_exe_test_completed_resume_count==before+1);
    NTVWM_EXE_TEST_CHECK(state.resumed==!binding && state.entered==!binding && state.released==!(binding || begin_error));
    if(id)ntvwm_exe_test_dispose_observation(id);
}
static void ntvwm_exe_test_concurrent_io_cancellation(void)
{
    ntvwm_exe_executions group,*owner=&group;unsigned ids[16]={0},i;VDM_NATIVE payload={0};
    LONG before=ntvwm_exe_test_completed_cleanup_count;
    ntvwm_exe_carrier_t state={0};
    NTVWM_EXE_TEST_CHECK(!ntvwm_exe_executions_open(owner,&state));if(!owner->idle)return;
    state.all_entered=CreateEventW(NULL,TRUE,FALSE,NULL);NTVWM_EXE_TEST_CHECK(state.all_entered!=NULL);
    if(!ntvwm_exe_test_make_target_packet(L"--completed-target",NULL,&payload)) {
        for(i=0;i<16;++i)ids[i]=ntvwm_exe_test_submit(owner,&payload,NTVWM_EXE_TEST_SENDER_ACCESS,0,1);
        NTVWM_EXE_TEST_CHECK(WaitForSingleObject(state.all_entered,5000)==WAIT_OBJECT_0);NTVWM_EXE_TEST_CHECK(state.entered==16);
    }
    ntvwm_exe_executions_close(owner);
    NTVWM_EXE_TEST_CHECK(ntvwm_exe_test_completed_cleanup_count==before+16);
    for(i=0;i<16;++i)if(ids[i]) {
        ntvwm_exe_test_startup_observation *result=ntvwm_exe_test_collect(ids[i]);
        NTVWM_EXE_TEST_CHECK(result && result->status==ERROR_OPERATION_ABORTED && !result->target && !result->receipt);
        ntvwm_exe_test_dispose_observation(ids[i]);
    }
    common_codec_native_launch_free(&payload);if(state.all_entered)CloseHandle(state.all_entered);
}
static void ntvwm_exe_test_no_launch_failure(BOOL preflight)
{
    LONG before=ntvwm_exe_test_drains,bindings=ntvwm_exe_test_target_bindings;
    ntvwm_exe_executions group,*owner=&group;HANDLE marker,input=NULL,output=NULL;
    ntvwm_exe_carrier_t state={0};
    WCHAR name[128],argument[180];VDM_NATIVE payload={0};unsigned id=0;
    swprintf_s(name,ARRAYSIZE(name),L"Local\\ntvwm-no-launch-%lu-%u",GetCurrentProcessId(),ntvwm_exe_test_serial+1);
    swprintf_s(argument,ARRAYSIZE(argument),L"--probe-target %ls",name);
    marker=CreateEventW(NULL,TRUE,FALSE,name);NTVWM_EXE_TEST_CHECK(marker!=NULL);if(!marker)return;
    NTVWM_EXE_TEST_CHECK(!ntvwm_exe_executions_open(owner,&state));if(!owner->idle){CloseHandle(marker);return;}
    /* Model an admitted text endpoint before testing stream-access denial.
     * Missing I/O setup must not bypass this case's intended launch boundary. */
    if(!preflight)NTVWM_EXE_TEST_CHECK(CreatePipe(&input,&output,NULL,0));
    if(!ntvwm_exe_test_make_target_packet(argument,input,&payload)) {
        id=ntvwm_exe_test_submit(owner,&payload,preflight ? NTVWM_EXE_TEST_SENDER_ACCESS : SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,
            preflight ? ERROR_BUSY : 0,1);
        if(id) {
            ntvwm_exe_test_startup_observation *result=ntvwm_exe_test_collect(id);
            NTVWM_EXE_TEST_CHECK(result && result->status==(preflight ? ERROR_BUSY : ERROR_ACCESS_DENIED) && !result->target && !result->receipt);
            /* A rejected launcher has no completion receipt to wait on. */
            NTVWM_EXE_TEST_CHECK(result && result->ntvwm_exe_test_drains==before+!preflight);
            NTVWM_EXE_TEST_CHECK(!ntvwm_exe_executions_wait_idle(owner) && ntvwm_exe_test_drains==before+!preflight);
        }
    }
    ntvwm_exe_executions_close(owner);
    /* Binding must precede any target resume. The joined execution can no
     * longer launch a process, even if the OS has not scheduled it yet. */
    NTVWM_EXE_TEST_CHECK(ntvwm_exe_test_target_bindings==bindings);
    NTVWM_EXE_TEST_CHECK(WaitForSingleObject(marker,0)==WAIT_TIMEOUT);
    if(id)ntvwm_exe_test_dispose_observation(id);common_codec_native_launch_free(&payload);
    CloseHandle(marker);if(input)CloseHandle(input);if(output)CloseHandle(output);
}
static void ntvwm_exe_test_broker_completion_failure_stops_reentry(void)
{
    ntvwm_exe_executions group,*owner=&group;VDM_NATIVE invalid={0};unsigned id;
    NTVWM_EXE_TEST_CHECK(!ntvwm_exe_executions_open(owner,NULL));if(!owner->idle)return;
    ntvwm_exe_test_observed_broker_fault=0;
    ntvwm_exe_test_completion_error=RPC_S_SERVER_UNAVAILABLE;id=ntvwm_exe_test_submit(owner,&invalid,NTVWM_EXE_TEST_SENDER_ACCESS,0,1);
    if(id) {
        ntvwm_exe_test_startup_observation *result=ntvwm_exe_test_collect(id);NTVWM_EXE_TEST_CHECK(result && result->status==ERROR_INVALID_DATA);
        NTVWM_EXE_TEST_CHECK(ntvwm_exe_executions_wait_idle(owner)==RPC_S_SERVER_UNAVAILABLE);
        NTVWM_EXE_TEST_CHECK(ntvwm_exe_test_observed_broker_fault==RPC_S_SERVER_UNAVAILABLE);
    }
    ntvwm_exe_executions_close(owner);ntvwm_exe_test_completion_error=0;if(id)ntvwm_exe_test_dispose_observation(id);
}
static void ntvwm_exe_test_target_case(BOOL held,DWORD io_error,DWORD broker_error)
{
    ntvwm_exe_executions group,*owner=&group;VDM_NATIVE payload={0};unsigned id=0;
    LONG before=ntvwm_exe_test_completed_direct_count;
    ntvwm_exe_carrier_t state={0,io_error};
    NTVWM_EXE_TEST_CHECK(!ntvwm_exe_executions_open(owner,&state));if(!owner->idle)return;
    ntvwm_exe_test_completion_error=broker_error;ntvwm_exe_test_observed_broker_fault=0;

    if(!ntvwm_exe_test_make_target_packet(held ? L"--held-target" : L"--completed-target",NULL,&payload)) {
        id=ntvwm_exe_test_submit(owner,&payload,NTVWM_EXE_TEST_SENDER_ACCESS,0,1);
        if(id) {
            ntvwm_exe_test_startup_observation *result=ntvwm_exe_test_collect(id);NTVWM_EXE_TEST_CHECK(result && !result->status && result->target && result->receipt);
            if(!held) {
                NTVWM_EXE_TEST_CHECK(ntvwm_exe_executions_wait_idle(owner)==broker_error);
                NTVWM_EXE_TEST_CHECK(ntvwm_exe_test_completed_direct_count==before+1 && ntvwm_exe_test_completed_exit==73);
                NTVWM_EXE_TEST_CHECK(ntvwm_exe_test_completed_io_error==io_error && !ntvwm_exe_test_completed_io_flags);
                NTVWM_EXE_TEST_CHECK(ntvwm_exe_test_observed_broker_fault==broker_error);
            }
        }
    }
    ntvwm_exe_executions_close(owner);
    ntvwm_exe_test_completion_error=0;
    if(id && held) {
        ntvwm_exe_test_startup_observation *result=&ntvwm_exe_test_observations[id];
        NTVWM_EXE_TEST_CHECK(result->target && WaitForSingleObject(result->target,0)==WAIT_TIMEOUT);
        NTVWM_EXE_TEST_CHECK(result->receipt && WaitForSingleObject(result->receipt,0)==WAIT_TIMEOUT);
        NTVWM_EXE_TEST_CHECK(ntvwm_exe_test_completed_direct_count==before);
        /* Only the fixture kills its own held target after product cleanup. */
        if(result->target) {
            HANDLE cleanup=OpenProcess(PROCESS_TERMINATE|SYNCHRONIZE,FALSE,GetProcessId(result->target));
            NTVWM_EXE_TEST_CHECK(cleanup!=NULL);
            if(cleanup){NTVWM_EXE_TEST_CHECK(TerminateProcess(cleanup,0));NTVWM_EXE_TEST_CHECK(WaitForSingleObject(cleanup,5000)==WAIT_OBJECT_0);CloseHandle(cleanup);}
        }
    }
    if(id)ntvwm_exe_test_dispose_observation(id);common_codec_native_launch_free(&payload);
}
static void ntvwm_exe_test_character_start_gate(BOOL configured)
{
    ntvwm_exe_executions group,*owner=&group;
    ntvwm_exe_carrier_t state={ERROR_BUSY};
    VDM_NATIVE payload={0};
    NTVWM_EXE_TEST_CHECK(!ntvwm_exe_executions_open(owner,configured ? &state : NULL));if(!owner->idle)return;
    if(!ntvwm_exe_test_make_target_packet(L"--completed-target",NULL,&payload)) {
        unsigned id=ntvwm_exe_test_submit(owner,&payload,NTVWM_EXE_TEST_SENDER_ACCESS,0,1);
        if(id) {
            ntvwm_exe_test_startup_observation *result=ntvwm_exe_test_collect(id);
            NTVWM_EXE_TEST_CHECK(result && result->status==(configured ? ERROR_BUSY : ERROR_INVALID_PARAMETER));
            NTVWM_EXE_TEST_CHECK(result && !result->target && !result->receipt);
            NTVWM_EXE_TEST_CHECK(!ntvwm_exe_executions_wait_idle(owner));
            ntvwm_exe_test_dispose_observation(id);
        }
    }
    ntvwm_exe_executions_close(owner);
    NTVWM_EXE_TEST_CHECK(state.entered==configured && !state.released);
    common_codec_native_launch_free(&payload);
}
static void ntvwm_exe_test_raw_failed_create_control(void)
{
    WCHAR image[MAX_PATH];STARTUPINFOW startup={sizeof(startup)};
    PROCESS_INFORMATION process={0};DWORD before=0,after=0,error=0;
    NTVWM_EXE_TEST_CHECK(GetModuleFileNameW(NULL,image,ARRAYSIZE(image)));
    image[wcslen(image)-1]=L'!';
    NTVWM_EXE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    NTVWM_EXE_TEST_CHECK(!CreateProcessW(image,NULL,NULL,NULL,FALSE,CREATE_SUSPENDED,NULL,NULL,&startup,&process));
    error=GetLastError();NTVWM_EXE_TEST_CHECK(error==ERROR_FILE_NOT_FOUND);
    NTVWM_EXE_TEST_CHECK(!process.hProcess && !process.hThread);
    NTVWM_EXE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&after));
    fprintf(ntvwm_exe_test_log_file,"RAW-CreateProcess-failure handles-before=%lu handles-after=%lu error=%lu\n",before,after,error);
}
static void ntvwm_exe_test_gui_startup_failure_cleans_request(void)
{
    VDM_NATIVE payload={0};unsigned id=0;
    DWORD handles_before=0,handles_after=0;
    LONG before=ntvwm_exe_test_completed_cleanup_count;
    NTVWM_EXE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&handles_before));
    if(!ntvwm_exe_test_make_target_packet(L"--completed-target",NULL,&payload)) {
        WCHAR *application=payload.fields[0].data;
        application[wcslen(application)-1]=L'!';
        NTVWM_EXE_TEST_CHECK(GetFileAttributesW(application)==INVALID_FILE_ATTRIBUTES);
        id=ntvwm_exe_test_submit_kind(NULL,&payload,NTVWM_EXE_TEST_SENDER_ACCESS,0,1,TRUE);
        if(id) {
            ntvwm_exe_test_startup_observation *result=ntvwm_exe_test_collect(id);
            NTVWM_EXE_TEST_CHECK(result && result->status==ERROR_FILE_NOT_FOUND && !result->target && !result->receipt);
            NTVWM_EXE_TEST_CHECK(ntvwm_exe_test_completed_cleanup_count==before+1);
        }
    }

    if(id)ntvwm_exe_test_dispose_observation(id);common_codec_native_launch_free(&payload);
    NTVWM_EXE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&handles_after));
    fprintf(ntvwm_exe_test_log_file,"GUI-failed-start handles-before=%lu handles-after=%lu\n",handles_before,handles_after);
}
static void ntvwm_exe_test_rejected_startup_retires_child(void)
{
    VDM_NATIVE payload={0};unsigned id=0;
    ntvwm_exe_test_reject_target=TRUE;
    if(!ntvwm_exe_test_make_target_packet(L"--held-target",NULL,&payload)) {
        id=ntvwm_exe_test_submit_kind(NULL,&payload,NTVWM_EXE_TEST_SENDER_ACCESS,0,1,TRUE);
        if(id) {
            ntvwm_exe_test_startup_observation *result=ntvwm_exe_test_collect(id);
            NTVWM_EXE_TEST_CHECK(result && result->status==ERROR_ACCESS_DENIED && !result->target && !result->receipt);
            NTVWM_EXE_TEST_CHECK(ntvwm_exe_test_rejected_target!=NULL);
            if(ntvwm_exe_test_rejected_target) {
                DWORD code=0;
                NTVWM_EXE_TEST_CHECK(WaitForSingleObject(ntvwm_exe_test_rejected_target,0)==WAIT_OBJECT_0);
                NTVWM_EXE_TEST_CHECK(GetExitCodeProcess(ntvwm_exe_test_rejected_target,&code) && code==ERROR_ACCESS_DENIED);
            }
        }
    }
    ntvwm_exe_test_reject_target=FALSE;
    if(ntvwm_exe_test_rejected_target)CloseHandle(ntvwm_exe_test_rejected_target);ntvwm_exe_test_rejected_target=NULL;
    if(id)ntvwm_exe_test_dispose_observation(id);common_codec_native_launch_free(&payload);
}
static void ntvwm_exe_test_gui_startup_releases_execution(void)
{
    VDM_NATIVE payload={0};unsigned id=0;
    HANDLE cleanup=NULL;
    LONG direct_before=ntvwm_exe_test_completed_direct_count,cleanup_before=ntvwm_exe_test_completed_cleanup_count;
    /* An accidental text bind would reject this startup. This fixture tests
     * execution ownership, not subsystem discovery (the actual GUI integration
     * probe separately exercises the GUI image through the real broker). */
    if(!ntvwm_exe_test_make_target_packet(L"--held-target",NULL,&payload)) {
        id=ntvwm_exe_test_submit_kind(NULL,&payload,NTVWM_EXE_TEST_SENDER_ACCESS,0,1,TRUE);
        if(id) {
            ntvwm_exe_test_startup_observation *result=ntvwm_exe_test_collect(id);
            NTVWM_EXE_TEST_CHECK(result && !result->status && result->target && result->receipt);
            NTVWM_EXE_TEST_CHECK(result->target && WaitForSingleObject(result->target,0)==WAIT_TIMEOUT);
            NTVWM_EXE_TEST_CHECK(ntvwm_exe_test_completed_direct_count==direct_before && ntvwm_exe_test_completed_cleanup_count==cleanup_before);
        }
    }

    if(id && ntvwm_exe_test_observations[id].target) {
        NTVWM_EXE_TEST_CHECK(WaitForSingleObject(ntvwm_exe_test_observations[id].target,0)==WAIT_TIMEOUT);
        cleanup=OpenProcess(PROCESS_TERMINATE|SYNCHRONIZE,FALSE,GetProcessId(ntvwm_exe_test_observations[id].target));
        NTVWM_EXE_TEST_CHECK(cleanup!=NULL);
        if(cleanup){NTVWM_EXE_TEST_CHECK(TerminateProcess(cleanup,0));NTVWM_EXE_TEST_CHECK(WaitForSingleObject(cleanup,5000)==WAIT_OBJECT_0);CloseHandle(cleanup);}
    }
    if(id)ntvwm_exe_test_dispose_observation(id);common_codec_native_launch_free(&payload);
}
int wmain(int argc,WCHAR **argv)
{
    DWORD baseline,current;
    if(argc==3 && !lstrcmpW(argv[1],L"--probe-target")) {
        HANDLE marker=OpenEventW(EVENT_MODIFY_STATE,FALSE,argv[2]);
        if(!marker)return 4;SetEvent(marker);CloseHandle(marker);return 0;
    }
    if(argc==2 && !lstrcmpW(argv[1],L"--held-target")){Sleep(10000);return 73;}
    if(argc==2 && !lstrcmpW(argv[1],L"--completed-target"))return 73;
    if(argc==3 && !lstrcmpW(argv[1],L"--invalid-arguments")) {
        if(_wfopen_s(&ntvwm_exe_test_log_file,argv[2],L"wx"))return 2;
        ntvwm_exe_test_invalid_arguments_do_not_allocate();
        fprintf(ntvwm_exe_test_log_file,"INVALID-ARGUMENT-HEAP checks=%ld failures=%ld\n",ntvwm_exe_test_checks,ntvwm_exe_test_failures);
        fclose(ntvwm_exe_test_log_file);return ntvwm_exe_test_failures ? 1 : 0;
    }
    if(argc!=1)return 2;
    ntvwm_exe_test_log_file=stdout;
    ntvwm_exe_test_invalid_arguments_do_not_allocate();ntvwm_exe_test_launch_packet_boundaries();ntvwm_exe_test_target_case(TRUE,0,0);
    {HANDLE input=NULL,output=NULL;NTVWM_EXE_TEST_CHECK(CreatePipe(&input,&output,NULL,0));
        if(input)CloseHandle(input);if(output)CloseHandle(output);}
    /* Control the OS's first failed CreateProcess initialization separately.
     * Its measured handle growth occurs without any project launch/execution
     * code. The unchanged aggregate assertion below still covers all repeated
     * production requests, including real GUI creation failures. */
    ntvwm_exe_test_raw_failed_create_control();
    /* Windows retains DBWinMutex on first debug output. Include that
     * process-wide handle in the baseline before any failed GUI launches. */
    OutputDebugStringA("NTVWM lifetime fixture starting\n");
    NTVWM_EXE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&baseline));
    ntvwm_exe_test_character_start_gate(FALSE);ntvwm_exe_test_character_start_gate(TRUE);
    ntvwm_exe_test_malformed_commands();ntvwm_exe_test_concurrent_io_cancellation();ntvwm_exe_test_target_case(TRUE,0,0);
    ntvwm_exe_test_gui_startup_releases_execution();
    {unsigned attempt;for(attempt=0;attempt<8;++attempt)ntvwm_exe_test_gui_startup_failure_cleans_request();}
    ntvwm_exe_test_no_launch_failure(FALSE);ntvwm_exe_test_no_launch_failure(TRUE);ntvwm_exe_test_broker_completion_failure_stops_reentry();
    ntvwm_exe_test_rejected_startup_retires_child();ntvwm_exe_test_adjacent_completions();
    ntvwm_exe_test_target_case(FALSE,0,0);ntvwm_exe_test_target_case(FALSE,ERROR_WRITE_FAULT,0);
    ntvwm_exe_test_target_case(FALSE,ERROR_BROKEN_PIPE,0);ntvwm_exe_test_target_case(FALSE,0,RPC_S_SERVER_UNAVAILABLE);
    ntvwm_exe_test_resume_barrier(0,0,0);ntvwm_exe_test_resume_barrier(0,ERROR_ACCESS_DENIED,0);
    ntvwm_exe_test_resume_barrier(0,0,ERROR_PIPE_NOT_CONNECTED);ntvwm_exe_test_resume_barrier(ERROR_BUSY,0,0);
    NTVWM_EXE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&current) && current==baseline);
    fprintf(ntvwm_exe_test_log_file,"NTVWM-REQUEST-LIFETIME checks=%ld failures=%ld completed=%ld cancelled=16 target-survival=yes remaining-handles=%ld\n",
        ntvwm_exe_test_checks,ntvwm_exe_test_failures,ntvwm_exe_test_completed_direct_count+ntvwm_exe_test_completed_cleanup_count+ntvwm_exe_test_completed_resume_count,(long)(current-baseline));
    return ntvwm_exe_test_failures ? 1 : 0;
}
