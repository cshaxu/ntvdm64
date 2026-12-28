/* Native transport/ownership fixture, not DOS acceptance. Run with the private
 * desktop observer's normal Console: CREATE_NO_WINDOW rejects buffer shrink
 * even through the native API. Only broker delivery and session binding are
 * stubbed; both I/O implementations and Console operations are real. */
#define FIXTURE_USE_HOST_CONTEXT
#include "../../support/worker_lifecycle_fixture.h"
BOOL ntvdm_exe_test_hung_callback(void) { return hang_close; }
#include "ntvdm-exe/win32/console_client.h"
#include "compat/console/console_activation_interface.h"
#include "compat/console/console_endpoint_interface.h"
#include "compat/include/console_text.h"
#include "compat/include/mvdm_softpc_mouse_bridge.h"
/* This transport fixture does not execute the guest ICA/IRQ provider. */
void host_ica_lock(void) {}
void host_ica_unlock(void) {}
void DoMouseInterrupt(void) {}
#include "console_fixture.h"
#include "compat/console/console_services_interface.h"
#include "common/protocol/frontend_protocol_interface.h"
static BOOL native_write_cells(HANDLE output,const CHAR_INFO *buffer,COORD size,
    COORD origin,PSMALL_RECT region) { return WriteConsoleOutputA(output,buffer,size,origin,region); }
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
static BOOL native_font(HANDLE h,BOOL maximum,PCONSOLE_FONT_INFO font)
{ return GetCurrentConsoleFont(h,maximum,font); }
static COORD native_font_size(HANDLE h,DWORD index) { return GetConsoleFontSize(h,index); }
#include "conapi.h"
#include "compat/console/console_title_interface.h"
#include "conroute.h"
#include "compat/console/console_win32_interface.h"
BOOL ntvdm_console_set_active(BOOL);
#include "compat/include/console_input.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
static DWORD activation_caller,activation_seen;
static int activation_failure=-1;
static BOOL keep_on_pause;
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
static HANDLE delivery,peer,stop,readiness,frontend_process,video_wait;
static HANDLE server_thread;
static void create_transport(void);
static frontend_console frontend;
static DWORD peer_sequence;
static DWORD bind_error;
static DWORD bind_dos(void *context,BOOL active)
{
    (void)context;if(bind_error)return bind_error;
    dos_active=active;return ERROR_SUCCESS;
}
void common_base_srv_client_set_command_binding(common_base_srv_console_activate ready,
    struct compat_console_activation *context)
{ (void)ready;(void)context; }
DWORD common_base_srv_client_worker_frontend_capability(HANDLE *capability)
{
    /* Broker identity is exercised in the service/RPC tests, not this I/O fixture. */
    *capability=CreateEventW(NULL,TRUE,FALSE,NULL);
    return *capability ? ERROR_SUCCESS : GetLastError();
}
DWORD common_base_srv_client_worker_shutdown_event(HANDLE *shutdown)
{
    CHECK(shutdown!=NULL);
    if(!broker_shutdown)broker_shutdown=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!broker_shutdown)return GetLastError();
    /* Mock only the authenticated broker instruction; production workers no
     * longer treat root process death itself as a lifecycle decision. */
    return DuplicateHandle(GetCurrentProcess(),broker_shutdown,GetCurrentProcess(),
        shutdown,SYNCHRONIZE,FALSE,0) ? ERROR_SUCCESS : GetLastError();
}
static DWORD execution_error;
DWORD common_base_srv_client_acquire_console_context(HANDLE root_capability,HANDLE *capability)
{
    CHECK(root_capability!=NULL);
    *capability=NULL;
    if (execution_error) return execution_error;
    *capability=CreateEventW(NULL,TRUE,FALSE,NULL);
    return *capability ? ERROR_SUCCESS : GetLastError();
}

