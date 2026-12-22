/* Independent native worker. Launcher registration authorizes the broker
 * connection; no inherited frontend-private pipe or helper role is accepted. */
#define _WIN32_WINNT 0x0A00
#include "common/base_srv/scope.h"
#include "execution.h"
#include "lib-win32/handle/duplicate.h"
#include "console_state.h"
#include "presentation.h"
#include "worker-base/connection.h"
#include "worker-base/input_watch.h"
#include "common/protocol/frontend_protocol.h"
#include "next_command.h"
#include "common/base_srv/base_rpc_client.h"
#include "native_pc_font.h"
#include <stdio.h>

typedef struct native_membership {
    HWND carrier;
    ntvwm_console_guard *guard;
    HANDLE quit,thread,capability,stop_requested,admission_ready,shutdown,console_close,io_release,server;
    HANDLE pipe,frontend,ready;
    HANDLE route_changed;
    worker_base_input_watch *input_watch;
    ntvwm_presentation *presentation;
    CRITICAL_SECTION *lock;
    console_text_style font;
    DWORD users,admissions;
    BOOL presenting;
    volatile LONG carrier_closing;
    volatile LONG exit_requested;
} native_membership;
/* Called with the execution/I/O lock held, after final paint/input return.
 * Dispose only local transport state; the broker retains logical association. */
