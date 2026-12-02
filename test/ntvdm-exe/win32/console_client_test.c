/* Native transport/ownership fixture, not DOS acceptance. Run with the private
 * desktop observer's normal Console: CREATE_NO_WINDOW rejects buffer shrink
 * even through the native API. Only broker delivery and session binding are
 * stubbed; both I/O implementations and Console operations are real. */
#include "common/base_srv/base_rpc_client.h"
#include "ntvdm-exe/win32/console_client.h"
#include "compat/include/console_activation.h"
#include "compat/include/console_endpoint.h"
#include "compat/include/command_process.h"
#include "compat/include/wow_startup_report.h"
#include "ntvdm-exe/win32/worker_lifecycle.h"
#include "compat/include/mvdm_softpc_event_thread.h"
#include "compat/include/mvdm_softpc_worker_exit.h"
#include "compat/include/mvdm_vm_continuation_store.h"
#include "compat/include/console_text.h"
#include "compat/include/mvdm_softpc_mouse_bridge.h"
/* This transport fixture does not execute the guest ICA/IRQ provider. */
void host_ica_lock(void) {}
void host_ica_unlock(void) {}
void DoMouseInterrupt(void) {}
#include "ntcon-exe/console_frontend.h"
#include "compat/include/console_transport.h"
#include "common/protocol/frontend_protocol.h"
static BOOL native_write_cells(HANDLE output,const CHAR_INFO *buffer,COORD size,
    COORD origin,PSMALL_RECT region) { return WriteConsoleOutputW(output,buffer,size,origin,region); }
static BOOL native_read_cells(HANDLE output,PCHAR_INFO buffer,COORD size,
    COORD origin,PSMALL_RECT region) { return ReadConsoleOutputW(output,buffer,size,origin,region); }
static BOOL native_set_size(HANDLE output,COORD size) { return SetConsoleScreenBufferSize(output,size); }
static BOOL native_write(HANDLE output,const char *text,DWORD *written)
{ return WriteConsoleA(output,text,1,written,NULL); }
static BOOL native_get_mode(HANDLE handle,DWORD *mode) { return GetConsoleMode(handle,mode); }
static BOOL native_set_mode(HANDLE handle,DWORD mode) { return SetConsoleMode(handle,mode); }
static BOOL native_cursor(HANDLE handle,PCONSOLE_CURSOR_INFO info) { return GetConsoleCursorInfo(handle,info); }
static BOOL native_peek(HANDLE handle,INPUT_RECORD *record,DWORD *read)
{ return PeekConsoleInputW(handle,record,1,read); }
static BOOL native_read_input(HANDLE handle,INPUT_RECORD *record,DWORD *read)
{ return ReadConsoleInputW(handle,record,1,read); }
static UINT native_input_cp(void) { return GetConsoleCP(); }
static UINT native_output_cp(void) { return GetConsoleOutputCP(); }
static DWORD native_title(char *buffer,DWORD size) { return GetConsoleTitleA(buffer,size); }
static BOOL native_set_title(const char *title) { return SetConsoleTitleA(title); }
static BOOL native_pointer(POINT *point) { return GetCursorPos(point); }
static BOOL native_clip(RECT *rect) { return GetClipCursor(rect); }
static BOOL native_font(HANDLE h,BOOL maximum,PCONSOLE_FONT_INFO font)
{ return GetCurrentConsoleFont(h,maximum,font); }
static COORD native_font_size(HANDLE h,DWORD index) { return GetConsoleFontSize(h,index); }
static BOOL native_display(DWORD *mode) { return GetConsoleDisplayMode(mode); }
static BOOL native_set_display(HANDLE h,DWORD flags,COORD *size)
{ return SetConsoleDisplayMode(h,flags,size); }
#include "compat/include/conapi.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL %d error=%lu\n",__LINE__,GetLastError()); ExitProcess(1); } } while (0)
static session owner;
static HANDLE command_entered, command_release;

static DWORD activation_caller,activation_seen;
static int activation_failure=-1;
static DWORD (*activation_provider)(void *,compat_console_activation_operation);
static DWORD checked_activation(void *context,compat_console_activation_operation operation)
{
    CHECK(GetCurrentThreadId()==activation_caller);
    activation_seen|=1u<<operation;
    if((int)operation==activation_failure) {
        activation_failure=-1;
        return ERROR_WRITE_FAULT;
    }
    return activation_provider(context,operation);
}
static __declspec(thread) DWORD command_caller;
void ntvdm_command_start_original(void *target, compat_command_child_request *request)
{
    CHECK(command_caller == GetCurrentThreadId());
    request->error = (target == &owner && request->host == &owner.host_context) ?
        ERROR_SUCCESS : ERROR_INVALID_STATE;
    if (command_entered && request->flags == CREATE_SUSPENDED) {
        CHECK(SetEvent(command_entered));
        CHECK(WaitForSingleObject(command_release, 5000) == WAIT_OBJECT_0);
    }
    request->created = !request->error;
}
static DWORD WINAPI synchronous_command(void *request)
{
    command_caller = GetCurrentThreadId();
    return compat_command_start_child(request);
}
static __declspec(thread) session *bound;
static HANDLE delivery,peer,stop,readiness,frontend_process,video_wait;
static HANDLE server_thread;
static void create_transport(void);
static HANDLE broker_shutdown,broker_console_close,broker_wow_task_close;
static HANDLE broker_lifetime;
static BOOL lifecycle_wow;
static LONG vm_frontend_closes;
static mvdm_vm_rundown rundown;
static DWORD cleanup_thread;
static volatile LONG rundown_closed;
void mvdm_vm_ingress_reset(void)
{ CHECK(cleanup_thread == GetCurrentThreadId()); }
DWORD mvdm_vm_rundown_close(mvdm_vm_rundown *value, BOOL active)
{
    CHECK(value == &rundown && active && cleanup_thread == GetCurrentThreadId());
    InterlockedIncrement(&rundown_closed);
    return ERROR_SUCCESS;
}
DWORD mvdm_standalone_worker_close_frontends(void)
{
    if (mvdm_softpc_exit_rundown)
        CHECK(cleanup_thread == GetCurrentThreadId() && rundown_closed);
    InterlockedIncrement(&vm_frontend_closes);
    return ERROR_SUCCESS;
}
DWORD worker_base_take_wow_task_close(uint64_t *identity)
{ (void)identity;return ERROR_NOT_FOUND; }
DWORD worker_base_fail_wow_task_close(uint64_t identity)
{ (void)identity;return ERROR_NOT_FOUND; }
HANDLE hWOWDll;
static HANDLE console_intent, console_reply;
static volatile LONG console_requests;
DWORD worker_base_request_console_exit(void)
{
    CHECK(InterlockedIncrement(&console_requests)==1);
    CHECK(SetEvent(console_intent));
    CHECK(WaitForSingleObject(console_reply,5000)==WAIT_OBJECT_0);
    return ERROR_NOT_READY;
}
DWORD worker_base_io_release_event(HANDLE *event)
{
    *event=CreateEventW(NULL,TRUE,FALSE,NULL);
    return *event ? ERROR_SUCCESS : GetLastError();
}
static DWORD startup_caller;
static volatile LONG starts, binds;
DWORD WINAPI OpenNtBaseClientWowStarted(ULONG request)
{
    CHECK(startup_caller && startup_caller == GetCurrentThreadId());
    CHECK(request == 0x4321 && !binds);
    return InterlockedIncrement(&starts) == 1 ? ERROR_RETRY : ERROR_SUCCESS;
}

DWORD WINAPI OpenNtBaseClientBindWowTask(ULONG request, USHORT task, uint64_t *ticket)
{
    CHECK(startup_caller == GetCurrentThreadId());
    CHECK(request == 0x4321 && task == 0x1234 && starts == 2);
    *ticket = 1;
    InterlockedIncrement(&binds);
    return ERROR_SUCCESS;
}

DWORD OpenNtBaseClientFailure(DWORD error)
{ return broker_lifetime && WaitForSingleObject(broker_lifetime,0)==WAIT_OBJECT_0 ? ERROR_INVALID_HANDLE : error; }
DWORD worker_base_controls(HANDLE *process,HANDLE *shutdown,HANDLE *console_close,HANDLE *wow_task_close)
{
    if(!broker_lifetime)broker_lifetime=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!broker_shutdown)broker_shutdown=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(lifecycle_wow && !broker_wow_task_close)broker_wow_task_close=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!lifecycle_wow && !broker_console_close)broker_console_close=CreateEventW(NULL,TRUE,FALSE,NULL);
    *process=broker_lifetime;*shutdown=broker_shutdown;*console_close=broker_console_close;*wow_task_close=broker_wow_task_close;
    return broker_lifetime && broker_shutdown && (lifecycle_wow ? broker_wow_task_close : broker_console_close) ? ERROR_SUCCESS : GetLastError();
}
static HANDLE fault_reported;
static volatile LONG fault_reports;
DWORD worker_base_request_exit(void)
{
    InterlockedIncrement(&fault_reports);
    CHECK(SetEvent(fault_reported));
    return ERROR_SUCCESS; /* Acceptance deliberately withholds an exit order. */
}
static frontend_console frontend;
static BOOL dos_active;
static DWORD bind_error;
static DWORD prepare_error,prepare_calls;
static BOOL text_required;
static BOOL require_text(void *context) { (void)context;return text_required; }
static DWORD bind_dos(void *context,BOOL active)
{
    (void)context;if(bind_error)return bind_error;
    dos_active=active;return ERROR_SUCCESS;
}
static DWORD prepare_text(void *context,COORD size)
{
    static SMALL_RECT logical;
    CONSOLE_SCREEN_BUFFER_INFO info;
    (void)context;
    CHECK(dos_active);
    ++prepare_calls;
    if(prepare_error)return prepare_error;
    if(!frontend.logical_window) {
        if(!GetConsoleScreenBufferInfo(frontend.output,&info))return GetLastError();
        logical=info.srWindow;frontend.logical_window=&logical;
    }
    return frontend_console_prepare_text(frontend.output,frontend.logical_window,size);
}
static BOOL hang_close;
static DWORD execution_error;
UINT VdmExitCode;
static void (*loss_callback)(void *);
static void *loss_context;
static BOOL expect_loss;
DWORD worker_base_watch_service(void (*lost)(void *),void *context)
{ CHECK(lost && !loss_callback);loss_callback=lost;loss_context=context;return ERROR_SUCCESS; }
void worker_base_unwatch_service(void)
{ loss_callback=NULL;loss_context=NULL; }
int session_thread_bind(session *instance) { bound=instance;return 1; }
int session_thread_unbind(session *instance) { CHECK(bound==instance);bound=NULL;return 1; }
BOOL CntrlHandler(ULONG type)
{
    CHECK(type==CTRL_CLOSE_EVENT && bound==&owner);
    cleanup_thread=GetCurrentThreadId();
    ntvdm_worker_lifecycle_authorize_exit();
    CHECK(vm_frontend_closes);
    puts("PASS authenticated root death dispatches original-shape close callback");
    fflush(stdout);
    if (hang_close) Sleep(INFINITE);
    ExitProcess(73); /* Test substitute for original VDM close, not guest proof. */
}
void TerminateVDM(void)
{
    CHECK(bound==&owner);
    ntvdm_worker_lifecycle_authorize_exit();
    CHECK(vm_frontend_closes);
    if(expect_loss){CHECK(VdmExitCode==ERROR_INVALID_HANDLE);puts("PASS service loss reaches original worker cleanup entry with disconnected-port result");fflush(stdout);}
    ExitProcess(74); /* Separate worker-close source entry. */
}
DWORD worker_base_console_close_event(HANDLE *event)
{
    if(!broker_console_close)broker_console_close=CreateEventW(NULL,TRUE,FALSE,NULL);
    return broker_console_close && DuplicateHandle(GetCurrentProcess(),broker_console_close,
        GetCurrentProcess(),event,SYNCHRONIZE,FALSE,0) ? ERROR_SUCCESS : GetLastError();
}
void OpenNtBaseClientSetCommandBinding(opennt_base_console_activate ready,
    struct compat_console_activation *context)
{ (void)ready;(void)context; }
DWORD OpenNtBaseClientWorkerFrontendCapability(HANDLE *capability)
{
    /* Broker identity is exercised in the service/RPC tests, not this I/O fixture. */
    *capability=CreateEventW(NULL,TRUE,FALSE,NULL);
    return *capability ? ERROR_SUCCESS : GetLastError();
}
DWORD worker_base_shutdown_event(HANDLE *shutdown)
{
    CHECK(shutdown!=NULL);
    if(!broker_shutdown)broker_shutdown=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!broker_shutdown)return GetLastError();
    /* Mock only the authenticated broker instruction; production workers no
     * longer treat root process death itself as a lifecycle decision. */
    return DuplicateHandle(GetCurrentProcess(),broker_shutdown,GetCurrentProcess(),
        shutdown,SYNCHRONIZE,FALSE,0) ? ERROR_SUCCESS : GetLastError();
}
DWORD OpenNtBaseClientAcquireConsoleContext(HANDLE root_capability,HANDLE *capability)
{
    CHECK(root_capability!=NULL);
    *capability=NULL;
    if (execution_error) return execution_error;
    *capability=CreateEventW(NULL,TRUE,FALSE,NULL);
    return *capability ? ERROR_SUCCESS : GetLastError();
}

