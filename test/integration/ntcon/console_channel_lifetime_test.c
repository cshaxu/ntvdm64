#include "common/base_srv/frontend_client.h"
#include "common/protocol/frontend_instance.h"
static const common_frontend_key fixture_frontend={7,11};
/* Production channel/dispatcher, real pipes, threads and Console APIs.
 * Only broker attachment is substituted; this is not an RPC/authentication
 * or guest test. Run on an unswitched private-desktop Console. */
#include <windows.h>
#include "compat/include/console_mouse.h"
#include <stdio.h>
#include <stddef.h>
#include <tlhelp32.h>
#include "session_test.h"
#include "console_geometry_fixture.h"
/* Geometry-only probes supply their own private handles; pipe probes use live ownership. */
#include "ntcon-exe/console_frontend.h"
#define frontend_channel_enter(c,s) ((c)->root ? frontend_channel_enter(c,s) : 0)
#define frontend_channel_leave(c,s,w) ((c)->root ? frontend_channel_leave(c,s,w) : 0)
#define frontend_console_dispatch actual_dispatch
#include "../../../src/ntcon-exe/console_frontend.c"
#undef frontend_console_dispatch
#undef frontend_channel_enter
#undef frontend_channel_leave
static HANDLE read_entered,peer;
static FILE *private_report;
static HANDLE held_dispatch,release_dispatch;
static frontend_session *test_frontend;
static DWORD expected_request;
static BOOL input_output_only;
static DWORD WINAPI snapshot_contender(void *context)
{
    frontend_session_snapshot_begin(test_frontend);
    SetEvent((HANDLE)context);
    frontend_session_snapshot_end(test_frontend);
    return 0;
}
DWORD frontend_console_dispatch(frontend_console *owner,
    const console_io_request *request,console_io_reply *reply)
{
#ifdef NTCON_FRAME_FAILURE_TEST
    if((request->operation==CONSOLE_IO_VIDEO_DATA || request->operation==CONSOLE_IO_PUBLICATION_END) &&
        InterlockedCompareExchange(&arm_pipe_projection,0,1)==1)
        fail_projection_target=test_frontend->console_output;
#endif
    if(held_dispatch && request->operation==CONSOLE_IO_BARRIER) {
        frontend_session_snapshot_begin(test_frontend);
        SetEvent(held_dispatch);
        WaitForSingleObject(release_dispatch,INFINITE);
        frontend_session_snapshot_end(test_frontend);
    }
    if(request->operation==CONSOLE_IO_READ_INPUT) SetEvent(read_entered);
    return actual_dispatch(owner,request,reply);
}
#include "../../../src/ntcon-exe/console_channel.c"
typedef struct channel_stop_test {
    frontend_base_service *base;
    HANDLE entered;
} channel_stop_test;
static DWORD WINAPI stop_channel(void *context)
{
    channel_stop_test *test=context;
    SetEvent(test->entered);
    return frontend_base_channel_stop(test->base);
}
#define CHECK(x) do { if(!(x)) { DWORD check_error=GetLastError(); \
    fprintf(private_report ? private_report : stderr,"FAIL line=%u error=%lu\n", \
    (unsigned)__LINE__,check_error);if(private_report)fflush(private_report);ExitProcess(1); } } while(0)
DWORD frontend_retire_console(void *context,DWORD action)
{ (void)context;(void)action;CHECK(FALSE);return ERROR_INVALID_FUNCTION; }
DWORD frontend_prepare_requests(void *context)
{ (void)context;CHECK(FALSE);return ERROR_INVALID_FUNCTION; }
static frontend_console *open_test_channel(frontend_session_service *scope,HANDLE worker)
{
    scope->presentation=test_frontend;
    scope->base.context=scope;
    scope->base.ops=&frontend_console_ops;
    scope->base.key=&fixture_frontend;
    scope->base.input_ready=frontend_session_ready(test_frontend);
    CHECK(!frontend_base_channel_start(&scope->base,expected_request,worker));
    return scope->base.io;
}
/* Fixtures explicitly compose acquisition with the worker's requested VGA
 * geometry. Production bind itself is worker-neutral and selects no mode. */
static DWORD test_bind(frontend_session *frontend,const void *owner,BOOL active,BOOL request_vga)
{
    DWORD error=frontend_session_bind(frontend,owner,active);
    if(!error && active && request_vga) {
        SMALL_RECT region;
        error=frontend_session_enter(frontend,owner);
        if(!error) {
            region=*frontend_session_text_region(frontend);
            frontend_session_leave(frontend);
            error=frontend_session_prepare_text(frontend,owner,(COORD){80,
                ntvdm_console_return_height(region.Bottom-region.Top+1)},NULL);
        }
    }
    return error;
}
static INPUT_RECORD console_key(WORD vk,WORD scan,BOOL down,DWORD control)
{
    INPUT_RECORD record={KEY_EVENT};
    KEY_EVENT_RECORD *key=&record.Event.KeyEvent;
    key->bKeyDown=down;key->wRepeatCount=1;
    key->wVirtualKeyCode=vk;key->wVirtualScanCode=scan;
    key->dwControlKeyState=control;
    return record;
}

static void test_console_source_owner_handoff(void)
{
    int owner_a=0,owner_b=0;HANDLE input,output;DWORD written,count,i,down=0,up=0;
    BOOL compact=GetEnvironmentVariableW(L"MVDM_TEST_SOURCE_LIVE_HISTORY",NULL,0)!=0;
    BOOL repeat=compact || GetEnvironmentVariableW(L"MVDM_TEST_SOURCE_REPEAT_RETURN",NULL,0)!=0;
    BOOL late_unread=GetEnvironmentVariableW(L"MVDM_TEST_SOURCE_LATE_UNREAD",NULL,0)!=0;
    BOOL late_neutral=GetEnvironmentVariableW(L"MVDM_TEST_SOURCE_LATE_NEUTRAL",NULL,0)!=0;
    BOOL no_return=GetEnvironmentVariableW(L"MVDM_TEST_SOURCE_NO_RETURN",NULL,0)!=0;
    BOOL late=late_unread || late_neutral || GetEnvironmentVariableW(L"MVDM_TEST_SOURCE_LATE_RETURN",NULL,0)!=0;
    BOOL returned=repeat || late || GetEnvironmentVariableW(L"MVDM_TEST_SOURCE_RETURNED",NULL,0)!=0;
    INPUT_RECORD key=console_key(VK_CONTROL,0x1d,TRUE,LEFT_CTRL_PRESSED),records[16];uint64_t receipts[16],receipt=0;frontend_video video={0};
    console_video_description description={4,2,4,8,8,{0}};
    BYTE pixels[8]={0};HWND window=NULL;ULONGLONG deadline;
    CHECK(!frontend_session_console(test_frontend,&input,&output));
    CHECK(!frontend_session_bind(test_frontend,&owner_a,TRUE));
    /* Commit Ctrl with an ordinary chord before transferring its receipt.
     * A lone Ctrl is still a possible host shortcut. */
    INPUT_RECORD sent[]={key,console_key('A',0x1e,TRUE,LEFT_CTRL_PRESSED),
        console_key('A',0x1e,FALSE,LEFT_CTRL_PRESSED),key};
    DWORD amount=late_unread ? 2 : repeat ? 4 : 3;
    CHECK(WriteConsoleInputW(input,sent,amount,&written) && written==amount);
    deadline=GetTickCount64()+5000;
    do {
        CHECK(!frontend_session_enter(test_frontend,&owner_a));
        CHECK(!frontend_session_read_owned(test_frontend,FALSE,!no_return,records,receipts,late_unread ? 1 : 16,&count));
        frontend_session_leave(test_frontend);
        for(i=0;i<count;++i)if(records[i].EventType==KEY_EVENT && records[i].Event.KeyEvent.bKeyDown) {
            if(records[i].Event.KeyEvent.wVirtualScanCode==0x1d){++down;receipt=receipts[i];}
        }
        if(down<(repeat ? 2u : 1u))Sleep(10);
    } while(down<(repeat ? 2u : 1u) && GetTickCount64()<deadline);
    CHECK(down==(repeat ? 2u : 1u));
    if(late) {
        /* The source boundary has already been consumed before the worker
         * discovers that its earlier make remained in its device queue. */
        CHECK(!frontend_video_begin(&video,1,&description));
        CHECK(!frontend_video_data(&video,1,0,pixels,sizeof(pixels)));
        CHECK(!frontend_session_publish(test_frontend,&owner_a,&video,FALSE,NULL,(SMALL_RECT){0}));
        deadline=GetTickCount64()+5000;
        while(!(window=FindWindowW(L"LibKvmWindow",NULL)) && GetTickCount64()<deadline)Sleep(10);
        CHECK(window);
        if(late_unread) {
            /* Observe the boundary without consuming either older typeahead
             * or the releases that follow it. */
            deadline=GetTickCount64()+5000;
            do {
                CHECK(!frontend_session_enter(test_frontend,&owner_a));
                CHECK(!frontend_session_read_owned(test_frontend,TRUE,TRUE,records,NULL,16,&count));
                frontend_session_leave(test_frontend);up=0;
                for(i=0;i<count;++i)if(records[i].EventType==KEY_EVENT &&
                    records[i].Event.KeyEvent.wVirtualScanCode==0x1d && !records[i].Event.KeyEvent.bKeyDown)++up;
                if(!up)Sleep(10);
            }while(!up && GetTickCount64()<deadline);
            CHECK(up==1);up=0;
        } else {
            CHECK(!frontend_session_enter(test_frontend,&owner_a));
            CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,records,NULL,16,&count));
            frontend_session_leave(test_frontend);
            for(i=0;i<count;++i)if(records[i].EventType==KEY_EVENT &&
                records[i].Event.KeyEvent.wVirtualScanCode==0x1d && !records[i].Event.KeyEvent.bKeyDown)++up;
            CHECK(up==1);up=0;
        }
    }
    if(returned) {
        /* The worker did not consume this input: return it before relinquishing
         * ownership, exactly as ReturnUnusedKeyEvents uses the prepend path. */
        CHECK(!frontend_session_enter(test_frontend,&owner_a));
        if(compact)CHECK(!frontend_session_input_live(test_frontend,&receipt,1));
        if(late_neutral) {
            INPUT_RECORD returned_records[2]={key,{0}};uint64_t ids[2]={receipt,0};
            returned_records[1].EventType=FOCUS_EVENT;
            returned_records[1].Event.FocusEvent.bSetFocus=TRUE;
            CHECK(receipt && !frontend_session_prepend_tagged(test_frontend,returned_records,ids,2));
        } else CHECK(receipt && !frontend_session_prepend_tagged(test_frontend,&key,&receipt,1));
        frontend_session_leave(test_frontend);
    }
    CHECK(!frontend_session_bind(test_frontend,&owner_a,FALSE));
    CHECK(!frontend_session_bind(test_frontend,&owner_b,TRUE));
    if(!late) {
        CHECK(!frontend_video_begin(&video,1,&description));
        CHECK(!frontend_video_data(&video,1,0,pixels,sizeof(pixels)));
    }
    CHECK(!frontend_session_publish(test_frontend,&owner_b,&video,FALSE,NULL,(SMALL_RECT){0}));
    deadline=GetTickCount64()+5000;
    while(!(window=FindWindowW(L"LibKvmWindow",NULL)) && GetTickCount64()<deadline)Sleep(10);
    CHECK(window);
    CHECK(!frontend_session_enter(test_frontend,&owner_b));
    CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,records,NULL,16,&count));
    frontend_session_leave(test_frontend);
    if(late_neutral) {
        BOOL found=FALSE;
        for(i=0;i<count;++i)if(records[i].EventType==FOCUS_EVENT &&
            records[i].Event.FocusEvent.bSetFocus)found=TRUE;
        CHECK(found);
    }
    down=0;
    for(i=0;i<count;++i)if(records[i].EventType==KEY_EVENT &&
        records[i].Event.KeyEvent.wVirtualScanCode==0x1d) {
        if(records[i].Event.KeyEvent.bKeyDown)++down;
        else { CHECK(!returned || down==1);++up; }
    }
    if(returned) {
        if(down!=1 || up!=1)fprintf(private_report ? private_report : stderr,
            "returned source: B down=%lu up=%lu\n",down,up);
        CHECK(down==1 && up==1);
    } else {
        if(up)fprintf(private_report ? private_report : stderr,"source owner: B received %lu releases for A's key\n",up);
        CHECK(down==0 && up==0);
    }
    CHECK(!frontend_session_bind(test_frontend,&owner_b,FALSE));
    CHECK(!frontend_session_bind(test_frontend,&owner_a,TRUE));
    CHECK(!frontend_session_enter(test_frontend,&owner_a));
    CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,records,NULL,16,&count));
    frontend_session_leave(test_frontend);
    for(i=0;i<count;++i)if(records[i].EventType==KEY_EVENT && !records[i].Event.KeyEvent.bKeyDown &&
        records[i].Event.KeyEvent.wVirtualScanCode==0x1d)++up;
    CHECK(up==(repeat ? 2u : 1u)); /* A still owns the first repeated make. */
    CHECK(!frontend_session_bind(test_frontend,&owner_a,FALSE));
    frontend_video_dispose(&video);CloseHandle(input);CloseHandle(output);
}
static void test_window_source_owner_handoff(void)
{
    int owner_a=0,owner_b=0;DWORD count,i,down=0,up=0;
    INPUT_RECORD records[16];frontend_video video={0},replacement={0},text={0};
    frontend_base_cancel cancel={0};
    console_video_description description={4,2,4,8,8,{0}};
    BYTE pixels[8]={0};HWND window=NULL;ULONGLONG deadline;
    GUITHREADINFO gui={sizeof(gui)};DWORD window_thread;DWORD_PTR ignored;
    BOOL button=FALSE;
    CHECK(!frontend_session_bind(test_frontend,&owner_a,TRUE));
    CHECK(!frontend_video_begin(&video,1,&description));
    CHECK(!frontend_video_data(&video,1,0,pixels,sizeof(pixels)));
    CHECK(!frontend_session_publish(test_frontend,&owner_a,&video,FALSE,NULL,(SMALL_RECT){0}));
    deadline=GetTickCount64()+5000;
    while(!(window=FindWindowW(L"LibKvmWindow",NULL)) && GetTickCount64()<deadline)Sleep(10);
    CHECK(window && PostMessageW(window,WM_KEYDOWN,'A',0x001e0001));
    window_thread=GetWindowThreadProcessId(window,NULL);CHECK(window_thread);
    CHECK(SendMessageTimeoutW(window,WM_LBUTTONDOWN,MK_LBUTTON,0x00100010,
        SMTO_ABORTIFHUNG,3000,&ignored));
    CHECK(GetGUIThreadInfo(window_thread,&gui) && gui.hwndCapture==window);
    CHECK(SendMessageTimeoutW(window,WM_LBUTTONDOWN,MK_LBUTTON,0x00100010,
        SMTO_ABORTIFHUNG,3000,&ignored));
    deadline=GetTickCount64()+5000;
    do {
        CHECK(!frontend_session_enter(test_frontend,&owner_a));
        CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,records,NULL,16,&count));
        frontend_session_leave(test_frontend);
        for(i=0;i<count;++i) {
            if(records[i].EventType==KEY_EVENT && records[i].Event.KeyEvent.wVirtualScanCode==0x1e) {
                if(records[i].Event.KeyEvent.bKeyDown)++down;else ++up;
            } else if(records[i].EventType==CONSOLE_INPUT_FRAME_MOUSE) {
                console_frame_mouse_input mouse;
                memcpy(&mouse,&records[i].Event,sizeof(mouse));
                if(mouse.buttons)button=TRUE;
            }
        }
        if(!down || !button)Sleep(10);
    }while((!down || !button) && GetTickCount64()<deadline);
    if(up)fprintf(private_report ? private_report : stderr,"window owner: release preceded handoff: %lu\n",up);
    CHECK(down==1 && up==0 && button);
    CHECK(!frontend_session_bind(test_frontend,&owner_a,FALSE));
    CHECK(IsWindow(window));
    CHECK(GetGUIThreadInfo(window_thread,&gui) && gui.hwndCapture==window);
    CHECK(frontend_session_publish(test_frontend,&owner_a,&video,FALSE,NULL,(SMALL_RECT){0})==ERROR_NOT_READY);
    frontend_video_dispose(&video);
    CHECK(!frontend_session_bind(test_frontend,&owner_b,TRUE));
    CHECK(IsWindow(window));
    CHECK(SendMessageTimeoutW(window,WM_RBUTTONDOWN,MK_RBUTTON,0x00100010,
        SMTO_ABORTIFHUNG,3000,&ignored));
    CHECK(SendMessageTimeoutW(window,WM_KEYDOWN,'Z',0x002c0001,
        SMTO_ABORTIFHUNG,3000,&ignored));
    CHECK(GetGUIThreadInfo(window_thread,&gui) && gui.hwndCapture==window);
    description.width=2;
    CHECK(!frontend_video_begin(&replacement,1,&description));
    CHECK(!frontend_video_data(&replacement,1,0,pixels,sizeof(pixels)));
    CHECK(!frontend_session_publish(test_frontend,&owner_b,&replacement,FALSE,NULL,(SMALL_RECT){0}));
    cancel.stop=cancel.worker=CreateEventW(NULL,TRUE,FALSE,NULL);
    CHECK(cancel.stop);
    CHECK(!frontend_session_present_barrier(test_frontend,&owner_b,&replacement,1,&cancel));
    CloseHandle(cancel.stop);
    CHECK(IsWindow(window));
    CHECK(GetGUIThreadInfo(window_thread,&gui) && gui.hwndCapture==window);
    CHECK(SendMessageTimeoutW(window,WM_KEYDOWN,'A',0x401e0001,
        SMTO_ABORTIFHUNG,3000,&ignored));
    CHECK(SendMessageTimeoutW(window,WM_KEYUP,'A',0xc01e0001,
        SMTO_ABORTIFHUNG,3000,&ignored));
    CHECK(SendMessageTimeoutW(window,WM_LBUTTONUP,0,0x00100010,
        SMTO_ABORTIFHUNG,3000,&ignored));
    CHECK(SendMessageTimeoutW(window,WM_LBUTTONDOWN,MK_LBUTTON,0x00100010,
        SMTO_ABORTIFHUNG,3000,&ignored));
    deadline=GetTickCount64()+5000;button=FALSE;
    do {
        CHECK(!frontend_session_enter(test_frontend,&owner_b));
        CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,records,NULL,16,&count));
        frontend_session_leave(test_frontend);
        for(i=0;i<count;++i) {
            if(records[i].EventType==KEY_EVENT)
                CHECK(records[i].Event.KeyEvent.wVirtualScanCode!=0x2c &&
                    records[i].Event.KeyEvent.wVirtualScanCode!=0x1e);
            if(records[i].EventType==CONSOLE_INPUT_FRAME_MOUSE) {
                console_frame_mouse_input mouse;
                memcpy(&mouse,&records[i].Event,sizeof(mouse));
                CHECK(mouse.width==2 && mouse.height==2);
                if(mouse.action==CONSOLE_MOUSE_MOVE && mouse.buttons) {
                    CHECK(!button && mouse.buttons==1);
                    button=TRUE;
                }
            }
        }
        if(!button)Sleep(10);
    }while(!button && GetTickCount64()<deadline);
    CHECK(button);
    /* Same-owner rebinding retains capture as well. A modal hold during the
     * handoff still releases it and must never recapture automatically. */
    CHECK(!frontend_session_bind(test_frontend,&owner_b,FALSE));
    CHECK(!frontend_session_bind(test_frontend,&owner_b,TRUE));
    CHECK(GetGUIThreadInfo(window_thread,&gui) && gui.hwndCapture==window);
    CHECK(!frontend_session_window_modal(test_frontend,TRUE,1));
    CHECK(GetGUIThreadInfo(window_thread,&gui) && !gui.hwndCapture);
    CHECK(!frontend_session_window_modal(test_frontend,FALSE,1));
    CHECK(GetGUIThreadInfo(window_thread,&gui) && !gui.hwndCapture);
    CHECK(IsWindow(window));
    text.published_serial=2;
    CHECK(!frontend_session_publish(test_frontend,&owner_b,&text,FALSE,NULL,(SMALL_RECT){0}));
    deadline=GetTickCount64()+5000;
    while(IsWindow(window) && GetTickCount64()<deadline)Sleep(10);
    CHECK(!IsWindow(window));
    CHECK(!frontend_session_enter(test_frontend,&owner_b));
    CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,records,NULL,16,&count));
    frontend_session_leave(test_frontend);
    for(i=0;i<count;++i)if(records[i].EventType==KEY_EVENT &&
        records[i].Event.KeyEvent.wVirtualScanCode==0x1e && !records[i].Event.KeyEvent.bKeyDown)++up;
    CHECK(up==0);
    CHECK(!frontend_session_bind(test_frontend,&owner_b,FALSE));
    CHECK(!frontend_session_bind(test_frontend,&owner_a,TRUE));
    CHECK(!frontend_session_enter(test_frontend,&owner_a));
    CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,records,NULL,16,&count));
    frontend_session_leave(test_frontend);
    for(i=0;i<count;++i)if(records[i].EventType==KEY_EVENT &&
        records[i].Event.KeyEvent.wVirtualScanCode==0x1e && !records[i].Event.KeyEvent.bKeyDown)++up;
    CHECK(up==1);
    CHECK(!frontend_video_begin(&video,1,&description));
    CHECK(!frontend_video_data(&video,1,0,pixels,sizeof(pixels)));
    CHECK(!frontend_session_publish(test_frontend,&owner_a,&video,FALSE,NULL,(SMALL_RECT){0}));
    deadline=GetTickCount64()+5000;
    while(!(window=FindWindowW(L"LibKvmWindow",NULL)) && GetTickCount64()<deadline)Sleep(10);
    CHECK(window);
    /* An abandoned producer releases its channel, then management parks the
     * borrowed Console because there is no authorized successor. */
    frontend_session_forget(test_frontend,&owner_a);
    CHECK(IsWindow(window));
    CHECK(!frontend_session_park(test_frontend));
    CHECK(!IsWindow(window));
    frontend_video_dispose(&video);
    frontend_video_dispose(&replacement);
}
/* Exercise replay after retaining non-contiguous receipts. Intermediate
 * unretained transitions still determine each key's final state. */