static DWORD membership_release_io(native_membership *state)
{
    DWORD error;
    ntvwm_presentation_close(state->presentation);state->presentation=NULL;
    error=worker_base_io_close(&state->pipe,&state->frontend,&state->ready);
    state->presenting=FALSE;
    ResetEvent(state->admission_ready);
    return error;
}
static DWORD begin_io(void *context,HANDLE stop)
{
    native_membership *state=context;
    DWORD error=ERROR_SUCCESS,wait;
    EnterCriticalSection(state->lock);
    ++state->admissions;
    if(!SetEvent(state->route_changed)) {
        error=GetLastError();--state->admissions;
        LeaveCriticalSection(state->lock);return error;
    }
    for(;;) {
        /* A Console target must not run before its frontend can receive output
         * and provide input. Broker delivery alone is not an I/O handoff. */
        HANDLE waits[4];
        if(WaitForSingleObject(stop,0)!=WAIT_TIMEOUT ||
            WaitForSingleObject(state->stop_requested,0)!=WAIT_TIMEOUT) {
            error=ERROR_OPERATION_ABORTED;break;
        }
        /* Successful admission keeps the lock through CreateProcess, not
         * through the target lifetime or response I/O. */
        if(state->presentation && state->presenting) {
            ++state->users;--state->admissions;
            error=worker_base_input_watch_bind(state->input_watch,state->ready);
            if(!error && !SetEvent(state->route_changed))error=GetLastError();
            if(error){--state->users;LeaveCriticalSection(state->lock);return error;}
            return ERROR_SUCCESS;
        }
        waits[0]=stop;waits[1]=state->stop_requested;
        waits[2]=state->thread;waits[3]=state->admission_ready;
        LeaveCriticalSection(state->lock);
        wait=WaitForMultipleObjects(4,waits,FALSE,INFINITE);
        EnterCriticalSection(state->lock);
        if(wait==WAIT_OBJECT_0 || wait==WAIT_OBJECT_0+1)
            {error=ERROR_OPERATION_ABORTED;break;}
        if(wait==WAIT_OBJECT_0+2) {
            if(!GetExitCodeThread(state->thread,&error))error=GetLastError();
            if(!error)error=ERROR_OPERATION_ABORTED;
            break;
        }
        if(wait==WAIT_FAILED){error=GetLastError();break;}
    }
    --state->admissions;
    LeaveCriticalSection(state->lock);
    ntvwm_trace_error("begin-io",0,error);
    return error;
}
static void release_launch(void *context)
{
    native_membership *state=context;
    LeaveCriticalSection(state->lock);
}
static DWORD end_io(void *context,DWORD request)
{
    native_membership *state=context;DWORD error,decision=WORKER_IO_KEEP;
    EnterCriticalSection(state->lock);
    /* Report the exact direct completion. Neither local admissions nor
     * physical Console membership decides whether this channel closes. */
    error=OpenNtBaseClientWorkerIoCheckpoint(WORKER_IO_CHECKPOINT_COMPLETE,request,&decision);
    if(!error && decision==WORKER_IO_RELEASE && state->presenting) {
        error=worker_base_input_watch_bind(state->input_watch,NULL);
        if(!error)error=ntvwm_presentation_end(state->presentation,&state->font);
    } else if(!error && state->presenting)
        error=ntvwm_presentation_flush(state->presentation,&state->font);
    ntvwm_trace_error("carrier-final-hide",0,ntvwm_console_hide(state->carrier));
    if(!error && decision==WORKER_IO_RELEASE && state->presenting)
        error=membership_release_io(state);
    if(state->users)--state->users;
    ntvwm_trace_error("end-io",0,error);
    LeaveCriticalSection(state->lock);return error;
}
static DWORD resume_io(void *context)
{
    native_membership *state=context;
    /* begin_io's temporary admission is not a new target. The authenticated
     * resume keeps the parent presenting instead of releasing it again. */
    EnterCriticalSection(state->lock);
    if(state->users)--state->users;
    LeaveCriticalSection(state->lock);
    return ERROR_SUCCESS;
}
static DWORD take_presentation(native_membership *state)
{
    DWORD generation=0,error;
    if(state->presentation)return ERROR_SUCCESS;
    error=worker_base_io_open(&state->pipe,&state->frontend,&state->ready,&generation);
    if(error)return error;
    error=ntvwm_presentation_open(state->pipe,state->frontend,state->quit,generation,&state->presentation);
    if(error)return error;
    /* Transport attachment is not ownership. The service-authorized begin
     * below is the first ownership-sensitive operation; probing an inactive
     * route and calling a rejection success only hid broken handoff order. */
    return ERROR_SUCCESS;
}
static DWORD WINAPI ntvwm_release_console_carrier(void *context)
{
    native_membership *state=context;
    ntvwm_console_guard_stop(state->guard);state->guard=NULL;
    return ntvwm_console_close();
}
static void terminate_carrier(native_membership *state,DWORD status)
{
    DWORD error=ntvwm_release_console_carrier(state);
    TerminateProcess(GetCurrentProcess(),error ? error : status);
}
static void service_lost(void *context)
{
    native_membership *state=context;
    /* Claim before waking the launch owner. Wait for suspended creation or
     * rollback to finish before sending CTRL_CLOSE to the carrier. */
    if(!InterlockedCompareExchange(&state->carrier_closing,1,0)) {
        if(state->quit)SetEvent(state->quit);
        EnterCriticalSection(state->lock);
        terminate_carrier(state,ERROR_INVALID_HANDLE);
    }
    WaitForSingleObject(GetCurrentProcess(),INFINITE);
}
static void close_if_service_lost(native_membership *state)
{
    /* A transport error alone is not proof of service death. The client
     * verifies the authenticated process and latches the disconnected status. */
    if(OpenNtBaseClientFailure(0)==ERROR_INVALID_HANDLE)service_lost(state);
}
static void close_if_requested(native_membership *state)
{
    if((!state->console_close || WaitForSingleObject(state->console_close,0)!=WAIT_OBJECT_0) &&
       (!state->shutdown || WaitForSingleObject(state->shutdown,0)!=WAIT_OBJECT_0))return;
    EnterCriticalSection(state->lock);
    if(!InterlockedCompareExchange(&state->carrier_closing,1,0))
        terminate_carrier(state,ERROR_CANCELLED);
    LeaveCriticalSection(state->lock);
}
static void request_fault_exit(native_membership *state,DWORD error)
{
    HANDLE waits[3];DWORD status,wait;
    close_if_service_lost(state);
    ntvwm_trace_error("worker-fault",0,error);
    /* Local cancellation stops new I/O admission, never grants teardown.
     * All reporting threads join the existing service instruction. */
    if(state->stop_requested)SetEvent(state->stop_requested);
    if(!InterlockedCompareExchange(&state->exit_requested,1,0)) {
        status=OpenNtBaseClientRequestParticipantExit();
        ntvwm_trace_error("worker-exit-request",0,status);
        close_if_service_lost(state);
    }
    {
        waits[0]=state->server;waits[1]=state->console_close;waits[2]=state->shutdown;
        wait=WaitForMultipleObjects(3,waits,FALSE,INFINITE);
        if(wait==WAIT_OBJECT_0)service_lost(state);
        else if(wait==WAIT_OBJECT_0+1 || wait==WAIT_OBJECT_0+2)close_if_requested(state);
        else ntvwm_trace_error("worker-exit-wait",0,
            wait==WAIT_FAILED ? GetLastError() : ERROR_INVALID_STATE);
    }
    /* Another terminal owner may already be cleaning up. A failed request or
     * local wait never authorizes this thread to tear down the carrier. The
     * independent service-loss watcher and accepted close remain active. */
    WaitForSingleObject(GetCurrentProcess(),INFINITE);
}
static void input_failure(void *context,DWORD error)
{
    native_membership *state=context;
    close_if_service_lost(state);
    close_if_requested(state);
    if(WaitForSingleObject(state->quit,0)!=WAIT_TIMEOUT)return;
    request_fault_exit(state,error);
}
static DWORD consume_input(void *context)
{
    native_membership *state=context;DWORD error=ERROR_SUCCESS,accepted=0;
    EnterCriticalSection(state->lock);
    /* Only presentation_loop consumes the auto-reset release event. Until
     * it takes this lock and ends presentation, reads belong to this route
     * and final input return includes any keys still pending. */
    if(state->users && state->presenting &&
        WaitForSingleObject(state->quit,0)==WAIT_TIMEOUT) {
        error=ntvwm_presentation_input(state->presentation,GetStdHandle(STD_INPUT_HANDLE),&accepted);
        if(!error)error=compat_input_readiness_ack(worker_base_input_watch_readiness(state->input_watch));
    } else error=worker_base_input_watch_bind(state->input_watch,NULL);
    LeaveCriticalSection(state->lock);return error;
}
static DWORD presentation_loop(void *context)
{
    native_membership *state=context;DWORD error=0;
    HANDLE waits[6]={state->console_close,state->shutdown,state->stop_requested,state->quit,state->io_release,state->route_changed};
    DWORD wait,timeout;
    for(;;) {
        EnterCriticalSection(state->lock);
        timeout=state->presenting && state->users ? 20 : INFINITE;
        LeaveCriticalSection(state->lock);
        wait=WaitForMultipleObjects(6,waits,FALSE,timeout);
        if(wait==WAIT_OBJECT_0+3)break;
        EnterCriticalSection(state->lock);
        if(wait==WAIT_OBJECT_0 || wait==WAIT_OBJECT_0+1 || wait==WAIT_OBJECT_0+2) {
            LeaveCriticalSection(state->lock);
            if(wait==WAIT_OBJECT_0+2)request_fault_exit(state,ERROR_OPERATION_ABORTED);
            else close_if_requested(state);
            return error ? error : ERROR_CANCELLED;
        }
        if(wait==WAIT_OBJECT_0+4) {
            error=worker_base_input_watch_bind(state->input_watch,NULL);
            if(!error && state->presenting)error=ntvwm_presentation_end(state->presentation,&state->font);
            if(!error && state->presentation)error=membership_release_io(state);
            LeaveCriticalSection(state->lock);
            if(error)return error;
            continue;
        }
        if(wait!=WAIT_TIMEOUT && wait!=WAIT_OBJECT_0+5) {
            error=wait==WAIT_FAILED ? GetLastError() : ERROR_INVALID_STATE;
            LeaveCriticalSection(state->lock);return error;
        }
        if(wait==WAIT_OBJECT_0+5 && state->admissions) {
            error=take_presentation(state);
            if(!error && !state->presenting) {
                HANDLE output=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,
                    FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
                error=output==INVALID_HANDLE_VALUE ? GetLastError() : ntvwm_presentation_begin(state->presentation,output);
                if(output!=INVALID_HANDLE_VALUE)CloseHandle(output);
                if(!error) {
                    state->presenting=TRUE;
                    if(!SetEvent(state->admission_ready))error=GetLastError();
                }
            }
        }
        /* Only hidden Console output lacks a change notification. Input and
         * launch admission above never depend on this acquisition timeout. */
        if(wait==WAIT_TIMEOUT && state->presenting && state->users)
            error=ntvwm_presentation_capture(state->presentation,&state->font);
        if(error==ERROR_RETRY)error=0;
        /* Unexpected transport failure is not permission to rediscover or
         * reconnect a frontend. Expected broker release was handled above. */
        LeaveCriticalSection(state->lock);
        if(error)return error;
    }
    return 0;
}
static DWORD WINAPI presentation_pump(void *context)
{
    native_membership *state=context;
    DWORD error=presentation_loop(context);
    close_if_service_lost(state);
    ntvwm_trace_error("pump",0,error);
    close_if_requested(state);
    if(!error || WaitForSingleObject(state->quit,0)!=WAIT_TIMEOUT)return error;
    request_fault_exit(state,error);
    return error;
}
static void membership_close(native_membership *state)
{
    CRITICAL_SECTION *lock=state->lock;
    OpenNtBaseClientStopBrokerWatch();
    if(state->quit && !SetEvent(state->quit))RaiseFailFastException(NULL,NULL,0);
    if(state->thread) {
        if(WaitForSingleObject(state->thread,INFINITE)!=WAIT_OBJECT_0)
            RaiseFailFastException(NULL,NULL,0); /* Membership state is still borrowed. */
        CloseHandle(state->thread);
    }
    worker_base_input_watch_destroy(state->input_watch);
    ntvwm_console_guard_stop(state->guard);state->guard=NULL;
    ntvwm_presentation_close(state->presentation);
    if(state->pipe)CloseHandle(state->pipe);
    if(state->frontend)CloseHandle(state->frontend);
    if(state->ready)CloseHandle(state->ready);
    if(state->quit)CloseHandle(state->quit);
    if(state->capability)CloseHandle(state->capability);
    if(state->stop_requested)CloseHandle(state->stop_requested);
    if(state->admission_ready)CloseHandle(state->admission_ready);
    /* Lifecycle handles are borrowed from the connection until disconnect. */
    if(state->io_release)CloseHandle(state->io_release);
    if(state->route_changed)CloseHandle(state->route_changed);
    ZeroMemory(state,sizeof(*state));
    state->lock=lock;
}
static DWORD membership_initialize(native_membership *state)
{
    DWORD error;
    {
        unsigned bank,glyph;
        /* Match original startup 80x25 VGA; later handoffs supply the actual
         * DOS font banks. This bitmap font is not the hidden Console font. */
        state->font.font_height=16;
        for(bank=0;bank<2;++bank)for(glyph=0;glyph<256;++glyph)
            memcpy(state->font.fonts[bank][glyph],frontend_native_vga_font[glyph],16);
    }
    state->quit=CreateEventW(NULL,TRUE,FALSE,NULL);
    state->stop_requested=CreateEventW(NULL,TRUE,FALSE,NULL);
    state->admission_ready=CreateEventW(NULL,TRUE,FALSE,NULL);
    state->route_changed=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(!state->quit || !state->stop_requested || !state->admission_ready || !state->route_changed)error=GetLastError();
    else error=ERROR_SUCCESS;
    if(!error)error=OpenNtBaseClientOpenNativeBackend(&state->io_release);
    if(!error) {
        state->input_watch=worker_base_input_watch_create(state->console_close,state->shutdown,NULL,state->quit,
            consume_input,NULL,NULL,NULL,input_failure,state);
        if(!state->input_watch)error=GetLastError();
    }
    if(!error) {
        state->thread=CreateThread(NULL,0,presentation_pump,state,0,NULL);
        if(!state->thread)error=GetLastError();
    }
    /* The caller retains partial state until service disposition. In
     * particular, do not discard its close events or join a reporting thread
     * before that thread can receive the instruction it is awaiting. */
    return error;
}