session *__cdecl session_thread_current(void) { return bound; }
compat_host_context *__cdecl compat_host_context_current(void)
{ return bound ? &bound->host_context : NULL; }
DWORD OpenNtBaseClientWaitFrontend(HANDLE *pipe,HANDLE *process,DWORD *generation,HANDLE *ready)
{
    if(readiness)CloseHandle(readiness);
    readiness=CreateEventW(NULL,TRUE,FALSE,NULL);
    CHECK(readiness);
    CHECK(DuplicateHandle(GetCurrentProcess(),readiness,GetCurrentProcess(),ready,
        SYNCHRONIZE,FALSE,0));
    *pipe=delivery;delivery=NULL;*generation=17;
    CHECK(DuplicateHandle(GetCurrentProcess(),frontend_process,GetCurrentProcess(),process,
        SYNCHRONIZE,FALSE,0));
    return ERROR_SUCCESS;
}
DWORD worker_base_io_open(HANDLE *pipe,HANDLE *process,HANDLE *ready,DWORD *generation)
{
    DWORD error=bind_dos(NULL,TRUE);
    if(error)return error;
    if(!delivery)create_transport();
    return OpenNtBaseClientWaitFrontend(pipe,process,generation,ready);
}
DWORD worker_base_io_checkpoint(DWORD reason,DWORD request,DWORD *decision)
{
    CHECK(reason==WORKER_IO_CHECKPOINT_PAUSE && !request && decision);
    *decision=WORKER_IO_RELEASE;return ERROR_SUCCESS;
}
DWORD worker_base_io_close(HANDLE *pipe,HANDLE *process,HANDLE *ready)
{
    DWORD error=bind_dos(NULL,FALSE);
    if(error)return error;
    CHECK(*pipe && *process && *ready);
    CloseHandle(*pipe);CloseHandle(*process);CloseHandle(*ready);
    *pipe=*process=*ready=NULL;
    CHECK(WaitForSingleObject(server_thread,5000)==WAIT_OBJECT_0);
    CloseHandle(server_thread);server_thread=NULL;
    return ERROR_SUCCESS;
}
static BOOL transfer(BOOL write,void *buffer,DWORD size)
{
    BYTE *cursor=buffer;
    while (size) {
        DWORD done=0;
        BOOL ok=write ? WriteFile(peer,cursor,size,&done,NULL) : ReadFile(peer,cursor,size,&done,NULL);
        if (!ok || !done || done>size) return FALSE;
        cursor+=done;size-=done;
    }
    return TRUE;
}
static DWORD WINAPI serve(void *unused)
{
    console_io_request request={0};
    console_io_reply reply;
    BYTE reply_data[CONSOLE_IO_TILE_BYTES];
    (void)unused;
    while (transfer(FALSE,&request,CONSOLE_IO_REQUEST_HEADER_BYTES)) {
        BOOL video_part,video_final=FALSE;
        if(request.data) { HeapFree(GetProcessHeap(),0,(void *)request.data);request.data=NULL; }
        if (WaitForSingleObject(stop,0)==WAIT_OBJECT_0) break;
        CHECK(request.bytes<=CONSOLE_IO_MAX_DATA_BYTES);
        if(request.bytes) { request.data=HeapAlloc(GetProcessHeap(),0,request.bytes);CHECK(request.data); }
        CHECK(!request.bytes || transfer(FALSE,(void *)console_io_request_payload(&request),request.bytes));
        video_part=request.operation==CONSOLE_IO_VIDEO_DATA;
        if(video_part && frontend.video.pending && request.state.mode==frontend.video.pending_serial &&
            request.state.count==frontend.video.received && request.bytes==
                frontend.video.pending_description.bytes-frontend.video.received)
            video_final=TRUE;
        reply.data=reply_data;
        CHECK(!frontend_console_dispatch(&frontend,&request,&reply));
        if(video_part && !video_final) {
            CHECK(reply.result);continue;
        }
        CHECK(transfer(TRUE,&reply,CONSOLE_IO_REPLY_HEADER_BYTES));
        CHECK(!reply.bytes || transfer(TRUE,reply.data,reply.bytes));
        if(request.operation==CONSOLE_IO_VIDEO_DATA || request.operation==CONSOLE_IO_VIDEO_TEXT)
            SetEvent(video_wait);
    }
    if(request.data)HeapFree(GetProcessHeap(),0,(void *)request.data);
    CloseHandle(peer);return 0;
}
static BOOL wait_video_serial(DWORD serial)
{
    DWORD status;
    for(;;) {
        if(frontend.video.published_serial>=serial)return TRUE;
        status=WaitForSingleObject(video_wait,5000);
        if(status!=WAIT_OBJECT_0)return FALSE;
        ResetEvent(video_wait);
    }
}
static void create_transport(void)
{
    WCHAR name[96];
    static DWORD instance;
    swprintf_s(name,ARRAYSIZE(name),L"\\\\.\\pipe\\ntvdm-console-fixture-%lu-%lu",GetCurrentProcessId(),++instance);
    delivery=CreateNamedPipeW(name,PIPE_ACCESS_DUPLEX|FILE_FLAG_OVERLAPPED|FILE_FLAG_FIRST_PIPE_INSTANCE,
        PIPE_TYPE_BYTE|PIPE_WAIT|PIPE_REJECT_REMOTE_CLIENTS,1,32768,32768,0,NULL);
    CHECK(delivery!=INVALID_HANDLE_VALUE);
    peer=CreateFileW(name,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,0,NULL);
    CHECK(peer!=INVALID_HANDLE_VALUE);
    frontend.sequence=0;
    server_thread=CreateThread(NULL,0,serve,NULL,0,NULL);CHECK(server_thread);
}
static int variable_video_case(void)
{
    ntcon_worker_client client={0};
    console_video_description description={0};
    BYTE *pixels;
    DWORD before;
    CHECK(!ntcon_worker_client_init(&client,delivery,frontend_process,stop,17));
    description.width=640;description.height=480;description.stride=640;
    description.depth=8;description.bytes=640u*480u;description.palette[1]=0x123456;
    pixels=HeapAlloc(GetProcessHeap(),0,description.bytes);CHECK(pixels);
    if(pixels) {
        memset(pixels,0x81,description.bytes);before=frontend.sequence;
        CHECK(!ntcon_worker_video(&client,&description,pixels));
        CHECK(frontend.sequence==before+2 && frontend.video.published_serial==1 &&
            frontend.video.pixels && frontend.video.pixels[description.bytes-1]==0x81);
        HeapFree(GetProcessHeap(),0,pixels);
    }
    description.width=1280;description.height=1024;description.stride=1280;
    description.bytes=1280u*1024u;
    pixels=HeapAlloc(GetProcessHeap(),0,description.bytes);CHECK(pixels);
    if(pixels) {
        memset(pixels,0x42,description.bytes);before=frontend.sequence;
        CHECK(!ntcon_worker_video(&client,&description,pixels));
        CHECK(frontend.sequence==before+3 && frontend.video.published_serial==2 &&
            frontend.video.pixels && frontend.video.pixels[description.bytes-1]==0x42);
        HeapFree(GetProcessHeap(),0,pixels);
    }
    ntcon_worker_client_dispose(&client);
    CHECK(SetEvent(stop));CloseHandle(delivery);delivery=NULL;
    CHECK(WaitForSingleObject(server_thread,5000)==WAIT_OBJECT_0);
    CloseHandle(server_thread);server_thread=NULL;
    CloseHandle(frontend_process);frontend_process=NULL;
    frontend_video_dispose(&frontend.video);
    printf("PASS variable records: 307200B uses BEGIN+one payload; 1310720B uses BEGIN+two payload parts and one final reply\n");
    return 0;
}
static DWORD WINAPI request_console_group_exit(void *context)
{
    (void)context;
    return mvdm_softpc_request_console_exit();
}

static DWORD WINAPI natural_wow_exit(void *context)
{
    (void)context;
    return NtvdmAuthorizeExit(131);
}