DWORD common_base_srv_client_wait_frontend(HANDLE *pipe,HANDLE *process,DWORD *generation,HANDLE *ready)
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
DWORD worker_base_channel_open(HANDLE *pipe,HANDLE *process,HANDLE *ready,DWORD *generation)
{
    DWORD error=bind_dos(NULL,TRUE);
    if(error)return error;
    if(!delivery)create_transport();
    return common_base_srv_client_wait_frontend(pipe,process,generation,ready);
}
DWORD common_base_srv_client_worker_io_checkpoint(DWORD reason,DWORD request,DWORD *decision)
{
    CHECK(reason==COMMON_PROTOCOL_WORKER_IO_CHECKPOINT_PAUSE && !request && decision);
    *decision=keep_on_pause ? COMMON_PROTOCOL_WORKER_IO_KEEP : COMMON_PROTOCOL_WORKER_IO_RELEASE;return ERROR_SUCCESS;
}
DWORD worker_base_channel_close(HANDLE *pipe,HANDLE *process,HANDLE *ready)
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
    compat_console_io_request request={0};
    compat_console_io_reply reply;
    BYTE reply_data[COMPAT_CONSOLE_IO_TILE_BYTES];
    (void)unused;
    while (transfer(FALSE,&request,COMPAT_CONSOLE_IO_REQUEST_HEADER_BYTES)) {
        BOOL video_part,video_final=FALSE;
        if(request.data) { HeapFree(GetProcessHeap(),0,(void *)request.data);request.data=NULL; }
        CHECK(request.bytes<=COMPAT_CONSOLE_IO_MAX_DATA_BYTES);
        if(request.bytes) { request.data=HeapAlloc(GetProcessHeap(),0,request.bytes);CHECK(request.data); }
        CHECK(!request.bytes || transfer(FALSE,(void *)request.data,request.bytes));
        /* Break on the reply, never race the write of the video descriptor. */
        if (WaitForSingleObject(stop,0)==WAIT_OBJECT_0) break;
        video_part=request.operation==COMPAT_CONSOLE_IO_VIDEO_DATA;
        if(video_part && frontend.video.pending && request.state.mode==frontend.video.pending_serial &&
            request.state.count==frontend.video.received && request.bytes==
                frontend.video.pending_description.bytes-frontend.video.received)
            video_final=TRUE;
        reply.data=reply_data;
        CHECK(request.version==COMPAT_CONSOLE_IO_VERSION && request.generation==17 &&
            request.sequence && request.sequence==peer_sequence+1);
        CHECK(!frontend_console_dispatch(&frontend,&request,&reply));
        peer_sequence=request.sequence;
        reply.version=request.version;reply.generation=request.generation;reply.sequence=peer_sequence;
        if(video_part && !video_final) {
            CHECK(reply.result);continue;
        }
        CHECK(transfer(TRUE,&reply,COMPAT_CONSOLE_IO_REPLY_HEADER_BYTES));
        CHECK(!reply.bytes || transfer(TRUE,reply.data,reply.bytes));
        if(request.operation==COMPAT_CONSOLE_IO_VIDEO_DATA || request.operation==COMPAT_CONSOLE_IO_VIDEO_TEXT)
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
    peer_sequence=0;
    server_thread=CreateThread(NULL,0,serve,NULL,0,NULL);CHECK(server_thread);
}
static int variable_video_case(void)
{
    compat_console_ntcon_worker_client client={0};
    compat_console_video_description description={0};
    BYTE *pixels;
    DWORD before;
    {
        compat_console_io_request request={0};
        compat_console_io_reply reply={0};
        CHECK(compat_console_ntcon_worker_exchange(&client,&request,&reply)==ERROR_NOT_READY);
        request.bytes=COMPAT_CONSOLE_IO_MAX_DATA_BYTES+1;
        CHECK(compat_console_ntcon_worker_exchange(&client,&request,&reply)==ERROR_INVALID_PARAMETER);
        CHECK(!client.failure && !client.sequence);
    }
    CHECK(!compat_console_ntcon_worker_client_init(&client,delivery,frontend_process,stop,17));
    description.width=640;description.height=480;description.stride=640;
    description.depth=8;description.bytes=640u*480u;description.palette[1]=0x123456;
    pixels=HeapAlloc(GetProcessHeap(),0,description.bytes);CHECK(pixels);
    if(pixels) {
        memset(pixels,0x81,description.bytes);before=peer_sequence;
        CHECK(!compat_console_ntcon_worker_video(&client,&description,pixels,NULL));
        CHECK(peer_sequence==before+2 && frontend.video.published_serial==1 &&
            frontend.video.pixels && frontend.video.pixels[description.bytes-1]==0x81);
        HeapFree(GetProcessHeap(),0,pixels);
    }
    description.width=1280;description.height=1024;description.stride=1280;
    description.bytes=1280u*1024u;
    pixels=HeapAlloc(GetProcessHeap(),0,description.bytes);CHECK(pixels);
    if(pixels) {
        memset(pixels,0x42,description.bytes);before=peer_sequence;
        CHECK(!compat_console_ntcon_worker_video(&client,&description,pixels,NULL));
        CHECK(peer_sequence==before+3 && frontend.video.published_serial==2 &&
            frontend.video.pixels && frontend.video.pixels[description.bytes-1]==0x42);
        HeapFree(GetProcessHeap(),0,pixels);
    }
    compat_console_ntcon_worker_client_dispose(&client);
    CHECK(SetEvent(stop));CloseHandle(delivery);delivery=NULL;
    CHECK(WaitForSingleObject(server_thread,5000)==WAIT_OBJECT_0);
    CloseHandle(server_thread);server_thread=NULL;
    CloseHandle(frontend_process);frontend_process=NULL;
    compat_console_frontend_video_dispose(&frontend.video);
    printf("PASS variable records: 307200B uses BEGIN+one payload; 1310720B uses BEGIN+two payload parts and one final reply\n");
    return 0;
}
/* Read the immutable acquisition snapshot through the calls used by XP. */
static void check_cell_transfers(HANDLE local,SHORT screen_width)
{
    DWORD sequence=peer_sequence;
    CHAR_INFO grid[12],readback[12],large[5000];
    COORD size={4,3},origin={1,1},zero={0};
    SMALL_RECT r={-1,3,1,4};
    memset(readback,0x55,sizeof readback);
    CHECK(ReadConsoleOutputA(local,readback,size,origin,&r));
    CHECK(r.Left==0 && r.Right==1 && r.Top==3 && r.Bottom==4);
    CHECK(readback[5].Char.UnicodeChar==0x5555 && readback[9].Char.UnicodeChar==0x5555);
    for(int i=6;i<12;i++)if(i%4>=2)
        CHECK(readback[i].Char.AsciiChar=='A'+i && readback[i].Attributes==0x10+i);
    r=(SMALL_RECT){0,5,0,5};
    CHECK(ReadConsoleOutputA(local,grid,(COORD){1,1},zero,&r));
    CHECK(grid[0].Char.AsciiChar=='Z' && grid[0].Attributes==0x3f);
    for(int h=1;h<=2;h++){
        memset(large,0x55,sizeof large);
        size=(COORD){5000/h,h};
        r=(SMALL_RECT){0,6,size.X-1,5+h};
        CHECK(ReadConsoleOutputA(local,large,size,zero,&r));
        CHECK(r.Left==0 && r.Top==6 && r.Right==screen_width-1 && r.Bottom==5+h);
        for(int j=0;j<h;j++){
            CHAR_INFO *line=large+j*size.X;
            CHECK(line[0].Char.AsciiChar=='T' && line[r.Right].Attributes==0x4e &&
                line[r.Right+1].Char.UnicodeChar==0x5555);
        }
    }
    r=(SMALL_RECT){4096,6,4999,6};
    CHECK(!ReadConsoleOutputA(local,large,(COORD){5000,1},zero,&r) && GetLastError()==ERROR_INVALID_PARAMETER);
    r=(SMALL_RECT){0,3,3,4};
    CHECK(ReadConsoleOutputA(local,grid,(COORD){4,3},(COORD){0,1},&r));
    CHECK(grid[4].Char.AsciiChar=='G' && grid[8].Char.AsciiChar=='K' && peer_sequence==sequence);
}
static void seed_cells(void)
{
    CHAR_INFO data[80*25];
    COORD n={80,25};
    SMALL_RECT r={0,0,79,24};
    for(int i=0;i<80*25;i++)data[i]=(CHAR_INFO){.Char.AsciiChar=(CHAR)('A'+i/80),.Attributes=(WORD)(i%80==79?0x1e:7)};
    for(int i=6;i<12;i++)if(i%4>=2)data[(i/4+2)*80+i%4-2]=(CHAR_INFO){.Char.AsciiChar=(CHAR)('A'+i),.Attributes=(WORD)(0x10+i)};
    data[5*80]=(CHAR_INFO){.Char.AsciiChar='Z',.Attributes=0x3f};
    for(int i=6*80;i<8*80;i++)data[i]=(CHAR_INFO){.Char.AsciiChar='T',.Attributes=0x4e};
    CHECK(native_write_cells(frontend.output,data,n,(COORD){0},&r));
    CHECK(r.Right==79 && r.Bottom==24);
}