static DWORD membership_bind(native_membership *state,HANDLE frontend,ntvwm_executions *requests)
{
    win32_handle_compare_fn compare=win32_handle_compare_provider();
    DWORD error;
    if(state->capability && (!compare || !compare(state->capability,frontend))) {
        if(!ntvwm_executions_idle(requests))return ERROR_BUSY;
        return compare ? ERROR_PIPE_NOT_CONNECTED : ERROR_CALL_NOT_IMPLEMENTED;
    }
    if(!compare)return ERROR_CALL_NOT_IMPLEMENTED;
    if(state->capability) {
        if(WaitForSingleObject(state->thread,0)==WAIT_TIMEOUT)return ERROR_SUCCESS;
        return GetExitCodeThread(state->thread,&error) ? (error ? error : ERROR_OPERATION_ABORTED) : GetLastError();
    }
    if(!DuplicateHandle(GetCurrentProcess(),frontend,GetCurrentProcess(),
        &state->capability,SYNCHRONIZE,FALSE,0))return GetLastError();
    error=OpenNtBaseClientRegisterNativeBackend(frontend);
    if(error){CloseHandle(state->capability);state->capability=NULL;}
    return error;
}

static BOOL WINAPI control_event(DWORD event)
{ return event==CTRL_C_EVENT || event==CTRL_BREAK_EVENT; }

