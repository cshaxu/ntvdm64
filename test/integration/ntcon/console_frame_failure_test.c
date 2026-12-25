/* Inject failures only into the fixture translation unit. Every successful
 * resource acquisition still executes the real retirement operation. */
#include <windows.h>
#include "kvm/session/session_interface.h"
#include "frontend-base/channel_internal.h"
#include "lib/console-broker/console_interface.h"
#include "kvm/base/publisher_interface.h"
#include <stdlib.h>
static __declspec(thread) BOOL fail_allocate;
static volatile LONG fail_capture,restore_fault,seen,fail_write;
static HANDLE ack_entered;
static void *allocate(size_t bytes)
{
    if(!fail_allocate)return malloc(bytes);
    fail_allocate=FALSE;return NULL;
}
static BOOL put_cells(HANDLE h,const CHAR_INFO *cells,COORD size,COORD at,PSMALL_RECT region)
{
    if(!InterlockedExchange(&fail_write,0))return WriteConsoleOutputW(h,cells,size,at,region);
    SetLastError(ERROR_WRITE_FAULT);return FALSE;
}
static lib_status retired(lib_status status,LONG bit)
{
    InterlockedOr(&seen,bit);
    return (restore_fault&bit)?LIB_STATUS_IO_ERROR:status;
}
static lib_status disconnect_broker(lib_console_broker *b){return retired(lib_console_broker_destroy(b),1);}
static lib_status disconnect_window(kvm_session *k){return retired(kvm_session_destroy_window(k),2);}
static lib_status disconnect_console(kvm_session *k){return retired(kvm_session_destroy_console(k),4);}
static lib_status wait_ack(kvm_session *k,kvm_types_session_selection mode)
{
    if(!ack_entered)return kvm_session_request_ack(k,mode);
    SetEvent(ack_entered);return LIB_STATUS_OK;
}
static lib_status reject_capture(void *ctx,lib_u32 gen,kvm_types_frame_fill fill,void *source,const kvm_types_window_frame **frame)
{
    (void)ctx;(void)gen;(void)fill;(void)source;(void)frame;
    return LIB_STATUS_IO_ERROR;
}
static kvm_types_frame_output test_output(kvm_base_publisher *p)
{
    kvm_types_frame_output out=kvm_base_publisher_output(p);
    if(InterlockedExchange(&fail_capture,0))out.capture=reject_capture;
    return out;
}
#define kvm_base_publisher_output test_output
#define malloc allocate
#define WriteConsoleOutputW put_cells
#define kvm_session_destroy_window disconnect_window
#define kvm_session_destroy_console disconnect_console
#define lib_console_broker_destroy disconnect_broker
#define kvm_session_request_ack wait_ack
#include "ntcon-exe/frontend_session.c"
#undef kvm_session_request_ack
#undef lib_console_broker_destroy
#undef kvm_session_destroy_console
#undef kvm_session_destroy_window
#undef WriteConsoleOutputW
#undef malloc
#undef kvm_base_publisher_output
#define NTCON_EXE_TEST_INCLUDED_SESSION
#define NTCON_FRAME_FAILURE_TEST
static int test_restore_failures(void);
static int test_present_cancellation(void);
static void test_projection_failure_pipe(BOOL batch);
#include "console_channel_lifetime_test.c"

static int test_restore_failures(void)
{
    const LONG faults[]={1,2,4,7,0};
    HANDLE input=GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode,current;
    CHECK(GetConsoleMode(input,&mode));
    for(unsigned i=0;i<ARRAYSIZE(faults);i++){
        ntcon_exe_frontend_session *s;
        CHECK(!ntcon_exe_frontend_session_create(&s));
        CHECK(!ntcon_exe_test_attach(s) && !ntcon_exe_test_drain(s));
        seen=0;restore_fault=faults[i];
        if(!restore_fault){
            CHECK(!ntcon_exe_test_prepare(s,(COORD){80,25}));
            InterlockedExchange(&fail_write,1);
        }
        CHECK(ntcon_exe_frontend_session_destroy(s)==(restore_fault?ERROR_IO_DEVICE:ERROR_WRITE_FAULT) && !fail_write);
        restore_fault=0;
        CHECK(seen==7);
        CHECK(GetConsoleMode(input,&current) && current==mode);
    }
    puts("PASS restoration API faults: real broker release, Window and Console retirement, mode restored");
    return 0;
}
typedef struct {ntcon_exe_frontend_session *s;frontend_base_cancel cancel;} pending_call;
static DWORD WINAPI wait_barrier(void *context)
{
    pending_call *p=context;
    compat_console_io_reply r={0};frontend_base_result result={TRUE};
    DWORD error=ntcon_exe_dispatch(p->s,&p->cancel,&(compat_console_io_request){
        .operation=COMPAT_CONSOLE_IO_PRESENT_BARRIER,.state.mode=1},&r,&result);
    return error?error:r.error;
}
static int test_present_cancellation(void)
{
    for(unsigned i=0;i<4;i++){
        pending_call p={0};DWORD code;
        CHECK(!ntcon_exe_frontend_session_create(&p.s) && !ntcon_exe_test_attach(p.s));
        CHECK(!op(p.s,COMPAT_CONSOLE_IO_VIDEO_TEXT,((compat_console_io_state){.mode=1}),NULL,0));
        p.cancel.stop=CreateEventW(NULL,TRUE,FALSE,NULL);
        p.cancel.worker=CreateEventW(NULL,TRUE,FALSE,NULL);
        ack_entered=CreateEventW(NULL,TRUE,FALSE,NULL);
        CHECK(ack_entered && p.cancel.stop && p.cancel.worker);
        HANDLE thread=CreateThread(NULL,0,wait_barrier,&p,0,NULL);
        CHECK(thread && WaitForSingleObject(ack_entered,5000)==WAIT_OBJECT_0);
        CHECK(WaitForSingleObject(thread,0)==WAIT_TIMEOUT);
        HANDLE signals[]={p.cancel.stop,p.cancel.worker,p.s->stop,p.s->ack};
        CHECK(SetEvent(signals[i]));
        CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
        CHECK(GetExitCodeThread(thread,&code) && code==(i==3?0:ERROR_OPERATION_ABORTED));
        CHECK(!ntcon_exe_frontend_session_destroy(p.s));
        CloseHandle(thread);CloseHandle(ack_entered);ack_entered=NULL;
        CloseHandle(p.cancel.stop);CloseHandle(p.cancel.worker);
    }
    puts("PASS presentation barrier stops on reader cancellation, worker death or frontend retirement and waits for ACK");
    return 0;
}

