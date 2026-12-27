#include "ntvwm-exe/execution.h"
#include "common/protocol/frontend_protocol_interface.h"
#include "common/codec/native_launch_interface.h"
#include <stdio.h>

static FILE *log_file;
static volatile LONG checks,failures,completed_resume_count,completed_direct_count,completed_cleanup_count;
static unsigned serial;
static DWORD completion_error,observed_broker_fault;
static volatile LONG checkpoint,drains;
static BOOL reject_target,gui_launch;
static HANDLE rejected_target;
static DWORD completed_exit,completed_io_error,completed_io_flags;
typedef struct startup_observation {
    HANDLE ready,target,receipt;
    DWORD request,status;
    LONG drains;
} startup_observation;
static startup_observation observations[1024];
#define CHECK(x) do {InterlockedIncrement(&checks);if(!(x)){InterlockedIncrement(&failures);fprintf(log_file,"FAIL %d %s\n",__LINE__,#x);}} while(0)

BOOL ntvwm_exe_console_quiescent(DWORD completed_target,BOOL *occupied)
{ *occupied=FALSE; (void)completed_target;return FALSE; } /* No carrier in this fixture. */
void ntvwm_exe_worker_fault(ntvwm_exe_carrier_t *context,DWORD error)
{ (void)context;observed_broker_fault=error; }
DWORD ntvwm_exe_complete_next_command(DWORD request,DWORD exit_code)
{ (void)exit_code;if(!request)InterlockedIncrement(&completed_resume_count);else InterlockedIncrement(&completed_cleanup_count);return completion_error; }
DWORD common_base_srv_client_complete_native_request(DWORD request,DWORD exit_code,DWORD io_error,DWORD io_flags)
{
    if(!request)return ERROR_INVALID_PARAMETER;
    if(request>=100){
        CHECK(InterlockedExchange(&checkpoint,0)==(LONG)request);
        CHECK(exit_code==73 && !io_error && !io_flags);
        InterlockedIncrement(&completed_direct_count);
        return 0;
    }
    completed_exit=exit_code;completed_io_error=io_error;completed_io_flags=io_flags;
    InterlockedIncrement(&completed_direct_count);return completion_error;
}
DWORD common_base_srv_client_bind_native_target(DWORD request,HANDLE target,HANDLE receipt)
{
    if(reject_target) {
        CHECK(DuplicateHandle(GetCurrentProcess(),target,GetCurrentProcess(),
            &rejected_target,SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,0));
        return ERROR_ACCESS_DENIED;
    }
    return request && target && receipt ? ERROR_SUCCESS : ERROR_INVALID_PARAMETER;
}

/* Substitute the authenticated RPC carrier only. Observations are local typed
 * handles, not old control headers or trusted sender-local handle numbers. */
