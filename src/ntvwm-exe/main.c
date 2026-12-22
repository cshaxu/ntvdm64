#define _WIN32_WINNT 0x0A00
#include "execution.h"
#include "presentation.h"
#include "console_state.h"
#include "common/base_srv/scope.h"
#include "common/base_srv/base_rpc_client.h"
#include "common/protocol/frontend_protocol.h"
#include "lib-win32/handle/duplicate.h"
#include "worker-base/connection.h"
#include "worker-base/input_watch.h"
#include "native_pc_font.h"

typedef struct native_membership {
    CRITICAL_SECTION *lock;
    HWND carrier;
    ntvwm_console_guard *guard;
    HANDLE server,shutdown,console_close;
    HANDLE pipe,frontend,ready,io_release,capability;
    HANDLE quit,stop_requested,route_changed,admission_ready,thread;
    ntvwm_presentation *presentation;
    worker_base_input_watch *input_watch;
    console_text_style font;
    unsigned users,pending;
    BOOL presenting;
    volatile LONG closing,requested;
} native_membership;

static DWORD membership_release_io(Carrier *s)
{
    ResetEvent(s->admission_ready);
    s->presenting=FALSE;
    ntvwm_presentation_close(s->presentation);
    s->presentation=NULL;
    return worker_base_io_close(&s->pipe,&s->frontend,&s->ready);
}

/* Both a direct completion and an ordered handoff use the same drain.
 * Request zero here denotes the pump's release, never a task completion. */
DWORD end_io(Carrier *s,DWORD request)
{
    DWORD action=WORKER_IO_RELEASE;
    EnterCriticalSection(s->lock);
    DWORD status=request ? OpenNtBaseClientWorkerIoCheckpoint(
        WORKER_IO_CHECKPOINT_COMPLETE,request,&action) : 0;
    BOOL release=action==WORKER_IO_RELEASE;
    if(!status && release)status=worker_base_input_watch_bind(s->input_watch,NULL);
    if(!status && s->presenting)
        status=release ? ntvwm_presentation_end(s->presentation,&s->font)
                       : ntvwm_presentation_flush(s->presentation,&s->font);
    if(request){
        ntvwm_trace_error("hide",request,ntvwm_console_hide(s->carrier));
        --s->users;
    }
    if(!status && release && s->presentation)status=membership_release_io(s);
    LeaveCriticalSection(s->lock);
    return status;
}

static DWORD consume_input(void *context)
{
    Carrier *s=context;
    DWORD accepted,status;
    EnterCriticalSection(s->lock);
    if(s->presenting && s->users && WaitForSingleObject(s->quit,0)==WAIT_TIMEOUT){
        status=ntvwm_presentation_input(s->presentation,GetStdHandle(STD_INPUT_HANDLE),&accepted);
        if(!status)status=compat_input_readiness_ack(worker_base_input_watch_readiness(s->input_watch));
    }else status=worker_base_input_watch_bind(s->input_watch,NULL);
    LeaveCriticalSection(s->lock);
    return status;
}

static DWORD ntvwm_release_console_carrier(Carrier *s)
{
    ntvwm_console_guard_stop(s->guard);
    s->guard=NULL;
    return ntvwm_console_close();
}

static void retire(Carrier *s,DWORD reason)
{
    if(!InterlockedExchange(&s->closing,1)){
        if(s->quit)SetEvent(s->quit);
        EnterCriticalSection(s->lock);
        DWORD error=ntvwm_release_console_carrier(s);
        TerminateProcess(GetCurrentProcess(),error ? error : reason);
    }
    WaitForSingleObject(GetCurrentProcess(),INFINITE);
}

static void service_lost(void *context){retire(context,ERROR_INVALID_HANDLE);}

static void close_if_requested(Carrier *s)
{
    if(WaitForSingleObject(s->console_close,0)==WAIT_OBJECT_0 ||
       WaitForSingleObject(s->shutdown,0)==WAIT_OBJECT_0)retire(s,ERROR_CANCELLED);
}

static void request_fault_exit(void *context,DWORD error)
{
    Carrier *s=context;
    if(OpenNtBaseClientFailure(0)==ERROR_INVALID_HANDLE)service_lost(s);
    close_if_requested(s);
    ntvwm_trace_error("worker",0,error);
    if(s->stop_requested)SetEvent(s->stop_requested);
    if(!InterlockedExchange(&s->requested,1)){
        DWORD status=OpenNtBaseClientRequestParticipantExit();
        ntvwm_trace_error("exit request",0,status);
        if(OpenNtBaseClientFailure(0)==ERROR_INVALID_HANDLE)service_lost(s);
    }
    HANDLE signals[]={s->server,s->console_close,s->shutdown};
    DWORD result=WaitForMultipleObjects(3,signals,FALSE,INFINITE);
    if(result==WAIT_OBJECT_0)service_lost(s);
    if(result==WAIT_OBJECT_0+1 || result==WAIT_OBJECT_0+2)retire(s,ERROR_CANCELLED);
    WaitForSingleObject(GetCurrentProcess(),INFINITE);
}