static void broker_completion_fault(void *context,DWORD error)
{
    request_fault_exit(context,error);
}

/* GetNext may reenter a busy text carrier. Only the one-shot GUI launcher
 * drains after its first dispatch. Ownership transfers on thread creation. */
static DWORD dispatch(ntvwm_executions *requests,native_membership *carrier)
{
    ntvwm_next_command cmd;
    DWORD error=ntvwm_get_next_command(&cmd);
    if(error)return error;
    DWORD binding=cmd.frontend && carrier ? membership_bind(carrier,cmd.frontend,requests) :
        !cmd.frontend && cmd.request ? ERROR_SUCCESS : ERROR_INVALID_DATA;
    error=!carrier && binding ? binding : ntvwm_execution_start(requests,&cmd,binding);
    if(error) {
        DWORD completion=OpenNtBaseClientNativeStartupResult(cmd.caller_generation,cmd.request,error,NULL,NULL);
        if(!completion || !carrier)completion=ntvwm_complete_next_command(cmd.request,0);
        if(completion && carrier)ntvwm_executions_note_broker_failure(requests,completion);
        ntvwm_dispose_next_command(&cmd);
    }
    if(!carrier)return error ? error : ntvwm_executions_wait_idle(requests);
    if(binding!=ERROR_PIPE_NOT_CONNECTED && binding!=ERROR_ACCESS_DENIED)return ERROR_SUCCESS;
    DWORD drained=ntvwm_executions_wait_idle(requests);
    return drained ? drained : binding;
}