DWORD common_base_srv_client_native_startup_result(DWORD generation,DWORD request,DWORD status,HANDLE target,HANDLE receipt)
{
    startup_observation *result;
    CHECK(generation && generation<ARRAYSIZE(observations));
    if(!generation || generation>=ARRAYSIZE(observations))return ERROR_INVALID_PARAMETER;
    result=&observations[generation];
    CHECK(result->ready && result->request==request);
    CHECK(WaitForSingleObject(result->ready,0)==WAIT_TIMEOUT);
    if(status || !request)CHECK(!target && !receipt);
    else {
        CHECK(target && receipt);
        if(!DuplicateHandle(GetCurrentProcess(),target,GetCurrentProcess(),&result->target,
                SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,0) ||
            !DuplicateHandle(GetCurrentProcess(),receipt,GetCurrentProcess(),&result->receipt,
                SYNCHRONIZE,FALSE,0))return GetLastError();
    }
    if(status)fprintf(log_file,"startup generation=%lu status=%lu\n",generation,status);
    result->drains=InterlockedCompareExchange(&drains,0,0);
    result->status=status;
    return SetEvent(result->ready) ? ERROR_SUCCESS : GetLastError();
}
static void dispose_observation(unsigned id)
{
    startup_observation *result=&observations[id];
    if(result->target)CloseHandle(result->target);
    if(result->receipt)CloseHandle(result->receipt);
    if(result->ready)CloseHandle(result->ready);
    ZeroMemory(result,sizeof(*result));
}
static startup_observation *collect(unsigned id)
{
    CHECK(id && id<ARRAYSIZE(observations));
    if(!id || id>=ARRAYSIZE(observations))return NULL;
    CHECK(WaitForSingleObject(observations[id].ready,5000)==WAIT_OBJECT_0);
    return &observations[id];
}
static unsigned submit_kind(ntvwm_exe_executions *owner,const VDM_NATIVE *payload,
    DWORD access,DWORD preflight_error,DWORD request_id,BOOL gui)
{
    ntvwm_exe_next_command command={0};DWORD error;unsigned id=++serial;
    CHECK(id<ARRAYSIZE(observations));if(id>=ARRAYSIZE(observations))return 0;
    observations[id].ready=CreateEventW(NULL,TRUE,FALSE,NULL);
    observations[id].request=request_id;
    CHECK(observations[id].ready!=NULL);
    command.request=request_id;command.caller_generation=id;
    if(payload) {
        if(!payload->fields[0].data) {
            command.start.fields[0].data=_wcsdup(L"x");
            command.start.fields[0].size=payload->fields[0].size;
        } else {
            error=common_codec_native_launch_copy(&command.start,payload);CHECK(!error);
            if(error){dispose_observation(id);return 0;}
        }
    }
    if(!gui) {
        command.frontend=CreateEventW(NULL,TRUE,FALSE,NULL);
        command.execution=CreateEventW(NULL,TRUE,FALSE,NULL);
        CHECK(command.frontend && command.execution);
    }
    CHECK(DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),
        &command.sender,access,FALSE,0));
    if(!observations[id].ready || (!gui && (!command.frontend || !command.execution)) || !command.sender) {
        ntvwm_exe_dispose_next_command(&command);dispose_observation(id);return 0;
    }
    if(gui) {
        gui_launch=TRUE;
        error=ntvwm_exe_launch_gui(&command);
        gui_launch=FALSE;
        CHECK(WaitForSingleObject(observations[id].ready,0)==WAIT_OBJECT_0);
    } else error=ntvwm_exe_execution_start(owner,&command,preflight_error);
    CHECK(!error);
    if(error){ntvwm_exe_dispose_next_command(&command);dispose_observation(id);return 0;}
    CHECK(!command.start.fields[0].data && !command.start.fields[0].size && !command.sender && !command.execution &&
        !command.frontend && !command.request && !command.caller_generation);
    return id;
}
static unsigned submit(ntvwm_exe_executions *owner,const VDM_NATIVE *payload,
    DWORD access,DWORD preflight_error,DWORD request_id)
{ return submit_kind(owner,payload,access,preflight_error,request_id,FALSE); }
#define SENDER_ACCESS (SYNCHRONIZE|PROCESS_DUP_HANDLE|PROCESS_QUERY_LIMITED_INFORMATION)
static DWORD make_target_packet(const WCHAR *argument,HANDLE input,VDM_NATIVE *payload)
{
    WCHAR image[MAX_PATH],command[MAX_PATH+200],directory[MAX_PATH],*environment;
    common_codec_run16_native_start start={0};DWORD error;
    CHECK(GetModuleFileNameW(NULL,image,MAX_PATH));CHECK(GetCurrentDirectoryW(MAX_PATH,directory));
    swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" %ls",image,argument);
    environment=GetEnvironmentStringsW();CHECK(environment!=NULL);
    start.application=image;start.command=command;start.directory=directory;
    start.environment=environment;start.console_mask=input ? 6 : 7;start.standard[0]=input;
    VDM_NATIVE view;
    error=common_codec_native_launch_view(&view,&start);
    if(!error)error=common_codec_native_launch_copy(payload,&view);
    CHECK(!error);
    if(environment)FreeEnvironmentStringsW(environment);return error;
}
static SIZE_T busy_heap_bytes(void)
{
    PROCESS_HEAP_ENTRY entry={0};SIZE_T bytes=0;
    CHECK(HeapLock(GetProcessHeap()));
    while(HeapWalk(GetProcessHeap(),&entry))if(entry.wFlags&PROCESS_HEAP_ENTRY_BUSY)bytes+=entry.cbData;
    CHECK(GetLastError()==ERROR_NO_MORE_ITEMS);CHECK(HeapUnlock(GetProcessHeap()));return bytes;
}
struct ntvwm_exe_native_membership {
    DWORD begin_error,end_error;
    LONG entered,released,resumed;
    BOOL pair;
    HANDLE all_entered;
};
DWORD ntvwm_exe_begin_io(ntvwm_exe_carrier_t *c,HANDLE stop)
{
    CHECK(!gui_launch);
    if(!c)return ERROR_INVALID_PARAMETER;
    LONG n=InterlockedIncrement(&c->entered);
    if(c->all_entered) {
        if(n==16)SetEvent(c->all_entered);
        return WaitForSingleObject(stop,INFINITE)==WAIT_OBJECT_0 ? ERROR_OPERATION_ABORTED : GetLastError();
    }
    CHECK(WaitForSingleObject(stop,0)==WAIT_TIMEOUT);
    return c->begin_error;
}
void ntvwm_exe_release_launch(ntvwm_exe_carrier_t *c)
{ CHECK(!gui_launch && c && (c->pair ? c->entered>0 : c->entered==1));InterlockedIncrement(&c->released); }
DWORD ntvwm_exe_end_io(ntvwm_exe_carrier_t *c,DWORD request,BOOL occupied)
{
    CHECK(!occupied);
    if(request>=100){
        CHECK(InterlockedCompareExchange(&checkpoint,(LONG)request,0)==0);
        SwitchToThread();
    }else CHECK(!gui_launch && request && c->released==1);
    InterlockedIncrement(&drains);
    return c->end_error;
}
static void adjacent_completions(void)
{
    ntvwm_exe_executions g;
    ntvwm_exe_carrier_t route={.pair=TRUE};
    VDM_NATIVE v={0};
    LONG before=completed_direct_count;
    CHECK(!ntvwm_exe_executions_open(&g,&route));if(!g.idle)return;
    if(!make_target_packet(L"--completed-target",NULL,&v)){
        unsigned a=submit(&g,&v,SENDER_ACCESS,0,100),b=submit(&g,&v,SENDER_ACCESS,0,101);
        CHECK(a && b && !ntvwm_exe_executions_wait_idle(&g));
        CHECK(!checkpoint && completed_direct_count==before+2 && route.entered==2 && route.released==2);
        if(a)dispose_observation(a);
        if(b)dispose_observation(b);
        common_codec_native_launch_free(&v);
    }
    ntvwm_exe_executions_close(&g);
}
DWORD ntvwm_exe_resume_io(ntvwm_exe_carrier_t *c,HANDLE stop)
{
    CHECK(!gui_launch && !c->entered && !c->released);
    InterlockedIncrement(&c->resumed);
    DWORD error=ntvwm_exe_begin_io(c,stop);
    if(error)return error;
    ntvwm_exe_release_launch(c);
    return c->end_error;
}
static void invalid_arguments_do_not_allocate(void)
{
    ntvwm_exe_executions group,*owner=&group;ntvwm_exe_next_command command={0};SIZE_T before,after;unsigned i;
    CHECK(!ntvwm_exe_executions_open(owner,NULL));if(!owner->idle)return;
    before=busy_heap_bytes();
    for(i=0;i<32;++i) {
        CHECK(ntvwm_exe_execution_start(NULL,&command,0)==ERROR_INVALID_PARAMETER);
        CHECK(ntvwm_exe_execution_start(owner,NULL,0)==ERROR_INVALID_PARAMETER);
        CHECK(ntvwm_exe_execution_start(NULL,NULL,0)==ERROR_INVALID_PARAMETER);
    }
    after=busy_heap_bytes();CHECK(before==after);
    CHECK(WaitForSingleObject(owner->idle,0)==WAIT_OBJECT_0);ntvwm_exe_executions_close(owner);
}
static void launch_packet_boundaries(void)
{
    common_codec_run16_native_start start={0};VDM_NATIVE view;
    WCHAR *environment;
    DWORD count=(COMMON_CODEC_NATIVE_LAUNCH_MAX_BYTES-64u)/sizeof(WCHAR)-5,i;
    environment=HeapAlloc(GetProcessHeap(),0,(count+1)*sizeof(WCHAR));
    CHECK(environment!=NULL);if(!environment)return;
    for(i=0;i<count+1;++i)environment[i]=L'A';
    environment[1]=L'=';environment[count-2]=environment[count-1]=0;
    start.command=L"x";start.directory=L".";start.environment=environment;
    CHECK(!common_codec_native_launch_view(&view,&start));
    CHECK(view.fields[3].size==count && count>65536);
    CHECK(!common_codec_native_launch_validate(&view));
    CHECK(common_codec_native_launch_validate(NULL)==ERROR_INVALID_DATA);
    view.fields[3].size=count+1;
    CHECK(common_codec_native_launch_validate(&view)==ERROR_INVALID_DATA);
    view.fields[3].size=MAXDWORD;
    CHECK(common_codec_native_launch_validate(&view)==ERROR_INVALID_DATA);
    environment[count-2]=L'A';environment[count]=0;
    CHECK(common_codec_native_launch_view(&view,&start)==ERROR_INVALID_PARAMETER);
    HeapFree(GetProcessHeap(),0,environment);
}
static void malformed_commands(void)
{
    ntvwm_exe_executions group,*owner=&group;VDM_NATIVE invalid={0};unsigned i,id;
    DWORD lengths[]={COMMON_CODEC_NATIVE_LAUNCH_MAX_BYTES+1,MAXDWORD};
    CHECK(!ntvwm_exe_executions_open(owner,NULL));if(!owner->idle)return;
    for(i=0;i<14;++i) {
        DWORD baseline,current;startup_observation *result;
        CHECK(GetProcessHandleCount(GetCurrentProcess(),&baseline));
        invalid.fields[0].size=i<12 ? 1 : lengths[i-12];
        id=submit(owner,&invalid,SENDER_ACCESS,0,1);
        if(!id)continue;
        result=collect(id);CHECK(result && result->status==ERROR_INVALID_DATA && !result->target && !result->receipt);
        CHECK(!ntvwm_exe_executions_wait_idle(owner));dispose_observation(id);
        CHECK(GetProcessHandleCount(GetCurrentProcess(),&current) && current==baseline);
    }
    ntvwm_exe_executions_close(owner);
}
static void resume_barrier(DWORD binding,DWORD begin_error,DWORD end_error)
{
    ntvwm_exe_executions group;
    ntvwm_exe_carrier_t state={begin_error,end_error};
    LONG before=completed_resume_count;
    DWORD expected=binding ? binding : begin_error ? begin_error : end_error;
    CHECK(!ntvwm_exe_executions_open(&group,&state));if(!group.idle)return;
    unsigned id=submit(&group,NULL,SENDER_ACCESS,binding,0);
    if(id) {
        startup_observation *result=collect(id);
        CHECK(result && result->status==expected);
        CHECK(!result->target && !result->receipt);
    }
    ntvwm_exe_executions_close(&group);
    CHECK(completed_resume_count==before+1);
    CHECK(state.resumed==!binding && state.entered==!binding && state.released==!(binding || begin_error));
    if(id)dispose_observation(id);
}
static void concurrent_io_cancellation(void)
{
    ntvwm_exe_executions group,*owner=&group;unsigned ids[16]={0},i;VDM_NATIVE payload={0};
    LONG before=completed_cleanup_count;
    ntvwm_exe_carrier_t state={0};
    CHECK(!ntvwm_exe_executions_open(owner,&state));if(!owner->idle)return;
    state.all_entered=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(state.all_entered!=NULL);
    if(!make_target_packet(L"--completed-target",NULL,&payload)) {
        for(i=0;i<16;++i)ids[i]=submit(owner,&payload,SENDER_ACCESS,0,1);
        CHECK(WaitForSingleObject(state.all_entered,5000)==WAIT_OBJECT_0);CHECK(state.entered==16);
    }
    ntvwm_exe_executions_close(owner);
    CHECK(completed_cleanup_count==before+16);
    for(i=0;i<16;++i)if(ids[i]) {
        startup_observation *result=collect(ids[i]);
        CHECK(result && result->status==ERROR_OPERATION_ABORTED && !result->target && !result->receipt);
        dispose_observation(ids[i]);
    }
    common_codec_native_launch_free(&payload);if(state.all_entered)CloseHandle(state.all_entered);
}
static void no_launch_failure(BOOL preflight)
{
    LONG before=drains;
    ntvwm_exe_executions group,*owner=&group;HANDLE marker,input=NULL,output=NULL;
    ntvwm_exe_carrier_t state={0};
    WCHAR name[128],argument[180];VDM_NATIVE payload={0};unsigned id=0;
    swprintf_s(name,ARRAYSIZE(name),L"Local\\ntvwm-no-launch-%lu-%u",GetCurrentProcessId(),serial+1);
    swprintf_s(argument,ARRAYSIZE(argument),L"--probe-target %ls",name);
    marker=CreateEventW(NULL,TRUE,FALSE,name);CHECK(marker!=NULL);if(!marker)return;
    CHECK(!ntvwm_exe_executions_open(owner,&state));if(!owner->idle){CloseHandle(marker);return;}
    /* Model an admitted text endpoint before testing stream-access denial.
     * Missing I/O setup must not bypass this case's intended launch boundary. */
    if(!preflight)CHECK(CreatePipe(&input,&output,NULL,0));
    if(!make_target_packet(argument,input,&payload)) {
        id=submit(owner,&payload,preflight ? SENDER_ACCESS : SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,
            preflight ? ERROR_BUSY : 0,1);
        if(id) {
            startup_observation *result=collect(id);
            CHECK(result && result->status==(preflight ? ERROR_BUSY : ERROR_ACCESS_DENIED) && !result->target && !result->receipt);
            /* A rejected launcher has no completion receipt to wait on. */
            CHECK(result && result->drains==before+!preflight);
            CHECK(!ntvwm_exe_executions_wait_idle(owner) && drains==before+!preflight);
        }
    }
    ntvwm_exe_executions_close(owner);CHECK(WaitForSingleObject(marker,1500)==WAIT_TIMEOUT);
    if(id)dispose_observation(id);common_codec_native_launch_free(&payload);
    CloseHandle(marker);if(input)CloseHandle(input);if(output)CloseHandle(output);
}
static void broker_completion_failure_stops_reentry(void)
{
    ntvwm_exe_executions group,*owner=&group;VDM_NATIVE invalid={0};unsigned id;
    CHECK(!ntvwm_exe_executions_open(owner,NULL));if(!owner->idle)return;
    observed_broker_fault=0;
    completion_error=RPC_S_SERVER_UNAVAILABLE;id=submit(owner,&invalid,SENDER_ACCESS,0,1);
    if(id) {
        startup_observation *result=collect(id);CHECK(result && result->status==ERROR_INVALID_DATA);
        CHECK(ntvwm_exe_executions_wait_idle(owner)==RPC_S_SERVER_UNAVAILABLE);
        CHECK(observed_broker_fault==RPC_S_SERVER_UNAVAILABLE);
    }
    ntvwm_exe_executions_close(owner);completion_error=0;if(id)dispose_observation(id);
}
static void target_case(BOOL held,DWORD io_error,DWORD broker_error)
{
    ntvwm_exe_executions group,*owner=&group;VDM_NATIVE payload={0};unsigned id=0;
    LONG before=completed_direct_count;
    ntvwm_exe_carrier_t state={0,io_error};
    CHECK(!ntvwm_exe_executions_open(owner,&state));if(!owner->idle)return;
    completion_error=broker_error;observed_broker_fault=0;

    if(!make_target_packet(held ? L"--held-target" : L"--completed-target",NULL,&payload)) {
        id=submit(owner,&payload,SENDER_ACCESS,0,1);
        if(id) {
            startup_observation *result=collect(id);CHECK(result && !result->status && result->target && result->receipt);
            if(!held) {
                CHECK(ntvwm_exe_executions_wait_idle(owner)==broker_error);
                CHECK(completed_direct_count==before+1 && completed_exit==73);
                CHECK(completed_io_error==io_error && !completed_io_flags);
                CHECK(observed_broker_fault==broker_error);
            }
        }
    }
    ntvwm_exe_executions_close(owner);
    completion_error=0;
    if(id && held) {
        startup_observation *result=&observations[id];
        CHECK(result->target && WaitForSingleObject(result->target,0)==WAIT_TIMEOUT);
        CHECK(result->receipt && WaitForSingleObject(result->receipt,0)==WAIT_TIMEOUT);
        CHECK(completed_direct_count==before);
        /* Only the fixture kills its own held target after product cleanup. */
        if(result->target) {
            HANDLE cleanup=OpenProcess(PROCESS_TERMINATE|SYNCHRONIZE,FALSE,GetProcessId(result->target));
            CHECK(cleanup!=NULL);
            if(cleanup){CHECK(TerminateProcess(cleanup,0));CHECK(WaitForSingleObject(cleanup,5000)==WAIT_OBJECT_0);CloseHandle(cleanup);}
        }
    }
    if(id)dispose_observation(id);common_codec_native_launch_free(&payload);
}
static void character_start_gate(BOOL configured)
{
    ntvwm_exe_executions group,*owner=&group;
    ntvwm_exe_carrier_t state={ERROR_BUSY};
    VDM_NATIVE payload={0};
    CHECK(!ntvwm_exe_executions_open(owner,configured ? &state : NULL));if(!owner->idle)return;
    if(!make_target_packet(L"--completed-target",NULL,&payload)) {
        unsigned id=submit(owner,&payload,SENDER_ACCESS,0,1);
        if(id) {
            startup_observation *result=collect(id);
            CHECK(result && result->status==(configured ? ERROR_BUSY : ERROR_INVALID_PARAMETER));
            CHECK(result && !result->target && !result->receipt);
            CHECK(!ntvwm_exe_executions_wait_idle(owner));
            dispose_observation(id);
        }
    }
    ntvwm_exe_executions_close(owner);
    CHECK(state.entered==configured && !state.released);
    common_codec_native_launch_free(&payload);
}
static void raw_failed_create_control(void)
{
    WCHAR image[MAX_PATH];STARTUPINFOW startup={sizeof(startup)};
    PROCESS_INFORMATION process={0};DWORD before=0,after=0,error=0;
    CHECK(GetModuleFileNameW(NULL,image,ARRAYSIZE(image)));
    image[wcslen(image)-1]=L'!';
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    CHECK(!CreateProcessW(image,NULL,NULL,NULL,FALSE,CREATE_SUSPENDED,NULL,NULL,&startup,&process));
    error=GetLastError();CHECK(error==ERROR_FILE_NOT_FOUND);
    CHECK(!process.hProcess && !process.hThread);
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&after));
    fprintf(log_file,"RAW-CreateProcess-failure handles-before=%lu handles-after=%lu error=%lu\n",before,after,error);
}
static void gui_startup_failure_cleans_request(void)
{
    VDM_NATIVE payload={0};unsigned id=0;
    DWORD handles_before=0,handles_after=0;
    LONG before=completed_cleanup_count;
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&handles_before));
    if(!make_target_packet(L"--completed-target",NULL,&payload)) {
        WCHAR *application=payload.fields[0].data;
        application[wcslen(application)-1]=L'!';
        CHECK(GetFileAttributesW(application)==INVALID_FILE_ATTRIBUTES);
        id=submit_kind(NULL,&payload,SENDER_ACCESS,0,1,TRUE);
        if(id) {
            startup_observation *result=collect(id);
            CHECK(result && result->status==ERROR_FILE_NOT_FOUND && !result->target && !result->receipt);
            CHECK(completed_cleanup_count==before+1);
        }
    }

    if(id)dispose_observation(id);common_codec_native_launch_free(&payload);
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&handles_after));
    fprintf(log_file,"GUI-failed-start handles-before=%lu handles-after=%lu\n",handles_before,handles_after);
}
static void rejected_startup_retires_child(void)
{
    VDM_NATIVE payload={0};unsigned id=0;
    reject_target=TRUE;
    if(!make_target_packet(L"--held-target",NULL,&payload)) {
        id=submit_kind(NULL,&payload,SENDER_ACCESS,0,1,TRUE);
        if(id) {
            startup_observation *result=collect(id);
            CHECK(result && result->status==ERROR_ACCESS_DENIED && !result->target && !result->receipt);
            CHECK(rejected_target!=NULL);
            if(rejected_target) {
                DWORD code=0;
                CHECK(WaitForSingleObject(rejected_target,0)==WAIT_OBJECT_0);
                CHECK(GetExitCodeProcess(rejected_target,&code) && code==ERROR_ACCESS_DENIED);
            }
        }
    }
    reject_target=FALSE;
    if(rejected_target)CloseHandle(rejected_target);rejected_target=NULL;
    if(id)dispose_observation(id);common_codec_native_launch_free(&payload);
}
static void gui_startup_releases_execution(void)
{
    VDM_NATIVE payload={0};unsigned id=0;
    HANDLE cleanup=NULL;
    LONG direct_before=completed_direct_count,cleanup_before=completed_cleanup_count;
    /* An accidental text bind would reject this startup. This fixture tests
     * execution ownership, not subsystem discovery (the actual GUI integration
     * probe separately exercises the GUI image through the real broker). */
    if(!make_target_packet(L"--held-target",NULL,&payload)) {
        id=submit_kind(NULL,&payload,SENDER_ACCESS,0,1,TRUE);
        if(id) {
            startup_observation *result=collect(id);
            CHECK(result && !result->status && result->target && result->receipt);
            CHECK(result->target && WaitForSingleObject(result->target,0)==WAIT_TIMEOUT);
            CHECK(completed_direct_count==direct_before && completed_cleanup_count==cleanup_before);
        }
    }

    if(id && observations[id].target) {
        CHECK(WaitForSingleObject(observations[id].target,0)==WAIT_TIMEOUT);
        cleanup=OpenProcess(PROCESS_TERMINATE|SYNCHRONIZE,FALSE,GetProcessId(observations[id].target));
        CHECK(cleanup!=NULL);
        if(cleanup){CHECK(TerminateProcess(cleanup,0));CHECK(WaitForSingleObject(cleanup,5000)==WAIT_OBJECT_0);CloseHandle(cleanup);}
    }
    if(id)dispose_observation(id);common_codec_native_launch_free(&payload);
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
        if(_wfopen_s(&log_file,argv[2],L"wx"))return 2;
        invalid_arguments_do_not_allocate();
        fprintf(log_file,"INVALID-ARGUMENT-HEAP checks=%ld failures=%ld\n",checks,failures);
        fclose(log_file);return failures ? 1 : 0;
    }
    if(argc!=2 || _wfopen_s(&log_file,argv[1],L"wx"))return 2;
    invalid_arguments_do_not_allocate();launch_packet_boundaries();target_case(TRUE,0,0);
    {HANDLE input=NULL,output=NULL;CHECK(CreatePipe(&input,&output,NULL,0));
        if(input)CloseHandle(input);if(output)CloseHandle(output);}
    /* Control the OS's first failed CreateProcess initialization separately.
     * Its measured handle growth occurs without any project launch/execution
     * code. The unchanged aggregate assertion below still covers all repeated
     * production requests, including real GUI creation failures. */
    raw_failed_create_control();
    /* Windows retains DBWinMutex on first debug output. Include that
     * process-wide handle in the baseline before any failed GUI launches. */
    OutputDebugStringA("NTVWM lifetime fixture starting\n");
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&baseline));
    character_start_gate(FALSE);character_start_gate(TRUE);
    malformed_commands();concurrent_io_cancellation();target_case(TRUE,0,0);
    gui_startup_releases_execution();
    {unsigned attempt;for(attempt=0;attempt<8;++attempt)gui_startup_failure_cleans_request();}
    no_launch_failure(FALSE);no_launch_failure(TRUE);broker_completion_failure_stops_reentry();
    rejected_startup_retires_child();adjacent_completions();
    target_case(FALSE,0,0);target_case(FALSE,ERROR_WRITE_FAULT,0);
    target_case(FALSE,ERROR_BROKEN_PIPE,0);target_case(FALSE,0,RPC_S_SERVER_UNAVAILABLE);
    resume_barrier(0,0,0);resume_barrier(0,ERROR_ACCESS_DENIED,0);
    resume_barrier(0,0,ERROR_PIPE_NOT_CONNECTED);resume_barrier(ERROR_BUSY,0,0);
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&current) && current==baseline);
    fprintf(log_file,"NTVWM-REQUEST-LIFETIME checks=%ld failures=%ld completed=%ld cancelled=16 target-survival=yes remaining-handles=%ld\n",
        checks,failures,completed_direct_count+completed_cleanup_count+completed_resume_count,(long)(current-baseline));
    fclose(log_file);return failures ? 1 : 0;
}