static void test_input_history_compaction(void)
{
    int owner_a=0,owner_b=0;HANDLE input,output;DWORD written,count,total=0,i,a_up=0,b_up=0;
    INPUT_RECORD sent[8],got[16],returned[2];uint64_t ids[16],live[3],back[2];
    frontend_video video={0};console_video_description description={4,2,4,8,8,{0}};
    BYTE pixels[8]={0};HWND window=NULL;ULONGLONG deadline;
    const WORD vk[8]={'A','B','A','A','B','A','B','A'};
    const BOOL down[8]={TRUE,TRUE,FALSE,TRUE,FALSE,FALSE,TRUE,TRUE};
    CHECK(!frontend_session_console(test_frontend,&input,&output));
    CHECK(!frontend_session_bind(test_frontend,&owner_a,TRUE));
    ZeroMemory(sent,sizeof(sent));
    for(i=0;i<8;++i) {
        sent[i].EventType=KEY_EVENT;sent[i].Event.KeyEvent.bKeyDown=down[i];
        sent[i].Event.KeyEvent.wRepeatCount=1;sent[i].Event.KeyEvent.wVirtualKeyCode=vk[i];
        sent[i].Event.KeyEvent.wVirtualScanCode=vk[i]=='A' ? 0x1e : 0x30;
    }
    CHECK(WriteConsoleInputW(input,sent,8,&written) && written==8);
    deadline=GetTickCount64()+5000;
    do {
        CHECK(!frontend_session_enter(test_frontend,&owner_a));
        CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,got+total,ids+total,8-total,&count));
        frontend_session_leave(test_frontend);total+=count;
        if(total<8)Sleep(10);
    }while(total<8 && GetTickCount64()<deadline);
    CHECK(total==8);
    for(i=0;i<8;++i)CHECK(ids[i] && got[i].Event.KeyEvent.wVirtualKeyCode==vk[i] &&
        got[i].Event.KeyEvent.bKeyDown==down[i]);
    live[0]=ids[5];live[1]=ids[0];live[2]=ids[3]; /* deliberately unsorted */
    returned[0]=got[0];returned[1]=got[5];back[0]=ids[0];back[1]=ids[5];
    CHECK(!frontend_session_enter(test_frontend,&owner_a));
    CHECK(!frontend_session_input_live(test_frontend,live,3));
    CHECK(!frontend_session_prepend_tagged(test_frontend,returned,back,2));
    frontend_session_leave(test_frontend);
    CHECK(!frontend_session_bind(test_frontend,&owner_a,FALSE));
    CHECK(!frontend_session_bind(test_frontend,&owner_b,TRUE));
    CHECK(!frontend_video_begin(&video,1,&description));
    CHECK(!frontend_video_data(&video,1,0,pixels,sizeof(pixels)));
    CHECK(!frontend_session_publish(test_frontend,&owner_b,&video,FALSE,NULL,(SMALL_RECT){0}));
    deadline=GetTickCount64()+5000;
    while(!(window=FindWindowW(L"LibKvmWindow",NULL)) && GetTickCount64()<deadline)Sleep(10);
    CHECK(window);
    CHECK(!frontend_session_enter(test_frontend,&owner_b));
    CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,got,NULL,16,&count));
    frontend_session_leave(test_frontend);
    CHECK(count>=2 && got[0].Event.KeyEvent.bKeyDown && !got[1].Event.KeyEvent.bKeyDown);
    CHECK(!frontend_session_bind(test_frontend,&owner_b,FALSE));
    CHECK(!frontend_session_bind(test_frontend,&owner_a,TRUE));
    CHECK(!frontend_session_enter(test_frontend,&owner_a));
    CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,got,NULL,16,&count));
    frontend_session_leave(test_frontend);
    for(i=0;i<count;++i)if(got[i].EventType==KEY_EVENT && !got[i].Event.KeyEvent.bKeyDown) {
        if(got[i].Event.KeyEvent.wVirtualKeyCode=='A')++a_up;
        if(got[i].Event.KeyEvent.wVirtualKeyCode=='B')++b_up;
    }
    CHECK(a_up==1 && b_up==1);
    CHECK(!frontend_session_bind(test_frontend,&owner_a,FALSE));
    frontend_video_dispose(&video);CloseHandle(input);CloseHandle(output);
    puts("PASS retained non-contiguous receipts preserve intermediate key transitions");
}
static void test_input_mixed_source_return(void)
{
    int owner_a=0,owner_b=0;HANDLE input,output;DWORD written,count,i,found;
    INPUT_RECORD got[16],returned[2];uint64_t ids[16],back[2]={0};
    frontend_video video={0},text={0};console_video_description description={4,2,4,8,8,{0}};
    BYTE pixels[8]={0};HWND window=NULL;ULONGLONG deadline;BOOL saw_ctrl_up=FALSE,saw_a_up=FALSE;
    CHECK(!frontend_session_console(test_frontend,&input,&output));
    CHECK(!frontend_session_bind(test_frontend,&owner_a,TRUE));
    INPUT_RECORD chord[]={console_key(VK_CONTROL,0x1d,TRUE,LEFT_CTRL_PRESSED),
        console_key('B',0x30,TRUE,LEFT_CTRL_PRESSED),console_key('B',0x30,FALSE,LEFT_CTRL_PRESSED)};
    CHECK(WriteConsoleInputW(input,chord,3,&written) && written==3);
    deadline=GetTickCount64()+5000;
    do {
        CHECK(!frontend_session_enter(test_frontend,&owner_a));
        CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,got,ids,16,&count));
        frontend_session_leave(test_frontend);
        for(i=0;i<count;++i)if(got[i].EventType==KEY_EVENT && got[i].Event.KeyEvent.bKeyDown &&
            got[i].Event.KeyEvent.wVirtualScanCode==0x1d){returned[0]=got[i];back[0]=ids[i];}
        if(!back[0])Sleep(10);
    }while(!back[0] && GetTickCount64()<deadline);
    CHECK(back[0]);
    CHECK(!frontend_video_begin(&video,1,&description));
    CHECK(!frontend_video_data(&video,1,0,pixels,sizeof(pixels)));
    CHECK(!frontend_session_publish(test_frontend,&owner_a,&video,FALSE,NULL,(SMALL_RECT){0}));
    deadline=GetTickCount64()+5000;
    while(!(window=FindWindowW(L"LibKvmWindow",NULL)) && GetTickCount64()<deadline)Sleep(10);
    CHECK(window && PostMessageW(window,WM_KEYDOWN,'A',0x001e0001));
    deadline=GetTickCount64()+5000;
    do {
        CHECK(!frontend_session_enter(test_frontend,&owner_a));
        CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,got,ids,16,&count));
        frontend_session_leave(test_frontend);
        for(i=0;i<count;++i)if(got[i].EventType==KEY_EVENT) {
            if(got[i].Event.KeyEvent.wVirtualScanCode==0x1d && !got[i].Event.KeyEvent.bKeyDown)saw_ctrl_up=TRUE;
            if(got[i].Event.KeyEvent.wVirtualScanCode==0x1e && got[i].Event.KeyEvent.bKeyDown)
                {returned[1]=got[i];back[1]=ids[i];}
        }
        if(!back[1] || !saw_ctrl_up)Sleep(10);
    }while((!back[1] || !saw_ctrl_up) && GetTickCount64()<deadline);
    CHECK(back[1] && saw_ctrl_up);
    text.published_serial=2;
    CHECK(!frontend_session_publish(test_frontend,&owner_a,&text,FALSE,NULL,(SMALL_RECT){0}));
    CHECK(!frontend_session_display(test_frontend,FALSE));
    deadline=GetTickCount64()+5000;
    while(IsWindow(window) && GetTickCount64()<deadline)Sleep(10);
    CHECK(!IsWindow(window));
    deadline=GetTickCount64()+5000;
    do {
        CHECK(!frontend_session_enter(test_frontend,&owner_a));
        CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,got,ids,16,&count));
        frontend_session_leave(test_frontend);
        for(i=0;i<count;++i)if(got[i].EventType==KEY_EVENT &&
            got[i].Event.KeyEvent.wVirtualScanCode==0x1e && !got[i].Event.KeyEvent.bKeyDown)saw_a_up=TRUE;
        if(!saw_a_up)Sleep(10);
    }while(!saw_a_up && GetTickCount64()<deadline);
    CHECK(saw_a_up);
    CHECK(!frontend_session_enter(test_frontend,&owner_a));
    CHECK(!frontend_session_prepend_tagged(test_frontend,returned,back,2));
    frontend_session_leave(test_frontend);
    CHECK(!frontend_session_bind(test_frontend,&owner_a,FALSE));
    CHECK(!frontend_session_bind(test_frontend,&owner_b,TRUE));
    CHECK(!frontend_session_enter(test_frontend,&owner_b));
    CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,got,NULL,16,&count));
    frontend_session_leave(test_frontend);
    found=0;
    for(i=0;i<count;++i)if(got[i].EventType==KEY_EVENT) {
        WORD scan=got[i].Event.KeyEvent.wVirtualScanCode;
        if((scan==0x1d || scan==0x1e) && found<4) {
            CHECK(scan==(found<2 ? 0x1d : 0x1e));
            CHECK(!!got[i].Event.KeyEvent.bKeyDown==!(found%2));++found;
        }
    }
    CHECK(found==4);
    CHECK(!frontend_session_bind(test_frontend,&owner_b,FALSE));
    frontend_video_dispose(&video);CloseHandle(input);CloseHandle(output);
    puts("PASS late return of two retired input sources preserves ordered boundaries");
}
static void test_input_receipt_identity(void)
{
    int owner=0;HANDLE input,output;DWORD written,count,i,keys;ULONGLONG deadline;
    INPUT_RECORD key[2]={0},peeked[16],read[16];uint64_t peek_ids[16],read_ids[16];
    CHECK(!frontend_session_console(test_frontend,&input,&output));
    CHECK(!frontend_session_bind(test_frontend,&owner,TRUE));
    key[0].EventType=KEY_EVENT;key[0].Event.KeyEvent.bKeyDown=TRUE;
    key[0].Event.KeyEvent.wRepeatCount=1;key[0].Event.KeyEvent.wVirtualKeyCode='A';
    key[0].Event.KeyEvent.wVirtualScanCode=0x1e;key[1]=key[0];
    CHECK(WriteConsoleInputW(input,key,2,&written) && written==2);
    deadline=GetTickCount64()+5000;
    do {
        CHECK(!frontend_session_enter(test_frontend,&owner));
        CHECK(!frontend_session_read_owned(test_frontend,TRUE,TRUE,peeked,peek_ids,16,&count));
        frontend_session_leave(test_frontend);
        keys=0;for(i=0;i<count;++i)if(peeked[i].EventType==KEY_EVENT)++keys;
        if(keys<2)Sleep(10);
    }while(keys<2 && GetTickCount64()<deadline);
    CHECK(keys==2 && count==2 && peek_ids[0] && peek_ids[1] && peek_ids[0]!=peek_ids[1]);
    CHECK(!memcmp(&peeked[0],&peeked[1],sizeof(INPUT_RECORD)));
    CHECK(!frontend_session_enter(test_frontend,&owner));
    CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,read,read_ids,16,&count));
    frontend_session_leave(test_frontend);
    CHECK(count==2 && read_ids[0]==peek_ids[0] && read_ids[1]==peek_ids[1]);
    CHECK(!memcmp(read,peeked,2*sizeof(INPUT_RECORD)));
    {
        uint64_t duplicate[2]={read_ids[0],read_ids[0]},unknown=UINT64_MAX;
        CHECK(!frontend_session_enter(test_frontend,&owner));
        CHECK(frontend_session_prepend_tagged(test_frontend,read,duplicate,2)==ERROR_INVALID_DATA);
        CHECK(frontend_session_prepend_tagged(test_frontend,read,&unknown,1)==ERROR_NOT_FOUND);
        CHECK(!frontend_session_read_owned(test_frontend,TRUE,TRUE,peeked,peek_ids,16,&count) && !count);
        frontend_session_leave(test_frontend);
    }
    /* Returning only the second identical make must preserve the first one. */
    CHECK(!frontend_session_enter(test_frontend,&owner));
    CHECK(!frontend_session_prepend_tagged(test_frontend,&read[1],&read_ids[1],1));
    CHECK(!frontend_session_read_owned(test_frontend,TRUE,TRUE,peeked,peek_ids,16,&count));
    CHECK(count==1 && peek_ids[0]==read_ids[1] && !memcmp(&peeked[0],&read[1],sizeof(INPUT_RECORD)));
    CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,peeked,peek_ids,16,&count));
    CHECK(count==1 && peek_ids[0]==read_ids[1]);
    frontend_session_leave(test_frontend);
    /* An input record with no representable physical key identity must not
     * claim a receipt that the return ledger can never resolve. */
    key[0].Event.KeyEvent.wVirtualKeyCode='Q';key[0].Event.KeyEvent.wVirtualScanCode=0xe100;
    CHECK(WriteConsoleInputW(input,key,1,&written) && written==1);
    deadline=GetTickCount64()+5000;
    do {
        CHECK(!frontend_session_enter(test_frontend,&owner));
        CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,read,read_ids,16,&count));
        frontend_session_leave(test_frontend);
        if(!count)Sleep(10);
    }while(!count && GetTickCount64()<deadline);
    CHECK(count==1 && !read_ids[0] && read[0].Event.KeyEvent.wVirtualScanCode==0xe100);
    CHECK(!frontend_session_enter(test_frontend,&owner));
    CHECK(!frontend_session_prepend_tagged(test_frontend,read,read_ids,1));
    CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,peeked,peek_ids,16,&count));
    CHECK(count==1 && !peek_ids[0] && !memcmp(&peeked[0],&read[0],sizeof(INPUT_RECORD)));
    frontend_session_leave(test_frontend);
    CHECK(!frontend_session_bind(test_frontend,&owner,FALSE));
    frontend_session_forget(test_frontend,&owner);CloseHandle(input);CloseHandle(output);
}
/* Diagnostic-only self-process snapshot; never enters a product binary. */
static void audit_handles(const char *stage)
{
    typedef LONG (NTAPI *query_process)(HANDLE,ULONG,void *,ULONG,ULONG *);
    typedef LONG (NTAPI *query_object)(HANDLE,ULONG,void *,ULONG,ULONG *);
    typedef struct entry { HANDLE handle;ULONG_PTR handles,pointers;ULONG access,type,attributes,reserved; } entry;
    typedef struct snapshot { ULONG_PTR count,reserved;entry entries[1]; } snapshot;
    typedef struct text { USHORT length,capacity;WCHAR *value; } text;
    query_process qp=(query_process)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtQueryInformationProcess");
    query_object qo=(query_object)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtQueryObject");
    ULONG bytes=1024*1024,needed=0,counts[256]={0};HANDLE representatives[256]={0};
    snapshot *info=HeapAlloc(GetProcessHeap(),0,bytes);ULONG_PTR i;DWORD total;
    CHECK(info && qp && qo && qp(GetCurrentProcess(),51,info,bytes,&needed)>=0);
    CHECK(info->count<=(bytes-sizeof(ULONG_PTR)*2)/sizeof(entry));
    for(i=0;i<info->count;++i) {
        CHECK(info->entries[i].type<256);
        ++counts[info->entries[i].type];representatives[info->entries[i].type]=info->entries[i].handle;
    }
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&total));printf("AUDIT %s total=%lu\n",stage,total);
    for(i=0;i<256;++i)if(counts[i]) {
        BYTE buffer[8192];text *name=(text *)buffer;
        if(qo(representatives[i],2,buffer,sizeof(buffer),&needed)>=0)
            printf("AUDIT type=%lu count=%lu name=%.*ls\n",(ULONG)i,counts[i],name->length/2,name->value);
    }
    HeapFree(GetProcessHeap(),0,info);
}
static HANDLE attached_ready;
DWORD OpenNtBaseClientAttachFrontendRequest(const common_frontend_key *key,DWORD request,HANDLE pipe,
    HANDLE ready)
{CHECK(key && key->instance==fixture_frontend.instance && key->generation==fixture_frontend.generation);
    attached_ready=ready;
    if(request!=expected_request) return ERROR_INVALID_PARAMETER;
    if(!DuplicateHandle(GetCurrentProcess(),pipe,GetCurrentProcess(),&peer,
        0,FALSE,DUPLICATE_SAME_ACCESS)) return GetLastError();
    return 0;
}
static void peer_io(BOOL write,void *buffer,DWORD bytes)
{
    BYTE *cursor=buffer;
    while(bytes) {
        OVERLAPPED io={0};DWORD done=0;BOOL ok;
        io.hEvent=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(io.hEvent);
        ok=write ? WriteFile(peer,cursor,bytes,&done,&io) : ReadFile(peer,cursor,bytes,&done,&io);
        if(!ok) {
            CHECK(GetLastError()==ERROR_IO_PENDING);
            CHECK(WaitForSingleObject(io.hEvent,5000)==WAIT_OBJECT_0);
            CHECK(GetOverlappedResult(peer,&io,&done,FALSE));
        }
        CHECK(done && done<=bytes);CloseHandle(io.hEvent);cursor+=done;bytes-=done;
    }
}
static void peer_request(const console_io_request *request)
{
    peer_io(TRUE,(void *)request,CONSOLE_IO_REQUEST_HEADER_BYTES);
    if(request->bytes)peer_io(TRUE,(void *)request->data,request->bytes);
}
static void verify_dos_input_queue(frontend_console *channel)
{
    INPUT_RECORD first[130]={0},second[130]={0},received[260];
    DWORD i,count,pending;HANDLE ready=frontend_session_ready(test_frontend);
    for(i=0;i<130;++i) {
        first[i].EventType=second[i].EventType=KEY_EVENT;
        first[i].Event.KeyEvent.wRepeatCount=second[i].Event.KeyEvent.wRepeatCount=1;
        first[i].Event.KeyEvent.uChar.UnicodeChar=(WCHAR)(0x100+i);
        second[i].Event.KeyEvent.uChar.UnicodeChar=(WCHAR)(0x200+i);
    }
    CHECK(!frontend_session_enter(test_frontend,channel));
    CHECK(WaitForSingleObject(ready,0)==WAIT_TIMEOUT);
    CHECK(!frontend_session_prepend_tagged(test_frontend,second,NULL,130));
    CHECK(!frontend_session_prepend_tagged(test_frontend,first,NULL,130));
    CHECK(WaitForSingleObject(ready,0)==WAIT_OBJECT_0);
    CHECK(!frontend_session_read_owned(test_frontend,TRUE,TRUE,received,NULL,260,&count) && count==260);
    CHECK(!memcmp(received,first,sizeof(first)) && !memcmp(received+130,second,sizeof(second)));
    CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,received,NULL,17,&count) && count==17);
    CHECK(!memcmp(received,first,17*sizeof(*first)));
    CHECK(WaitForSingleObject(ready,0)==WAIT_OBJECT_0);
    CHECK(frontend_session_prepend_tagged(test_frontend,first,NULL,MAXDWORD)==ERROR_ARITHMETIC_OVERFLOW);
    CHECK(!frontend_session_prepend_tagged(test_frontend,first,NULL,0));
    CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,received,NULL,260,&count) && count==243);
    CHECK(!memcmp(received,first+17,113*sizeof(*first)) && !memcmp(received+113,second,sizeof(second)));
    CHECK(WaitForSingleObject(ready,0)==WAIT_TIMEOUT);
    CHECK(FlushConsoleInputBuffer(channel->input));
    CHECK(!frontend_session_prepend_tagged(test_frontend,first,NULL,3));
    frontend_session_leave(test_frontend);
    /* Both backend channels consume the same frontend-owned unsent queue.
     * Handoff must not inject these records into the visible Console. */
    CHECK(!test_bind(test_frontend,channel,FALSE,TRUE));
    CHECK(WaitForSingleObject(ready,0)==WAIT_OBJECT_0);
    CHECK(GetNumberOfConsoleInputEvents(channel->input,&pending) && pending==0);
    CHECK(!test_bind(test_frontend,channel,TRUE,FALSE));
    CHECK(!frontend_session_enter(test_frontend,channel));
    CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,received,NULL,3,&count) && count==3);
    CHECK(!memcmp(received,first,3*sizeof(*first)));
    frontend_session_leave(test_frontend);
    CHECK(!test_bind(test_frontend,channel,FALSE,FALSE));
    CHECK(!test_bind(test_frontend,channel,TRUE,TRUE));
    CHECK(!frontend_session_enter(test_frontend,channel));
    CHECK(FlushConsoleInputBuffer(channel->input));
    do { CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,received,NULL,260,&count)); } while(count);
    frontend_session_leave(test_frontend);
    /* Keep OS control-dispatch thread initialization outside the separate
     * steady-state channel handle-count experiment. The --input-output
     * process exercises actual delivery, not merely survival of the event. */
    if(input_output_only)CHECK(SetConsoleCtrlHandler(NULL,FALSE));
    for(i=0;input_output_only && i<2;++i) {
        CHECK(GenerateConsoleCtrlEvent(i ? CTRL_BREAK_EVENT : CTRL_C_EVENT,0));
        CHECK(WaitForSingleObject(ready,5000)==WAIT_OBJECT_0);
        CHECK(!frontend_session_enter(test_frontend,channel));
        CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,received,NULL,260,&count) && count==4);
        CHECK(received[0].EventType==KEY_EVENT && received[1].EventType==KEY_EVENT);
        CHECK(received[0].Event.KeyEvent.bKeyDown && received[1].Event.KeyEvent.bKeyDown);
        CHECK(!received[2].Event.KeyEvent.bKeyDown && !received[3].Event.KeyEvent.bKeyDown);
        CHECK(received[0].Event.KeyEvent.wVirtualKeyCode==VK_CONTROL &&
            received[3].Event.KeyEvent.wVirtualKeyCode==VK_CONTROL);
        CHECK(received[3].Event.KeyEvent.dwControlKeyState==0);
        CHECK(received[1].Event.KeyEvent.wVirtualKeyCode==(i ? VK_CANCEL : 'C'));
        CHECK(received[1].Event.KeyEvent.wVirtualScanCode==(i ? 0x46 : 0x2e));
        CHECK(received[1].Event.KeyEvent.uChar.UnicodeChar==3);
        CHECK(received[0].Event.KeyEvent.dwControlKeyState==LEFT_CTRL_PRESSED);
        CHECK(WaitForSingleObject(ready,0)==WAIT_TIMEOUT);
        frontend_session_leave(test_frontend);
    }
    if(input_output_only)
        fprintf(private_report ? private_report : stdout,
            "PASS real Console Ctrl+C/Break reaches the active copied input queue as complete key gestures\n");
    puts("PASS DOS input growth, atomic prepend/order, peek, partial drain/readiness, overflow preservation and shared native-channel handoff");
}
static void run_case(unsigned mode,unsigned round)
{
    frontend_session_service scope={0};
    frontend_console *channel;
    HANDLE worker,thread,ready;
    PROCESS_INFORMATION child={0};
    console_io_request request={0};console_io_reply reply={0};
    BYTE request_data[CONSOLE_IO_TILE_BYTES],reply_data[CONSOLE_IO_TILE_BYTES];
    DWORD exit_code;ULONGLONG started;
    expected_request=1+round*6+mode;
    request.data=request_data;reply.data=reply_data;
    CHECK(ResetEvent(read_entered));
    if(mode==4) {
        STARTUPINFOW startup={sizeof(startup)};
        WCHAR image[MAX_PATH],command[MAX_PATH+32];
        DWORD length=GetModuleFileNameW(NULL,image,MAX_PATH);
        CHECK(length && length<MAX_PATH);
        CHECK(swprintf_s(command,MAX_PATH+32,L"\"%s\" --worker-wait",image)>0);
        CHECK(CreateProcessW(image,command,NULL,NULL,FALSE,CREATE_SUSPENDED,
            NULL,NULL,&startup,&child));
        CHECK(DuplicateHandle(GetCurrentProcess(),child.hProcess,GetCurrentProcess(),
            &worker,SYNCHRONIZE,FALSE,0));
    } else CHECK(DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),
        &worker,SYNCHRONIZE,FALSE,0));
    channel=open_test_channel(&scope,worker);
    {
        WCHAR cell;DWORD count,flags;COORD origin={0,0};
        CHECK(ReadConsoleOutputCharacterW(channel->output,&cell,1,origin,&count) && count==1 &&
            (input_output_only || cell==L'K'));
        CHECK(GetHandleInformation(channel->output,&flags) && !(flags&HANDLE_FLAG_INHERIT));
        CHECK(GetHandleInformation(channel->input,&flags) && !(flags&HANDLE_FLAG_INHERIT));
    }
    CHECK(!activate(channel,TRUE));
    if(mode<5)CHECK(!prepare_text(channel,(COORD){80,25}));
    CHECK(DuplicateHandle(GetCurrentProcess(),scope.base.reader,GetCurrentProcess(),
        &thread,0,FALSE,DUPLICATE_SAME_ACCESS));
    CHECK(DuplicateHandle(GetCurrentProcess(),attached_ready,GetCurrentProcess(),
        &ready,0,FALSE,DUPLICATE_SAME_ACCESS));
    {
        INPUT_RECORD stale[64];DWORD count;
        CHECK(!frontend_session_enter(test_frontend,channel));
        CHECK(FlushConsoleInputBuffer(channel->input));
        do { CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,stale,NULL,64,&count)); } while(count);
        frontend_session_leave(test_frontend);
    }
    request.version=CONSOLE_IO_VERSION;request.generation=fixture_frontend.generation;
    request.sequence=1;request.operation=CONSOLE_IO_BARRIER;
    peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
    peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));
    CHECK(reply.result && reply.sequence==1 && reply.generation==fixture_frontend.generation && !reply.bytes);
    if(mode==0 && round<4) {
        console_video_description description={4,2,4,8,8,{0}};
        HWND window=NULL;DWORD window_pid;ULONGLONG deadline;
        BOOL source_handoff=round==0 && GetEnvironmentVariableW(L"MVDM_TEST_SOURCE_HANDOFF",NULL,0);
        BOOL source_unread=source_handoff && GetEnvironmentVariableW(L"MVDM_TEST_SOURCE_UNREAD",NULL,0);
        if(source_handoff) {
            DWORD both=LEFT_CTRL_PRESSED|LEFT_ALT_PRESSED,written,count,i,downs=0;
            INPUT_RECORD keys[]={console_key(VK_CONTROL,0x1d,TRUE,LEFT_CTRL_PRESSED),
                console_key(VK_MENU,0x38,TRUE,both),console_key('X',0x2d,TRUE,both),
                console_key('X',0x2d,FALSE,both)},received[16];
            CHECK(WriteConsoleInputW(channel->input,keys,4,&written) && written==4);
            deadline=GetTickCount64()+5000;
            do {
                CHECK(!frontend_session_enter(test_frontend,channel));
                CHECK(!frontend_session_read_owned(test_frontend,source_unread,TRUE,received,NULL,16,&count));
                frontend_session_leave(test_frontend);
                for(i=0;i<count;++i)if(received[i].EventType==KEY_EVENT && received[i].Event.KeyEvent.bKeyDown)++downs;
                if(downs<3)Sleep(10);
            } while(downs<3 && GetTickCount64()<deadline);
            CHECK(downs==3);
        }
        description.palette[1]=0xffffff;
        request.sequence=2;request.operation=CONSOLE_IO_VIDEO_BEGIN;
        request.state.mode=1;request.bytes=sizeof(description);
        memcpy(request.data,&description,sizeof(description));
        peer_request(&request);
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));CHECK(reply.result);
        request.sequence=3;request.operation=CONSOLE_IO_VIDEO_DATA;request.bytes=4;
        memset(request.data,1,4);
        peer_request(&request);
        /* Non-final frame parts have no reply. The final part below is the
         * sole acknowledgement for the complete frame. */
        Sleep(100);CHECK(!FindWindowW(L"LibKvmWindow",NULL));
        { DWORD available=0;
          CHECK(PeekNamedPipe(peer,NULL,0,NULL,&available,NULL) && !available); }
        request.sequence=4;request.state.count=4;
        peer_request(&request);
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));CHECK(reply.result);
        /* Final native-CUI release must not acknowledge the frame merely
         * because its channel accepted VIDEO_DATA. PRESENT_BARRIER returns
         * only after the presentation thread has committed this serial. */
        request.sequence=5;request.operation=CONSOLE_IO_PRESENT_BARRIER;
        request.state=(console_io_state){0};request.state.mode=1;request.bytes=0;
        peer_request(&request);
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));CHECK(reply.result);
        window=FindWindowW(L"LibKvmWindow",NULL);
        CHECK(window && GetWindowThreadProcessId(window,&window_pid) && window_pid==GetCurrentProcessId());
        if(source_handoff) {
            INPUT_RECORD received[16];DWORD count,i,ctrl=0,alt=0,downs=0;
            CHECK(!frontend_session_enter(test_frontend,channel));
            CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,received,NULL,16,&count));
            frontend_session_leave(test_frontend);
            for(i=0;i<count;++i)if(received[i].EventType==KEY_EVENT) {
                if(received[i].Event.KeyEvent.bKeyDown) {++downs;CHECK(!ctrl && !alt);}
                else {
                    if(received[i].Event.KeyEvent.wVirtualScanCode==0x1d)++ctrl;
                    if(received[i].Event.KeyEvent.wVirtualScanCode==0x38)++alt;
                }
            }
            if(downs!=(source_unread ? 3u : 0u) || ctrl!=1 || alt!=1)
                fprintf(private_report ? private_report : stderr,
                    "source handoff unread=%d downs=%lu ctrl-up=%lu alt-up=%lu\n",
                    source_unread,downs,ctrl,alt);
            CHECK(downs==(source_unread ? 3u : 0u) && ctrl==1 && alt==1);
        }
        deadline=GetTickCount64()+5000;
        do {
            window=FindWindowW(L"LibKvmWindow",NULL);
            if(window)break;
            Sleep(10);
        } while(GetTickCount64()<deadline);
        CHECK(window && GetWindowThreadProcessId(window,&window_pid) && window_pid==GetCurrentProcessId());
        if(!round) {
            INPUT_RECORD physical={0},records[64];DWORD count,written,i,keys=0;
            CHECK(!frontend_session_enter(test_frontend,channel));
            do { CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,records,NULL,64,&count)); } while(count);
            frontend_session_leave(test_frontend);
            physical.EventType=KEY_EVENT;physical.Event.KeyEvent.bKeyDown=TRUE;
            physical.Event.KeyEvent.wRepeatCount=1;physical.Event.KeyEvent.wVirtualKeyCode='Z';
            CHECK(WriteConsoleInputW(channel->input,&physical,1,&written) && written==1);
            CHECK(PostMessageW(window,WM_KEYDOWN,'A',0x001e0001));
            CHECK(PostMessageW(window,WM_KEYUP,'A',(LPARAM)0xc01e0001));
            deadline=GetTickCount64()+5000;
            while(keys<2 && GetTickCount64()<deadline) {
                CHECK(!frontend_session_enter(test_frontend,channel));
                CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,records,NULL,64,&count));
                frontend_session_leave(test_frontend);
                for(i=0;i<count;++i)if(records[i].EventType==KEY_EVENT) {
                    CHECK(records[i].Event.KeyEvent.wVirtualKeyCode=='A');
                    CHECK(records[i].Event.KeyEvent.bKeyDown==(keys==0));++keys;
                }
                if(keys<2)Sleep(10);
            }
            CHECK(keys==2);
            { DWORD_PTR result;
              CHECK(SendMessageTimeoutW(window,WM_KEYDOWN,'B',0x00300001,
                  SMTO_ABORTIFHUNG,3000,&result)); }
        }
        Sleep(100);CHECK(IsWindow(window)); /* No new frame is not TEXT. */
        request.sequence=6;request.operation=CONSOLE_IO_VIDEO_TEXT;
        request.state.mode=2;request.bytes=0;request.state.count=0;
        peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));CHECK(reply.result);
        deadline=GetTickCount64()+5000;
        while(IsWindow(window) && GetTickCount64()<deadline)Sleep(10);
        CHECK(!IsWindow(window));
        if(!round) {
            INPUT_RECORD records[64];DWORD count,i,keys=0;
            CHECK(!frontend_session_enter(test_frontend,channel));
            CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,records,NULL,64,&count));
            frontend_session_leave(test_frontend);
            for(i=0;i<count;++i)if(records[i].EventType==KEY_EVENT) {
                CHECK(records[i].Event.KeyEvent.wVirtualKeyCode=='B');
                CHECK(records[i].Event.KeyEvent.bKeyDown==(keys==0));++keys;
            }
            CHECK(keys==2);
            puts("PASS Window retirement releases held DOS B before returning to Console");
        }
        if(!round)puts("PASS production channel complete graphics opens Window; partial/static frames and explicit TEXT retain correct mode");
        /* TEXT restored canonical output; fixture diagnostics above therefore
         * changed its first cell. Re-establish the next case's marker. */
        { DWORD written;COORD origin={0,0};
          CHECK(WriteConsoleOutputCharacterW(channel->output,L"K",1,origin,&written) && written==1); }
        request.sequence=7;request.operation=CONSOLE_IO_VIDEO_BEGIN;
        request.state.mode=3;request.bytes=sizeof(description);
        memcpy(request.data,&description,sizeof(description));
        peer_request(&request);
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));CHECK(reply.result);
        request.sequence=8;request.operation=CONSOLE_IO_VIDEO_DATA;request.bytes=8;
        memset(request.data,1,8);
        peer_request(&request);
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));CHECK(reply.result);
        deadline=GetTickCount64()+5000;
        while(!FindWindowW(L"LibKvmWindow",NULL) && GetTickCount64()<deadline)Sleep(10);
        CHECK(FindWindowW(L"LibKvmWindow",NULL));
    }
    if(mode==0 && !round) {
        uint32_t serial=frontend_console_video(channel)->serial;
        console_video_description stale={0};
        CHECK(serial && frontend_console_video(channel)->pixels);
        CHECK(!activate(channel,FALSE));
        CHECK(!frontend_console_video(channel)->pixels && !frontend_console_video(channel)->pending &&
            frontend_console_video(channel)->serial==serial);
        CHECK(!activate(channel,TRUE));
        CHECK(frontend_video_begin(frontend_console_video(channel),serial,&stale)==ERROR_INVALID_DATA);
        puts("PASS ownership return discards stale pixels but retains the anti-replay serial");
    }
    if(mode==0 && round<4) {
        ULONGLONG deadline;
        /* The next fixture starts in text mode. End the graphics scenario
         * explicitly, independently of closing this worker's channel. */
        ++request.sequence;request.operation=CONSOLE_IO_VIDEO_TEXT;
        request.state=(console_io_state){0};
        request.state.mode=frontend_console_video(channel)->serial+1;
        request.bytes=0;
        peer_request(&request);
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));CHECK(reply.result);
        deadline=GetTickCount64()+5000;
        while(FindWindowW(L"LibKvmWindow",NULL) && GetTickCount64()<deadline)Sleep(10);
        CHECK(!FindWindowW(L"LibKvmWindow",NULL));
    }
    if(mode==1) {
        if(!round)verify_dos_input_queue(channel);
        request.sequence=2;request.operation=CONSOLE_IO_READ_INPUT;
        request.state.input=1;request.state.count=1;
        peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
        CHECK(WaitForSingleObject(read_entered,5000)==WAIT_OBJECT_0);
        /* Production binding holds the I/O lock: an empty read must return
         * immediately, otherwise native handoff/teardown would deadlock. */
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));
        CHECK(reply.result && !reply.state.count && !reply.bytes && reply.sequence==2);
        CHECK(WaitForSingleObject(thread,0)==WAIT_TIMEOUT);
        /* This is the ordinary COMMAND shape: a key arrives before the
         * worker asks for it, the worker consumes it, then immediately emits
         * text.  Keep it in the real channel (not the lightweight client
         * fixture) because channel readiness is part of the contract. */
        {
            INPUT_RECORD key={0};console_io_input received;
            DWORD written;
            key.EventType=KEY_EVENT;key.Event.KeyEvent.bKeyDown=TRUE;
            key.Event.KeyEvent.wRepeatCount=1;key.Event.KeyEvent.wVirtualKeyCode='V';
            key.Event.KeyEvent.wVirtualScanCode=0x2f;key.Event.KeyEvent.uChar.UnicodeChar=L'v';
            CHECK(WriteConsoleInputW(channel->input,&key,1,&written) && written==1);
            CHECK(WaitForSingleObject(frontend_session_ready(test_frontend),5000)==WAIT_OBJECT_0);
            ZeroMemory(&request.state,sizeof(request.state));
            request.sequence=3;request.operation=CONSOLE_IO_READ_INPUT;request.state.count=1;
            request.state.mode=CONSOLE_IO_INPUT_RETURNABLE;
            peer_io(TRUE,&request,CONSOLE_IO_REQUEST_HEADER_BYTES);
            peer_io(FALSE,&reply,CONSOLE_IO_REPLY_HEADER_BYTES);
            CHECK(reply.result && reply.sequence==3 && reply.state.count==1 &&
                reply.bytes==sizeof(console_io_input));
            peer_io(FALSE,&received,reply.bytes);
            CHECK(received.type==KEY_EVENT && received.event.key.virtual_key=='V' && received.event.key.character==L'v' &&
                (received.receipt_low || received.receipt_high));
            if(!round) {
                console_io_input original=received;
                uint64_t live=(uint64_t)received.receipt_low|((uint64_t)received.receipt_high<<32);
                request.sequence=4;request.operation=CONSOLE_IO_READ_INPUT;
                request.state.count=1;request.bytes=sizeof(live);request.data=(BYTE *)&live;
                peer_request(&request);peer_io(FALSE,&reply,CONSOLE_IO_REPLY_HEADER_BYTES);
                CHECK(reply.result && !reply.state.count && !reply.bytes);
                /* An empty non-consuming probe cannot retire the live key. */
                request.sequence=5;request.operation=CONSOLE_IO_PEEK_INPUT;
                request.state.mode=0;request.bytes=0;
                peer_request(&request);peer_io(FALSE,&reply,CONSOLE_IO_REPLY_HEADER_BYTES);
                CHECK(reply.result && reply.sequence==5 && !reply.state.count && !reply.bytes);
                request.state.mode=CONSOLE_IO_INPUT_RETURNABLE;
                request.sequence=6;request.operation=CONSOLE_IO_PREPEND_KEYS;
                request.state.count=1;request.bytes=sizeof(received);request.data=(BYTE *)&received;
                peer_request(&request);peer_io(FALSE,&reply,CONSOLE_IO_REPLY_HEADER_BYTES);
                CHECK(reply.result && reply.state.count==1);
                request.sequence=7;request.operation=CONSOLE_IO_READ_INPUT;
                request.state.count=1;request.state.mode=CONSOLE_IO_INPUT_RETURNABLE;
                request.bytes=0;peer_request(&request);
                peer_io(FALSE,&reply,CONSOLE_IO_REPLY_HEADER_BYTES);
                CHECK(reply.result && reply.state.count==1 && reply.bytes==sizeof(received));
                peer_io(FALSE,&received,reply.bytes);
                CHECK(!memcmp(&received,&original,sizeof(received)));
                puts("PASS authenticated wire return preserves the exact key receipt");
            }
            request.sequence=round ? 4 : 8;request.operation=CONSOLE_IO_WRITE;request.bytes=1;
            request.data=(BYTE *)"!";
            peer_request(&request);
            peer_io(FALSE,&reply,CONSOLE_IO_REPLY_HEADER_BYTES);
            CHECK(reply.result && reply.sequence==(round ? 4u : 8u) && reply.state.count==1 && !reply.bytes);
            puts("PASS queued input is consumed and the following output completes on the real variable-record channel");
        }
    } else if(mode==2) {
        /* Real channel callback reads frontend policy under the I/O lock.
         * A request alone must not fabricate a DOS frame or open a Window. */
        unsigned selection;
        request.sequence=2;request.operation=CONSOLE_IO_WINDOW_QUERY;
        request.state.mode=CONSOLE_WINDOW_TEXT_FRAME_REQUIRED;
        for(selection=0;selection<3;++selection) {
            BOOL wanted=selection==1;
            ULONGLONG deadline=GetTickCount64()+5000;
            if(wanted) {
                const DWORD ctrl=LEFT_CTRL_PRESSED, both=ctrl|LEFT_ALT_PRESSED;
                INPUT_RECORD keys[]={
                    console_key(VK_CONTROL,0x1d,TRUE,ctrl),
                    console_key(VK_MENU,0x38,TRUE,both),
                    console_key('F',0x21,TRUE,both),
                    console_key('F',0x21,TRUE,both),
                    console_key('F',0x21,FALSE,both),
                    console_key(VK_MENU,0x38,FALSE,ctrl),
                    console_key(VK_CONTROL,0x1d,FALSE,0),
                    console_key('X',0x2d,TRUE,0)
                };
                console_io_input received[4];DWORD written;
                keys[7].Event.KeyEvent.uChar.UnicodeChar=L'x';
                CHECK(WriteConsoleInputW(channel->input,keys,2,&written) && written==2);
                CHECK(WaitForSingleObject(frontend_session_ready(test_frontend),50)==WAIT_TIMEOUT);
                CHECK(WriteConsoleInputW(channel->input,keys+2,6,&written) && written==6);
                CHECK(WaitForSingleObject(frontend_session_ready(test_frontend),5000)==WAIT_OBJECT_0);
                request.operation=CONSOLE_IO_PEEK_INPUT;request.state.mode=0;request.state.count=4;
                peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
                peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));
                if(!reply.result || reply.state.count!=1 || reply.bytes!=sizeof(console_io_input))
                    printf("CAF peek round=%u result=%lu count=%lu bytes=%lu status=%lu\n",
                        round,(DWORD)reply.result,(DWORD)reply.state.count,(DWORD)reply.bytes,(DWORD)reply.error);
                CHECK(reply.result && reply.state.count==1 && reply.bytes==sizeof(console_io_input));
                peer_io(FALSE,received,reply.bytes);++request.sequence;
                CHECK(received[0].event.key.virtual_key=='X'); /* Peek does not consume. */
                request.operation=CONSOLE_IO_READ_INPUT;
                peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
                peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));
                CHECK(reply.result && reply.state.count==1 && reply.bytes==sizeof(console_io_input));
                peer_io(FALSE,received,reply.bytes);++request.sequence;
                CHECK(received[0].event.key.virtual_key=='X' && received[0].event.key.character=='x');
                request.operation=CONSOLE_IO_WINDOW_QUERY;request.state.count=0;
                request.state.mode=CONSOLE_WINDOW_TEXT_FRAME_REQUIRED;
            } else CHECK(!frontend_session_display(test_frontend,FALSE));
            do {
                peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
                peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));
                CHECK(reply.result && !reply.bytes);++request.sequence;
                if(reply.state.left==wanted)break;
                Sleep(10);
            } while(GetTickCount64()<deadline);
             /* A frame request disables the guest's original stream output.
              * Console must retain that path and its scrollback. */
             CHECK(reply.state.left==wanted && !FindWindowW(L"LibKvmWindow",NULL));
        }
        /* Acknowledged normal output followed by peer EOF races owner stop. */
        CHECK(CloseHandle(peer));peer=NULL;
    } else if(mode==3) {
        request.sequence=2;request.bytes=CONSOLE_IO_MAX_DATA_BYTES+1;
        peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
        CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
        CHECK(GetExitCodeThread(thread,&exit_code) && exit_code==ERROR_INVALID_DATA);
        CHECK(WaitForSingleObject(ready,0)==WAIT_OBJECT_0);
    } else if(mode==4) {
        CHECK(TerminateProcess(child.hProcess,91));
        CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
        CHECK(GetExitCodeThread(thread,&exit_code) && exit_code==ERROR_PROCESS_ABORTED);
        CHECK(WaitForSingleObject(ready,0)==WAIT_OBJECT_0);
    } else if(mode==5) {
        HANDLE acquired=CreateEventW(NULL,TRUE,FALSE,NULL),contender;
        CHECK(acquired);
        request.sequence=2;request.operation=CONSOLE_IO_SNAPSHOT_BEGIN;
        peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));
        CHECK(reply.result && channel->snapshot_held);
        contender=CreateThread(NULL,0,snapshot_contender,acquired,0,NULL);CHECK(contender);
        CHECK(WaitForSingleObject(acquired,0)==WAIT_TIMEOUT);
        request.sequence=3;request.operation=CONSOLE_IO_SCREEN_INFO;
        peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));
        CHECK(reply.result && reply.state.width>0 && reply.state.height>0);
        CHECK(WaitForSingleObject(acquired,0)==WAIT_TIMEOUT);
        request.sequence=4;request.operation=CONSOLE_IO_SNAPSHOT_END;
        peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));
        CHECK(reply.result && !channel->snapshot_held);
        CHECK(WaitForSingleObject(acquired,5000)==WAIT_OBJECT_0);
        CHECK(WaitForSingleObject(contender,5000)==WAIT_OBJECT_0);
        CloseHandle(contender);ResetEvent(acquired);
        request.sequence=5;request.operation=CONSOLE_IO_SNAPSHOT_BEGIN;
        peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));
        CHECK(reply.result && channel->snapshot_held);
        contender=CreateThread(NULL,0,snapshot_contender,acquired,0,NULL);CHECK(contender);
        CHECK(WaitForSingleObject(acquired,0)==WAIT_TIMEOUT);
        if(round&1) {
            request.sequence=6;request.operation=38; /* Retired peer activation. */
            peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
            CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
            CHECK(GetExitCodeThread(thread,&exit_code) && exit_code==ERROR_INVALID_DATA);
        } else { CloseHandle(peer);peer=NULL; }
        CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
        CHECK(WaitForSingleObject(acquired,5000)==WAIT_OBJECT_0);
        CHECK(WaitForSingleObject(contender,5000)==WAIT_OBJECT_0);
        CloseHandle(contender);CloseHandle(acquired);
        CHECK(!channel->snapshot_held);
        if(!round)puts("PASS channel snapshot blocks concurrent screen owner until END; EOF and invalid activation release held lock");
    }
    if(mode==6) {
        HANDLE committed;WCHAR cell;DWORD count;
        console_io_cell replacement={'R',0x4f};
        request.sequence=2;request.operation=CONSOLE_IO_PUBLICATION_BEGIN;
        peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));CHECK(reply.result);
        request.sequence=3;request.operation=CONSOLE_IO_WRITE_CELLS_W;
        request.state.width=request.state.height=1;request.bytes=sizeof(replacement);
        memcpy(request.data,&replacement,sizeof(replacement));
        peer_request(&request);
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));CHECK(reply.result);
        CloseHandle(peer);peer=NULL;
        CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
        CHECK(!channel->publication_surface);
        CHECK(!frontend_session_logical_console(test_frontend,&committed));
        CHECK(ReadConsoleOutputCharacterW(committed,&cell,1,(COORD){0,0},&count) && count==1 && cell==L'K');
        CloseHandle(committed);
        fprintf(private_report ? private_report : stdout,"PASS real pipe EOF aborts unpublished channel grid without replacing committed cells\n");
    }
    if(mode==3 || mode==4) {
        OVERLAPPED io={0};BYTE byte;DWORD done=0,error;
        io.hEvent=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(io.hEvent);
        CHECK(!ReadFile(peer,&byte,1,&done,&io));error=GetLastError();
        if(error==ERROR_IO_PENDING) {
            CHECK(WaitForSingleObject(io.hEvent,5000)==WAIT_OBJECT_0);
            CHECK(!GetOverlappedResult(peer,&io,&done,FALSE));error=GetLastError();
        }
        CHECK(error==ERROR_BROKEN_PIPE && done==0);
        CloseHandle(io.hEvent);
    }
    started=GetTickCount64();
    CHECK(!frontend_base_channel_stop(&scope.base));
    CHECK(GetTickCount64()-started<5000);
    CHECK(WaitForSingleObject(thread,0)==WAIT_OBJECT_0);
    CHECK(GetExitCodeThread(thread,&exit_code) && exit_code!=STILL_ACTIVE && exit_code!=0);
    CHECK(WaitForSingleObject(ready,0)==WAIT_OBJECT_0);
    CloseHandle(thread);CloseHandle(ready);
    if(child.hProcess) {CloseHandle(child.hThread);CloseHandle(child.hProcess);}
    if(peer) {CloseHandle(peer);peer=NULL;}
    if(mode==4) { DWORD handles,written;COORD origin={0,0};
        CHECK(GetProcessHandleCount(GetCurrentProcess(),&handles));
        printf("completed graphics/channel round=%u handles=%lu tick=%llu\n",round,handles,GetTickCount64());
        CHECK(WriteConsoleOutputCharacterW(GetStdHandle(STD_OUTPUT_HANDLE),L"K",1,origin,&written)); }
}
static void wait_initial_window_resources(void)
{
    DWORD previous,current,quiet=0;ULONGLONG deadline=GetTickCount64()+10000;
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&previous));
    /* The first Window starts OS text-input initialization after it closes.
     * No channels run during this bounded warm-up. Subsequent Window/channel
     * cycles still require exact handle equality, without a leak allowance. */
    do {
        Sleep(100);CHECK(GetProcessHandleCount(GetCurrentProcess(),&current));
        quiet=current==previous ? quiet+1 : 0;previous=current;
        if(quiet==20)return;
    } while(GetTickCount64()<deadline);
    CHECK(FALSE);
}
static void test_dos_geometry_handoff(HANDLE canonical,SHORT rows)
{
    frontend_session *frontend=NULL;
    HANDLE input,output,active;
    CONSOLE_SCREEN_BUFFER_INFO final;
    CONSOLE_CURSOR_INFO shape,changed,restored;
    SMALL_RECT tiny={0,0,0,0},full={0,0,79,29},dos_view={0,0,79,rows-1};
    COORD outer_size={80,30},dos_size={80,rows};
    COORD old_cursor={0,29},dos_cursor={0,rows-1},old_cell={0,29};
    WCHAR cell;DWORD written,mode,restored_mode;

    /* This is a private Console API fixture, not a synthesized terminal.
     * The caller presents 80x30; the DOS mode switch retains the original
     * cursor-containing tail without reflowing any of its cells. */
    CHECK(SetConsoleActiveScreenBuffer(canonical));
    CHECK(SetConsoleWindowInfo(canonical,TRUE,&tiny));
    CHECK(opennt_console_resize_grid(canonical,&outer_size,GRID_ABSOLUTE,NULL));
    CHECK(SetConsoleWindowInfo(canonical,TRUE,&full));
    CHECK(WriteConsoleOutputCharacterW(canonical,L"C",1,old_cell,&written) && written==1);
    CHECK(SetConsoleCursorPosition(canonical,old_cursor));
    CHECK(GetConsoleCursorInfo(canonical,&shape));
    CHECK(!frontend_session_create(&frontend));
    CHECK(!frontend_session_console(frontend,&input,&output));
    CHECK(SetConsoleWindowInfo(canonical,TRUE,&dos_view));
    CHECK(opennt_console_resize_grid(canonical,&dos_size,GRID_ABSOLUTE,NULL));
    CHECK(SetConsoleCursorPosition(canonical,dos_cursor));
    changed=shape;changed.bVisible=!shape.bVisible;
    CHECK(SetConsoleCursorInfo(canonical,&changed));
    CHECK(GetConsoleMode(input,&mode));
    CHECK(SetConsoleMode(input,mode^ENABLE_PROCESSED_INPUT));
    CHECK(!frontend_session_destroy(frontend));
    CHECK(GetConsoleScreenBufferInfo(canonical,&final));
    CHECK(final.dwSize.X==80 && final.dwSize.Y==rows &&
        final.srWindow.Left==0 && final.srWindow.Right==79 &&
        final.srWindow.Top==0 && final.srWindow.Bottom==rows-1 &&
        final.dwCursorPosition.X==0 && final.dwCursorPosition.Y==rows-1);
    CHECK(ReadConsoleOutputCharacterW(canonical,&cell,1,dos_cursor,&written) &&
        written==1 && cell==L'C');
    CHECK(GetConsoleCursorInfo(canonical,&restored));
    CHECK(restored.dwSize==shape.dwSize && restored.bVisible==shape.bVisible);
    CHECK(GetConsoleMode(input,&restored_mode) && restored_mode==mode);
    /* CONOUT$ opened after teardown must address the canonical active
     * buffer, not the temporary Window presentation surface. */
    active=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    CHECK(active!=INVALID_HANDLE_VALUE);
    CHECK(ReadConsoleOutputCharacterW(active,&cell,1,dos_cursor,&written) &&
        written==1 && cell==L'C');
    CloseHandle(active);CloseHandle(output);CloseHandle(input);
}
static void test_native_projected_viewport(HANDLE output)
{
    frontend_console owner={0};console_io_request request={0};console_io_reply reply;
    SMALL_RECT logical={0,0,79,27};CONSOLE_SCREEN_BUFFER_INFO info;DWORD count;WCHAR cell;
    CHECK(SetConsoleWindowInfo(output,TRUE,&(SMALL_RECT){0,0,79,29}));
    CHECK(SetConsoleScreenBufferSize(output,(COORD){80,30}));
    CHECK(WriteConsoleOutputCharacterW(output,L"N",1,(COORD){0,29},&count) && count==1);
    owner.output=output;owner.logical_window=&logical;
    request.operation=CONSOLE_IO_WINDOW_RECT;request.state.mode=1;
    request.state.top=2;request.state.right=79;request.state.bottom=29;
    CHECK(!actual_dispatch(&owner,&request,&reply) && !reply.error);
    CHECK(GetConsoleScreenBufferInfo(output,&info) && info.dwSize.Y==30);
    CHECK(logical.Top==2 && logical.Bottom==29);
    request.operation=CONSOLE_IO_CURSOR_POSITION;
    request.state.x=0;request.state.y=29;
    CHECK(!actual_dispatch(&owner,&request,&reply) && !reply.error);
    CHECK(GetConsoleScreenBufferInfo(output,&info) && info.dwCursorPosition.Y==29);
    CHECK(ReadConsoleOutputCharacterW(output,&cell,1,(COORD){0,29},&count) && count==1 && cell==L'N');
    /* A genuine storage shrink must still work for native full-screen TUIs. */
    request.operation=CONSOLE_IO_BUFFER_SIZE;
    request.state.width=80;request.state.height=25;
    CHECK(!actual_dispatch(&owner,&request,&reply) && !reply.error);
    CHECK(GetConsoleScreenBufferInfo(output,&info) && info.dwSize.Y==25 && info.dwCursorPosition.Y==24);
    fprintf(private_report ? private_report : stdout,
        "PASS native viewport metadata preserves storage/last-row cursor; explicit TUI shrink remains valid\n");
}
/* A DOS logical viewport can already match the native alternate screen while
 * the canonical Console still has the larger caller viewport. A WINDOW_RECT
 * acknowledgment must cover the real physical projection before BUFFER_SIZE. */