void worker_fault(Carrier *s,DWORD error){request_fault_exit(s,error);}

static DWORD activate(Carrier *s)
{
    DWORD generation,status=worker_base_io_open(&s->pipe,&s->frontend,&s->ready,&generation);
    if(status)return status;
    status=ntvwm_presentation_open(s->pipe,s->frontend,s->quit,generation,&s->presentation);
    if(status)return status;
    HANDLE out=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    if(out==INVALID_HANDLE_VALUE)return GetLastError();
    status=ntvwm_presentation_begin(s->presentation,out);
    CloseHandle(out);
    if(status)return status;
    s->presenting=TRUE;
    return SetEvent(s->admission_ready) ? 0 : GetLastError();
}

/* The pump alone consumes the auto-reset release. Input has its own wait. */
static DWORD presentation_loop(Carrier *state)
{
    HANDLE waits[6]={state->console_close,state->shutdown,state->stop_requested,state->quit,state->io_release,state->route_changed};
    for(;;){
        EnterCriticalSection(state->lock);
        DWORD timeout=state->presenting && state->users ? 20 : INFINITE;
        LeaveCriticalSection(state->lock);
        DWORD wait=WaitForMultipleObjects(6,waits,FALSE,timeout);
        if(wait==WAIT_OBJECT_0 || wait==WAIT_OBJECT_0+1 || wait==WAIT_OBJECT_0+2){
            if(wait==WAIT_OBJECT_0+2)return ERROR_OPERATION_ABORTED;
            else close_if_requested(state);
        }
        if(wait==WAIT_OBJECT_0+3)return 0;
        if(wait==WAIT_FAILED)return GetLastError();
        DWORD error=0;
        if(wait==WAIT_OBJECT_0+4)error=end_io(state,0);
        else{
            EnterCriticalSection(state->lock);
            if(wait==WAIT_OBJECT_0+5 && state->pending && !state->presenting)
                error=activate(state);
            if(wait==WAIT_TIMEOUT && state->presenting && state->users)
                error=ntvwm_presentation_capture(state->presentation,&state->font);
            LeaveCriticalSection(state->lock);
            if(wait==WAIT_TIMEOUT && error==ERROR_RETRY)continue;
        }
        if(error)return error;
    }
}

static DWORD WINAPI presentation_pump(void *context)
{
    DWORD status=presentation_loop(context);
    if(status)request_fault_exit(context,status);
    return status;
}

/* Keep launch and rollback indivisible with respect to Console shutdown. */
static DWORD admit(Carrier *s,HANDLE stop,BOOL resume)
{
    HANDLE waits[]={stop,s->stop_requested,s->quit,s->thread,s->admission_ready};
    EnterCriticalSection(s->lock);
    ++s->pending;
    DWORD status=0;
    while(!status){
        if(!SetEvent(s->route_changed)){status=GetLastError();break;}
        LeaveCriticalSection(s->lock);
        DWORD wait=WaitForMultipleObjects(5,waits,FALSE,INFINITE);
        EnterCriticalSection(s->lock);
        if(wait!=WAIT_OBJECT_0+4 || s->closing || s->requested)
            status=wait==WAIT_FAILED ? GetLastError() : ERROR_OPERATION_ABORTED;
        else if(s->presenting){
            status=worker_base_input_watch_bind(s->input_watch,s->ready);
            if(!status && !resume){
                ++s->users;
                SetEvent(s->route_changed);
            }
            break;
        }
    }
    --s->pending;
    if(status || resume)LeaveCriticalSection(s->lock);
    return status;
}
DWORD begin_io(Carrier *s,HANDLE stop){return admit(s,stop,FALSE);}
DWORD resume_io(Carrier *s,HANDLE stop){return admit(s,stop,TRUE);}
void release_launch(Carrier *s){LeaveCriticalSection(s->lock);}

static void membership_close(Carrier *s)
{
    OpenNtBaseClientStopBrokerWatch();
    if(s->quit && !SetEvent(s->quit))RaiseFailFastException(NULL,NULL,0);
    if(s->thread && WaitForSingleObject(s->thread,INFINITE)!=WAIT_OBJECT_0)
        RaiseFailFastException(NULL,NULL,0);
    worker_base_input_watch_destroy(s->input_watch);
    ntvwm_console_guard_stop(s->guard);
    ntvwm_presentation_close(s->presentation);
    HANDLE owned[]={s->thread,s->quit,s->stop_requested,s->route_changed,s->admission_ready,
        s->pipe,s->frontend,s->ready,s->io_release,s->capability};
    for(unsigned i=0;i<ARRAYSIZE(owned);i++)if(owned[i])CloseHandle(owned[i]);
    s->thread=s->quit=s->stop_requested=NULL;
    s->guard=NULL;
}