static DWORD serve_text(native_membership *m)
{
    ntvwm_executions *requests=NULL;
    ntvwm_execution_io io={m,begin_io,end_io,release_launch,resume_io};
    CRITICAL_SECTION lock;
    InitializeCriticalSection(&lock);
    m->lock=&lock;
    DWORD error=ntvwm_console_initialize();
    if(!error) {
        m->carrier=GetConsoleWindow();
        ntvwm_trace_error("carrier-start",0,ntvwm_console_guard_start(m->carrier,&m->guard));
        error=membership_initialize(m);
    }
    if(!error)error=ntvwm_executions_open(&requests);
    if(!error)error=OpenNtBaseClientWatchBroker(service_lost,m);
    if(!error) {
        ntvwm_executions_bind_io(requests,&io);
        ntvwm_executions_bind_fault(requests,broker_completion_fault,m);
        if(!SetConsoleCtrlHandler(control_event,TRUE))error=GetLastError();
    }
    while(!error)error=dispatch(requests,m);
    close_if_service_lost(m);
    close_if_requested(m);
    request_fault_exit(m,error);
    if(m->quit)SetEvent(m->quit);
    ntvwm_executions_close(requests);
    membership_close(m);
    DeleteCriticalSection(&lock);
    return error;
}

int wmain(int argc,WCHAR **argv)
{
    native_membership m={0};
    HANDLE wow=NULL;
    if(argc==3 && broker_parse_id(argv[1],wcslen(argv[1]),&broker_run16_id)){++argv;--argc;}
    if(argc!=2)return ERROR_INVALID_PARAMETER;
    BOOL text=!wcscmp(argv[1],L"--cui-worker");
    if(!text && wcscmp(argv[1],L"--gui-launcher"))return ERROR_INVALID_PARAMETER;
    DWORD error=OpenNtBaseClientConnectCurrent();
    if(!error)error=OpenNtBaseClientWorkerControls(&m.server,&m.shutdown,&m.console_close,&wow);
    if(!error && text)error=serve_text(&m);
    else if(!error) {
        ntvwm_executions *requests=NULL;
        error=ntvwm_executions_open(&requests);
        if(!error)error=dispatch(requests,NULL);
        ntvwm_executions_close(requests);
    }
    error=OpenNtBaseClientFailure(error);
    OpenNtBaseClientDisconnectCurrent();
    return (int)error;
}