static void test_native_geometry_projection(SHORT rows)
{
    frontend_console owner={0};
    console_io_request request={0};console_io_reply reply;
    SMALL_RECT logical={0,0,79,(SHORT)(rows-1)},large={0,0,79,29};
    CONSOLE_SCREEN_BUFFER_INFO info;
    WCHAR cell;DWORD count;
    HANDLE output=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
    CHECK(output!=INVALID_HANDLE_VALUE);
    CHECK(GetConsoleScreenBufferInfo(output,&info));
    CHECK(SetConsoleScreenBufferSize(output,(COORD){max(info.dwSize.X,80),max(info.dwSize.Y,60)}));
    if(!SetConsoleWindowInfo(output,TRUE,&large)) {
        DWORD error=GetLastError();COORD largest=GetLargestConsoleWindowSize(output);
        CHECK(GetConsoleScreenBufferInfo(output,&info));
        fprintf(private_report ? private_report : stderr,
            "fixture canvas failed error=%lu buffer=%d,%d window=%d,%d,%d,%d largest=%d,%d\n",
            error,info.dwSize.X,info.dwSize.Y,info.srWindow.Left,info.srWindow.Top,
            info.srWindow.Right,info.srWindow.Bottom,largest.X,largest.Y);
        SetLastError(error);CHECK(FALSE);
    }
    CHECK(SetConsoleScreenBufferSize(output,(COORD){80,60}));
    CHECK(WriteConsoleOutputCharacterW(output,L"P",1,(COORD){7,17},&count) && count==1);
    CHECK(SetConsoleCursorPosition(output,(COORD){3,11}));
    owner.output=output;owner.logical_window=&logical;
    request.operation=CONSOLE_IO_WINDOW_RECT;request.state.mode=1;
    request.state.right=logical.Right;request.state.bottom=logical.Bottom;
    CHECK(!actual_dispatch(&owner,&request,&reply) && !reply.error);
    CHECK(GetConsoleScreenBufferInfo(output,&info));
    CHECK(!memcmp(&info.srWindow,&large,sizeof(large)));
    CHECK(logical.Bottom==rows-1 && info.dwSize.Y==60);
    CHECK(info.dwCursorPosition.X==3 && info.dwCursorPosition.Y==11);
    /* A second identical request is a verified no-op, not a cached guess. */
    CHECK(!actual_dispatch(&owner,&request,&reply) && !reply.error);
    request.operation=CONSOLE_IO_BUFFER_SIZE;
    request.state.width=80;request.state.height=rows;
    CHECK(!actual_dispatch(&owner,&request,&reply) && !reply.error);
    CHECK(GetConsoleScreenBufferInfo(output,&info) && info.dwSize.X==80 && info.dwSize.Y==rows);
    CHECK(ReadConsoleOutputCharacterW(output,&cell,1,(COORD){7,17},&count) && count==1 && cell==L'P');
    CHECK(info.dwCursorPosition.X==3 && info.dwCursorPosition.Y==11);
    request.operation=CONSOLE_IO_WINDOW_RECT;
    request.state.bottom=rows;
    CHECK(!actual_dispatch(&owner,&request,&reply) && reply.error==ERROR_INVALID_PARAMETER);
    CHECK(logical.Bottom==rows-1);
    request.operation=CONSOLE_IO_BUFFER_SIZE;
    request.state.height=60;
    CHECK(!actual_dispatch(&owner,&request,&reply) && !reply.error);
    request.operation=CONSOLE_IO_WINDOW_RECT;
    request.state.bottom=29;
    CHECK(!actual_dispatch(&owner,&request,&reply) && !reply.error);
    CHECK(GetConsoleScreenBufferInfo(output,&info) && info.dwSize.Y==60 && logical.Bottom==29);
    CHECK(ReadConsoleOutputCharacterW(output,&cell,1,(COORD){7,17},&count) && count==1 && cell==L'P');
    CHECK(info.dwCursorPosition.X==3 && info.dwCursorPosition.Y==11);
    test_native_projected_viewport(output);
    CloseHandle(output);
    fprintf(private_report ? private_report : stdout,
        "PASS native logical/physical 80x30 -> 80x%d projection, repeat, shrink/grow, cells/cursor and invalid rectangle\n",rows);
}
static void test_native_seed_origin(HANDLE canonical)
{
    frontend_session *frontend=NULL;
    frontend_console owner={0};
    console_io_request request={0};console_io_reply reply;
    CONSOLE_SCREEN_BUFFER_INFO info;
    SMALL_RECT tiny={0,0,0,0},view={4,2,83,29},*logical;
    DWORD mode,written;WCHAR cell;
    HANDLE input,output;
    CHECK(SetConsoleActiveScreenBuffer(canonical));
    CHECK(SetConsoleWindowInfo(canonical,TRUE,&tiny));
    CHECK(SetConsoleScreenBufferSize(canonical,(COORD){120,100}));
    CHECK(SetConsoleCursorPosition(canonical,(COORD){4,29}));
    CHECK(SetConsoleWindowInfo(canonical,TRUE,&view));
    CHECK(GetConsoleMode(canonical,&mode));
    CHECK(SetConsoleMode(canonical,mode|ENABLE_VIRTUAL_TERMINAL_PROCESSING));
    CHECK(WriteConsoleOutputCharacterW(canonical,L"K",1,(COORD){83,2},&written) && written==1);
    CHECK(!frontend_session_create(&frontend));
    CHECK(!frontend_session_console(frontend,&input,&output));
    logical=frontend_session_text_region(frontend);
    CHECK(!test_bind(frontend,&owner,TRUE,FALSE));
    CloseHandle(output);
    CHECK(!frontend_session_logical_console(frontend,&output));
    owner.output=output;owner.logical_window=logical;
    request.operation=CONSOLE_IO_SCREEN_INFO;
    CHECK(!actual_dispatch(&owner,&request,&reply) && !reply.error);
    CHECK(reply.state.left==4 && reply.state.top==2 &&
        reply.state.right==83 && reply.state.bottom==29 &&
        reply.state.x==4 && reply.state.y==29);
    CHECK(GetConsoleScreenBufferInfo(canonical,&info));
    CHECK(!memcmp(&info.srWindow,&view,sizeof(view)) && info.dwSize.X==120 && info.dwSize.Y==100);
    CHECK(ReadConsoleOutputCharacterW(canonical,&cell,1,(COORD){83,2},&written) && written==1 && cell==L'K');
    CHECK(GetConsoleMode(canonical,&written) && written==(mode|ENABLE_VIRTUAL_TERMINAL_PROCESSING));
    CHECK(WriteConsoleW(canonical,L"S10-SEED\r\n",10,&written,NULL) && written==10);
    CHECK(GetConsoleScreenBufferInfo(canonical,&info) &&
        info.dwCursorPosition.X==0 && info.dwCursorPosition.Y==30);
    CHECK(!test_bind(frontend,&owner,FALSE,FALSE));
    CHECK(!frontend_session_destroy(frontend));
    CHECK(GetConsoleScreenBufferInfo(canonical,&info) && info.dwCursorPosition.Y==30);
    CHECK(SetConsoleMode(canonical,mode));
    CloseHandle(output);CloseHandle(input);
    fprintf(private_report ? private_report : stdout,
        "PASS native seed absolute origin, unchanged logical extent/grid/cursor/VT, real CRLF and teardown\n");
}
static void test_dos_conversion_thresholds(void)
{
    const SHORT heights[]={23,24,26,27,30,35,36,46,47,50};
    const SHORT expected[]={22,25,25,28,28,28,43,43,50,50};
    for(unsigned index=0;index<sizeof(heights)/sizeof(*heights);++index) {
        HANDLE output=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
        CONSOLE_SCREEN_BUFFER_INFO info;SMALL_RECT physical={0,0,79,19};
        SMALL_RECT logical={0,0,79,heights[index]-1};DWORD count;WCHAR cell;
        CHECK(output!=INVALID_HANDLE_VALUE);
        /* New buffers inherit the canonical viewport, including its width
         * and origin. Shrink it before requesting this fixture's80x60 buffer;
         * a previous viewport wider than80 cannot fit that buffer. */
        CHECK(SetConsoleWindowInfo(output,TRUE,&(SMALL_RECT){0,0,0,0}));
        CHECK(SetConsoleScreenBufferSize(output,(COORD){80,60}));
        CHECK(SetConsoleWindowInfo(output,TRUE,&physical));
        CHECK(SetConsoleScreenBufferSize(output,(COORD){80,heights[index]}));
        for(SHORT row=0;row<heights[index];++row) {
            WCHAR marker=L'A'+row%26;
            CHECK(WriteConsoleOutputCharacterW(output,&marker,1,(COORD){0,row},&count) && count==1);
        }
        CHECK(SetConsoleCursorPosition(output,(COORD){0,heights[index]-1}));
        CHECK(!test_prepare_vga(output,&logical));
        CHECK(GetConsoleScreenBufferInfo(output,&info) && info.dwSize.X==80 &&
            info.dwSize.Y==expected[index] && info.dwCursorPosition.Y==min(heights[index]-1,expected[index]-1));
        CHECK(logical.Top==0 && logical.Bottom==expected[index]-1);
        CHECK(ReadConsoleOutputCharacterW(output,&cell,1,(COORD){0,0},&count) && count==1 &&
            cell==L'A'+max(0,heights[index]-expected[index])%26);
        if(expected[index]>heights[index])
            CHECK(ReadConsoleOutputCharacterW(output,&cell,1,(COORD){0,expected[index]-1},&count) && count==1 && cell==L' ');
        CloseHandle(output);
    }
    fprintf(private_report ? private_report : stdout,
        "PASS ten original VGA height thresholds; cursor-containing row retention and blank growth\n");
}
typedef struct publication_read_case {
    WCHAR cell;
    CONSOLE_SCREEN_BUFFER_INFO info;
    DWORD error;
} publication_read_case;
static DWORD WINAPI publication_reader(void *context)
{
    publication_read_case *read=context;
    HANDLE logical=NULL;DWORD count;
    frontend_session_snapshot_begin(test_frontend);
    read->error=frontend_session_logical_console(test_frontend,&logical);
    if(!read->error && (!ReadConsoleOutputCharacterW(logical,&read->cell,1,
        (COORD){0,2},&count) || count!=1 || !GetConsoleScreenBufferInfo(logical,&read->info)))
        read->error=GetLastError() ? GetLastError() : ERROR_READ_FAULT;
    if(logical)CloseHandle(logical);
    frontend_session_snapshot_end(test_frontend);
    return read->error;
}
static void test_title_handoff(void)
{
    frontend_console a={0},b={0};char original[CONSOLE_IO_TITLE_BYTES],title[CONSOLE_IO_TITLE_BYTES];
    a.root=b.root=test_frontend;
    GetConsoleTitleA(original,sizeof(original));
    CHECK(SetConsoleTitleA("root title"));
    CHECK(!activate(&a,TRUE));
    CHECK(!handoff_title(&a,title,sizeof(title)) && !strcmp(title,"root title"));
    CHECK(!frontend_channel_enter(&a,FALSE));publish_title(&a,"parent title");leave(&a);
    CHECK(!activate(&a,FALSE));
    CHECK(!activate(&b,TRUE));
    CHECK(!handoff_title(&b,title,sizeof(title)) && !strcmp(title,"parent title"));
    CHECK(!frontend_channel_enter(&b,FALSE));publish_title(&b,"child title");leave(&b);
    CHECK(!activate(&b,FALSE));
    CHECK(!activate(&a,TRUE));
    CHECK(!handoff_title(&a,title,sizeof(title)) && !strcmp(title,"parent title"));
    CHECK(!activate(&a,FALSE));
    CHECK(!frontend_session_park(test_frontend));
    CHECK(SetConsoleTitleA("new root title"));
    CHECK(!activate(&b,TRUE));
    CHECK(!handoff_title(&b,title,sizeof(title)) && !strcmp(title,"new root title"));
    CHECK(!activate(&b,FALSE));
    CHECK(SetConsoleTitleA(original));
    frontend_session_forget(test_frontend,&a);frontend_session_forget(test_frontend,&b);
    fprintf(private_report ? private_report : stdout,
        "PASS title handoff: root, nested owner, restored owner and parked root\n");
}
static void test_prepare_operation(void)
{
    frontend_console channel={0};console_io_request request={0};console_io_reply reply;
    CONSOLE_SCREEN_BUFFER_INFO info;
    channel.root=test_frontend;
    request.operation=CONSOLE_IO_PREPARE_TEXT_REGION;request.state.width=100;request.state.height=35;
    CHECK(!actual_dispatch(&channel,&request,&reply) && !reply.result && reply.error==ERROR_NOT_READY);
    CHECK(!activate(&channel,TRUE)); /* Local application of an NTSRV grant. */
    CHECK(!actual_dispatch(&channel,&request,&reply) && reply.result);
    CHECK(GetConsoleScreenBufferInfo(channel.output,&info) && info.dwSize.X==100 && info.dwSize.Y==35);
    request.state.width=0;
    CHECK(actual_dispatch(&channel,&request,&reply)==ERROR_INVALID_DATA);
    CHECK(GetConsoleScreenBufferInfo(channel.output,&info) && info.dwSize.X==100 && info.dwSize.Y==35);
    CHECK(!activate(&channel,FALSE));
    frontend_session_forget(test_frontend,&channel);
    fprintf(private_report ? private_report : stdout,
        "PASS RPC-only activation and exact text-region request: inactive denied, invalid geometry preserves state\n");
}
static void test_standalone_text(BOOL native,BOOL styled)
{
    frontend_console channel={0};
    console_video_description description={0};
    console_text_style *style;
    BYTE *payload,*text;
    HANDLE logical;
    DWORD count,index,bytes,step=styled ? 3 : 2;
    WCHAR cell;WORD attribute;
    channel.root=test_frontend;
    CHECK(!test_bind(test_frontend,&channel,TRUE,!native));
    CHECK(!borrow_grid(&channel));
    description.kind=CONSOLE_VIDEO_TEXT_FRAME;
    description.width=80;description.height=25;description.stride=80*step;
    description.bytes=sizeof(console_text_style)+description.stride*25;
    bytes=description.bytes;
    payload=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,bytes);CHECK(payload);
    style=(console_text_style *)payload;style->font_height=16;
    style->cursor_visible=1;style->cursor_column=3;style->cursor_row=24;style->cursor_height=4;
    text=payload+sizeof(*style);
    for(index=0;index<80*25;++index){text[index*step]=' ';text[index*step+1]=7;}
    text[0]='K';text[1]=0x1e;if(styled)text[2]=CONSOLE_TEXT_UNDERLINE;
    CHECK(!frontend_channel_enter(&channel,TRUE));
    CHECK(!frontend_video_begin(frontend_console_video(&channel),1,&description));
    CHECK(!video_data(&channel,1,0,payload,bytes/2));
    CHECK(!frontend_console_video(&channel)->pixels && frontend_console_video(&channel)->pending && !frontend_console_video(&channel)->pending_validated);
    CHECK(!video_data(&channel,1,bytes/2,payload+bytes/2,bytes-bytes/2));
    CHECK(frontend_console_video(&channel)->published_serial==1 && !frontend_console_video(&channel)->pending && !channel.publication_terminal_error);
    CHECK(!frontend_session_logical_console(test_frontend,&logical));
    CHECK(ReadConsoleOutputCharacterW(logical,&cell,1,(COORD){0,0},&count) && count==1 && cell==L'K');
    CHECK(ReadConsoleOutputAttribute(logical,&attribute,1,(COORD){0,0},&count) && count==1 &&
        attribute==(WORD)(0x1e|(styled ? COMMON_LVB_UNDERSCORE : 0)));
    if(styled) {
        /* A bad optional style cannot replace either the committed frame
         * or grid; the type-neutral validator still rejects it. */
        text[2]=CONSOLE_TEXT_STYLE_MASK+1;
        CHECK(!frontend_video_begin(frontend_console_video(&channel),2,&description));
        CHECK(video_data(&channel,2,0,payload,bytes)==ERROR_INVALID_DATA);
        CHECK(frontend_console_video(&channel)->published_serial==1 && !frontend_console_video(&channel)->pending);
        CHECK(ReadConsoleOutputCharacterW(logical,&cell,1,(COORD){0,0},&count) && cell==L'K');
    }
    CloseHandle(logical);
    leave(&channel);
    CHECK(!test_bind(test_frontend,&channel,FALSE,FALSE));
    frontend_session_forget(test_frontend,&channel);
    frontend_video_dispose(frontend_console_video(&channel));HeapFree(GetProcessHeap(),0,payload);

    fprintf(private_report ? private_report : stdout,
        "PASS standalone text kind=%u styled=%u committed glyph/attribute, optional underline and malformed-style preservation\n",
        (unsigned)native,(unsigned)styled);
}
#ifdef NTCON_FRAME_FAILURE_TEST
static void test_projection_failure_pipe(BOOL batch)
{
    frontend_session_service scope={0};
    frontend_console *channel;
    console_io_request request={0};console_io_reply reply;
    console_video_description description={0};
    console_text_style *style;
    BYTE *payload,*text;HANDLE worker;
    DWORD bytes,index,offset,count,code;WCHAR cell;
    expected_request=batch ? 922 : 921;
    CHECK(DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),&worker,SYNCHRONIZE,FALSE,0));
    channel=open_test_channel(&scope,worker);
    CHECK(!activate(channel,TRUE));
    CHECK(!prepare_text(channel,(COORD){80,25}));
    request.version=CONSOLE_IO_VERSION;request.generation=fixture_frontend.generation;
    if(batch) {
        request.sequence++;request.operation=CONSOLE_IO_PUBLICATION_BEGIN;
        peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));CHECK(reply.result);
        CHECK(!frontend_channel_enter(channel,TRUE));
        CHECK(SetConsoleCursorPosition(channel->output,(COORD){0,0}));
        CHECK(WriteConsoleOutputCharacterW(channel->output,L"P",1,(COORD){0,0},&count));
        leave(channel);
    }
    description.kind=CONSOLE_VIDEO_TEXT_FRAME;description.width=80;description.height=25;
    description.stride=160;bytes=description.bytes=sizeof(*style)+160*25;
    payload=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,bytes);CHECK(payload);
    style=(console_text_style *)payload;style->font_height=16;
    style->cursor_visible=1;style->cursor_height=4;
    text=payload+sizeof(*style);
    for(index=0;index<80*25;++index){text[index*2]=' ';text[index*2+1]=7;}
    text[0]='P';
    request.sequence++;request.operation=CONSOLE_IO_VIDEO_BEGIN;
    request.state.mode=1;request.bytes=sizeof(description);
    request.data=(BYTE *)&description;
    peer_request(&request);
    peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));CHECK(reply.result);
    for(offset=0;offset<bytes;offset+=count) {
        count=min(bytes-offset,CONSOLE_IO_MAX_DATA_BYTES);
        request.sequence++;request.operation=CONSOLE_IO_VIDEO_DATA;
        request.state.count=offset;request.bytes=count;request.data=payload+offset;
        if(!batch && offset+count==bytes)InterlockedExchange(&arm_pipe_projection,1);
        peer_request(&request);
        if(offset+count==bytes) {
            peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));
            CHECK(reply.result==(BOOL)batch);
        }
    }
    if(batch) {
        request.sequence++;request.operation=CONSOLE_IO_PUBLICATION_END;request.bytes=0;
        InterlockedExchange(&arm_pipe_projection,1);
        peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));CHECK(!reply.result);
    }
    CHECK(reply.error==ERROR_WRITE_FAULT && !arm_pipe_projection);
    CHECK(WaitForSingleObject(scope.base.reader,3000)==WAIT_OBJECT_0);
    CHECK(GetExitCodeThread(scope.base.reader,&code) && code==ERROR_WRITE_FAULT);
    CHECK(channel->publication_terminal_error==ERROR_WRITE_FAULT && !channel->publication_surface);
    CHECK(!frontend_session_enter(test_frontend,channel));
    CHECK(test_frontend->video==frontend_console_video(channel) && frontend_console_video(channel)->published_serial==1);
    CHECK(ReadConsoleOutputCharacterW(test_frontend->logical_surface,&cell,1,(COORD){0,0},&count) && cell==L'P');
    CHECK(frontend_console_video(channel)->pixels[sizeof(*style)]=='P');
    frontend_session_leave(test_frontend);
    CHECK(!PeekNamedPipe(peer,NULL,0,NULL,&count,NULL) && GetLastError()==ERROR_BROKEN_PIPE);
    CloseHandle(peer);peer=NULL;
    CHECK(!frontend_base_channel_stop(&scope.base));HeapFree(GetProcessHeap(),0,payload);
    fprintf(private_report ? private_report : stdout,
        "PASS real pipe postcommit projection failure batch=%u: error reply, coherent grid/frame, terminal thread and EOF, no unsafe retry\n",(unsigned)batch);
}
static void test_failed_text_commit(BOOL styled)
{
    frontend_console channel={0};
    console_video_description description={0};
    console_text_configuration saved_configuration;
    CONSOLE_SCREEN_BUFFER_INFO before,after;
    console_text_style *style;
    BYTE *payload,*text,*previous;
    HANDLE old_surface;
    DWORD bytes,count,index,revision,step=styled ? 3 : 2;
    WCHAR cell;WORD attribute;
    channel.root=test_frontend;
    CHECK(!test_bind(test_frontend,&channel,TRUE,FALSE));
    CHECK(!borrow_grid(&channel));
    CHECK(!frontend_channel_enter(&channel,TRUE));
    description.kind=CONSOLE_VIDEO_TEXT_FRAME;
    description.width=80;description.height=25;description.stride=80*step;
    bytes=description.bytes=sizeof(*style)+description.stride*25;
    payload=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,bytes);CHECK(payload);
    style=(console_text_style *)payload;style->font_height=16;
    style->cursor_visible=1;style->cursor_column=3;style->cursor_row=24;style->cursor_height=4;
    text=payload+sizeof(*style);
    for(index=0;index<80*25;++index){text[index*step]=' ';text[index*step+1]=7;}
    text[0]='K';text[1]=0x1e;if(styled)text[2]=CONSOLE_TEXT_UNDERLINE;
    CHECK(!frontend_video_begin(frontend_console_video(&channel),1,&description));
    CHECK(!video_data(&channel,1,0,payload,bytes));
    previous=frontend_console_video(&channel)->pixels;old_surface=test_frontend->logical_surface;
    revision=test_frontend->text_revision;saved_configuration=test_frontend->text_configuration;
    CHECK(GetConsoleScreenBufferInfo(old_surface,&before));

    text[0]='Z';style->cursor_column=1;style->cursor_row=0;style->font_height=8;
    CHECK(!frontend_video_begin(frontend_console_video(&channel),2,&description));
    fail_frame_allocation=TRUE;
    CHECK(video_data(&channel,2,0,payload,bytes)==ERROR_NOT_ENOUGH_MEMORY);
    CHECK(!fail_frame_allocation && !channel.publication_terminal_error);
    CHECK(frontend_console_video(&channel)->pixels==previous && frontend_console_video(&channel)->published_serial==1);
    CHECK(!frontend_console_video(&channel)->pending && frontend_console_video(&channel)->serial==2);
    CHECK(test_frontend->logical_surface==old_surface && test_frontend->video==frontend_console_video(&channel));
    CHECK(test_frontend->text_revision==revision &&
        !memcmp(&test_frontend->text_configuration,&saved_configuration,sizeof(saved_configuration)));
    CHECK(GetConsoleScreenBufferInfo(old_surface,&after) &&
        !memcmp(&before.dwSize,&after.dwSize,sizeof(before.dwSize)) &&
        !memcmp(&before.dwCursorPosition,&after.dwCursorPosition,sizeof(before.dwCursorPosition)));
    CHECK(ReadConsoleOutputCharacterW(old_surface,&cell,1,(COORD){0,0},&count) && cell==L'K');
    CHECK(ReadConsoleOutputAttribute(old_surface,&attribute,1,(COORD){0,0},&count) &&
        attribute==(WORD)(0x1e|(styled ? COMMON_LVB_UNDERSCORE : 0)));
    CHECK(frontend_video_begin(frontend_console_video(&channel),2,&description)==ERROR_INVALID_DATA);

    /* Revision exhaustion is another precommit failure, before any grid or
     * frame swap. The test alters only the real instance's boundary counter. */
    test_frontend->text_revision=UINT32_MAX;
    CHECK(!frontend_video_begin(frontend_console_video(&channel),3,&description));
    CHECK(video_data(&channel,3,0,payload,bytes)==ERROR_ARITHMETIC_OVERFLOW);
    CHECK(test_frontend->logical_surface==old_surface && frontend_console_video(&channel)->pixels==previous);
    CHECK(!frontend_console_video(&channel)->pending && frontend_console_video(&channel)->published_serial==1);
    CHECK(!channel.publication_terminal_error &&
        !memcmp(&test_frontend->text_configuration,&saved_configuration,sizeof(saved_configuration)));
    test_frontend->text_revision=revision;
    CHECK(!frontend_video_begin(frontend_console_video(&channel),4,&description));
    CHECK(!video_data(&channel,4,0,payload,bytes));
    CHECK(frontend_console_video(&channel)->published_serial==4 && !frontend_console_video(&channel)->pending);
    CHECK(ReadConsoleOutputCharacterW(channel.output,&cell,1,(COORD){0,0},&count) && cell==L'Z');
    CHECK(GetConsoleScreenBufferInfo(channel.output,&after) && after.dwCursorPosition.X==1 && after.dwCursorPosition.Y==0);
    /* A staged batch must not consume its private grid before font metadata
     * is admitted. Failure leaves the old complete grid/frame available to
     * the renderer; abort returns its ownership to the channel. */
    old_surface=test_frontend->logical_surface;
    revision=test_frontend->text_revision;saved_configuration=test_frontend->text_configuration;
    previous=frontend_console_video(&channel)->pixels;
    CHECK(!publication(&channel,CONSOLE_IO_PUBLICATION_BEGIN));
    CHECK(WriteConsoleOutputCharacterW(channel.output,L"Y",1,(COORD){0,0},&count));
    text[0]='Y';style->font_height=16;
    CHECK(!frontend_video_begin(frontend_console_video(&channel),5,&description));
    CHECK(!video_data(&channel,5,0,payload,bytes));
    test_frontend->text_revision=UINT32_MAX;
    CHECK(publication(&channel,CONSOLE_IO_PUBLICATION_END)==ERROR_ARITHMETIC_OVERFLOW);
    CHECK(channel.publication_surface && !channel.publication_terminal_error);
    CHECK(test_frontend->logical_surface==old_surface && test_frontend->video==&channel.video);
    CHECK(channel.video.pixels==previous && channel.video.published_serial==4);
    CHECK(!memcmp(&test_frontend->text_configuration,&saved_configuration,sizeof(saved_configuration)));
    CHECK(ReadConsoleOutputCharacterW(old_surface,&cell,1,(COORD){0,0},&count) && cell==L'Z');
    CHECK(!publication(&channel,CONSOLE_IO_PUBLICATION_ABORT));
    CHECK(test_frontend->video==frontend_console_video(&channel) && frontend_console_video(&channel)->pixels==previous);
    CHECK(frontend_console_video(&channel)->serial==5 && frontend_console_video(&channel)->published_serial==4);
    test_frontend->text_revision=revision;
    CHECK(!publication(&channel,CONSOLE_IO_PUBLICATION_BEGIN));
    CHECK(WriteConsoleOutputCharacterW(channel.output,L"Y",1,(COORD){0,0},&count));
    CHECK(!frontend_video_begin(frontend_console_video(&channel),6,&description));
    CHECK(!video_data(&channel,6,0,payload,bytes));
    CHECK(!publication(&channel,CONSOLE_IO_PUBLICATION_END));
    CHECK(!channel.publication_surface && !channel.video.pixels && !channel.publication_terminal_error);
    CHECK(test_frontend->video==frontend_console_video(&channel) && frontend_console_video(&channel)->published_serial==6);
    CHECK(ReadConsoleOutputCharacterW(channel.output,&cell,1,(COORD){0,0},&count) && cell==L'Y');
    /* A committed geometry conversion must detach the old frame even if
     * canonical projection fails; the transport must not silently continue. */
    fail_projection_target=test_frontend->console_output;
    CHECK(prepare_text(&channel,(COORD){80,28})==ERROR_WRITE_FAULT);
    CHECK(!fail_projection_target && channel.publication_terminal_error==ERROR_WRITE_FAULT);
    CHECK(!test_frontend->video && !test_frontend->committed_video_serial);
    CHECK(GetConsoleScreenBufferInfo(test_frontend->logical_surface,&after));
    CHECK(after.dwSize.X==80 && after.dwSize.Y==28);
    CHECK(ReadConsoleOutputCharacterW(test_frontend->logical_surface,&cell,1,(COORD){0,0},&count) && cell==L'Y');
    fprintf(private_report ? private_report : stdout,
        "PASS actual batch revision failure styled=%u: grid/frame/font commit remains coherent, abort preserves high-water and subsequent batch succeeds\n",(unsigned)styled);
    leave(&channel);
    CHECK(!test_bind(test_frontend,&channel,FALSE,FALSE));
    frontend_session_forget(test_frontend,&channel);
    frontend_video_dispose(frontend_console_video(&channel));
    HeapFree(GetProcessHeap(),0,payload);
    fprintf(private_report ? private_report : stdout,
        "PASS actual standalone import failure styled=%u: allocation/revision failures preserve frame/grid/cursor/font, serial high-water and next success\n",(unsigned)styled);
}
#endif
static void test_logical_publication(BOOL native)
{
    frontend_console channel={0};
    HANDLE committed,staging,canonical,input;
    CONSOLE_SCREEN_BUFFER_INFO info,after;
    console_video_description description={0};
    console_text_style *style;
    BYTE *payload;
    DWORD count,bytes;WCHAR cell;
    SMALL_RECT window;
    channel.root=test_frontend;
    CHECK(!test_bind(test_frontend,&channel,TRUE,FALSE));
    CHECK(!frontend_session_console(test_frontend,&input,&canonical));
    /* Each operation-mode run starts with the same physical canvas. The
     * previous run deliberately finishes with a smaller clipped canvas. */
    CHECK(SetConsoleCursorPosition(canonical,(COORD){0,0}));
    CHECK(SetConsoleScreenBufferSize(canonical,(COORD){120,60}));
    CHECK(SetConsoleWindowInfo(canonical,TRUE,&(SMALL_RECT){0,0,79,29}));
    CHECK(!borrow_grid(&channel));
    channel.logical_window=frontend_session_text_region(test_frontend);
    CHECK(!frontend_channel_enter(&channel,TRUE));
    CHECK(!frontend_session_clone_text(test_frontend,&staging,&window));
    CHECK(SetConsoleWindowInfo(staging,TRUE,&(SMALL_RECT){0,0,79,24}));
    CHECK(SetConsoleScreenBufferSize(staging,(COORD){80,30}));
    CHECK(SetConsoleCursorPosition(staging,(COORD){7,29}));
    CHECK(WriteConsoleOutputCharacterW(staging,L"A",1,(COORD){0,2},&count) && count==1);
    CHECK(!frontend_session_commit_text(test_frontend,staging,(SMALL_RECT){0,2,79,29}));

    CHECK(!borrow_grid(&channel));
    CHECK(!publication(&channel,CONSOLE_IO_PUBLICATION_BEGIN));
    CHECK(publication(&channel,CONSOLE_IO_PUBLICATION_BEGIN)==ERROR_BUSY);
    CHECK(WriteConsoleOutputCharacterW(channel.output,L"B",1,(COORD){0,2},&count) && count==1);
    {
        publication_read_case read={0};HANDLE reader;
        /* Unlike a single locked fixture call, production releases the root
         * lock between incoming tiles. A different reader must see the prior
         * complete grid, not this publication's candidate cell/geometry. */
        leave(&channel);
        reader=CreateThread(NULL,0,publication_reader,&read,0,NULL);CHECK(reader);
        CHECK(WaitForSingleObject(reader,3000)==WAIT_OBJECT_0);
        CloseHandle(reader);
        CHECK(!read.error && read.cell==L'A' && read.info.dwSize.Y==30 &&
            read.info.dwCursorPosition.Y==29);
        CHECK(!frontend_channel_enter(&channel,TRUE));
    }
    CHECK(!frontend_session_logical_console(test_frontend,&committed));
    CHECK(ReadConsoleOutputCharacterW(committed,&cell,1,(COORD){0,2},&count) && count==1 && cell==L'A');
    CHECK(GetConsoleScreenBufferInfo(committed,&info) && info.dwSize.Y==30 && info.dwCursorPosition.Y==29);
    CloseHandle(committed);
    CHECK(publication(&channel,CONSOLE_IO_PUBLICATION_END)==ERROR_INVALID_DATA);
    CHECK(!publication(&channel,CONSOLE_IO_PUBLICATION_ABORT));
    CHECK(ReadConsoleOutputCharacterW(channel.output,&cell,1,(COORD){0,2},&count) && cell==L'A');
    CHECK(!publication(&channel,CONSOLE_IO_PUBLICATION_BEGIN));
    CHECK(WriteConsoleOutputCharacterW(channel.output,L"C",1,(COORD){0,2},&count) && count==1);
    description.kind=CONSOLE_VIDEO_TEXT_FRAME;description.width=80;description.height=28;
    description.stride=160;description.bytes=sizeof(console_text_style)+160*28;
    bytes=description.bytes;payload=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,bytes);CHECK(payload);
    style=(console_text_style *)payload;style->font_height=16;style->cursor_column=7;
    style->cursor_row=27;style->cursor_height=4;style->cursor_visible=1;
    CHECK(!frontend_video_begin(frontend_console_video(&channel),1,&description));
    CHECK(!frontend_video_data(frontend_console_video(&channel),1,0,payload,bytes/2));
    CHECK(publication(&channel,CONSOLE_IO_PUBLICATION_END)==ERROR_INVALID_DATA);
    CHECK(!frontend_video_data(frontend_console_video(&channel),1,bytes/2,payload+bytes/2,bytes-bytes/2));
    CHECK(!publication(&channel,CONSOLE_IO_PUBLICATION_END));
    CHECK(ReadConsoleOutputCharacterW(channel.output,&cell,1,(COORD){0,2},&count) && cell==L'C');
    CHECK(GetConsoleScreenBufferInfo(channel.output,&after) &&
        after.dwSize.Y==30 && after.dwCursorPosition.Y==29);
    CHECK(!frontend_session_project_text(test_frontend));
    CHECK(GetConsoleScreenBufferInfo(canonical,&after) &&
        after.dwCursorPosition.X==after.srWindow.Left+7 &&
        after.dwCursorPosition.Y==after.srWindow.Top+27);