static DWORD membership_initialize(Carrier *state)
{
    state->font.font_height=16;
    for(unsigned b=0;b<2;b++)for(unsigned i=0;i<256;i++)
        memcpy(state->font.fonts[b][i],frontend_native_vga_font[i],16);
    HANDLE *events[]={&state->quit,&state->stop_requested,&state->admission_ready,&state->route_changed};
    for(unsigned i=0;i<ARRAYSIZE(events);i++){
        *events[i]=CreateEventW(NULL,i!=3,FALSE,NULL);
        if(!*events[i])return GetLastError();
    }
    DWORD status=OpenNtBaseClientOpenNativeBackend(&state->io_release);
    if(status)return status;
    state->input_watch=worker_base_input_watch_create(state->console_close,state->shutdown,NULL,
        state->quit,consume_input,NULL,NULL,NULL,request_fault_exit,state);
    if(!state->input_watch)return GetLastError();
    state->thread=CreateThread(NULL,0,presentation_pump,state,0,NULL);
    return state->thread ? 0 : GetLastError();
}

static DWORD bind_route(Carrier *s,HANDLE frontend,HANDLE idle)
{
    if(!frontend)return ERROR_INVALID_DATA;
    win32_handle_compare_fn compare=win32_handle_compare_provider();
    if(!compare)return ERROR_CALL_NOT_IMPLEMENTED;
    if(s->capability){
        if(compare(s->capability,frontend))return 0;
        return WaitForSingleObject(idle,0)==WAIT_TIMEOUT ? ERROR_BUSY : ERROR_PIPE_NOT_CONNECTED;
    }
    HANDLE pin;
    if(!DuplicateHandle(GetCurrentProcess(),frontend,GetCurrentProcess(),&pin,SYNCHRONIZE,FALSE,0))
        return GetLastError();
    DWORD status=OpenNtBaseClientRegisterNativeBackend(frontend);
    if(status)CloseHandle(pin);
    else s->capability=pin;
    return status;
}

static DWORD dispatch(Carrier *s,ntvwm_executions *jobs)
{
    ntvwm_next_command command;
    DWORD error=ntvwm_get_next_command(&command);
    if(error)return error;
    DWORD binding=bind_route(s,command.frontend,jobs->idle);
    error=ntvwm_execution_start(jobs,&command,binding);
    if(error){
        DWORD id=command.request;
        DWORD reply=OpenNtBaseClientNativeStartupResult(command.caller_generation,id,error,NULL,NULL);
        ntvwm_dispose_next_command(&command);
        if(reply)return reply;
        error=ntvwm_complete_next_command(id,0);
        if(error)return error;
    }
    if(binding!=ERROR_PIPE_NOT_CONNECTED && binding!=ERROR_ACCESS_DENIED)return 0;
    DWORD drained=ntvwm_executions_wait_idle(jobs);
    return drained ? drained : binding;
}

static BOOL WINAPI handle_control(DWORD kind)
{
    return kind==CTRL_C_EVENT || kind==CTRL_BREAK_EVENT;
}

static void serve_text(Carrier *s)
{
    CRITICAL_SECTION route;
    ntvwm_executions jobs;
    InitializeCriticalSection(&route);
    s->lock=&route;
    DWORD error=ntvwm_console_initialize();
    if(!error)error=ntvwm_executions_open(&jobs,s);
    if(!error){
        s->carrier=GetConsoleWindow();
        ntvwm_trace_error("guard",0,ntvwm_console_guard_start(s->carrier,&s->guard));
        error=membership_initialize(s);
        if(error){
            membership_close(s);
            ntvwm_executions_close(&jobs);
        }else{
            error=OpenNtBaseClientWatchBroker(service_lost,s);
            if(!error && !SetConsoleCtrlHandler(handle_control,TRUE))error=GetLastError();
            while(!error)error=dispatch(s,&jobs);
        }
    }
    request_fault_exit(s,error);
}

int wmain(int argc,WCHAR **argv)
{
    Carrier worker={0};
    HANDLE wow;
    if(argc==3 && broker_parse_id(argv[1],wcslen(argv[1]),&broker_run16_id)){--argc;++argv;}
    if(argc!=2)return ERROR_INVALID_PARAMETER;
    BOOL gui=!wcscmp(argv[1],L"--gui-launcher");
    if(!gui && wcscmp(argv[1],L"--cui-worker"))return ERROR_INVALID_PARAMETER;
    DWORD error=OpenNtBaseClientConnectCurrent();
    if(!error)error=OpenNtBaseClientWorkerControls(&worker.server,&worker.shutdown,&worker.console_close,&wow);
    if(!error){
        if(gui){
            ntvwm_next_command cmd;
            error=ntvwm_get_next_command(&cmd);
            if(!error)error=launch_gui(&cmd);
        }else serve_text(&worker);
    }
    error=OpenNtBaseClientFailure(error);
    OpenNtBaseClientDisconnectCurrent();
    return (int)error;
}