int main(int argc,char **argv)
{
    HANDLE local;
    CONSOLE_SCREEN_BUFFER_INFO info;
    CONSOLE_CURSOR_INFO cursor={20,FALSE},actual;
    COORD p={2,1};
    DWORD count;
    char untouched;
    int i;
    HANDLE stable_wait;
    BOOL broken_video=argc==2 && !strcmp(argv[1],"--broken-video");
    BOOL broken_pipe=broken_video || (argc==2 && !strcmp(argv[1],"--broken-pipe"));
    BOOL variable_video=argc==2 && !strcmp(argv[1],"--variable-video");
    hang_close=argc==2 && !strcmp(argv[1],"--close-hang");
    fault_reported=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(fault_reported);
    if (argc==2 && !strcmp(argv[1],"--readiness-peer")) { Sleep(INFINITE);return 0; }
    if (broken_pipe || variable_video) {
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
    CHECK(local!=INVALID_HANDLE_VALUE && frontend.output!=INVALID_HANDLE_VALUE &&
        frontend.input!=INVALID_HANDLE_VALUE);
    CHECK(SetConsoleActiveScreenBuffer(frontend.output));
    seed_cells();
    stop=CreateEventW(NULL,TRUE,FALSE,NULL);video_wait=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(stop && video_wait);
    frontend.session.wake=CreateEventW(NULL,FALSE,FALSE,NULL);CHECK(frontend.session.wake);
    create_transport();
    if(variable_video) {
        int result=variable_video_case();
        ntcon_exe_grid_dispose(&frontend.session);
        CloseHandle(local);CloseHandle(frontend.output);CloseHandle(frontend.input);CloseHandle(frontend.session.wake);
        CloseHandle(video_wait);CloseHandle(stop);CloseHandle(fault_reported);
        return result;
    }
    CHECK(!ntvdm_exe_worker_lifecycle_begin(&owner,TRUE));
    /* Mirror standalone text-worker startup before activating lifecycle callbacks. */
    compat_worker_exit_rundown=&rundown;
    CHECK(!ntvdm_exe_worker_lifecycle_activate());
    owner.host_context.state=NTVDM_EXE_SESSION_STATE_ACTIVE;
    CHECK(!ntvdm_exe_console_client_begin(&owner));CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&owner.host_context)); bound=&owner;
    {
        mvdm_mouse_bridge *mouse=mvdm_softpc_mouse_current();
        HANDLE input_ready=GetConsoleInputWaitHandle();
        const compat_console_mouse_services *services=mouse ? mouse->services : NULL;
        CHECK(services && services->lock==host_ica_lock &&
            services->unlock==host_ica_unlock && services->interrupt==DoMouseInterrupt);
        CHECK(mouse && dos_active && mouse->input_ready==input_ready && input_ready);
        mouse->submitted=mouse->active=TRUE;
        mouse->queue.count=1;
        keep_on_pause=TRUE;
        CHECK(ntvdm_console_set_active(FALSE) && dos_active && mouse->submitted && mouse->queue.count==1);
        prepare_error=ERROR_NOT_ENOUGH_MEMORY;
        CHECK(!ntvdm_console_set_active(TRUE) && GetLastError()==prepare_error && dos_active);
        CHECK(!mouse->submitted && !mouse->active && !mouse->queue.count);
        CHECK(mouse->input_ready==input_ready && mouse->services==services);
        keep_on_pause=FALSE;prepare_error=ERROR_SUCCESS;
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
            compat_console_text_style style={0};
            compat_console_video_description description={0};
            DWORD serial=frontend.video.serial;
            style.font_height=16;
            description.kind=COMPAT_CONSOLE_VIDEO_TEXT_CONFIGURATION;
            description.bytes=sizeof(style);
            CHECK(!compat_console_publish_video(&description,&style,sizeof(style)) &&
                GetLastError()==ERROR_NOT_READY);
            CHECK(!compat_console_publish_video(NULL,NULL,0) &&
                GetLastError()==ERROR_NOT_READY);
            CHECK(!compat_console_publish_video(&description,NULL,0) &&
                GetLastError()==ERROR_INVALID_PARAMETER);
            {
                DWORD before=peer_sequence;
                BOOL iconic;
                CHECK(VDMConsoleOperation(VDM_IS_ICONIC,&iconic) && peer_sequence==before);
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
            compat_console_activation *activation=((compat_console_endpoint *)owner.host_context.console_endpoint)->activation;
            unsigned operation;
            activation_provider=activation->invoke;activation_caller=GetCurrentThreadId();
            activation_seen=0;activation->invoke=checked_activation;
            for(operation=0;operation<=COMPAT_CONSOLE_ACTIVATION_UNBIND_INPUT;++operation) {
                BOOL activate=operation==COMPAT_CONSOLE_ACTIVATION_OPEN || operation==COMPAT_CONSOLE_ACTIVATION_BIND_INPUT;
                if(operation==COMPAT_CONSOLE_ACTIVATION_OPEN)CHECK(ntvdm_console_set_active(FALSE));
                activation_failure=(int)operation;
                CHECK(!ntvdm_console_set_active(activate) && GetLastError()==ERROR_WRITE_FAULT);
                CHECK(activation_failure==-1);
                CHECK(dos_active==(operation!=COMPAT_CONSOLE_ACTIVATION_OPEN && operation!=COMPAT_CONSOLE_ACTIVATION_UNBIND_INPUT));
                CHECK(ntvdm_console_set_active(TRUE) && dos_active);
            }
            CHECK(activation_seen==31);
            activation->invoke=activation_provider;
            puts("PASS five synchronous activation providers on caller thread; each error propagated, close ownership retained and retry succeeds");
        }
    }
    {
        HANDLE input=MvdmCreateFileA("CONIN$",GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
        HANDLE output=MvdmCreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL),alias=NULL;
        HANDLE unrelated=CreateEventW(NULL,TRUE,FALSE,NULL);
        CONSOLE_SCREEN_BUFFER_INFO info;
        DWORD mode,expected,sequence;
        CHECK(input!=INVALID_HANDLE_VALUE && output!=INVALID_HANDLE_VALUE && unrelated);
        CHECK(compat_console_handle_kind(input)==1 && compat_console_handle_kind(output)==2);
        CHECK(!compat_console_handle_kind(unrelated) && GetFileType(frontend.input)==FILE_TYPE_CHAR && GetFileType(input)==FILE_TYPE_UNKNOWN);
        CHECK(!native_get_mode(input,&mode)); /* Event identity, not a local Console. */
        CHECK(native_get_mode(frontend.input,&expected) && GetConsoleMode(input,&mode) && mode==expected);
        CHECK(GetConsoleScreenBufferInfo(output,&info));
        CHECK(!GetConsoleScreenBufferInfo(input,&info));
        CHECK(DuplicateHandle(GetCurrentProcess(),output,GetCurrentProcess(),&alias,0,FALSE,DUPLICATE_SAME_ACCESS));
        CHECK(CloseHandle(output) && compat_console_handle_kind(alias)==2);
        CHECK(native_get_mode(frontend.output,&expected) && GetConsoleMode(alias,&mode) && mode==expected);
        CHECK(SetConsoleMode(alias,mode));
        CHECK(GetConsoleScreenBufferInfo(alias,&info));
        sequence=peer_sequence;
        {
            INPUT_RECORD observed;
            CHECK(!compat_console_read_input(alias,&observed,1,&count));
        }
        CHECK(!GetConsoleMode(unrelated,&mode) && peer_sequence==sequence);
        CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&owner.host_context)); bound=NULL;
        CHECK(!GetConsoleScreenBufferInfo(alias,&info) && !GetConsoleMode(alias,&mode));
        CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&owner.host_context)); bound=&owner;
        CHECK(GetConsoleMode(alias,&mode) && mode==expected && peer_sequence==sequence);
        CHECK(CloseHandle(alias) && CloseHandle(input) && CloseHandle(unrelated));
        puts("PASS local Console identities, direction, duplicate/close and unrelated-handle rejection");
    }
    {
        HANDLE root_capability=NULL,execution=NULL;
        DWORD handle_flags,before,after;
        CHECK(ntvdm_exe_console_inherit_launch_capabilities(&owner,&root_capability,&execution));
        CHECK(root_capability && execution);
        CHECK(GetHandleInformation(root_capability,&handle_flags) && (handle_flags&HANDLE_FLAG_INHERIT));
        CHECK(GetHandleInformation(execution,&handle_flags) && (handle_flags&HANDLE_FLAG_INHERIT));
        CHECK(WaitForSingleObject(execution,0)==WAIT_TIMEOUT);
        CHECK(!SetEvent(execution) && GetLastError()==ERROR_ACCESS_DENIED);
        CloseHandle(root_capability);CloseHandle(execution);
        CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
        execution_error=ERROR_PIPE_NOT_CONNECTED;
        CHECK(!ntvdm_exe_console_inherit_launch_capabilities(&owner,&root_capability,&execution));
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
        DWORD sequence=peer_sequence,error;
        BOOL result;
        CHECK(query!=NULL);
        memset(layout,0x55,sizeof(layout));
        SetLastError(0);result=query(expected);error=GetLastError();
        CHECK(GetConsoleKeyboardLayoutNameA(layout)==result && peer_sequence==sequence);
        if (result) CHECK(!memcmp(layout,expected,KL_NAMELENGTH));
        else CHECK(GetLastError()==error && layout[0]==0x55);
        CHECK(layout[KL_NAMELENGTH]==0x55);
        sequence=peer_sequence;
        CHECK(!GetConsoleKeyboardLayoutNameA(NULL) && GetLastError()==ERROR_INVALID_PARAMETER && peer_sequence==sequence);
    }
    {
        POINT expected={123,456},actual={123,456};
        DWORD sequence=peer_sequence;
        CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&owner.host_context)); bound=NULL;
        CHECK(GetCursorPos(&actual)==native_pointer(&expected) && peer_sequence==sequence);
        CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&owner.host_context)); bound=&owner;
    }
    {
        char saved[1024]={0},actual_title[32],expected_title[32];
        const char *titles[]={"TITLE-TRANSPORT","","AB","\x82-title"};
        DWORD capacities[]={0,1,4,32},t,c,native_count,native_error,sequence;
        native_title(saved,sizeof(saved));
        for (t=0;t<sizeof(titles)/sizeof(titles[0]);++t) {
            sequence=peer_sequence;
            CHECK(MvdmSetConsoleTitleA(titles[t]) && peer_sequence==sequence+1);
            for (c=0;c<4;++c) {
                memset(expected_title,0x7e,sizeof(expected_title));
                memset(actual_title,0x7e,sizeof(actual_title));
                SetLastError(0);
                native_count=native_title(expected_title,capacities[c]);native_error=GetLastError();
                sequence=peer_sequence;SetLastError(0);
                CHECK(MvdmGetConsoleTitleA(actual_title,capacities[c])==native_count);
                CHECK(GetLastError()==native_error && peer_sequence==sequence+1);
                CHECK(!memcmp(actual_title,expected_title,sizeof(actual_title)));
            }
        }
        sequence=peer_sequence;
        CHECK(!MvdmSetConsoleTitleA(NULL) && GetLastError()==ERROR_INVALID_PARAMETER && peer_sequence==sequence);
        CHECK(!MvdmGetConsoleTitleA(NULL,1) && GetLastError()==ERROR_INVALID_PARAMETER && peer_sequence==sequence);
        char large[COMPAT_CONSOLE_IO_TILE_BYTES+1];
        memset(large,0x55,sizeof(large));
        CHECK(MvdmGetConsoleTitleA(large,sizeof(large))==strlen(titles[t-1]) && !strcmp(large,titles[t-1]));
        CHECK(large[COMPAT_CONSOLE_IO_TILE_BYTES]==0x55 && peer_sequence==++sequence);
        CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&owner.host_context)); bound=NULL;
        CHECK(MvdmSetConsoleTitleA("NATIVE-TITLE"));
        CHECK(MvdmGetConsoleTitleA(actual_title,sizeof(actual_title))==12 &&
            !strcmp(actual_title,"NATIVE-TITLE") && peer_sequence==sequence);
        CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&owner.host_context)); bound=&owner;CHECK(native_set_title(saved));
    }
    {
        HWND window=GetConsoleWindow();
        RECT client_rect,after;
        POINT point={40000,-40000},expected=point;
        LONG values[4]={0};
        DWORD sequence=peer_sequence;
        DWORD attempts;
        CHECK(window && GetClientRect(window,&client_rect));
        CHECK(VDMConsoleOperation(VDM_IS_ICONIC,values)==1 &&
            values[0]==IsIconic(window));
        /* A new conhost can resize asynchronously. Compare only a query
         * bracketed by an unchanged native rectangle, never stale startup data. */
        for (attempts=0;attempts<10;++attempts) {
            CHECK(GetClientRect(window,&client_rect));
            CHECK(VDMConsoleOperation(VDM_CLIENT_RECT,values)==1);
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
        CHECK(VDMConsoleOperation(VDM_CLIENT_TO_SCREEN,values)==1 &&
            values[0]==expected.x && values[1]==expected.y);
        CHECK(peer_sequence==sequence);
        CHECK(VDMConsoleOperation(0xffffffffu,values)==0 &&
            GetLastError()==ERROR_CALL_NOT_IMPLEMENTED);
        CHECK(VDMConsoleOperation(VDM_IS_ICONIC,values)==1);
        CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&owner.host_context)); bound=NULL;
        CHECK(VDMConsoleOperation(VDM_IS_ICONIC,values) && values[0]==IsIconic(window));
        CHECK(peer_sequence==sequence);
        CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&owner.host_context)); bound=&owner;
    }
    {
        DWORD sequence=peer_sequence;
        UINT input_cp=native_input_cp(),output_cp=native_output_cp();
        CHECK(input_cp && output_cp);
        CHECK(SetConsoleCP(437) && SetConsoleOutputCP(850));
        CHECK(GetConsoleCP()==input_cp && GetConsoleOutputCP()==output_cp && peer_sequence==sequence);
        CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&owner.host_context)); bound=NULL;
        CHECK(GetConsoleCP()==437 && GetConsoleOutputCP()==850 && peer_sequence==sequence);
        CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&owner.host_context)); bound=&owner;
        CHECK(ntvdm_console_set_active(FALSE) && ntvdm_console_set_active(TRUE));
        CHECK(GetConsoleCP()==437 && GetConsoleOutputCP()==850 && peer_sequence==1);
        CHECK(SetConsoleCP(input_cp) && SetConsoleOutputCP(output_cp));
        CHECK(ntvdm_console_set_active(FALSE) && ntvdm_console_set_active(TRUE));
        CHECK(GetConsoleCP()==input_cp && GetConsoleOutputCP()==output_cp && peer_sequence==1);
    }
    HANDLE remote=MvdmCreateFileW(L"CONOUT$",GENERIC_WRITE,FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    HANDLE keys=MvdmCreateFileA("CONIN$",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    CHECK(compat_console_handle_kind(remote)==2 && compat_console_handle_kind(keys)==1);
    {
        BYTE *plane;
        SMALL_RECT rect={0,0,0,0};
        DWORD sequence=peer_sequence;
        HANDLE saved=GetStdHandle(STD_OUTPUT_HANDLE);
        CHECK(compat_worker_host_text_acquire_writable(&owner.host_context,80,50,4,&plane));
        plane[0]='V';plane[1]=7;
        CHECK(SetStdHandle(STD_OUTPUT_HANDLE,remote));
        BOOL accepted=InvalidateConsoleDIBits(remote,&rect);
        CHECK(SetStdHandle(STD_OUTPUT_HANDLE,saved));
        CHECK(accepted && peer_sequence==sequence);
        CHECK(FillConsoleOutputCharacterA(remote,'#',3,(COORD){0,0},&count) && count==3);
        CHECK(FillConsoleOutputAttribute(remote,0x2e,3,(COORD){0,0},&count) && count==3);
        for(i=0;i<3;i++)CHECK(plane[4*i]=='#' && plane[4*i+1]==0x2e);
        CHECK(peer_sequence==sequence);
        compat_worker_host_text_clear(&owner.host_context);
    }
    stable_wait=GetConsoleInputWaitHandle();
    {
        CONSOLE_FONT_INFO expected,font;
        COORD size,expected_size;
        DWORD sequence=peer_sequence;
        CHECK(native_font(frontend.output,TRUE,&expected));
        expected_size=native_font_size(frontend.output,expected.nFont);
        for(BOOL maximum=FALSE;maximum<=TRUE;++maximum){
            CHECK(GetCurrentConsoleFont(remote,maximum,&font));
            size=GetConsoleFontSize(remote,font.nFont);
            CHECK(size.X==8 && size.Y==expected_size.Y && peer_sequence==sequence);
        }
        size=GetConsoleFontSize(remote,0xffffffffu);
        CHECK(!size.X && !size.Y && GetLastError()==ERROR_INVALID_PARAMETER);
        CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&owner.host_context)); bound=NULL;
        CHECK(native_font(local,FALSE,&expected));
        CHECK(GetCurrentConsoleFont(local,FALSE,&font) && !memcmp(&font,&expected,sizeof(font)));
        expected_size=native_font_size(local,font.nFont);size=GetConsoleFontSize(local,font.nFont);
        CHECK(size.X==expected_size.X && size.Y==expected_size.Y && peer_sequence==sequence);
        CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&owner.host_context)); bound=&owner;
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
        CHECK(!native_read_input(local,&record,&count));expected_error=GetLastError();
        CHECK(!compat_console_read_input(local,&record,1,&count) && GetLastError()==expected_error);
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
        /* A local console cannot exercise the worker transport. Prepend at the
         * connected client, observe readiness at the owning Console, and read
         * through the worker after both partial and complete drains. */
        INPUT_RECORD keys_in[3]={0};
        for(i=0;i<3;i++) {
            keys_in[i].EventType=KEY_EVENT;
            keys_in[i].Event.KeyEvent.wRepeatCount=1;
            keys_in[i].Event.KeyEvent.bKeyDown=TRUE;
        }
        keys_in[0].Event.KeyEvent.uChar.UnicodeChar=L'F';
        keys_in[1].Event.KeyEvent.uChar.UnicodeChar=L'T';
        CHECK(WriteConsoleInputW(frontend.input,keys_in+1,1,&count) && count==1);
        CHECK(WriteConsoleInputVDMW(keys,keys_in,1,&count) && count==1);
        for(i=0;i<2;i++) {
            CHECK(WaitForSingleObject(frontend.input,0)==WAIT_OBJECT_0);
            CHECK(compat_console_read_input(keys,received,1,&count) && count==1);
            CHECK(!memcmp(received,keys_in+i,sizeof(*received)));
        }
        CHECK(WaitForSingleObject(frontend.input,0)==WAIT_TIMEOUT);
        keys_in[0].Event.KeyEvent=(KEY_EVENT_RECORD){TRUE,1,VK_RETURN,0,{0},LEFT_ALT_PRESSED};
        keys_in[1].Event.KeyEvent=(KEY_EVENT_RECORD){FALSE,1,VK_RETURN};
        keys_in[2].Event.KeyEvent.uChar.UnicodeChar=L'K';
        CHECK(WriteConsoleInputW(frontend.input,keys_in,3,&count) && count==3);
        for(i=0;i<3;i++) {
            CHECK(WaitForSingleObject(frontend.input,0)==WAIT_OBJECT_0);
            CHECK(compat_console_read_input(keys,received,1,&count) && count==1);
            CHECK(!memcmp(received,keys_in+i,sizeof(*received)));
        }
        keys_in[1].Event.KeyEvent=(KEY_EVENT_RECORD){TRUE,1,'A'};
        CHECK(WriteConsoleInputW(frontend.input,keys_in,2,&count) && count==2);
        CHECK(compat_console_read_input(keys,received,2,&count) && count==2);
        CHECK(!memcmp(received,keys_in,2*sizeof(*received)));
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
        CHECK(compat_console_read_input(keys,received,4,&count) && count==4);
        CHECK(!memcmp(injected,received,sizeof(injected)));
        CHECK(compat_console_read_input(keys,received,4,&count) && count==0);
        {
            INPUT_RECORD returned[2],native_record;
            returned[0]=injected[0];returned[0].Event.KeyEvent.uChar.UnicodeChar=L'X';
            returned[1]=injected[2];returned[1].Event.KeyEvent.uChar.UnicodeChar=L'X';
            CHECK(WriteConsoleInputW(frontend.input,injected,4,&count) && count==4);
            CHECK(WriteConsoleInputVDMW(keys,returned,2,&count) && count==2);
            returned[0].Event.KeyEvent.uChar.UnicodeChar=L'Y';
            CHECK(WriteConsoleInputVDMW(keys,returned,1,&count) && count==1);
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
            count=0;
            CHECK(!WriteConsoleInputVDMW(keys,&injected[1],1,&count) &&
                GetLastError()==ERROR_INVALID_DATA && count==0);
            CHECK(!WriteConsoleInputVDMW(keys,returned,COMPAT_CONSOLE_IO_INPUT_CAPACITY+1,&count) &&
                GetLastError()==ERROR_INVALID_PARAMETER && count==0);
            CHECK(native_peek(frontend.input,&native_record,&count) && count==0);
            CHECK(!WriteConsoleInputVDMW(keys,NULL,0,&count) && GetLastError()==ERROR_INVALID_PARAMETER && count==0);
        }
    }
    CHECK(SetConsoleCursorPosition(remote,p));
    {
        /* Copied records, not physical focus acceptance: preserve ordering
         * through focus loss, releases, resize/menu and focus restoration. */
        INPUT_RECORD injected[7]={0},received[7]={0};
        DWORD before_sequence=peer_sequence;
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
        CHECK(!compat_console_read_input(keys,received,7,&count) && GetLastError()==ERROR_INVALID_PARAMETER);
        compat_console_io_input wire[7];compat_console_io_state state;
        compat_console_io_request read={.operation=COMPAT_CONSOLE_IO_READ_INPUT,.state={.count=7}};
        CHECK(!compat_console_endpoint_call(owner.host_context.console_endpoint,&read,&state,wire,sizeof(wire)) && state.count==7);
        for(i=0;i<7;i++)CHECK(compat_console_ntcon_worker_decode_input(wire+i,received+i));
        CHECK(!memcmp(injected,received,sizeof(injected)));
        CHECK(WriteConsoleInputW(frontend.input,injected,7,&count) && count==7);
        for (i=0;i<7;++i) {
            CHECK(compat_console_read_input(keys,received,1,&count) && count==1);
            CHECK(!memcmp(&injected[i],received,sizeof(INPUT_RECORD)));
        }
        CHECK(compat_console_read_input(keys,received,5,&count) && count==0);
        CHECK(peer_sequence==before_sequence+9);
    }
    DWORD local_sequence=peer_sequence;
    CHECK(!WriteConsoleA(remote,"ABC",3,&count,NULL) && peer_sequence==local_sequence);
    CHECK(ReadConsoleOutputCharacterA(local,&untouched,1,p,&count) && untouched==' ');
    CHECK(GetConsoleScreenBufferInfo(remote,&info) && info.dwCursorPosition.X==p.X && info.dwCursorPosition.Y==p.Y);
    CHECK(SetConsoleCursorInfo(remote,&cursor));
    CHECK(GetConsoleCursorInfo(remote,&actual) && actual.dwSize==20 && !actual.bVisible);
    {
        DWORD local_mode,remote_mode,observed,input_mode;
        CHECK(native_get_mode(local,&local_mode) && native_get_mode(frontend.output,&remote_mode));
        CHECK(native_set_mode(local,local_mode ^ ENABLE_WRAP_AT_EOL_OUTPUT));
        CHECK(GetConsoleMode(remote,&observed) && observed==remote_mode);
        CHECK(SetConsoleMode(remote,remote_mode ^ ENABLE_WRAP_AT_EOL_OUTPUT));
        CHECK(GetConsoleMode(remote,&observed) && observed==(remote_mode ^ ENABLE_WRAP_AT_EOL_OUTPUT));
        CHECK(native_get_mode(frontend.output,&observed) && observed==remote_mode);
        CHECK(native_get_mode(local,&observed) && observed==(local_mode ^ ENABLE_WRAP_AT_EOL_OUTPUT));
        CHECK(native_set_mode(local,local_mode) && SetConsoleMode(remote,remote_mode));
        CHECK(native_get_mode(frontend.input,&input_mode));
        CHECK(SetConsoleMode(keys,input_mode ^ ENABLE_MOUSE_INPUT));
        CHECK(GetConsoleMode(keys,&observed) && observed==(input_mode ^ ENABLE_MOUSE_INPUT));
        CHECK(native_get_mode(frontend.input,&observed) && observed==input_mode);
        CHECK(SetConsoleMode(keys,input_mode));
    }
    CHECK(peer_sequence==local_sequence);
    check_cell_transfers(remote,info.dwSize.X);
    p.X=-1;
    CHECK(!SetConsoleCursorPosition(remote,p) && GetLastError()==ERROR_INVALID_PARAMETER);
    p.X=1;
    CHECK(SetConsoleCursorPosition(remote,p)); /* A native error must not poison the channel. */
    {
        CHAR_INFO crop[40*12];
        COORD full={80,25},cropped_size={40,12},zero={0,0},cursor_position={70,20};
        SMALL_RECT window={0,0,19,9},rectangle={0,0,79,24};
        CONSOLE_SCREEN_BUFFER_INFO local_before,local_after;
        int x,y;
        CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&owner.host_context)); bound=NULL;CHECK(GetConsoleScreenBufferInfo(local,&local_before));CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&owner.host_context)); bound=&owner;
        CHECK(MvdmSetConsoleWindowInfo(remote,TRUE,&window));
        CHECK(GetConsoleScreenBufferInfo(remote,&info));
        if (!MvdmSetConsoleScreenBufferSize(remote,full)) {
            DWORD remote_error=GetLastError();BOOL native_ok=native_set_size(frontend.output,full);
            fprintf(stderr,"resize remote=%lu native=%d error=%lu\n",remote_error,native_ok,GetLastError());
            CHECK(FALSE);
        }
        CHECK(SetConsoleCursorPosition(remote,cursor_position));
        CHECK(MvdmSetConsoleScreenBufferSize(remote,cropped_size));
        CHECK(GetConsoleScreenBufferInfo(remote,&info) && info.dwSize.X==40 && info.dwSize.Y==12 &&
            info.dwCursorPosition.X==0 && info.dwCursorPosition.Y==11);
        rectangle.Right=39;rectangle.Bottom=11;
        CHECK(ReadConsoleOutputA(remote,crop,cropped_size,zero,&rectangle));
        for(y=0;y<12;y++) for(x=0;x<40;x++) CHECK(crop[y*40+x].Char.AsciiChar=='A'+y+9);
        CHECK(MvdmSetConsoleScreenBufferSize(remote,full));
        CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&owner.host_context)); bound=NULL;CHECK(GetConsoleScreenBufferInfo(local,&local_after));CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&owner.host_context)); bound=&owner;
        CHECK(local_after.dwSize.X==local_before.dwSize.X && local_after.dwSize.Y==local_before.dwSize.Y);
    }
    if (broken_pipe) {
        SetEvent(stop);
        if(broken_video) {
            compat_console_video_description description={0};BYTE pixel=1;
            description.width=description.height=description.stride=1;
            description.depth=8;description.bytes=1;
            CHECK(ntvdm_console_video_async(TRUE));
            CHECK(compat_console_publish_video(&description,&pixel,1));
            CHECK(WaitForSingleObject(fault_reported,5000)==WAIT_OBJECT_0);
            CHECK(fault_reports==1 && owner.console_client);
            puts("PASS asynchronous video failure reports to service without local worker exit");
        }
        goto disconnected;
    }
    CHECK(ReadConsoleOutputCharacterA(local,&untouched,1,p,&count) && untouched==' ');
    CHECK(ResetEvent(stable_wait) && WaitForSingleObject(stable_wait,0)==WAIT_TIMEOUT);
    {
        compat_console_video_description description={0};
        DWORD sequence=peer_sequence;
        BYTE *pixels=HeapAlloc(GetProcessHeap(),0,640u*480u);
        CHECK(pixels);
        description.width=640;description.height=480;description.stride=640;
        description.depth=8;description.bytes=640u*480u;description.palette[1]=0x123456;
        memset(pixels,0x81,description.bytes);
        CHECK(!compat_console_publish_video(&description,pixels,description.bytes-1));
        CHECK(GetLastError()==ERROR_INVALID_PARAMETER);
        CHECK(compat_console_publish_video(&description,pixels,description.bytes));
        CHECK(wait_video_serial(1));
        /* BEGIN plus one variable-length payload record: no 16 KiB request/
         * reply staircase remains for a normal VGA frame. */
        CHECK(peer_sequence==sequence+2);
        CHECK(frontend.video.published_serial==1 && frontend.video.description.bytes==description.bytes);
        CHECK(frontend.video.pixels[0]==0x81 && frontend.video.pixels[description.bytes-1]==0x81);
        CHECK(frontend.video.description.palette[1]==0x123456);
        /* Above the one-MiB record ceiling, parts are still ordered but only
         * the completed frame returns a reply: BEGIN + two parts. */
        HeapFree(GetProcessHeap(),0,pixels);
        description.width=1280;description.height=1024;description.stride=1280;
        description.bytes=1280u*1024u;sequence=peer_sequence;
        pixels=HeapAlloc(GetProcessHeap(),0,description.bytes);CHECK(pixels);
        memset(pixels,0x42,description.bytes);
        CHECK(compat_console_publish_video(&description,pixels,description.bytes));
        CHECK(wait_video_serial(2));
        CHECK(peer_sequence==sequence+3 && frontend.video.published_serial==2 &&
            frontend.video.pixels[description.bytes-1]==0x42);
        CHECK(compat_console_publish_video(NULL,NULL,0));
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
        surface=MvdmCreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
            NULL,CONSOLE_GRAPHICS_BUFFER,&graphics);
        CHECK(surface!=INVALID_HANDLE_VALUE && graphics.hMutex && graphics.lpBitMap);
        /* Original SrvShowConsoleCursor accepts graphics output too. Keep
         * this bounded: the original show-until-nonnegative loop would hang. */
        CHECK(ShowConsoleCursor(surface,FALSE)==-1);
        CHECK(ShowConsoleCursor(surface,TRUE)==0);
        CHECK(ShowConsoleCursor(surface,FALSE)==-1);
        CHECK(ShowConsoleCursor(remote,TRUE)==1); /* independent text counter */
        CHECK(ShowConsoleCursor(keys,TRUE)==-1);
        CHECK(ShowConsoleCursor(remote,FALSE)==0); /* rejected input changed nothing */
        CHECK(ShowConsoleCursor(surface,FALSE)==-2);
        CHECK(ShowConsoleCursor(surface,TRUE)==-1);
        CHECK(ShowConsoleCursor(surface,TRUE)==0);
        CHECK(MvdmSetConsoleActiveScreenBuffer(surface));
        palette=CreatePalette((LOGPALETTE *)&logical);CHECK(palette);
        CHECK(compat_console_graphics_palette(surface,palette,SYSPAL_STATIC)==1);
        CHECK(WaitForSingleObject(graphics.hMutex,0)==WAIT_OBJECT_0);
        memset(graphics.lpBitMap,17,16);CHECK(ReleaseMutex(graphics.hMutex));
        serial=frontend.video.published_serial;
        CHECK(compat_console_graphics_invalidate(surface,&dirty)==1);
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
        CHECK(compat_console_graphics_palette(surface,palette,SYSPAL_STATIC)==1);
        CHECK(GetObjectType(palette)==OBJ_PAL);
        logical.entries[17].peRed=99;
        replacement=CreatePalette((LOGPALETTE *)&logical);CHECK(replacement && replacement!=palette);
        CHECK(compat_console_graphics_palette(surface,replacement,SYSPAL_STATIC)==1);
        CHECK(GetPaletteEntries(palette,17,1,logical.entries)==1 && logical.entries[0].peRed==0);
        CHECK(DeleteObject(palette));
        CHECK(GetObjectType(replacement)==OBJ_PAL);
        CHECK(compat_console_graphics_invalidate(surface,&invalid)==-1 && GetLastError()==ERROR_INVALID_PARAMETER);
        CHECK(MvdmSelectConsoleTextBuffer(remote,FALSE));
        CHECK(!frontend.video.pixels && !frontend.video.pending);
        serial=frontend.video.published_serial;
        CHECK(MvdmSetConsoleActiveScreenBuffer(surface));
        CHECK(ntvdm_console_video_async(TRUE));
        CHECK(wait_video_serial(serial+1));
        CHECK(frontend.video.pixels && frontend.video.pixels[15]==17);
        CHECK(MvdmSelectConsoleTextBuffer(remote,FALSE));
        CHECK(ShowConsoleCursor(surface,FALSE)==-1);
        CHECK(MvdmCloseConsoleHandle(surface));
        CHECK(ShowConsoleCursor(surface,TRUE)==-1); /* retired output */
        CHECK(WaitForSingleObject(graphics.hMutex,0)==WAIT_OBJECT_0);
        CHECK(ReleaseMutex(graphics.hMutex));CHECK(CloseHandle(graphics.hMutex));
        CHECK(GetPaletteEntries(replacement,17,1,logical.entries)==1 && logical.entries[0].peRed==99);
        CHECK(DeleteObject(replacement));
        surface=MvdmCreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
            NULL,CONSOLE_GRAPHICS_BUFFER,&graphics);
        CHECK(surface!=INVALID_HANDLE_VALUE);
        CHECK(ShowConsoleCursor(surface,FALSE)==-1); /* fresh surface reset */
        CHECK(ShowConsoleCursor(surface,TRUE)==0);
        CHECK(MvdmCloseConsoleHandle(surface));CHECK(CloseHandle(graphics.hMutex));
    }
    {
        PALETTEENTRY palette[16]={0},copied[16];
        compat_console_endpoint *ep=owner.host_context.console_endpoint;
        INPUT_RECORD input;
        CHECK(!ep->window && FlushConsoleInputBuffer(frontend.input));
        for(i=0;i<2;i++){
            text_required=!i;
            CHECK(compat_console_read_input(keys,&input,1,&count));
            CHECK(!count && ep->window==text_required);
        }
        CHECK(!compat_console_text_palette(copied) && GetLastError()==ERROR_NO_DATA);
        palette[9].peRed=0x12;palette[9].peGreen=0x34;palette[9].peBlue=0x56;
        NtvdmConsoleTextColours(palette);
        CHECK(compat_console_text_palette(copied) && !memcmp(palette,copied,sizeof(palette)));
        puts("PASS frontend policy query and worker-local resolved palette copy");
    }
    {
        compat_console_video_description description={80,50,160,0,0,{0},COMPAT_CONSOLE_VIDEO_TEXT_FRAME};
        compat_console_text_style *style;
        BYTE *payload;
        DWORD serial=frontend.video.serial;
        description.bytes=sizeof(*style)+description.stride*description.height;
        payload=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,description.bytes);CHECK(payload);
        style=(compat_console_text_style *)payload;style->font_height=8;style->attribute_font_select=1;
        style->fonts[1][65][7]=0xa5;description.palette[9]=0x123456;
        payload[description.bytes-2]=65;payload[description.bytes-1]=9;
        CHECK(compat_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.published_serial==serial+1 &&
            frontend.video.description.kind==COMPAT_CONSOLE_VIDEO_TEXT_FRAME);
        CHECK(!memcmp(frontend.video.pixels,payload,description.bytes));
        CHECK(frontend.video.description.palette[9]==0x123456);
        style->font_height=33;
        CHECK(!compat_console_publish_video(&description,payload,description.bytes) &&
            GetLastError()==ERROR_INVALID_DATA);
        CHECK(frontend.video.published_serial==serial+1 && !frontend.video.pending);
        CHECK(((compat_console_text_style *)frontend.video.pixels)->font_height==8);
        style->font_height=14;description.height=43;
        description.bytes=sizeof(*style)+description.stride*description.height;
        CHECK(compat_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.published_serial==serial+3 && frontend.video.description.height==43);
        CHECK(compat_console_publish_video(NULL,NULL,0));
        CHECK(!frontend.video.pixels && !frontend.video.pending);
        HeapFree(GetProcessHeap(),0,payload);
        puts("PASS copied text over worker/frontend IPC: 80x50 dual font, malformed retention, 43-row replacement and retirement");
        fflush(stdout);
    }
    {
        compat_console_video_description description={80,25,160,0,0,{0},COMPAT_CONSOLE_VIDEO_TEXT_FRAME};
        BYTE *payload;
        compat_console_text_style *style;
        DWORD sequence,serial,index;
        description.bytes=sizeof(*style)+description.stride*description.height;
        payload=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,description.bytes);CHECK(payload);
        style=(compat_console_text_style *)payload;style->font_height=16;
        CHECK(compat_console_publish_video(&description,payload,description.bytes));
        sequence=peer_sequence;serial=frontend.video.serial;
        for(index=0;index<100;++index)
            CHECK(compat_console_publish_video(&description,payload,description.bytes));
        CHECK(peer_sequence>sequence && frontend.video.serial==serial+100);
        serial=frontend.video.serial;
        style->cursor_visible=1;style->cursor_column=1;
        CHECK(compat_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.serial==++serial);
        style->fonts[0][65][0]=0x81;
        CHECK(compat_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.serial==++serial);
        description.palette[1]=0x123456;
        CHECK(compat_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.serial==++serial);
        payload[description.bytes-2]=65;
        CHECK(compat_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.serial==++serial);
        CHECK(SetConsoleCursorPosition(remote,(COORD){1,0}));
        CHECK(compat_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.serial==++serial);
        CHECK(SetConsoleCursorPosition(remote,(COORD){2,0}));
        CHECK(compat_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.serial==++serial);
        /* A VGA cell change is a frame, never a remote character operation. */
        payload[sizeof(*style)]='X';
        CHECK(compat_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.serial==++serial);
        CHECK(ntvdm_console_set_active(FALSE));
        /* Production retires the channel-local decoder with the old pipe. */
        compat_console_frontend_video_dispose(&frontend.video);serial=0;
        CHECK(ntvdm_console_set_active(TRUE));
        CHECK(compat_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.serial==++serial);
        CHECK(compat_console_publish_video(NULL,NULL,0));
        CHECK(compat_console_publish_video(&description,payload,description.bytes));
        CHECK(frontend.video.serial==serial+2);
        serial=frontend.video.serial;
        style->font_height=33;
        CHECK(!compat_console_publish_video(&description,payload,description.bytes) &&
            GetLastError()==ERROR_INVALID_DATA);
        CHECK(frontend.video.published_serial==serial);
        style->font_height=16;
        CHECK(compat_console_publish_video(&description,payload,description.bytes));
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
    DWORD pipe_error=0;
    for (i=0;i<3;++i) {
        CHECK(!MvdmSetConsoleTitleA("DISCONNECTED"));
        if(!i)pipe_error=GetLastError();
        CHECK(GetLastError()==pipe_error && (pipe_error==ERROR_BROKEN_PIPE || pipe_error==ERROR_PIPE_NOT_CONNECTED));
        CHECK(compat_console_current()->channel.failure==pipe_error);
        CHECK(owner.console_client);
    }
    {
        INPUT_RECORD record;
        CHECK(!compat_console_read_input(keys,&record,1,&count) && GetLastError()==pipe_error);
        CHECK(!GetConsoleScreenBufferInfo(remote,&info) && GetLastError()==pipe_error);
        CHECK(!SetConsoleMode(keys,ENABLE_MOUSE_INPUT) && GetLastError()==pipe_error);
    }
    CHECK(WaitForSingleObject(fault_reported,5000)==WAIT_OBJECT_0);
    CHECK(fault_reports==1 && WaitForSingleObject(broker_shutdown,0)==WAIT_TIMEOUT);
    puts("PASS terminal I/O failure reports once; acceptance alone does not exit worker");
    ntvdm_exe_worker_lifecycle_end();
    ntvdm_exe_console_client_end(&owner);
    CHECK(!owner.console_client && !owner.host_context.console_endpoint &&
        !owner.host_context.mouse);
    CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&owner.host_context)); bound=NULL;
    CHECK(!owner.console_client);
    CHECK(WaitForSingleObject(server_thread,5000)==WAIT_OBJECT_0);
    ntcon_exe_grid_dispose(&frontend.session);
    CloseHandle(server_thread);CloseHandle(stop);CloseHandle(video_wait);CloseHandle(remote);CloseHandle(keys);CloseHandle(local);CloseHandle(frontend.output);CloseHandle(frontend.input);CloseHandle(frontend.session.wake);
    CloseHandle(readiness);CloseHandle(frontend_process);CloseHandle(broker_shutdown);CloseHandle(broker_console_close);
    CloseHandle(fault_reported);
    puts("PASS client transport, distinct frontend ownership, native error and idle frontend loss");
    return 0;
}