#ifdef NTCON_FRAME_FAILURE_TEST
    /* The logical viewport starts at row 2. A redraw must not restart blink. */
    CHECK(SetConsoleWindowInfo(canonical,TRUE,&(SMALL_RECT){3,4,82,33}));
    CHECK(SetConsoleCursorPosition(canonical,(COORD){10,31}));
    CHECK(WriteConsoleOutputCharacterW(channel.output,L"K",1,(COORD){1,2},&count) && count==1);
    position_calls=0;
    CHECK(!frontend_session_project_text(test_frontend));
    CHECK(ReadConsoleOutputCharacterW(canonical,&cell,1,(COORD){4,4},&count) && count==1 && cell==L'K');
    CHECK(position_calls==0);
    CHECK(SetConsoleCursorPosition(channel.output,(COORD){8,29}));
    CHECK(!frontend_session_project_text(test_frontend) && position_calls==1);
    CHECK(GetConsoleScreenBufferInfo(canonical,&after) && after.dwCursorPosition.X==11 && after.dwCursorPosition.Y==31);
    CHECK(!frontend_session_project_text(test_frontend) && position_calls==1);
#endif
    /* Host-only canvas changes must neither clip storage nor pan the logical
     * viewport. The same upper-left mapping covers all four intersections. */
    for(unsigned index=0;index<4;++index) {
        /* A hidden/private desktop can legitimately cap the visible raster at
         * 80 columns even though the backing buffer remains 120.  The test is
         * about projection across wide/narrow physical viewports, not a host
         * claim that every desktop exposes a 100-column window. */
        SHORT maximum=GetLargestConsoleWindowSize(canonical).X;
        SHORT width=index&1 ? min((SHORT)60,maximum) : min((SHORT)100,maximum);
        SHORT height=index&2 ? 20 : 30;
        SMALL_RECT canvas={0,0,width-1,height-1};
        CONSOLE_CURSOR_INFO cursor;
        CHECK(maximum>=60 && SetConsoleCursorPosition(canonical,(COORD){0,0}));
        CHECK(SetConsoleScreenBufferSize(canonical,(COORD){120,60}));
        CHECK(SetConsoleWindowInfo(canonical,TRUE,&canvas));
        CHECK(FillConsoleOutputCharacterW(canonical,L'Z',120*60,(COORD){0,0},&count));
        CHECK(FillConsoleOutputAttribute(canonical,0x4f,120*60,(COORD){0,0},&count));
        CHECK(!frontend_session_project_text(test_frontend));
        CHECK(GetConsoleScreenBufferInfo(canonical,&after) && !memcmp(&after.srWindow,&canvas,sizeof(canvas)));
        CHECK(ReadConsoleOutputCharacterW(canonical,&cell,1,(COORD){0,0},&count) && cell==L'C');
        CHECK(GetConsoleCursorInfo(canonical,&cursor) && cursor.bVisible==(height>=28));
        if(width>80) {
            WORD attr;
            CHECK(ReadConsoleOutputCharacterW(canonical,&cell,1,(COORD){80,0},&count) && cell==L' ');
            CHECK(ReadConsoleOutputAttribute(canonical,&attr,1,(COORD){80,0},&count) && attr==info.wAttributes);
        }
        if(height>28)CHECK(ReadConsoleOutputCharacterW(canonical,&cell,1,(COORD){0,28},&count) && cell==L' ');
        CHECK(GetConsoleScreenBufferInfo(channel.output,&after) && after.dwSize.Y==30 && after.dwCursorPosition.Y==29);
        CHECK(channel.logical_window->Top==2 && channel.logical_window->Bottom==29);
    }
    CHECK(!publication(&channel,CONSOLE_IO_PUBLICATION_BEGIN));
    CHECK(WriteConsoleOutputCharacterW(channel.output,L"D",1,(COORD){0,2},&count));
    CHECK(!frontend_video_begin(frontend_console_video(&channel),2,&description));
    CHECK(!frontend_video_data(frontend_console_video(&channel),2,0,payload,bytes/2));
    CHECK(!publication(&channel,CONSOLE_IO_PUBLICATION_ABORT));
    CHECK(frontend_console_video(&channel)->serial==2 && frontend_console_video(&channel)->published_serial==1);
    CHECK(frontend_video_begin(frontend_console_video(&channel),2,&description)==ERROR_INVALID_DATA);
    CHECK(ReadConsoleOutputCharacterW(channel.output,&cell,1,(COORD){0,2},&count) && cell==L'C');
    leave(&channel);
    CHECK(!test_bind(test_frontend,&channel,FALSE,FALSE));
    CHECK(frontend_channel_enter(&channel,TRUE)==ERROR_NOT_READY);
    frontend_session_forget(test_frontend,&channel);
    frontend_video_dispose(frontend_console_video(&channel));HeapFree(GetProcessHeap(),0,payload);
    CloseHandle(input);CloseHandle(canonical);
    fprintf(private_report ? private_report : stdout,
        "PASS logical publication complete/partial/abort; offset viewport cursor; four canvas intersections, attributes and stale owner\n");
}
static int run_private_desktop(const char *report,const char *mode)
{
    char name[64],image[MAX_PATH],command[2*MAX_PATH];
    HDESK desktop;STARTUPINFOA start={sizeof(start)};
    PROCESS_INFORMATION child={0};DWORD code=ERROR_GEN_FAILURE;
    sprintf_s(name,sizeof(name),"NTVDMHandoff-%lu",GetCurrentProcessId());
    desktop=CreateDesktopA(name,NULL,NULL,0,GENERIC_ALL,NULL);
    if(!desktop)return (int)GetLastError();
    CHECK(GetModuleFileNameA(NULL,image,sizeof(image)));
    sprintf_s(command,sizeof(command),"\"%s\" %s \"%s\"",image,
        mode,report);
    start.lpDesktop=name;start.dwFlags=STARTF_USESHOWWINDOW;start.wShowWindow=SW_HIDE;
    if(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_NEW_CONSOLE,NULL,NULL,&start,&child)) {
        if(WaitForSingleObject(child.hProcess,120000)==WAIT_OBJECT_0)
            GetExitCodeProcess(child.hProcess,&code);
        else {TerminateProcess(child.hProcess,ERROR_TIMEOUT);
            WaitForSingleObject(child.hProcess,1000);code=ERROR_TIMEOUT;}
        CloseHandle(child.hThread);CloseHandle(child.hProcess);
    }else code=GetLastError();
    CloseDesktop(desktop);
    printf("private Console handoff exit=%lu report=%s\n",code,report);
    return (int)code;
}
/* Terminal management return needs a fresh presentation. It cannot be folded
 * into the reusable-channel rounds: subsequent acquisition must be rejected. */
