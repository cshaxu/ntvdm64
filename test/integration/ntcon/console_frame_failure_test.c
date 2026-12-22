/* Test-only allocator fault at the actual frontend import boundary. The
 * production source is compiled here, not replaced by a fixture renderer.
 * Thread-local arming cannot fault the independent presentation thread. */
#include <windows.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
static __declspec(thread) BOOL fail_frame_allocation;
static __declspec(thread) HANDLE fail_projection_target;
static __declspec(thread) unsigned position_calls;
static BOOL projection_position(HANDLE output,COORD pos)
{
    ++position_calls;
    return SetConsoleCursorPosition(output,pos);
}
static volatile LONG arm_pipe_projection;
static __declspec(thread) DWORD restore_fault,restore_seen;
static BOOL restore_test_failure(DWORD bit)
{
    if(!restore_fault)return FALSE;
    restore_seen|=bit;
    if(!(restore_fault&bit))return FALSE;
    SetLastError(ERROR_WRITE_FAULT+bit);
    return TRUE;
}
static BOOL restore_test_mode(HANDLE input,DWORD mode)
{ return restore_test_failure(1) ? FALSE : SetConsoleMode(input,mode); }
static BOOL restore_test_palette(HANDLE output,PCONSOLE_SCREEN_BUFFER_INFOEX info)
{ return restore_test_failure(2) ? FALSE : SetConsoleScreenBufferInfoEx(output,info); }
static BOOL restore_test_cursor(HANDLE output,const CONSOLE_CURSOR_INFO *cursor)
{ return restore_test_failure(4) ? FALSE : SetConsoleCursorInfo(output,cursor); }
static BOOL restore_test_buffer(HANDLE output)
{ return restore_test_failure(8) ? FALSE : SetConsoleActiveScreenBuffer(output); }
static LPVOID frame_test_heap_alloc(HANDLE heap,DWORD flags,SIZE_T bytes)
{
    if(fail_frame_allocation) {
        fail_frame_allocation=FALSE;
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    return HeapAlloc(heap,flags,bytes);
}
static BOOL frame_test_write_console_output(HANDLE output,const CHAR_INFO *cells,
    COORD size,COORD origin,PSMALL_RECT region)
{
    if(output==fail_projection_target) {
        fail_projection_target=NULL;
        SetLastError(ERROR_WRITE_FAULT);
        return FALSE;
    }
    return WriteConsoleOutputW(output,cells,size,origin,region);
}
static HANDLE barrier_wait_target,barrier_wait_entered;
static DWORD WINAPI barrier_test_wait(DWORD count,const HANDLE *handles,BOOL all,DWORD timeout)
{
    if(count && handles[0]==barrier_wait_target)SetEvent(barrier_wait_entered);
    return WaitForMultipleObjects(count,handles,all,timeout);
}
static int test_present_cancellation(void);
#define WaitForMultipleObjects barrier_test_wait
#define HeapAlloc frame_test_heap_alloc
#define WriteConsoleOutputW frame_test_write_console_output
#define SetConsoleMode restore_test_mode
#define SetConsoleScreenBufferInfoEx restore_test_palette
#define SetConsoleCursorPosition projection_position
#define SetConsoleCursorInfo restore_test_cursor
#define SetConsoleActiveScreenBuffer restore_test_buffer
#include "../../../src/ntcon-exe/frontend_session.c"
#undef WaitForMultipleObjects
#undef HeapAlloc
#undef WriteConsoleOutputW
#undef SetConsoleMode
#undef SetConsoleScreenBufferInfoEx
#undef SetConsoleCursorPosition
#undef SetConsoleCursorInfo
#undef SetConsoleActiveScreenBuffer
#include "session_test.h"
static int test_restore_failures(void)
{
    DWORD bits[]={1,2,4,8,15},i,mode,error;
    HANDLE input=NULL,output=NULL;
    frontend_session *frontend=NULL;
#define RESTORE_CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL restore line=%u error=%lu\n",__LINE__,GetLastError());return 1;}}while(0)
    for(i=0;i<ARRAYSIZE(bits);++i) {
        RESTORE_CHECK(!frontend_session_create(&frontend));
        RESTORE_CHECK(!frontend_session_console(frontend,&input,&output));
        RESTORE_CHECK(GetConsoleMode(input,&mode));
        RESTORE_CHECK(SetConsoleMode(input,mode^ENABLE_ECHO_INPUT));
        /* Force each actual restoration API to run, including palette setter. */
        frontend->original_palette[0]^=0xffffff;
        frontend->console_surface=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
        RESTORE_CHECK(frontend->console_surface!=INVALID_HANDLE_VALUE);
        restore_seen=0;restore_fault=bits[i];
        error=frontend_session_destroy(frontend);
        restore_fault=0;
        RESTORE_CHECK(restore_seen==15);
        RESTORE_CHECK(error==ERROR_WRITE_FAULT+(bits[i]==15 ? 8 : bits[i]));
        RESTORE_CHECK(GetConsoleMode(input,&mode));
        RESTORE_CHECK(mode==(frontend->original_input_mode^((bits[i]&1) ? ENABLE_ECHO_INPUT : 0)));
        RESTORE_CHECK(!frontend->thread); /* Joined before restoring/releasing. */
        RESTORE_CHECK(!frontend_session_destroy(frontend));frontend=NULL;
        CloseHandle(input);CloseHandle(output);input=output=NULL;
    }
    puts("PASS restoration API faults: all independent steps attempted, first error retained, input mode and retained cleanup verified");
    return 0;
#undef RESTORE_CHECK
}
#define NTCON_FRAME_FAILURE_TEST
#include "console_channel_lifetime_test.c"

typedef struct barrier_call {
    frontend_console channel;
    frontend_base_cancel cancel;
} barrier_call;
static DWORD WINAPI run_barrier_dispatch(void *context)
{
    barrier_call *call=context;
    console_io_request request={0};console_io_reply reply={0};frontend_base_result result={0};
    request.version=CONSOLE_IO_VERSION;request.generation=1;request.sequence=1;
    request.operation=CONSOLE_IO_PRESENT_BARRIER;request.state.mode=1;
    return dispatch(&call->channel,&call->cancel,&request,&reply,&result);
}
static int test_present_cancellation(void)
{
    DWORD mode,before,after;
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    for(mode=0;mode<4;++mode) {
        frontend_session frontend={0};barrier_call call={0};HANDLE thread;DWORD code;
        InitializeCriticalSection(&frontend.io_lock);
        frontend.video_committed=CreateEventW(NULL,TRUE,TRUE,NULL);
        frontend.stop=CreateEventW(NULL,TRUE,FALSE,NULL);
        /* No renderer advances the frontier until the test explicitly commits. */
        frontend.thread=CreateEventW(NULL,TRUE,FALSE,NULL);
        call.cancel.stop=CreateEventW(NULL,TRUE,FALSE,NULL);
        call.cancel.worker=CreateEventW(NULL,TRUE,FALSE,NULL);
        barrier_wait_entered=CreateEventW(NULL,TRUE,FALSE,NULL);
        CHECK(frontend.video_committed && frontend.stop && frontend.thread &&
            call.cancel.stop && call.cancel.worker && barrier_wait_entered);
        call.channel.root=&frontend;
        frontend.owner=&call.channel;frontend.video=&call.channel.video;
        call.channel.video.published_serial=1;
        barrier_wait_target=frontend.video_committed;
        thread=CreateThread(NULL,0,run_barrier_dispatch,&call,0,NULL);CHECK(thread);
        CHECK(WaitForSingleObject(barrier_wait_entered,5000)==WAIT_OBJECT_0);
        CHECK(WaitForSingleObject(frontend.video_committed,0)==WAIT_TIMEOUT);
        CHECK(WaitForSingleObject(thread,0)==WAIT_TIMEOUT);
        if(mode<2)CHECK(SetEvent(mode ? call.cancel.worker : call.cancel.stop));
        else {
            EnterCriticalSection(&frontend.io_lock);
            frontend.committed_video=frontend.video;
            frontend.committed_video_serial=mode==2 ? 1 : 2;
            CHECK(SetEvent(frontend.video_committed));
            LeaveCriticalSection(&frontend.io_lock);
        }
        CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
        CHECK(GetExitCodeThread(thread,&code));
        CHECK(code==(mode<2 ? ERROR_OPERATION_ABORTED : mode==2 ? ERROR_SUCCESS : ERROR_NOT_READY));
        if(mode<2)CHECK(!frontend.committed_video && !frontend.committed_video_serial);
        /* All borrowed frame/cancel storage survives until dispatch has joined. */
        CloseHandle(thread);CloseHandle(barrier_wait_entered);barrier_wait_entered=NULL;
        barrier_wait_target=NULL;CloseHandle(frontend.video_committed);
        CloseHandle(frontend.stop);CloseHandle(frontend.thread);
        CloseHandle(call.cancel.stop);CloseHandle(call.cancel.worker);
        DeleteCriticalSection(&frontend.io_lock);
    }
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && before==after);
    puts("PASS actual dispatch/frame wait: channel stop, worker cancellation signal, exact commit, replacement rejection; joined before release; handle delta=0");
    return 0;
}