static DWORD WINAPI natural_exit(void *context)
{
    (void)context;
    ntvdm_worker_lifecycle_authorize_exit();
    ntvdm_worker_lifecycle_authorize_exit(); /* Original terminate -> host close. */
    return ntvdm_worker_lifecycle_exit_result(131);
}
int main(int argc,char **argv)
{
    HANDLE local;
    CONSOLE_SCREEN_BUFFER_INFO info;
    CONSOLE_CURSOR_INFO cursor={20,FALSE},actual;
    COORD p={2,1};
    SMALL_RECT rect={2,1,4,1};
    CHAR_INFO fill;
    DWORD count;
    char cells[4]={0},untouched;
    WORD attributes[3];
    CHAR_INFO grid[12],readback[12];
    COORD grid_size={4,3},grid_origin={1,1};
    SMALL_RECT grid_rect={-1,3,1,4};
    int i;
    HANDLE stable_wait;
    BOOL broken_video=argc==2 && !strcmp(argv[1],"--broken-video");
    BOOL broken_pipe=broken_video || (argc==2 && !strcmp(argv[1],"--broken-pipe"));
    BOOL variable_video=argc==2 && !strcmp(argv[1],"--variable-video");
    if(argc==2 && !strcmp(argv[1],"--input-terminal")) {
        SetLastError(ERROR_PIPE_NOT_CONNECTED);
        CHECK(!ntvdm_worker_lifecycle_input_terminal());
        CHECK(GetLastError()==ERROR_PIPE_NOT_CONNECTED);
        CHECK(!ntvdm_worker_lifecycle_begin(&owner,TRUE));
        SetLastError(ERROR_PIPE_NOT_CONNECTED);
        CHECK(!ntvdm_worker_lifecycle_input_terminal());
        CHECK(GetLastError()==ERROR_PIPE_NOT_CONNECTED);
        CHECK(SetEvent(broker_lifetime));
        SetLastError(ERROR_PIPE_NOT_CONNECTED);
        CHECK(ntvdm_worker_lifecycle_input_terminal());
        CHECK(GetLastError()==ERROR_PIPE_NOT_CONNECTED);
        ntvdm_worker_lifecycle_end();
        CHECK(!ntvdm_worker_lifecycle_input_terminal());
        puts("PASS input failure remains ordinary until authenticated service death");
        return 0;
    }
    if (argc==2 && !strcmp(argv[1],"--console-exit-request")) {
        HANDLE thread;
        DWORD result;
        CHECK(mvdm_softpc_request_console_exit()==ERROR_INVALID_STATE);
        CHECK(!ntvdm_worker_lifecycle_begin(&owner,TRUE));
        CHECK(mvdm_softpc_request_console_exit()==ERROR_INVALID_STATE);
        console_intent=CreateEventW(NULL,TRUE,FALSE,NULL);
        console_reply=CreateEventW(NULL,TRUE,FALSE,NULL);
        CHECK(console_intent && console_reply && !ntvdm_worker_lifecycle_activate());
        thread=CreateThread(NULL,0,request_console_group_exit,NULL,0,NULL);
        CHECK(thread && WaitForSingleObject(console_intent,5000)==WAIT_OBJECT_0);
        CHECK(WaitForSingleObject(thread,0)==WAIT_TIMEOUT);
        CHECK(!ntvdm_worker_lifecycle_input_terminal() && !vm_frontend_closes);
        CHECK(SetEvent(console_reply) && WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
        CHECK(GetExitCodeThread(thread,&result) && result==ERROR_NOT_READY);
        CHECK(mvdm_softpc_request_console_exit()==ERROR_NOT_READY && console_requests==1);
        CloseHandle(thread);
        ntvdm_worker_lifecycle_end();
        CHECK(mvdm_softpc_request_console_exit()==ERROR_INVALID_STATE);
        CloseHandle(console_intent);
        CloseHandle(console_reply);
        puts("PASS Console-group request is synchronous, preserves the broker result and never grants local cleanup");
        return 0;
    }
    hang_close=argc==2 && !strcmp(argv[1],"--close-hang");
    fault_reported=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(fault_reported);
    if (argc == 2 && !strcmp(argv[1], "--command-start-control")) {
        compat_command_child_request first = {0}, second = {0};
        first.host = second.host = &owner.host_context;
        first.flags = CREATE_SUSPENDED;
        HANDLE first_thread;
        DWORD result;
        command_entered = CreateEventW(NULL, FALSE, FALSE, NULL);
        command_release = CreateEventW(NULL, FALSE, FALSE, NULL);
        CHECK(command_entered && command_release);
        CHECK(compat_command_start_child(&first) == ERROR_INVALID_STATE);
        lifecycle_wow = TRUE;
        CHECK(!ntvdm_worker_lifecycle_begin(&owner, FALSE));
        first_thread = CreateThread(NULL, 0, synchronous_command, &first, 0, NULL);
        CHECK(first_thread && WaitForSingleObject(command_entered, 5000) == WAIT_OBJECT_0);
        command_caller = GetCurrentThreadId();
        CHECK(!compat_command_start_child(&second));
        CHECK(second.created && !second.error);
        CHECK(WaitForSingleObject(first_thread, 0) == WAIT_TIMEOUT);
        CHECK(SetEvent(command_release));
        CHECK(WaitForSingleObject(first_thread, 5000) == WAIT_OBJECT_0);
        CHECK(GetExitCodeThread(first_thread, &result) && !result);
        CHECK(first.created && !first.error);
        ntvdm_worker_lifecycle_end();
        CHECK(compat_command_start_child(&second) == ERROR_INVALID_STATE);
        CloseHandle(first_thread);
        CloseHandle(command_release);
        CloseHandle(command_entered);
        CloseHandle(fault_reported);
        puts("PASS synchronous COMMAND callbacks stay on each caller thread; concurrent caller is not serialized; unbind rejects");
        return 0;
    }
    if(argc==2 && !strcmp(argv[1],"--wow-start-control")) {
        CHECK(NtvdmReportWowStartup(0x4321,0,FALSE)==ERROR_INVALID_STATE);
        lifecycle_wow=TRUE;
        CHECK(!ntvdm_worker_lifecycle_begin(&owner,FALSE));
        startup_caller=GetCurrentThreadId();
        CHECK(NtvdmReportWowStartup(0x4321,0,FALSE)==ERROR_RETRY && !binds);
        CHECK(!NtvdmReportWowStartup(0x4321,0,FALSE) && !binds);
        CHECK(!NtvdmReportWowStartup(0x4321,0x1234,TRUE) && binds==1);
        ntvdm_worker_lifecycle_end();
        puts("PASS same-thread WOW callbacks carry start/retry and explicit ticket bind");
        return 0;
    }
    if(argc==2 && (!strcmp(argv[1],"--natural-wow") || !strcmp(argv[1],"--natural-wow-loss"))) {
        BOOL lost=!strcmp(argv[1],"--natural-wow-loss");
        HANDLE thread;
        DWORD result;
        lifecycle_wow=TRUE;
        CHECK(!ntvdm_worker_lifecycle_begin(&owner,FALSE));
        thread=CreateThread(NULL,0,natural_wow_exit,NULL,0,NULL);
        CHECK(thread && WaitForSingleObject(fault_reported,5000)==WAIT_OBJECT_0);
        CHECK(WaitForSingleObject(thread,0)==WAIT_TIMEOUT && !vm_frontend_closes);
        CHECK(SetEvent(lost ? broker_lifetime : broker_shutdown));
        CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
        CHECK(GetExitCodeThread(thread,&result) && result==(lost ? ERROR_INVALID_HANDLE : 131));
        CHECK(fault_reports==1 && !vm_frontend_closes);
        CHECK(!lost || VdmExitCode==ERROR_INVALID_HANDLE);
        CloseHandle(thread);ntvdm_worker_lifecycle_end();
        puts("PASS whole-WOW authorization preserves exit status and uses no character frontend");
        return 0;
    }
    if(argc==2 && !strcmp(argv[1],"--natural-console-ready")) {
        HANDLE thread;
        CHECK(!ntvdm_worker_lifecycle_begin(&owner,TRUE));
        mvdm_softpc_exit_rundown=&rundown;
        CHECK(!ntvdm_worker_lifecycle_activate());
        thread=CreateThread(NULL,0,natural_exit,NULL,0,NULL);
        CHECK(thread && WaitForSingleObject(fault_reported,5000)==WAIT_OBJECT_0);
        CHECK(!vm_frontend_closes && WaitForSingleObject(thread,0)==WAIT_TIMEOUT);
        CHECK(SetEvent(broker_console_close));
        CHECK(WaitForSingleObject(thread,10000)==WAIT_TIMEOUT);
        CHECK(!"Console control did not run original cleanup");
    }
    if(argc==2 && (!strcmp(argv[1],"--natural-exit") || !strcmp(argv[1],"--natural-loss") || !strcmp(argv[1],"--natural-console"))) {
        HANDLE thread;DWORD result;
        BOOL loss=!strcmp(argv[1],"--natural-loss");
        BOOL text=!strcmp(argv[1],"--natural-console");
        lifecycle_wow=!text;
        CHECK(!ntvdm_worker_lifecycle_begin(&owner,text));
        thread=CreateThread(NULL,0,natural_exit,NULL,0,NULL);CHECK(thread);
        CHECK(WaitForSingleObject(fault_reported,5000)==WAIT_OBJECT_0);
        CHECK(fault_reports==1 && WaitForSingleObject(thread,0)==WAIT_TIMEOUT);
        CHECK(vm_frontend_closes==0);
        CHECK(!ntvdm_worker_lifecycle_input_terminal()); /* Request is not permission. */
        CHECK(SetEvent(loss ? broker_lifetime : text ? broker_console_close : broker_shutdown));
        CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
        CHECK(GetExitCodeThread(thread,&result) && result==(loss ? ERROR_INVALID_HANDLE : 131) && fault_reports==1);
        CHECK(!loss || VdmExitCode==ERROR_INVALID_HANDLE);
        CHECK(vm_frontend_closes==3);
        CHECK(ntvdm_worker_lifecycle_input_terminal());
        CloseHandle(thread);ntvdm_worker_lifecycle_end();
        puts("PASS natural pre-cleanup permission waits for instruction/loss; same-thread recursion reports once");
        return 0;
    }
    if(argc==2 && (!strcmp(argv[1],"--lifecycle-console") || !strcmp(argv[1],"--lifecycle-wow") || !strcmp(argv[1],"--lifecycle-loss") || !strcmp(argv[1],"--lifecycle-pending"))) {
        BOOL pending=!strcmp(argv[1],"--lifecycle-pending");
        BOOL text=pending || !strcmp(argv[1],"--lifecycle-console");
        lifecycle_wow=!text;
        CHECK(!ntvdm_worker_lifecycle_begin(&owner,text));
        CHECK(!owner.console_client && !delivery && !frontend_process);
        CHECK(text || !broker_console_close);
        CHECK(!loss_callback); /* No original cleanup receiver before ready. */
        if(pending)CHECK(SetEvent(broker_console_close));
        puts("PASS independent lifecycle reception without character resources");fflush(stdout);
        CHECK(!ntvdm_worker_lifecycle_activate());
        if(!strcmp(argv[1],"--lifecycle-loss")) {
            expect_loss=TRUE;CHECK(loss_callback);loss_callback(loss_context);
            CHECK(!"loss callback returned without cleanup");
        }
        CHECK(SetEvent(text ? broker_console_close : broker_shutdown));
        Sleep(10000);CHECK(!"lifecycle callback did not exit");
    }
    if (argc==2 && !strcmp(argv[1],"--readiness-peer")) { Sleep(INFINITE);return 0; }
    if (broken_pipe) {
        /* Keep the authenticated presenter process alive while its channel
         * closes. Channel loss must not kill this client or its presenter. */
        CHECK(DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),
            &frontend_process,SYNCHRONIZE,FALSE,0));
    } else {
        WCHAR image[MAX_PATH],command[MAX_PATH+40];
        STARTUPINFOW startup={sizeof(startup)};
        PROCESS_INFORMATION process={0};
        CHECK(GetModuleFileNameW(NULL,image,MAX_PATH));
        swprintf_s(command,MAX_PATH+40,L"\"%s\" --readiness-peer",image);
        CHECK(CreateProcessW(NULL,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&startup,&process));
        frontend_process=process.hProcess;CloseHandle(process.hThread);
    }
    local=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
        NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
    frontend.output=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
        NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
    frontend.input=CreateFileW(L"CONIN$",GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
        NULL,OPEN_EXISTING,0,NULL);
    frontend.generation=17;
    frontend.prepare_text=prepare_text;
    CHECK(local!=INVALID_HANDLE_VALUE && frontend.output!=INVALID_HANDLE_VALUE &&
        frontend.input!=INVALID_HANDLE_VALUE);
    CHECK(SetConsoleActiveScreenBuffer(frontend.output));
    stop=CreateEventW(NULL,TRUE,FALSE,NULL);video_wait=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(stop && video_wait);
    create_transport();
    if(variable_video)return variable_video_case();
    CHECK(!ntvdm_worker_lifecycle_begin(&owner,TRUE));
    CHECK(!ntvdm_worker_lifecycle_activate());
    owner.host_context.state=SESSION_STATE_ACTIVE;
    CHECK(!ntvdm_console_client_begin(&owner));bound=&owner;
    {
        mvdm_mouse_bridge *mouse=mvdm_softpc_mouse_current();
        HANDLE input_ready=GetConsoleInputWaitHandle();
        const mvdm_mouse_services *services=mouse ? mouse->services : NULL;
        CHECK(services && services->lock==host_ica_lock &&
            services->unlock==host_ica_unlock && services->interrupt==DoMouseInterrupt);
        CHECK(mouse && dos_active && mouse->input_ready==input_ready && input_ready);
        mouse->submitted=mouse->active=TRUE;
        mouse->queue.count=1;
        bind_error=ERROR_BUSY;
        CHECK(!ntvdm_console_set_active(FALSE) && GetLastError()==ERROR_BUSY);
        CHECK(dos_active && mouse->submitted && mouse->active && mouse->queue.count==1);
        bind_error=ERROR_SUCCESS;
        CHECK(ntvdm_console_set_active(FALSE) && !dos_active);
        CHECK(!mouse->submitted && !mouse->active && !mouse->queue.count && mouse->input_ready==input_ready);
        CHECK(mouse->services==services);
        {
            console_text_style style={0};
            console_video_description description={0};
            DWORD serial=frontend.video.serial;
            style.font_height=16;
            description.kind=CONSOLE_VIDEO_TEXT_CONFIGURATION;
            description.bytes=sizeof(style);
            CHECK(!ntvdm_console_publish_video(&description,&style,sizeof(style)) &&
                GetLastError()==ERROR_NOT_READY);
            CHECK(!ntvdm_console_publish_video(NULL,NULL,0) &&
                GetLastError()==ERROR_NOT_READY);
            CHECK(!ntvdm_console_publish_video(&description,NULL,0) &&
                GetLastError()==ERROR_INVALID_PARAMETER);
            {
                LONG values[4]={0};
                CHECK(!ntvdm_console_window_query(CONSOLE_WINDOW_TEXT_FRAME_REQUIRED,values) &&
                    GetLastError()==ERROR_NOT_READY);
            }
            CHECK(frontend.video.serial==serial && !dos_active);
        }
        CHECK(ntvdm_console_set_active(TRUE) && dos_active && !mouse->submitted);
        CHECK(ntvdm_console_set_active(FALSE) && !dos_active);
        prepare_error=ERROR_NOT_ENOUGH_MEMORY;
        CHECK(!ntvdm_console_set_active(TRUE) && GetLastError()==prepare_error && !dos_active);
        prepare_error=ERROR_SUCCESS;
        CHECK(ntvdm_console_set_active(TRUE) && dos_active && prepare_calls>=4);
        puts("PASS acquisition selects current VGA geometry at worker boundary; conversion failure releases owner before guest resume");
        {
            compat_console_activation *activation=owner.host_context.console_endpoint->activation;
            unsigned operation;
            activation_provider=activation->invoke;activation_caller=GetCurrentThreadId();
            activation_seen=0;activation->invoke=checked_activation;
            for(operation=0;operation<=CONSOLE_ACTIVATION_UNBIND_INPUT;++operation) {
                BOOL activate=operation==CONSOLE_ACTIVATION_OPEN || operation==CONSOLE_ACTIVATION_BIND_INPUT;
                if(operation==CONSOLE_ACTIVATION_OPEN)CHECK(ntvdm_console_set_active(FALSE));
                activation_failure=(int)operation;
                CHECK(!ntvdm_console_set_active(activate) && GetLastError()==ERROR_WRITE_FAULT);
                CHECK(activation_failure==-1);
                CHECK(dos_active==(operation!=CONSOLE_ACTIVATION_OPEN && operation!=CONSOLE_ACTIVATION_UNBIND_INPUT));
                CHECK(ntvdm_console_set_active(TRUE) && dos_active);
            }
            CHECK(activation_seen==31);
            activation->invoke=activation_provider;
            puts("PASS five synchronous activation providers on caller thread; each error propagated, close ownership retained and retry succeeds");
        }
    }
    {
        HANDLE input=CreateFileA("CONIN$",GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
        HANDLE output=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL),alias=NULL;
        HANDLE unrelated=CreateEventW(NULL,TRUE,FALSE,NULL);
        CONSOLE_SCREEN_BUFFER_INFO info;
        DWORD mode,expected;
        CHECK(input!=INVALID_HANDLE_VALUE && output!=INVALID_HANDLE_VALUE && unrelated);
        CHECK(ntvdm_console_handle_kind(input)==1 && ntvdm_console_handle_kind(output)==2);
        CHECK(!ntvdm_console_handle_kind(unrelated) && GetFileType(input)==FILE_TYPE_CHAR);
        CHECK(!native_get_mode(input,&mode)); /* Event identity, not a local Console. */
        CHECK(native_get_mode(frontend.input,&expected) && GetConsoleMode(input,&mode) && mode==expected);
        CHECK(GetConsoleScreenBufferInfo(output,&info));
        CHECK(!GetConsoleScreenBufferInfo(input,&info));
        CHECK(DuplicateHandle(GetCurrentProcess(),output,GetCurrentProcess(),&alias,0,FALSE,DUPLICATE_SAME_ACCESS));
        CHECK(CloseHandle(output) && ntvdm_console_handle_kind(alias)==2);
        CHECK(GetConsoleMode(alias,&mode));
        CHECK(!GetConsoleMode(unrelated,&mode));
        CHECK(CloseHandle(alias) && CloseHandle(input) && CloseHandle(unrelated));
        puts("PASS local Console identities, direction, duplicate/close and unrelated-handle rejection");
    }
    {
        HANDLE root_capability=NULL,execution=NULL;
        DWORD handle_flags,before,after;
        CHECK(ntvdm_console_inherit_launch_capabilities(&owner,&root_capability,&execution));
        CHECK(root_capability && execution);
        CHECK(GetHandleInformation(root_capability,&handle_flags) && (handle_flags&HANDLE_FLAG_INHERIT));
        CHECK(GetHandleInformation(execution,&handle_flags) && (handle_flags&HANDLE_FLAG_INHERIT));
        CHECK(WaitForSingleObject(execution,0)==WAIT_TIMEOUT);
        CHECK(!SetEvent(execution) && GetLastError()==ERROR_ACCESS_DENIED);
        CloseHandle(root_capability);CloseHandle(execution);
        CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
        execution_error=ERROR_PIPE_NOT_CONNECTED;
        CHECK(!ntvdm_console_inherit_launch_capabilities(&owner,&root_capability,&execution));
        CHECK(GetLastError()==execution_error && !root_capability && !execution);
        execution_error=0;
        CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && before==after);
        puts("PASS worker exports separate inheritable wait-only capabilities; failed export rolls back");
    }
    {
        typedef BOOL (WINAPI *query_layout)(LPSTR);
        query_layout query=(query_layout)GetProcAddress(GetModuleHandleW(L"kernel32.dll"),
            "GetConsoleKeyboardLayoutNameA");
        char expected[KL_NAMELENGTH]={0},layout[KL_NAMELENGTH+1];
        DWORD sequence=frontend.sequence,error;
        BOOL result;
        CHECK(query!=NULL);
        memset(layout,0x55,sizeof(layout));
        SetLastError(0);result=query(expected);error=GetLastError();
        CHECK(GetConsoleKeyboardLayoutNameA(layout)==result && frontend.sequence==sequence+1);
        if (result) CHECK(!memcmp(layout,expected,KL_NAMELENGTH));
        else CHECK(GetLastError()==error && layout[0]==0x55);
        CHECK(layout[KL_NAMELENGTH]==0x55);
        sequence=frontend.sequence;
        CHECK(!GetConsoleKeyboardLayoutNameA(NULL) && GetLastError()==ERROR_INVALID_PARAMETER &&
            frontend.sequence==sequence);
    }
    {
        POINT expected={123,456},actual={123,456};
        RECT expected_clip={1,2,3,4},actual_clip={1,2,3,4};
        DWORD sequence=frontend.sequence,error;
        BOOL result;
        SetLastError(0);result=native_pointer(&expected);error=GetLastError();
        SetLastError(0);CHECK(GetCursorPos(&actual)==result && frontend.sequence==sequence+1);
        if (!result) CHECK(GetLastError()==error && actual.x==123 && actual.y==456);
        /* A moving desktop pointer need not have identical samples. The
         * private-desktop failure must leave the caller's output untouched. */
        sequence=frontend.sequence;
        SetLastError(0);result=native_clip(&expected_clip);error=GetLastError();
        SetLastError(0);CHECK(GetClipCursor(&actual_clip)==result && frontend.sequence==sequence+1);
        if (result) CHECK(!memcmp(&expected_clip,&actual_clip,sizeof(actual_clip)));
        else CHECK(GetLastError()==error && actual_clip.left==1 && actual_clip.bottom==4);
        sequence=frontend.sequence;
        CHECK(!GetCursorPos(NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
        CHECK(!GetClipCursor(NULL) && GetLastError()==ERROR_INVALID_PARAMETER && frontend.sequence==sequence);
        bound=NULL;
        CHECK(GetCursorPos(&actual)==native_pointer(&expected) && frontend.sequence==sequence);
        bound=&owner;
    }
    {
        char saved[1024]={0},actual_title[32],expected_title[32];
        const char *titles[]={"TITLE-TRANSPORT","","AB","\x82-title"};
        DWORD capacities[]={0,1,4,32},t,c,native_count,native_error,sequence;
        native_title(saved,sizeof(saved));
        for (t=0;t<sizeof(titles)/sizeof(titles[0]);++t) {
            sequence=frontend.sequence;
            /* A successful original SetConsoleTitleA is followed by the
             * supplemental worker title publication for Window mode. */
            CHECK(SetConsoleTitleA(titles[t]) && frontend.sequence==sequence+2);
            for (c=0;c<4;++c) {
                memset(expected_title,0x7e,sizeof(expected_title));
                memset(actual_title,0x7e,sizeof(actual_title));
                SetLastError(0);
                native_count=native_title(expected_title,capacities[c]);native_error=GetLastError();
                sequence=frontend.sequence;SetLastError(0);
                CHECK(GetConsoleTitleA(actual_title,capacities[c])==native_count);
                CHECK(GetLastError()==native_error && frontend.sequence==sequence+1);
                CHECK(!memcmp(actual_title,expected_title,sizeof(actual_title)));
            }
        }
        sequence=frontend.sequence;
        CHECK(!SetConsoleTitleA(NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
        CHECK(!GetConsoleTitleA(actual_title,CONSOLE_IO_TILE_BYTES+1) &&
            GetLastError()==ERROR_INVALID_PARAMETER && frontend.sequence==sequence);
        bound=NULL;
        CHECK(SetConsoleTitleA("NATIVE-TITLE"));
        CHECK(GetConsoleTitleA(actual_title,sizeof(actual_title))==12 &&
            !strcmp(actual_title,"NATIVE-TITLE") && frontend.sequence==sequence);
        bound=&owner;CHECK(native_set_title(saved));
    }
    {
        HWND window=GetConsoleWindow();
        RECT client_rect,after;
        POINT point={40000,-40000},expected=point;
        LONG values[4]={0};
        DWORD sequence=frontend.sequence;
        DWORD attempts;
        CHECK(window && GetClientRect(window,&client_rect));
        CHECK(ntvdm_console_window_query(CONSOLE_WINDOW_ICONIC,values)==1 &&
            values[0]==IsIconic(window));
        /* A new conhost can resize asynchronously. Compare only a query
         * bracketed by an unchanged native rectangle, never stale startup data. */
        for (attempts=0;attempts<10;++attempts) {
            CHECK(GetClientRect(window,&client_rect));
            CHECK(ntvdm_console_window_query(CONSOLE_WINDOW_CLIENT_RECT,values)==1);
            CHECK(GetClientRect(window,&after));
            if (memcmp(&client_rect,&after,sizeof(client_rect))) continue;
            if (values[0]!=client_rect.left || values[1]!=client_rect.top ||
                values[2]!=client_rect.right || values[3]!=client_rect.bottom)
                fprintf(stderr,"rect native=%ld,%ld,%ld,%ld remote=%ld,%ld,%ld,%ld\n",
                    client_rect.left,client_rect.top,client_rect.right,client_rect.bottom,
                    values[0],values[1],values[2],values[3]);
            CHECK(values[0]==client_rect.left && values[1]==client_rect.top &&
                values[2]==client_rect.right && values[3]==client_rect.bottom);
            break;
        }
        CHECK(attempts<10);
        CHECK(ClientToScreen(window,&expected));
        values[0]=point.x;values[1]=point.y;
        CHECK(ntvdm_console_window_query(CONSOLE_WINDOW_CLIENT_TO_SCREEN,values)==1 &&
            values[0]==expected.x && values[1]==expected.y);
        CHECK(frontend.sequence==sequence+3+attempts);
        CHECK(ntvdm_console_window_query(0xffffffffu,values)==0 &&
            GetLastError()==ERROR_CALL_NOT_IMPLEMENTED);
        CHECK(ntvdm_console_window_query(CONSOLE_WINDOW_ICONIC,values)==1);
        bound=NULL;
        CHECK(ntvdm_console_window_query(CONSOLE_WINDOW_ICONIC,values)==-1);
        CHECK(frontend.sequence==sequence+5+attempts);
        bound=&owner;
    }
    {
        DWORD sequence=frontend.sequence;
        UINT input_cp=native_input_cp(),output_cp=native_output_cp();
        CHECK(input_cp && output_cp);
        CHECK(SetConsoleCP(437) && SetConsoleOutputCP(850));
        CHECK(GetConsoleCP()==437 && frontend.sequence==sequence+1);
        CHECK(GetConsoleOutputCP()==850 && frontend.sequence==sequence+2);
        bound=NULL;
        CHECK(GetConsoleCP()==437 && GetConsoleOutputCP()==850);
        CHECK(frontend.sequence==sequence+2);
        CHECK(SetConsoleCP(input_cp) && SetConsoleOutputCP(output_cp));
        bound=&owner;
    }
    stable_wait=GetConsoleInputWaitHandle();
    {
        CONSOLE_FONT_INFO expected,font;
        COORD size,expected_size;
        DWORD sequence=frontend.sequence,error;
        BOOL maximum;
        for (maximum=FALSE;maximum<=TRUE;++maximum) {
            CHECK(native_font(frontend.output,maximum,&expected));
            CHECK(GetCurrentConsoleFont(local,maximum,&font));
            CHECK(!memcmp(&font,&expected,sizeof(font)));
            expected_size=native_font_size(frontend.output,font.nFont);
            size=GetConsoleFontSize(local,font.nFont);
            CHECK(size.X==expected_size.X && size.Y==expected_size.Y);
        }
        CHECK(frontend.sequence==sequence+4);
        expected_size=native_font_size(frontend.output,0xffffffffu);error=GetLastError();
        size=GetConsoleFontSize(local,0xffffffffu);
        CHECK(size.X==expected_size.X && size.Y==expected_size.Y);
        if (!size.X && !size.Y) CHECK(GetLastError()==error);
        CHECK(frontend.sequence==sequence+5);
        bound=NULL;
        CHECK(native_font(local,FALSE,&expected));
        CHECK(GetCurrentConsoleFont(local,FALSE,&font) && !memcmp(&font,&expected,sizeof(font)));
        expected_size=native_font_size(local,font.nFont);size=GetConsoleFontSize(local,font.nFont);
        CHECK(size.X==expected_size.X && size.Y==expected_size.Y && frontend.sequence==sequence+5);
        bound=&owner;
    }
    {
        DWORD expected=0xdeadbeef,actual_mode=0xdeadbeef,error,sequence=frontend.sequence;
        BOOL native_result,result;
        COORD expected_size={-123,-456},actual_size;
        native_result=native_display(&expected);error=GetLastError();
        result=GetConsoleDisplayMode(&actual_mode);
        CHECK(result==native_result && actual_mode==expected);
        if (!result) CHECK(GetLastError()==error);
        CHECK(frontend.sequence==sequence+1);
        native_result=native_set_display(frontend.output,CONSOLE_WINDOWED_MODE,&expected_size);error=GetLastError();
        actual_size.X=-123;actual_size.Y=-456;
        result=SetConsoleDisplayMode(local,CONSOLE_WINDOWED_MODE,&actual_size);
        CHECK(result==native_result && !memcmp(&actual_size,&expected_size,sizeof(actual_size)));
        if (!result) CHECK(GetLastError()==error);
        CHECK(frontend.sequence==sequence+2);
        {
            HANDLE saved_output=frontend.output;
            frontend.output=INVALID_HANDLE_VALUE;
            expected_size.X=actual_size.X=-123;expected_size.Y=actual_size.Y=-456;
            native_result=native_set_display(frontend.output,CONSOLE_WINDOWED_MODE,&expected_size);error=GetLastError();
            result=SetConsoleDisplayMode(local,CONSOLE_WINDOWED_MODE,&actual_size);
            CHECK(!native_result && !result && GetLastError()==error);
            CHECK(!memcmp(&actual_size,&expected_size,sizeof(actual_size)));
            frontend.output=saved_output;
        }
        CHECK(!GetConsoleDisplayMode(NULL) && GetLastError()==ERROR_INVALID_ACCESS);
        CHECK(!SetConsoleDisplayMode(local,CONSOLE_WINDOWED_MODE,NULL) && GetLastError()==ERROR_INVALID_ACCESS);
        CHECK(frontend.sequence==sequence+3);
        bound=NULL;
        expected=actual_mode=0xdeadbeef;
        native_result=native_display(&expected);error=GetLastError();
        result=GetConsoleDisplayMode(&actual_mode);
        CHECK(result==native_result && actual_mode==expected);
        if (!result) CHECK(GetLastError()==error);
        CHECK(frontend.sequence==sequence+3);
        bound=&owner;
    }
    CHECK(stable_wait && WaitForSingleObject(stable_wait,0)==WAIT_TIMEOUT);
    CHECK(SetEvent(readiness) && WaitForSingleObject(stable_wait,5000)==WAIT_OBJECT_0);
    CHECK(ResetEvent(readiness));
    {
        INPUT_RECORD record;
        DWORD expected_error;
        CHECK(!native_write(frontend.input,"!",&count));expected_error=GetLastError();
        CHECK(!WriteConsoleA(frontend.input,"!",1,&count,NULL) && GetLastError()==expected_error);
        CHECK(!native_cursor(frontend.input,&actual));expected_error=GetLastError();
        CHECK(!GetConsoleCursorInfo(frontend.input,&actual) && GetLastError()==expected_error);
        CHECK(!native_peek(local,&record,&count));expected_error=GetLastError();
        CHECK(!PeekConsoleInputW(local,&record,1,&count) && GetLastError()==expected_error);
        CHECK(!native_read_input(local,&record,&count));expected_error=GetLastError();
        CHECK(!ReadConsoleInputW(local,&record,1,&count) && GetLastError()==expected_error);
    }
    {
        HANDLE null_output=CreateFileW(L"NUL",GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
        DWORD expected_error;
        CHECK(null_output!=INVALID_HANDLE_VALUE && GetFileType(null_output)==FILE_TYPE_CHAR);
        CHECK(!native_write(null_output,"N",&count));expected_error=GetLastError();
        CHECK(!WriteConsoleA(null_output,"N",1,&count,NULL) && GetLastError()==expected_error);
        CloseHandle(null_output);
    }
    {
        INPUT_RECORD injected[4]={0},received[4];
        CHECK(FlushConsoleInputBuffer(frontend.input));
        injected[0].EventType=KEY_EVENT;
        injected[0].Event.KeyEvent.bKeyDown=TRUE;
        injected[0].Event.KeyEvent.wRepeatCount=2;
        injected[0].Event.KeyEvent.wVirtualKeyCode='A';
        injected[0].Event.KeyEvent.wVirtualScanCode=30;
        injected[0].Event.KeyEvent.uChar.UnicodeChar=L'A';
        injected[0].Event.KeyEvent.dwControlKeyState=SHIFT_PRESSED;
        injected[1].EventType=MOUSE_EVENT;
        injected[1].Event.MouseEvent.dwMousePosition.X=10;
        injected[1].Event.MouseEvent.dwMousePosition.Y=5;
        injected[1].Event.MouseEvent.dwButtonState=FROM_LEFT_1ST_BUTTON_PRESSED;
        injected[1].Event.MouseEvent.dwEventFlags=MOUSE_MOVED;
        injected[2]=injected[0];injected[2].Event.KeyEvent.bKeyDown=FALSE;
        injected[3]=injected[1];injected[3].Event.MouseEvent.dwButtonState=0;
        injected[3].Event.MouseEvent.dwEventFlags=0;
        CHECK(WriteConsoleInputW(frontend.input,injected,4,&count) && count==4);
        CHECK(PeekConsoleInputW(frontend.input,received,4,&count) && count==4);
        CHECK(!memcmp(injected,received,sizeof(injected)));
        CHECK(ReadConsoleInputW(frontend.input,received,4,&count) && count==4);
        CHECK(!memcmp(injected,received,sizeof(injected)));
        CHECK(PeekConsoleInputW(frontend.input,received,4,&count) && count==0);
        {
            INPUT_RECORD returned[2],native_record;
            returned[0]=injected[0];returned[0].Event.KeyEvent.uChar.UnicodeChar=L'X';
            returned[1]=injected[2];returned[1].Event.KeyEvent.uChar.UnicodeChar=L'X';
            CHECK(WriteConsoleInputW(frontend.input,injected,4,&count) && count==4);
            CHECK(ntvdm_console_prepend_keys(frontend.input,returned,2,&count) && count==2);
            returned[0].Event.KeyEvent.uChar.UnicodeChar=L'Y';
            CHECK(ntvdm_console_prepend_keys(frontend.input,returned,1,&count) && count==1);
            CHECK(native_read_input(frontend.input,&native_record,&count) && count==1 &&
                !memcmp(&native_record,&returned[0],sizeof(native_record)));
            returned[0].Event.KeyEvent.uChar.UnicodeChar=L'X';
            for (i=0;i<2;++i) {
                CHECK(native_read_input(frontend.input,&native_record,&count) && count==1 &&
                    !memcmp(&native_record,&returned[i],sizeof(native_record)));
            }
            for (i=0;i<4;++i) {
                CHECK(native_read_input(frontend.input,&native_record,&count) && count==1 &&
                    !memcmp(&native_record,&injected[i],sizeof(native_record)));
            }
            CHECK(!ntvdm_console_prepend_keys(frontend.input,&injected[1],1,&count) &&
                GetLastError()==ERROR_INVALID_DATA && count==0);
            CHECK(!ntvdm_console_prepend_keys(frontend.input,returned,CONSOLE_IO_INPUT_CAPACITY+1,&count) &&
                GetLastError()==ERROR_INVALID_PARAMETER && count==0);
            CHECK(native_peek(frontend.input,&native_record,&count) && count==0);
            CHECK(ntvdm_console_prepend_keys(frontend.input,NULL,0,&count) && count==0);
        }
    }
    CHECK(SetConsoleCursorPosition(local,p));
    {
        /* Copied records, not physical focus acceptance: preserve ordering
         * through focus loss, releases, resize/menu and focus restoration. */
        INPUT_RECORD injected[7]={0},received[7]={0};
        DWORD before_sequence=frontend.sequence;
        CHECK(FlushConsoleInputBuffer(frontend.input));
        injected[0].EventType=MOUSE_EVENT;
        injected[0].Event.MouseEvent.dwMousePosition.X=79;
        injected[0].Event.MouseEvent.dwMousePosition.Y=49;
        injected[0].Event.MouseEvent.dwButtonState=FROM_LEFT_1ST_BUTTON_PRESSED;
        injected[0].Event.MouseEvent.dwControlKeyState=LEFT_CTRL_PRESSED;
        injected[1].EventType=FOCUS_EVENT;
        injected[1].Event.FocusEvent.bSetFocus=FALSE;
        injected[2].EventType=KEY_EVENT;
        injected[2].Event.KeyEvent.wRepeatCount=1;
        injected[2].Event.KeyEvent.wVirtualKeyCode=VK_CONTROL;
        injected[2].Event.KeyEvent.wVirtualScanCode=0x1d;
        injected[3]=injected[0];
        injected[3].Event.MouseEvent.dwButtonState=0;
        injected[3].Event.MouseEvent.dwControlKeyState=0;
        injected[4].EventType=WINDOW_BUFFER_SIZE_EVENT;
        injected[4].Event.WindowBufferSizeEvent.dwSize.X=80;
        injected[4].Event.WindowBufferSizeEvent.dwSize.Y=50;
        injected[5].EventType=MENU_EVENT;
        injected[5].Event.MenuEvent.dwCommandId=0x12345678;
        injected[6].EventType=FOCUS_EVENT;
        injected[6].Event.FocusEvent.bSetFocus=TRUE;
        CHECK(WriteConsoleInputW(frontend.input,injected,7,&count) && count==7);
        CHECK(PeekConsoleInputW(frontend.input,received,7,&count) && count==7);
        CHECK(!memcmp(injected,received,sizeof(injected)));
        for (i=0;i<7;++i) {
            CHECK(ReadConsoleInputW(frontend.input,received,1,&count) && count==1);
            CHECK(!memcmp(&injected[i],received,sizeof(INPUT_RECORD)));
        }
        CHECK(PeekConsoleInputW(frontend.input,received,7,&count) && count==0);
        CHECK(frontend.sequence==before_sequence+9);
    }
    CHECK(SetConsoleTextAttribute(local,0x1f));
    CHECK(WriteConsoleA(local,"ABC",3,&count,NULL) && count==3);
    CHECK(ReadConsoleOutputCharacterA(frontend.output,cells,3,p,&count) && !memcmp(cells,"ABC",3));
    CHECK(ReadConsoleOutputCharacterA(local,&untouched,1,p,&count) && untouched==' ');
    CHECK(GetConsoleScreenBufferInfo(local,&info) && info.dwCursorPosition.X==5 &&
        info.dwCursorPosition.Y==1 && info.wAttributes==0x1f);
    CHECK(SetConsoleCursorInfo(local,&cursor));
    CHECK(native_cursor(frontend.output,&actual) && actual.dwSize==20 && !actual.bVisible);
    CHECK(GetConsoleCursorInfo(local,&actual) && actual.dwSize==20 && !actual.bVisible);
    {
        DWORD local_mode,remote_mode,observed,input_mode;
        CHECK(native_get_mode(local,&local_mode) && native_get_mode(frontend.output,&remote_mode));
        CHECK(native_set_mode(local,local_mode ^ ENABLE_WRAP_AT_EOL_OUTPUT));
        CHECK(GetConsoleMode(local,&observed) && observed==remote_mode);
        CHECK(SetConsoleMode(local,remote_mode ^ ENABLE_WRAP_AT_EOL_OUTPUT));
        CHECK(native_get_mode(frontend.output,&observed) && observed==(remote_mode ^ ENABLE_WRAP_AT_EOL_OUTPUT));
        CHECK(native_get_mode(local,&observed) && observed==(local_mode ^ ENABLE_WRAP_AT_EOL_OUTPUT));
        CHECK(native_set_mode(local,local_mode) && SetConsoleMode(local,remote_mode));
        CHECK(native_get_mode(frontend.input,&input_mode));
        CHECK(SetConsoleMode(frontend.input,input_mode ^ ENABLE_MOUSE_INPUT));
        CHECK(GetConsoleMode(frontend.input,&observed) && observed==(input_mode ^ ENABLE_MOUSE_INPUT));
        CHECK(native_get_mode(frontend.input,&observed) && observed==(input_mode ^ ENABLE_MOUSE_INPUT));
        CHECK(SetConsoleMode(frontend.input,input_mode));
    }
    CHECK(FillConsoleOutputCharacterA(local,'#',3,p,&count) && count==3);
    CHECK(FillConsoleOutputAttribute(local,0x2e,3,p,&count) && count==3);
    ZeroMemory(&fill,sizeof(fill));fill.Char.AsciiChar=' ';fill.Attributes=7;
    p.Y=2;
    CHECK(ScrollConsoleScreenBufferA(local,&rect,NULL,p,&fill));
    CHECK(ReadConsoleOutputCharacterA(frontend.output,cells,3,p,&count) && !memcmp(cells,"###",3));
    CHECK(ReadConsoleOutputAttribute(frontend.output,attributes,3,p,&count) &&
        attributes[0]==0x2e && attributes[1]==0x2e && attributes[2]==0x2e);
    for (i=0;i<12;i++) {
        grid[i].Char.UnicodeChar=(WCHAR)(0x2500+i);grid[i].Attributes=(WORD)(0x10+i);
    }
    CHECK(WriteConsoleOutputW(local,grid,grid_size,grid_origin,&grid_rect));
    CHECK(grid_rect.Left==0 && grid_rect.Right==1 && grid_rect.Top==3 && grid_rect.Bottom==4);
    memset(readback,0x55,sizeof(readback));
    grid_rect.Left=-1;
    CHECK(ReadConsoleOutputW(local,readback,grid_size,grid_origin,&grid_rect));
    CHECK(grid_rect.Left==0 && grid_rect.Right==1 && grid_rect.Top==3 && grid_rect.Bottom==4);
    CHECK(readback[5].Char.UnicodeChar==0x5555 && readback[9].Char.UnicodeChar==0x5555);
    CHECK(!memcmp(&readback[6],&grid[6],2*sizeof(CHAR_INFO)) &&
        !memcmp(&readback[10],&grid[10],2*sizeof(CHAR_INFO)));
    grid[0].Char.UnicodeChar='Z';grid[0].Attributes=0x3f;
    grid_size.X=1;grid_size.Y=1;grid_origin.X=0;grid_origin.Y=0;
    grid_rect.Left=0;grid_rect.Right=0;grid_rect.Top=5;grid_rect.Bottom=5;
    CHECK(WriteConsoleOutputA(local,grid,grid_size,grid_origin,&grid_rect));
    CHECK(ReadConsoleOutputA(local,readback,grid_size,grid_origin,&grid_rect));
    CHECK(readback[0].Char.AsciiChar=='Z' && readback[0].Attributes==0x3f);
    {
        CHAR_INFO *large=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,5000*sizeof(CHAR_INFO));
        COORD large_size={5000,1},zero={0,0};
        SMALL_RECT large_rect={0,6,4999,6};
        DWORD sequence=frontend.sequence;
        SMALL_RECT native_rect=large_rect;
        CHECK(large);
        for (i=0;i<5000;i++) { large[i].Char.UnicodeChar='T';large[i].Attributes=0x4e; }
        CHECK(native_write_cells(frontend.output,large,large_size,zero,&native_rect));
        CHECK(WriteConsoleOutputW(local,large,large_size,zero,&large_rect));
        CHECK(frontend.sequence==sequence+2 && large_rect.Left==0 &&
            large_rect.Top==6 && large_rect.Right==info.dwSize.X-1);
        CHECK(!memcmp(&large_rect,&native_rect,sizeof(native_rect)));
        memset(large,0x55,5000*sizeof(CHAR_INFO));large_rect.Right=4999;
        CHECK(ReadConsoleOutputW(local,large,large_size,zero,&large_rect));
        CHECK(large[0].Char.UnicodeChar=='T' && large[large_rect.Right].Attributes==0x4e &&
            large[large_rect.Right+1].Char.UnicodeChar==0x5555);
        large_rect.Left=4096;large_rect.Right=4999;native_rect=large_rect;
        CHECK(!native_read_cells(frontend.output,large,large_size,zero,&native_rect) &&
            GetLastError()==ERROR_INVALID_PARAMETER);
        CHECK(!ReadConsoleOutputW(local,large,large_size,zero,&large_rect) &&
            GetLastError()==ERROR_INVALID_PARAMETER);
        CHECK(!memcmp(&large_rect,&native_rect,sizeof(native_rect)));
        HeapFree(GetProcessHeap(),0,large);
    }
    p.X=-1;
    CHECK(!SetConsoleCursorPosition(local,p) && GetLastError()==ERROR_INVALID_PARAMETER);
    p.X=1;
    CHECK(SetConsoleCursorPosition(local,p)); /* A native error must not poison the channel. */
    {
        CHAR_INFO resize_cells[80*25],crop[40*12];
        COORD full={80,25},cropped_size={40,12},zero={0,0},cursor_position={70,20};
        SMALL_RECT window={0,0,19,9},rectangle={0,0,79,24};
        CONSOLE_SCREEN_BUFFER_INFO local_before,local_after;
        int x,y;
        bound=NULL;CHECK(GetConsoleScreenBufferInfo(local,&local_before));bound=&owner;
        CHECK(MvdmSetConsoleWindowInfo(local,TRUE,&window));
        CHECK(GetConsoleScreenBufferInfo(local,&info));
        if (!MvdmSetConsoleScreenBufferSize(local,full)) {
            DWORD remote_error=GetLastError();BOOL native_ok=native_set_size(frontend.output,full);
            fprintf(stderr,"resize remote=%lu native=%d error=%lu\n",remote_error,native_ok,GetLastError());
            CHECK(FALSE);
        }
        for(y=0;y<25;y++) for(x=0;x<80;x++) {
            resize_cells[y*80+x].Char.UnicodeChar=(WCHAR)('A'+y);
            resize_cells[y*80+x].Attributes=(WORD)(x==79 ? 0x1e : 7);
        }
        CHECK(WriteConsoleOutputW(local,resize_cells,full,zero,&rectangle));
        CHECK(SetConsoleCursorPosition(local,cursor_position));
        CHECK(MvdmSetConsoleScreenBufferSize(local,cropped_size));
        CHECK(GetConsoleScreenBufferInfo(local,&info) && info.dwSize.X==40 && info.dwSize.Y==12 &&
            info.dwCursorPosition.X==0 && info.dwCursorPosition.Y==11);
        rectangle.Right=39;rectangle.Bottom=11;
        CHECK(ReadConsoleOutputW(local,crop,cropped_size,zero,&rectangle));
        for(y=0;y<12;y++) for(x=0;x<40;x++) CHECK(crop[y*40+x].Char.UnicodeChar=='A'+y+9);
        CHECK(MvdmSetConsoleScreenBufferSize(local,full));
        bound=NULL;CHECK(GetConsoleScreenBufferInfo(local,&local_after));bound=&owner;
        CHECK(local_after.dwSize.X==local_before.dwSize.X && local_after.dwSize.Y==local_before.dwSize.Y);
    }
    if (broken_pipe) {
        SetEvent(stop);
        if(broken_video) {
            console_video_description description={0};BYTE pixel=1;
            description.width=description.height=description.stride=1;
            description.depth=8;description.bytes=1;
            CHECK(ntvdm_console_video_async(TRUE));
            CHECK(ntvdm_console_publish_video(&description,&pixel,1));
            CHECK(WaitForSingleObject(fault_reported,5000)==WAIT_OBJECT_0);
            CHECK(fault_reports==1 && owner.console_client);
            puts("PASS asynchronous video failure reports to service without local worker exit");
        }
        goto disconnected;
    }
    CHECK(ReadConsoleOutputCharacterA(local,&untouched,1,p,&count) && untouched==' ');
    CHECK(ResetEvent(stable_wait) && WaitForSingleObject(stable_wait,0)==WAIT_TIMEOUT);
    {
        console_video_description description={0};
        DWORD sequence=frontend.sequence;
        BYTE *pixels=HeapAlloc(GetProcessHeap(),0,640u*480u);
        CHECK(pixels);
        description.width=640;description.height=480;description.stride=640;
        description.depth=8;description.bytes=640u*480u;description.palette[1]=0x123456;
        memset(pixels,0x81,description.bytes);
        CHECK(!ntvdm_console_publish_video(&description,pixels,description.bytes-1));
        CHECK(GetLastError()==ERROR_INVALID_PARAMETER);
        CHECK(ntvdm_console_publish_video(&description,pixels,description.bytes));
        CHECK(wait_video_serial(1));
        /* BEGIN plus one variable-length payload record: no 16 KiB request/
         * reply staircase remains for a normal VGA frame. */
        CHECK(frontend.sequence==sequence+2);
        CHECK(frontend.video.published_serial==1 && frontend.video.description.bytes==description.bytes);
        CHECK(frontend.video.pixels[0]==0x81 && frontend.video.pixels[description.bytes-1]==0x81);
        CHECK(frontend.video.description.palette[1]==0x123456);
        /* Above the one-MiB record ceiling, parts are still ordered but only
         * the completed frame returns a reply: BEGIN + two parts. */
        HeapFree(GetProcessHeap(),0,pixels);
        description.width=1280;description.height=1024;description.stride=1280;
        description.bytes=1280u*1024u;sequence=frontend.sequence;
        pixels=HeapAlloc(GetProcessHeap(),0,description.bytes);CHECK(pixels);
        memset(pixels,0x42,description.bytes);
        CHECK(ntvdm_console_publish_video(&description,pixels,description.bytes));
        CHECK(wait_video_serial(2));
        CHECK(frontend.sequence==sequence+3 && frontend.video.published_serial==2 &&
            frontend.video.pixels[description.bytes-1]==0x42);
        CHECK(ntvdm_console_publish_video(NULL,NULL,0));
        CHECK(!frontend.video.pixels && !frontend.video.pending && frontend.video.serial==3);
        HeapFree(GetProcessHeap(),0,pixels);
    }
    {
        struct {BITMAPINFOHEADER h;WORD indices[256];} bitmap={0};
        struct {WORD version,count;PALETTEENTRY entries[256];} logical={0};
        CONSOLE_GRAPHICS_BUFFER_INFO graphics={0};
        SMALL_RECT dirty={0,0,7,1},invalid={0,0,8,1};
        HANDLE surface;
        HPALETTE palette,replacement;
        DWORD serial;
        bitmap.h.biSize=sizeof(bitmap.h);bitmap.h.biWidth=8;bitmap.h.biHeight=-2;
        bitmap.h.biPlanes=1;bitmap.h.biBitCount=8;bitmap.h.biSizeImage=16;
        logical.version=0x300;logical.count=256;
        for(i=0;i<256;++i){bitmap.indices[i]=(WORD)i;logical.entries[i].peGreen=(BYTE)i;}
        graphics.lpBitMapInfo=(BITMAPINFO *)&bitmap;
        graphics.dwBitMapInfoLength=sizeof(bitmap);graphics.dwUsage=DIB_PAL_COLORS;
        surface=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
            NULL,CONSOLE_GRAPHICS_BUFFER,&graphics);
        CHECK(surface!=INVALID_HANDLE_VALUE && graphics.hMutex && graphics.lpBitMap);
        /* Original SrvShowConsoleCursor accepts graphics output too. Keep
         * this bounded: the original show-until-nonnegative loop would hang. */
        CHECK(ShowConsoleCursor(surface,FALSE)==-1);
        CHECK(ShowConsoleCursor(surface,TRUE)==0);
        CHECK(ShowConsoleCursor(surface,FALSE)==-1);
        CHECK(ShowConsoleCursor(local,TRUE)==1); /* independent text counter */
        CHECK(ShowConsoleCursor(frontend.input,TRUE)==-1);
        CHECK(ShowConsoleCursor(local,FALSE)==0); /* rejected input changed nothing */
        CHECK(ShowConsoleCursor(surface,FALSE)==-2);
        CHECK(ShowConsoleCursor(surface,TRUE)==-1);
        CHECK(ShowConsoleCursor(surface,TRUE)==0);
        CHECK(SetConsoleActiveScreenBuffer(surface));
        palette=CreatePalette((LOGPALETTE *)&logical);CHECK(palette);
        CHECK(ntvdm_console_graphics_palette(surface,palette,SYSPAL_STATIC)==1);
        CHECK(WaitForSingleObject(graphics.hMutex,0)==WAIT_OBJECT_0);
        memset(graphics.lpBitMap,17,16);CHECK(ReleaseMutex(graphics.hMutex));
        serial=frontend.video.published_serial;
        CHECK(ntvdm_console_graphics_invalidate(surface,&dirty)==1);
        /* This fixture has no SoftPC video tick. Explicitly perform that
         * owner's publication grant after the complete frame is prepared. */
        CHECK(ntvdm_console_video_async(TRUE));
        CHECK(wait_video_serial(serial+1));
        CHECK(frontend.video.pixels && frontend.video.pixels[15]==17);
        if(frontend.video.description.palette[17]!=0x001100)
            fprintf(stderr,"palette frame serial=%lu expected-after=%lu size=%lux%lu colour17=%08lx\n",
                frontend.video.published_serial,serial,frontend.video.description.width,
                frontend.video.description.height,frontend.video.description.palette[17]);
        CHECK(frontend.video.description.palette[17]==0x001100);
        CHECK(ntvdm_console_graphics_palette(surface,palette,SYSPAL_STATIC)==1);
        CHECK(GetObjectType(palette)==OBJ_PAL);
        logical.entries[17].peRed=99;
        replacement=CreatePalette((LOGPALETTE *)&logical);CHECK(replacement && replacement!=palette);
        CHECK(ntvdm_console_graphics_palette(surface,replacement,SYSPAL_STATIC)==1);
        CHECK(GetPaletteEntries(palette,0,1,logical.entries)==0);
        CHECK(GetObjectType(replacement)==OBJ_PAL);
        CHECK(ntvdm_console_graphics_invalidate(surface,&invalid)==-1 && GetLastError()==ERROR_INVALID_PARAMETER);
        CHECK(SetConsoleActiveScreenBuffer(GetStdHandle(STD_OUTPUT_HANDLE)));
        CHECK(!frontend.video.pixels && !frontend.video.pending);
        serial=frontend.video.published_serial;
        CHECK(SetConsoleActiveScreenBuffer(surface));
        CHECK(ntvdm_console_video_async(TRUE));
        CHECK(wait_video_serial(serial+1));
        CHECK(frontend.video.pixels && frontend.video.pixels[15]==17);
        CHECK(SetConsoleActiveScreenBuffer(GetStdHandle(STD_OUTPUT_HANDLE)));
        CHECK(ShowConsoleCursor(surface,FALSE)==-1);
        CHECK(CloseHandle(surface));
        CHECK(ShowConsoleCursor(surface,TRUE)==-1); /* retired output */
        CHECK(WaitForSingleObject(graphics.hMutex,0)==WAIT_OBJECT_0);
        CHECK(ReleaseMutex(graphics.hMutex));CHECK(CloseHandle(graphics.hMutex));
        CHECK(GetPaletteEntries(replacement,0,1,logical.entries)==0);
        surface=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
            NULL,CONSOLE_GRAPHICS_BUFFER,&graphics);
        CHECK(surface!=INVALID_HANDLE_VALUE);
        CHECK(ShowConsoleCursor(surface,FALSE)==-1); /* fresh surface reset */
        CHECK(ShowConsoleCursor(surface,TRUE)==0);
        CHECK(CloseHandle(surface));CHECK(CloseHandle(graphics.hMutex));
    }
    {
        LONG values[4]={0};
        PALETTEENTRY palette[16]={0},copied[16];
        frontend.text_frame_required=require_text;
        CHECK(ntvdm_console_window_query(CONSOLE_WINDOW_TEXT_FRAME_REQUIRED,values)==1 && !values[0]);
        text_required=TRUE;
        CHECK(ntvdm_console_window_query(CONSOLE_WINDOW_TEXT_FRAME_REQUIRED,values)==1 && values[0]==1);
        text_required=FALSE;
        CHECK(ntvdm_console_window_query(CONSOLE_WINDOW_TEXT_FRAME_REQUIRED,values)==1 && !values[0]);
        CHECK(!ntvdm_console_text_palette(copied) && GetLastError()==ERROR_NO_DATA);
        palette[9].peRed=0x12;palette[9].peGreen=0x34;palette[9].peBlue=0x56;
        NtvdmConsoleTextColours(palette);
        CHECK(ntvdm_console_text_palette(copied) && !memcmp(palette,copied,sizeof(palette)));
        puts("PASS frontend policy query and worker-local resolved palette copy");
    }
    {
        console_video_description description={80,50,160,0,0,{0},CONSOLE_VIDEO_TEXT_FRAME};
        console_text_style *style;
        BYTE *payload;
        DWORD serial=frontend.video.serial;
        description.bytes=sizeof(*style)+description.stride*description.height;
        payload=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,description.bytes);CHECK(payload);
        style=(console_text_style *)payload;style->font_height=8;style->attribute_font_select=1;
        style->fonts[1][65][7]=0xa5;description.palette[9]=0x123456;
        payload[description.bytes-2]=65;payload[description.bytes-1]=9;
        CHECK(ntvdm_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.published_serial==serial+1 &&
            frontend.video.description.kind==CONSOLE_VIDEO_TEXT_FRAME);
        CHECK(!memcmp(frontend.video.pixels,payload,description.bytes));
        CHECK(frontend.video.description.palette[9]==0x123456);
        style->font_height=33;
        CHECK(!ntvdm_console_publish_video(&description,payload,description.bytes) &&
            GetLastError()==ERROR_INVALID_DATA);
        CHECK(frontend.video.published_serial==serial+1 && !frontend.video.pending);
        CHECK(((console_text_style *)frontend.video.pixels)->font_height==8);
        style->font_height=14;description.height=43;
        description.bytes=sizeof(*style)+description.stride*description.height;
        CHECK(ntvdm_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.published_serial==serial+3 && frontend.video.description.height==43);
        CHECK(ntvdm_console_publish_video(NULL,NULL,0));
        CHECK(!frontend.video.pixels && !frontend.video.pending);
        HeapFree(GetProcessHeap(),0,payload);
        puts("PASS copied text over worker/frontend IPC: 80x50 dual font, malformed retention, 43-row replacement and retirement");
        fflush(stdout);
    }
    {
        console_video_description description={80,25,160,0,0,{0},CONSOLE_VIDEO_TEXT_FRAME};
        BYTE *payload;
        console_text_style *style;
        DWORD sequence,serial,index;
        description.bytes=sizeof(*style)+description.stride*description.height;
        payload=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,description.bytes);CHECK(payload);
        style=(console_text_style *)payload;style->font_height=16;
        CHECK(ntvdm_console_publish_video(&description,payload,description.bytes));
        sequence=frontend.sequence;serial=frontend.video.serial;
        for(index=0;index<100;++index)
            CHECK(ntvdm_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.sequence>sequence && frontend.video.serial==serial+100);
        serial=frontend.video.serial;
        style->cursor_visible=1;style->cursor_column=1;
        CHECK(ntvdm_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.serial==++serial);
        style->fonts[0][65][0]=0x81;
        CHECK(ntvdm_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.serial==++serial);
        description.palette[1]=0x123456;
        CHECK(ntvdm_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.serial==++serial);
        payload[description.bytes-2]=65;
        CHECK(ntvdm_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.serial==++serial);
        CHECK(SetConsoleCursorPosition(local,(COORD){1,0}));
        CHECK(ntvdm_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.serial==++serial);
        CHECK(SetConsoleCursorPosition(local,(COORD){2,0}));
        CHECK(ntvdm_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.serial==++serial);
        /* A delta replaces the frame's logical contents. The same guest frame
         * must be sent again, not incorrectly suppressed by the old cache. */
        CHECK(FillConsoleOutputCharacterA(local,'X',1,(COORD){0,0},&count));
        CHECK(ntvdm_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.serial==++serial);
        CHECK(ntvdm_console_set_active(FALSE));
        /* Production retires the channel-local decoder with the old pipe. */
        frontend_video_dispose(&frontend.video);serial=0;
        CHECK(ntvdm_console_set_active(TRUE));
        CHECK(ntvdm_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.serial==++serial);
        CHECK(ntvdm_console_publish_video(NULL,NULL,0));
        CHECK(ntvdm_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.serial==serial+2);
        serial=frontend.video.serial;
        style->font_height=33;
        CHECK(!ntvdm_console_publish_video(&description,payload,description.bytes) &&
            GetLastError()==ERROR_INVALID_DATA);
        CHECK(frontend.video.published_serial==serial);
        style->font_height=16;
        CHECK(ntvdm_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.published_serial==serial+2);
        HeapFree(GetProcessHeap(),0,payload);
        puts("PASS DOS repeated frames forwarded, cursor/font/palette/cell changes, reconnect and retirement");
        fflush(stdout);
    }
    SetEvent(stop);
    CHECK(TerminateProcess(frontend_process,23));
    CHECK(WaitForSingleObject(frontend_process,5000)==WAIT_OBJECT_0);
    CHECK(SetEvent(broker_console_close)); /* Simulated NTSRV Console-close instruction. */
    Sleep(10000);
    CHECK(!"root close did not terminate fixture");