static int management_return(void)
{
    frontend_session *frontend=NULL;frontend_video video={0};
    console_video_description description={4,2,4,8,8,{0}};
    BYTE pixels[8]={1,1,1,1,1,1,1,1};
    HANDLE input=NULL,output=NULL;DWORD before,after;HWND window=NULL;
    ULONGLONG deadline;
    FreeConsole();CHECK(AllocConsole());ShowWindow(GetConsoleWindow(),SW_HIDE);
    CHECK(!frontend_session_create(&frontend));
    CHECK(!frontend_session_console(frontend,&input,&output));
    CHECK(GetConsoleMode(input,&before));
    CHECK(!frontend_session_bind(frontend,&video,TRUE));
    description.palette[1]=0xffffff;
    CHECK(!frontend_video_begin(&video,1,&description));
    CHECK(!frontend_video_data(&video,1,0,pixels,sizeof(pixels)));
    CHECK(!frontend_session_publish(frontend,&video,&video,FALSE,NULL,(SMALL_RECT){0}));
    deadline=GetTickCount64()+10000;
    while(!(window=FindWindowW(L"LibKvmWindow",NULL)) && GetTickCount64()<deadline)Sleep(10);
    CHECK(window);
    CHECK(SetConsoleMode(input,before^ENABLE_ECHO_INPUT));
    CHECK(!frontend_session_return_console(frontend));
    CHECK(!IsWindow(window));
    CHECK(GetConsoleMode(input,&after) && after==before);
    CHECK(frontend_session_enter(frontend,&video)==ERROR_NOT_READY);
    CHECK(frontend_session_bind(frontend,&video,TRUE)==ERROR_NOT_READY);
    CHECK(frontend_session_publish(frontend,&video,&video,FALSE,NULL,(SMALL_RECT){0})==ERROR_NOT_READY);
    CHECK(!frontend_session_return_console(frontend));
    CHECK(!IsWindow(window));
    frontend_session_forget(frontend,&video);
    CHECK(!frontend_session_destroy(frontend));
    frontend_video_dispose(&video);CloseHandle(input);CloseHandle(output);
    fprintf(private_report ? private_report : stdout,
        "PASS management return restores mode, closes CAF, rejects late owner/video and permits terminal disposal\n");
    return 0;
}
int main(int argc,char **argv)
{
    unsigned round,mode;DWORD before,after;
    HANDLE input,canonical,alternate;DWORD count;COORD origin={0,0};
    CONSOLE_SCREEN_BUFFER_INFO current,restored;
    CONSOLE_CURSOR_INFO original_cursor={0},current_cursor={0},restored_cursor={0};
    SMALL_RECT reduced;
#ifdef NTCON_FRAME_FAILURE_TEST
    if(argc==2 && !strcmp(argv[1],"--restore-failures"))return test_restore_failures();
    if(argc==2 && !strcmp(argv[1],"--present-cancellation"))return test_present_cancellation();
#endif
    if((argc==2 || argc==3) && !strcmp(argv[1],"--management-return")) {
        int result;
        if(argc==3) {
            CHECK(!fopen_s(&private_report,argv[2],"w") && private_report);
            setvbuf(private_report,NULL,_IONBF,0);
        }
        result=management_return();
        if(private_report)fclose(private_report);
        return result;
    }
    if(argc==2 && !strcmp(argv[1],"--graphics-handoff")) {
        CHECK(!frontend_session_create(&test_frontend));
        test_window_source_owner_handoff();
        CHECK(!frontend_session_destroy(test_frontend));
        puts("PASS graphics handoff preserves HWND, releases held input, and clears on text or park");
        return 0;
    }
    if(argc==3 && !strcmp(argv[1],"--private-desktop"))return run_private_desktop(argv[2],"--geometry-child");
    if(argc==3 && !strcmp(argv[1],"--private-desktop-full"))return run_private_desktop(argv[2],"--private-full");
    if(argc==3 && !strcmp(argv[1],"--cursor-projection"))return run_private_desktop(argv[2],"--cursor-child");
    BOOL cursor_only=argc==3 && !strcmp(argv[1],"--cursor-child");
    if(cursor_only || (argc==3 && !strcmp(argv[1],"--private-full"))) {
        CHECK(!fopen_s(&private_report,argv[2],"w") && private_report);
        setvbuf(private_report,NULL,_IONBF,0);
    }
    if(private_report ||
        (argc==2 && !strcmp(argv[1],"--stop-join"))) {
        /* This child owns a hidden Console. Establish a small raster font on
         * its canonical buffer before derived buffers inherit it: private
         * desktops otherwise inherit user font/DPI and can expose only58x15.
         * All80x30 geometry assertions below remain unchanged. */
        {
            CONSOLE_FONT_INFOEX font={sizeof(font)};
            HANDLE fixture_output=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,
                FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
            CHECK(fixture_output!=INVALID_HANDLE_VALUE);
            font.dwFontSize.X=4;font.dwFontSize.Y=6;
            wcscpy_s(font.FaceName,LF_FACESIZE,L"Terminal");
            CHECK(SetCurrentConsoleFontEx(fixture_output,FALSE,&font));
            CHECK(GetCurrentConsoleFontEx(fixture_output,FALSE,&font));
            fprintf(private_report ? private_report : stdout,"private Console font=%dx%d maximum=%dx%d\\n",
                font.dwFontSize.X,font.dwFontSize.Y,
                GetLargestConsoleWindowSize(fixture_output).X,
                GetLargestConsoleWindowSize(fixture_output).Y);
            CloseHandle(fixture_output);
        }
    }
    if(cursor_only) {
        CHECK(!frontend_session_create(&test_frontend));
        test_logical_publication(TRUE);
        CHECK(!frontend_session_destroy(test_frontend));
        fclose(private_report);
        return 0;
    }
    if(argc==3 && !strcmp(argv[1],"--geometry-child")) {
        HANDLE geometry_output;
        CHECK(!fopen_s(&private_report,argv[2],"w") && private_report);
        setvbuf(private_report,NULL,_IONBF,0);
        geometry_output=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
        CHECK(geometry_output!=INVALID_HANDLE_VALUE);
        test_native_geometry_projection(25);
        test_native_geometry_projection(28);
        test_dos_geometry_handoff(geometry_output,25);
        test_dos_geometry_handoff(geometry_output,28);
        test_native_seed_origin(geometry_output);
        CloseHandle(geometry_output);
        fprintf(private_report,"PASS private 80x30 to 80x25/80x28 Console API handoff\n");
        fclose(private_report);return 0;
    }
    if((argc==2 || argc==3) && !strcmp(argv[1],"--input-output")) {
        if(argc==3) {
            CHECK(!fopen_s(&private_report,argv[2],"w") && private_report);
            setvbuf(private_report,NULL,_IONBF,0);
        }
        /* Keep the S5 regression probe independent of the broad geometry
         * fixture: it needs only an ordinary Console, one real frontend
         * channel and the queued-input/following-output transaction. */
        read_entered=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(read_entered);
        CHECK(GetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE),&original_cursor));
        CHECK(!frontend_session_create(&test_frontend));
        {
            HANDLE logical;DWORD count;COORD origin={0,0};
            CHECK(!frontend_session_logical_console(test_frontend,&logical));
            CHECK(WriteConsoleOutputCharacterW(logical,L"K",1,origin,&count) && count==1);
            CHECK(!frontend_session_project_text(test_frontend));
            CloseHandle(logical);
        }
        test_prepare_operation();
        input_output_only=TRUE;
        run_case(1,0);
        CHECK(!frontend_session_destroy(test_frontend));
        CloseHandle(read_entered);
        fprintf(private_report ? private_report : stdout,
            "PASS variable-record input/output regression probe\n");
        if(private_report)fclose(private_report);
        return 0;
    }
    if(argc==2 && !strcmp(argv[1],"--present-barrier")) {
        /* Keep the final-frame acknowledgement witness independent of the
         * broad 80x60 geometry fixture: it needs one ordinary Console, one
         * real channel and the production presentation thread. run_case(0)
         * sends VIDEO then PRESENT_BARRIER and verifies a committed Window
         * frame before the peer receives its reply. */
        if(!GetConsoleWindow()) {
            CHECK(FreeConsole());CHECK(AllocConsole());
            ShowWindow(GetConsoleWindow(),SW_HIDE);
        }
        read_entered=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(read_entered);
        CHECK(GetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE),&original_cursor));
        CHECK(!frontend_session_create(&test_frontend));
        {
            HANDLE logical;DWORD count;COORD origin={0,0};
            /* run_case verifies that channel cloning preserves the logical
             * Console seed.  Establish it in this focused fixture without
             * pulling in the unrelated geometry matrix. */
            CHECK(!frontend_session_logical_console(test_frontend,&logical));
            CHECK(WriteConsoleOutputCharacterW(logical,L"K",1,origin,&count) && count==1);
            CHECK(!frontend_session_project_text(test_frontend));
            CloseHandle(logical);
        }
        test_prepare_operation();
        run_case(0,0);
        CHECK(!frontend_session_destroy(test_frontend));
        CloseHandle(read_entered);
        puts("PASS native final frame waits for sequence-specific render commit");
        return 0;
    }
    if(argc==2 && !strcmp(argv[1],"--worker-wait")) {Sleep(INFINITE);return 0;}
    test_native_geometry_projection(25);
    test_native_geometry_projection(28);
    test_dos_conversion_thresholds();
    read_entered=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(read_entered);
    CHECK(GetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE),&original_cursor));
    CHECK(!frontend_session_create(&test_frontend));
    if(GetEnvironmentVariableW(L"MVDM_TEST_SOURCE_OWNER",NULL,0))
        test_console_source_owner_handoff();
    if(GetEnvironmentVariableW(L"MVDM_TEST_SOURCE_WINDOW_OWNER",NULL,0))
        test_window_source_owner_handoff();
    if(GetEnvironmentVariableW(L"MVDM_TEST_INPUT_RECEIPT",NULL,0))
        test_input_receipt_identity();
    if(GetEnvironmentVariableW(L"MVDM_TEST_INPUT_COMPACTION",NULL,0))
        test_input_history_compaction();
    if(GetEnvironmentVariableW(L"MVDM_TEST_INPUT_MIXED_SOURCES",NULL,0))
        test_input_mixed_source_return();
    test_title_handoff();
    test_prepare_operation();
    test_standalone_text(FALSE,FALSE);
    test_standalone_text(FALSE,TRUE);
    test_standalone_text(TRUE,FALSE);
    test_standalone_text(TRUE,TRUE);