static void test_projection_failure_pipe(BOOL batch)
{
    frontend_base_service scope={0};
    HANDLE worker;
    expected_request=batch?922:921;
    CHECK(DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),&worker,SYNCHRONIZE,FALSE,0));
    ntcon_exe_frontend_session *s=open_test_channel(&scope,worker);
    compat_console_io_request q={.version=COMPAT_CONSOLE_IO_VERSION,.generation=fixture_frontend.generation,.sequence=1};
    compat_console_io_reply r;
    if(batch){
        compat_console_io_cell cells[80*25]={{'P',7}};
        compat_console_video_description d={.kind=COMPAT_CONSOLE_VIDEO_SNAPSHOT,.width=80,.height=25,
            .stride=320,.depth=32,.bytes=sizeof cells};
        q.operation=COMPAT_CONSOLE_IO_VIDEO_BEGIN;q.state.mode=1;q.data=(BYTE *)&d;q.bytes=sizeof d;
        peer_request(&q);peer_io(FALSE,&r,COMPAT_CONSOLE_IO_REPLY_HEADER_BYTES);CHECK(r.result);
        ++q.sequence;q.operation=COMPAT_CONSOLE_IO_VIDEO_DATA;
        q.state=(compat_console_io_state){.mode=1,.width=80,.height=25,.attribute=7,.cursor_size=25,.right=79,.bottom=24,
            .pointer_x=-1,.pointer_y=-1};q.bytes=sizeof cells;q.data=(BYTE *)cells;
        InterlockedExchange(&fail_capture,1);peer_request(&q);
    }else{
        compat_console_video_description d={.kind=COMPAT_CONSOLE_VIDEO_TEXT_FRAME,.width=80,.height=25,
            .stride=160,.bytes=sizeof(compat_console_text_style)+4000};
        compat_console_text_style *p=calloc(1,d.bytes);CHECK(p);p->font_height=16;
        BYTE *text=(BYTE *)(p+1);text[0]='P';text[1]=7;
        q.operation=COMPAT_CONSOLE_IO_VIDEO_BEGIN;q.state.mode=1;q.data=(BYTE *)&d;q.bytes=sizeof d;
        peer_request(&q);peer_io(FALSE,&r,COMPAT_CONSOLE_IO_REPLY_HEADER_BYTES);CHECK(r.result);
        q.operation=COMPAT_CONSOLE_IO_VIDEO_DATA;
        for(DWORD i=0;i<d.bytes;i+=q.bytes){
            ++q.sequence;q.state.count=i;q.data=(BYTE *)p+i;q.bytes=min(COMPAT_CONSOLE_IO_TILE_BYTES,d.bytes-i);
            if(i+q.bytes==d.bytes)InterlockedExchange(&fail_capture,1);
            peer_request(&q);
        }
        free(p);
    }
    peer_io(FALSE,&r,COMPAT_CONSOLE_IO_REPLY_HEADER_BYTES);
    CHECK(!r.result && r.error==ERROR_INVALID_DATA && r.sequence==q.sequence);
    CHECK(WaitForSingleObject(scope.reader,5000)==WAIT_OBJECT_0);
    DWORD code,available;
    CHECK(GetExitCodeThread(scope.reader,&code) && code==r.error);
    CHECK(!PeekNamedPipe(peer,NULL,0,NULL,&available,NULL) && GetLastError()==ERROR_BROKEN_PIPE);
    CHECK(!s->video.pending && !fail_capture);
    cell_is(s->grid.cells,0,L'P',7);
    CHECK(!frontend_base_channel_close(&scope));
    CloseHandle(peer);peer=NULL;
}