disconnected:
    /* An I/O failure is not execution termination. Repeated calls must return
     * the same explicit error, without falling back to the local Console. */
    for (i=0;i<3;++i) {
        CHECK(!WriteConsoleA(local,"!",1,&count,NULL) && GetLastError()==ERROR_PIPE_NOT_CONNECTED);
        CHECK(owner.console_client);
    }
    {
        INPUT_RECORD record;
        CHECK(!ReadConsoleInputW(frontend.input,&record,1,&count) && GetLastError()==ERROR_PIPE_NOT_CONNECTED);
        CHECK(!GetConsoleScreenBufferInfo(local,&info) && GetLastError()==ERROR_PIPE_NOT_CONNECTED);
        CHECK(!SetConsoleMode(frontend.input,ENABLE_MOUSE_INPUT) && GetLastError()==ERROR_PIPE_NOT_CONNECTED);
    }
    CHECK(WaitForSingleObject(fault_reported,5000)==WAIT_OBJECT_0);
    CHECK(fault_reports==1 && WaitForSingleObject(broker_shutdown,0)==WAIT_TIMEOUT);
    puts("PASS terminal I/O failure reports once; acceptance alone does not exit worker");
    ntvdm_worker_lifecycle_end();
    ntvdm_console_client_end(&owner);
    CHECK(!owner.console_client && !owner.host_context.console_endpoint &&
        !owner.host_context.mouse);
    bound=NULL;
    CHECK(!owner.console_client);
    CHECK(WaitForSingleObject(server_thread,5000)==WAIT_OBJECT_0);
    CloseHandle(server_thread);CloseHandle(stop);CloseHandle(video_wait);CloseHandle(local);CloseHandle(frontend.output);CloseHandle(frontend.input);
    CloseHandle(readiness);CloseHandle(frontend_process);CloseHandle(broker_shutdown);CloseHandle(broker_console_close);
    CloseHandle(fault_reported);
    puts("PASS client transport, distinct frontend ownership, native error and idle frontend loss");
    return 0;
}