#ifdef NTCON_FRAME_FAILURE_TEST
    test_failed_text_commit(FALSE);
    test_failed_text_commit(TRUE);
    test_projection_failure_pipe(FALSE);
    test_projection_failure_pipe(TRUE);
#endif
    test_logical_publication(FALSE);
    test_logical_publication(TRUE);
    /* The publication fixture deliberately leaves an offset viewport. Start
     * the older channel marker fixture after the real DOS conversion edge. */
    CHECK(!test_bind(test_frontend,&before,TRUE,TRUE));
    CHECK(!test_bind(test_frontend,&before,FALSE,TRUE));
    {
        HANDLE logical;WCHAR cell;DWORD copied;
        CHECK(!frontend_session_logical_console(test_frontend,&logical));
        CHECK(ReadConsoleOutputCharacterW(logical,&cell,1,(COORD){0,0},&copied) &&
            copied==1 && cell==L'C');
        CHECK(GetConsoleScreenBufferInfo(logical,&current) &&
            current.dwSize.X==80 && current.dwSize.Y==28 && current.dwCursorPosition.Y==27);
        CloseHandle(logical);
    }
    if(argc==2 && !strcmp(argv[1],"--stop-join")) {
        frontend_session_service scope={0};
        frontend_console *channel;
        console_io_request request={0};HANDLE worker,stop_thread;
        channel_stop_test stopping={0};
        DWORD error;
        held_dispatch=CreateEventW(NULL,TRUE,FALSE,NULL);
        release_dispatch=CreateEventW(NULL,TRUE,FALSE,NULL);
        CHECK(held_dispatch && release_dispatch);
        expected_request=777;
        CHECK(DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),
            &worker,SYNCHRONIZE,FALSE,0));
        channel=open_test_channel(&scope,worker);
        CHECK(!test_bind(test_frontend,channel,TRUE,TRUE));
        request.version=CONSOLE_IO_VERSION;request.generation=fixture_frontend.generation;
        request.sequence=1;request.operation=CONSOLE_IO_BARRIER;
        peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
        CHECK(WaitForSingleObject(held_dispatch,1000)==WAIT_OBJECT_0);
        stopping.base=&scope.base;stopping.entered=CreateEventW(NULL,TRUE,FALSE,NULL);
        CHECK(stopping.entered);
        stop_thread=CreateThread(NULL,0,stop_channel,&stopping,0,NULL);CHECK(stop_thread);
        CHECK(WaitForSingleObject(stopping.entered,1000)==WAIT_OBJECT_0);
        CHECK(WaitForSingleObject(stop_thread,100)==WAIT_TIMEOUT);
        /* The original stop call retains ownership until the dispatcher
         * releases it; no timeout return or second cleanup attempt. */
        CHECK(SetEvent(release_dispatch));
        CHECK(WaitForSingleObject(stop_thread,5000)==WAIT_OBJECT_0);
        CHECK(GetExitCodeThread(stop_thread,&error) && !error);
        CloseHandle(stop_thread);CloseHandle(stopping.entered);
        CHECK(!frontend_session_destroy(test_frontend));
        CloseHandle(peer);CloseHandle(held_dispatch);CloseHandle(release_dispatch);
        CloseHandle(read_entered);
        puts("PASS stopped channel retains borrowed storage until dispatcher release and joins exactly once");
        return 0;
    }
    CHECK(!frontend_session_console(test_frontend,&input,&canonical));
    {
        HANDLE logical;
        CHECK(!frontend_session_logical_console(test_frontend,&logical));
        CHECK(WriteConsoleOutputCharacterW(logical,L"K",1,origin,&count) && count==1);
        CHECK(!frontend_session_project_text(test_frontend));CloseHandle(logical);
    }
    alternate=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
    CHECK(alternate!=INVALID_HANDLE_VALUE);
    CHECK(WriteConsoleOutputCharacterW(alternate,L"A",1,origin,&count) && count==1);
    CHECK(SetConsoleActiveScreenBuffer(alternate));
    /* Warm up lazy runtime/Console resources before counting owned handles. */
    for(mode=0;mode<6;++mode) run_case(mode,0);
    run_case(6,0);
    run_case(6,1);
    if(argc==2 && !strcmp(argv[1],"--handle-audit")) {
        HANDLE modules;MODULEENTRY32W module={sizeof(module)};
        audit_handles("before-idle");Sleep(3000);audit_handles("after-idle-no-channels");
        modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE,GetCurrentProcessId());
        CHECK(modules!=INVALID_HANDLE_VALUE && Module32FirstW(modules,&module));
        do { printf("MODULE %ls\n",module.szExePath); } while(Module32NextW(modules,&module));
        CloseHandle(modules);
        CHECK(WriteConsoleOutputCharacterW(canonical,L"K",1,origin,&count) && count==1);
    }
    wait_initial_window_resources();
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    for(round=1;round<=16;++round)
        for(mode=0;mode<6;++mode) run_case(mode,round);
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&after));
    fprintf(private_report ? private_report : stdout,
        "channel handles before=%lu after=%lu\n",before,after);
    CHECK(after==before);
    /* Connection waiting, cancellation and peer-death arbitration belong to
     * NTSRV (production-linked --io-authority and frontend-wait cases).
     * The frontend has no waiting owners: conflicting binds fail immediately
     * and cannot alter the current channel or consume its queued input. */
    {
        unsigned pattern,iteration;
        for(pattern=0;pattern<4;++pattern) {
            INPUT_RECORD queued={0},received={0};DWORD read=0;
            unsigned previous=0,incoming=0,unrelated=0;
            CHECK(!test_bind(test_frontend,&previous,TRUE,(pattern&2)!=0));
            CHECK(!frontend_session_enter(test_frontend,&previous));
            queued.EventType=KEY_EVENT;queued.Event.KeyEvent.wVirtualKeyCode='Q';
            CHECK(!frontend_session_prepend_tagged(test_frontend,&queued,NULL,1));
            queued.Event.KeyEvent.wVirtualKeyCode='R';
            CHECK(!frontend_session_prepend_tagged(test_frontend,&queued,NULL,1));
            frontend_session_leave(test_frontend);
            for(iteration=0;iteration<32;++iteration) {
                CHECK(test_bind(test_frontend,&incoming,TRUE,(pattern&1)!=0)==ERROR_BUSY);
                CHECK(test_bind(test_frontend,&unrelated,TRUE,FALSE)==ERROR_BUSY);
                CHECK(test_bind(test_frontend,&incoming,FALSE,FALSE)==ERROR_BUSY);
                CHECK(frontend_session_enter(test_frontend,&incoming)==ERROR_NOT_READY);
            }
            frontend_session_forget(test_frontend,&unrelated);
            CHECK(!frontend_session_enter(test_frontend,&previous));
            CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,&received,NULL,1,&read) &&
                read==1 && received.Event.KeyEvent.wVirtualKeyCode=='R');
            CHECK(!frontend_session_read_owned(test_frontend,TRUE,TRUE,&received,NULL,1,&read) &&
                read==1 && received.Event.KeyEvent.wVirtualKeyCode=='Q');
            frontend_session_leave(test_frontend);
            CHECK(!test_bind(test_frontend,&previous,FALSE,FALSE));
            CHECK(!test_bind(test_frontend,&incoming,TRUE,(pattern&1)!=0));
            CHECK(!frontend_session_enter(test_frontend,&incoming));
            CHECK(!frontend_session_read_owned(test_frontend,FALSE,TRUE,&received,NULL,1,&read) &&
                read==1 && received.Event.KeyEvent.wVirtualKeyCode=='Q');
            frontend_session_leave(test_frontend);
            CHECK(frontend_session_enter(test_frontend,&previous)==ERROR_NOT_READY);
            CHECK(!test_bind(test_frontend,&incoming,FALSE,FALSE));
        }
        CHECK(GetProcessHandleCount(GetCurrentProcess(),&after));
        CHECK(after==before);
        fprintf(private_report ? private_report : stdout,
            "PASS sole-channel binding: immediate conflict rejection, ordered input, stale isolation and stable handles=%lu\n",after);
    }
    {
        DWORD caller_mode,worker_mode,observed;
        CHECK(GetConsoleMode(input,&caller_mode));
        worker_mode=caller_mode^ENABLE_PROCESSED_INPUT;
        CHECK(SetConsoleMode(input,worker_mode));
        CHECK(!frontend_session_park(test_frontend));
        CHECK(GetConsoleMode(input,&observed) && observed==caller_mode);
        CHECK(!test_bind(test_frontend,&round,TRUE,TRUE));
        CHECK(GetConsoleMode(input,&observed) && observed==worker_mode);
        CHECK(!test_bind(test_frontend,&round,FALSE,TRUE));
        CHECK(!frontend_session_park(test_frontend));
        CHECK(GetConsoleMode(input,&observed) && observed==caller_mode);
    }
    {
        ULONGLONG began=GetTickCount64();
        frontend_session_cancel(test_frontend);
        CHECK(test_bind(test_frontend,&before,TRUE,TRUE)==ERROR_OPERATION_ABORTED);
        CHECK(GetTickCount64()-began<1000);
    }
    /* Ordinary teardown keeps the most recent shared Console geometry and
     * cursor while restoring cursor shape and input mode. */
    CHECK(GetConsoleScreenBufferInfo(canonical,&current));
    CHECK(GetConsoleCursorInfo(canonical,&current_cursor));
    reduced=current.srWindow;
    CHECK(reduced.Bottom>reduced.Top);
    --reduced.Bottom;
    /* User font/DPI changes can leave an existing viewport larger than the
     * current maximum. Pick a legal new viewport; teardown must still retain
     * this exact rectangle and cursor rather than restore startup geometry. */
    reduced.Right=min(reduced.Right,reduced.Left+current.dwMaximumWindowSize.X-1);
    reduced.Bottom=min(reduced.Bottom,reduced.Top+current.dwMaximumWindowSize.Y-1);
    CHECK(opennt_console_resize_grid(canonical,NULL,GRID_ABSOLUTE,&reduced));
    CHECK(SetConsoleCursorPosition(canonical,(COORD){reduced.Left,reduced.Top}));
    current_cursor.bVisible=!current_cursor.bVisible;
    CHECK(SetConsoleCursorInfo(canonical,&current_cursor));
    CHECK(!frontend_session_destroy(test_frontend));
    CHECK(GetConsoleScreenBufferInfo(canonical,&restored));
    CHECK(!memcmp(&restored.srWindow,&reduced,sizeof(reduced)) &&
        restored.dwCursorPosition.X==reduced.Left &&
        restored.dwCursorPosition.Y==reduced.Top);
    CHECK(GetConsoleCursorInfo(canonical,&restored_cursor));
    CHECK(restored_cursor.dwSize==original_cursor.dwSize &&
        restored_cursor.bVisible==original_cursor.bVisible);
    test_dos_geometry_handoff(canonical,25);
    test_dos_geometry_handoff(canonical,28);
    CloseHandle(alternate);CloseHandle(canonical);CloseHandle(input);
    CloseHandle(read_entered);
    puts("PASS 102 real channel lifetimes: pipe cancel, nonblocking empty input, barrier/EOF/stop race, oversized request, real process death, snapshot lock; joined threads, EOF readiness, no handle growth");
    puts("PASS four graphics channels each create/retire two Windows, including active graphics disposal; exact post-warm-up handle equality");
    puts("PASS all nested channels retain canonical K while active surface is A; private handle copies survive frontend teardown");
    puts("PASS ordinary teardown retains the final 80x25/80x28 DOS grid and cursor; restores canonical buffer, input mode and cursor shape");
    puts("PASS stopped presentation owner rejects handoff without waiting for execution or restarting a helper");
    puts("PASS conflicting channel binds cannot preempt the sole owner or create waiting owners");
    puts("PASS borrowed frontend park twice: caller input mode restored, resident worker binding resumes its prior mode");
    if(private_report) {fprintf(private_report,"PASS private Console handoff fixture\n");fclose(private_report);}
    return 0;
}
