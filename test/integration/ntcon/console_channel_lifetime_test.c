#include <stdio.h>
#include <windows.h>
#include "session_test.h"


static const common_frontend_key fixture_frontend={7,11};
static HANDLE read_entered,peer,held_dispatch,release_dispatch;
static FILE *private_report;
static frontend_session *test_frontend;
static DWORD expected_request;
static BOOL input_output_only;
#define CHECK(x) do { if(!(x)) { DWORD check_error=GetLastError(); \
    fprintf(private_report ? private_report : stderr,"FAIL line=%u error=%lu %s\n", \
    (unsigned)__LINE__,check_error,#x);if(private_report)fflush(private_report);ExitProcess(1); } } while(0)

static DWORD WINAPI snapshot_contender(void *context)
{
    EnterCriticalSection(&test_frontend->lock);
    SetEvent((HANDLE)context);
    LeaveCriticalSection(&test_frontend->lock);
    return 0;
}
static DWORD observed_dispatch(void *io,const frontend_base_cancel *cancel,
    const console_io_request *q,console_io_reply *r,frontend_base_result *result)
{
    if(held_dispatch && q->operation==CONSOLE_IO_BARRIER){
        SetEvent(held_dispatch);
        CHECK(WaitForSingleObject(release_dispatch,5000)==WAIT_OBJECT_0);
    }
    if(q->operation==CONSOLE_IO_READ_INPUT)SetEvent(read_entered);
    return ntcon_dispatch(io,cancel,q,r,result);
}
static frontend_session *open_test_channel(frontend_session_service *scope,HANDLE worker)
{
    static frontend_base_ops ops;
    ops=frontend_console_ops;ops.dispatch=observed_dispatch;
    scope->presentation=test_frontend;
    scope->base.context=scope;
    scope->base.ops=&ops;
    scope->base.key=&fixture_frontend;
    scope->base.input_ready=frontend_session_ready(test_frontend);
    CHECK(!frontend_base_channel_start(&scope->base,expected_request,worker));
    return scope->base.io;
}

/* The real pipe owner is never suspended. These source-ordering cases
 * retain each simulated reader's consumed log across an A/B/A switch.
 * All reads, boundaries and synthesis run in the product input code. */
typedef struct {input_log *log;} reader;
static void bind_reader(reader *owner,BOOL active)
{
    frontend_session *s=test_frontend;
    if(active)CHECK(!fixture_attach(s));
    EnterCriticalSection(&s->lock);
    if(active){
        CHECK(!s->input.log);
        s->input.log=owner->log;owner->log=NULL;
        for(input_log *l=s->input.log;l;l=l->next)
            if(l->source!=s->input.source){
                input_item *end;
                CHECK(!input_space(s,1,FALSE,&end));
                *end=(input_item){.source=l->source};
            }
    }else{
        owner->log=s->input.log;s->input.log=NULL;
        ntcon_finish(s);
    }
    LeaveCriticalSection(&s->lock);
}
static void forget_reader(reader *owner)
{
    frontend_session dummy={0};
    dummy.input.log=owner->log;
    input_dispose(&dummy);owner->log=NULL;
}
static uint64_t live_ids[2];
static DWORD read_owned(frontend_session *s,BOOL peek,BOOL returnable,INPUT_RECORD *out,
    uint64_t *ids,DWORD n,DWORD *count)
{
    console_io_input batch[CONSOLE_IO_INPUT_CAPACITY];
    console_io_request q={.operation=peek?CONSOLE_IO_PEEK_INPUT:CONSOLE_IO_READ_INPUT,
        .state={.count=n,.mode=returnable}};
    if(!peek && returnable && live_ids[0]){
        q.data=(BYTE *)live_ids;
        q.bytes=live_ids[1]?sizeof live_ids:sizeof *live_ids;
    }
    console_io_reply r={.data=(BYTE *)batch};
    DWORD error=fixture_send(s,&q,&r);
    if(error)return error;
    CHECK(r.bytes==r.state.count*sizeof(*batch) && r.state.count<=n);
    *count=r.state.count;
    for(DWORD i=0;i<*count;i++){
        CHECK(ntcon_worker_decode_input(batch+i,out+i));
        if(ids)ids[i]=input_tag(&batch[i]);
    }
    return 0;
}
static DWORD prepend(frontend_session *s,const INPUT_RECORD *records,const uint64_t *ids,DWORD count)
{
    console_io_input data[CONSOLE_IO_INPUT_CAPACITY];
    CHECK(count<=ARRAYSIZE(data));
    for(DWORD i=0;i<count;++i){
        CHECK(records[i].EventType==KEY_EVENT);
        data[i]=console_encode_key(&records[i].Event.KeyEvent);
        if(ids)input_mark(data+i,ids[i]);
    }
    console_io_request q={.operation=CONSOLE_IO_PREPEND_KEYS,.data=(BYTE *)data,
        .bytes=count*sizeof(*data),.state.count=count};
    return fixture_send(s,&q,&(console_io_reply){0});
}
static DWORD send_video(frontend_video *v)
{
    DWORD error=v->pixels?fixture_publish(test_frontend,v->published_serial,&v->description,v->pixels):
        fixture_send(test_frontend,&(console_io_request){.operation=CONSOLE_IO_VIDEO_TEXT,
            .state.mode=v->published_serial},&(console_io_reply){0});
    return error?error:fixture_drain(test_frontend);
}
static DWORD change_modal(BOOL hold)
{
    DWORD error=fixture_send(test_frontend,&(console_io_request){.operation=CONSOLE_IO_WINDOW_MODAL,
        .state={.count=1,.mode=hold}},&(console_io_reply){0});
    return error?error:fixture_drain(test_frontend);
}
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
    reader owner_a={0},owner_b={0};HANDLE input,output;DWORD written,count,i,down=0,up=0;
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
    bind_reader(&owner_a,TRUE);
    /* Commit Ctrl with an ordinary chord before transferring its receipt.
     * A lone Ctrl is still a possible host shortcut. */
    INPUT_RECORD sent[]={key,console_key('A',0x1e,TRUE,LEFT_CTRL_PRESSED),
        console_key('A',0x1e,FALSE,LEFT_CTRL_PRESSED),key};
    DWORD amount=late_unread ? 2 : repeat ? 4 : 3;
    CHECK(WriteConsoleInputW(input,sent,amount,&written) && written==amount);
    deadline=GetTickCount64()+5000;
    do {
        EnterCriticalSection(&test_frontend->lock);
        CHECK(!read_owned(test_frontend,FALSE,!no_return,records,receipts,late_unread ? 1 : 16,&count));
        LeaveCriticalSection(&test_frontend->lock);
        for(i=0;i<count;++i)if(records[i].EventType==KEY_EVENT && records[i].Event.KeyEvent.bKeyDown) {
            if(records[i].Event.KeyEvent.wVirtualScanCode==0x1d){++down;receipt=receipts[i];}
        }
        if(down<(repeat ? 2u : 1u))Sleep(10);
    } while(down<(repeat ? 2u : 1u) && GetTickCount64()<deadline);
    CHECK(down==(repeat ? 2u : 1u));
    if(late) {
        live_ids[0]=receipt;
        /* The source boundary has already been consumed before the worker
         * discovers that its earlier make remained in its device queue. */
        CHECK(!frontend_video_begin(&video,1,&description));
        CHECK(!frontend_video_data(&video,1,0,pixels,sizeof(pixels)));
        CHECK(!send_video(&video));
        deadline=GetTickCount64()+5000;
        while(!(window=FindWindowW(L"LibKvmWindow",NULL)) && GetTickCount64()<deadline)Sleep(10);
        CHECK(window);
        if(late_unread) {
            /* Observe the boundary without consuming either older typeahead
             * or the releases that follow it. */
            deadline=GetTickCount64()+5000;
            do {
                EnterCriticalSection(&test_frontend->lock);
                CHECK(!read_owned(test_frontend,TRUE,TRUE,records,NULL,16,&count));
                LeaveCriticalSection(&test_frontend->lock);up=0;
                for(i=0;i<count;++i)if(records[i].EventType==KEY_EVENT &&
                    records[i].Event.KeyEvent.wVirtualScanCode==0x1d && !records[i].Event.KeyEvent.bKeyDown)++up;
                if(!up)Sleep(10);
            }while(!up && GetTickCount64()<deadline);
            CHECK(up==1);up=0;
        } else {
            EnterCriticalSection(&test_frontend->lock);
            CHECK(!read_owned(test_frontend,FALSE,TRUE,records,NULL,16,&count));
            LeaveCriticalSection(&test_frontend->lock);
            for(i=0;i<count;++i)if(records[i].EventType==KEY_EVENT &&
                records[i].Event.KeyEvent.wVirtualScanCode==0x1d && !records[i].Event.KeyEvent.bKeyDown)++up;
            CHECK(up==1);up=0;
        }
    }
    if(returned) {
        /* The worker did not consume this input: return it before relinquishing
         * ownership, exactly as ReturnUnusedKeyEvents uses the prepend path. */
        EnterCriticalSection(&test_frontend->lock);
        if(compact)input_compact(&test_frontend->input,(const BYTE *)&receipt,1*sizeof(uint64_t),TRUE);
        if(late_neutral) {
            INPUT_RECORD returned_records[2]={key,{0}};uint64_t ids[2]={receipt,0};
            returned_records[1]=console_key(VK_PACKET,0,TRUE,0);
            CHECK(receipt && !prepend(test_frontend,returned_records,ids,2));
        } else CHECK(receipt && !prepend(test_frontend,&key,&receipt,1));
        LeaveCriticalSection(&test_frontend->lock);
    }
    bind_reader(&owner_a,FALSE);
    bind_reader(&owner_b,TRUE);
    if(!late) {
        CHECK(!frontend_video_begin(&video,1,&description));
        CHECK(!frontend_video_data(&video,1,0,pixels,sizeof(pixels)));
    }
    CHECK(!send_video(&video));
    deadline=GetTickCount64()+5000;
    while(!(window=FindWindowW(L"LibKvmWindow",NULL)) && GetTickCount64()<deadline)Sleep(10);
    CHECK(window);
    EnterCriticalSection(&test_frontend->lock);
    CHECK(!read_owned(test_frontend,FALSE,TRUE,records,NULL,16,&count));
    LeaveCriticalSection(&test_frontend->lock);
    if(late_neutral) {
        BOOL found=FALSE;
        for(i=0;i<count;++i)if(records[i].EventType==KEY_EVENT && records[i].Event.KeyEvent.wVirtualKeyCode==VK_PACKET)found=TRUE;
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
    bind_reader(&owner_b,FALSE);
    bind_reader(&owner_a,TRUE);
    EnterCriticalSection(&test_frontend->lock);
    CHECK(!read_owned(test_frontend,FALSE,TRUE,records,NULL,16,&count));
    LeaveCriticalSection(&test_frontend->lock);
    for(i=0;i<count;++i)if(records[i].EventType==KEY_EVENT && !records[i].Event.KeyEvent.bKeyDown &&
        records[i].Event.KeyEvent.wVirtualScanCode==0x1d)++up;
    CHECK(up==(repeat ? 2u : 1u)); /* A still owns the first repeated make. */
    bind_reader(&owner_a,FALSE);
    forget_reader(&owner_a);forget_reader(&owner_b);frontend_video_dispose(&video);CloseHandle(input);CloseHandle(output);
}
static void test_window_source_owner_handoff(void)
{
    reader owner_a={0},owner_b={0};DWORD count,i,down=0,up=0;
    INPUT_RECORD records[16];frontend_video video={0},replacement={0},text={0};
    frontend_base_cancel cancel={0};
    console_video_description description={4,2,4,8,8,{0}};
    BYTE pixels[8]={0};HWND window=NULL;ULONGLONG deadline;
    GUITHREADINFO gui={sizeof(gui)};DWORD window_thread;DWORD_PTR ignored;
    BOOL button=FALSE;
    bind_reader(&owner_a,TRUE);
    CHECK(!frontend_video_begin(&video,1,&description));
    CHECK(!frontend_video_data(&video,1,0,pixels,sizeof(pixels)));
    CHECK(!send_video(&video));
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
        EnterCriticalSection(&test_frontend->lock);
        CHECK(!read_owned(test_frontend,FALSE,TRUE,records,NULL,16,&count));
        LeaveCriticalSection(&test_frontend->lock);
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
    bind_reader(&owner_a,FALSE);
    CHECK(IsWindow(window));
    CHECK(GetGUIThreadInfo(window_thread,&gui) && gui.hwndCapture==window);
    CHECK(!test_frontend->input.attached);
    frontend_video_dispose(&video);
    bind_reader(&owner_b,TRUE);
    CHECK(IsWindow(window));
    CHECK(SendMessageTimeoutW(window,WM_RBUTTONDOWN,MK_RBUTTON,0x00100010,
        SMTO_ABORTIFHUNG,3000,&ignored));
    CHECK(SendMessageTimeoutW(window,WM_KEYDOWN,'Z',0x002c0001,
        SMTO_ABORTIFHUNG,3000,&ignored));
    CHECK(GetGUIThreadInfo(window_thread,&gui) && gui.hwndCapture==window);
    description.width=2;
    CHECK(!frontend_video_begin(&replacement,1,&description));
    CHECK(!frontend_video_data(&replacement,1,0,pixels,sizeof(pixels)));
    CHECK(!send_video(&replacement));
    cancel.stop=cancel.worker=CreateEventW(NULL,TRUE,FALSE,NULL);
    CHECK(cancel.stop);
    CHECK(!request(test_frontend,Drain,&cancel));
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
        EnterCriticalSection(&test_frontend->lock);
        CHECK(!read_owned(test_frontend,FALSE,TRUE,records,NULL,16,&count));
        LeaveCriticalSection(&test_frontend->lock);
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
    bind_reader(&owner_b,FALSE);
    bind_reader(&owner_b,TRUE);
    CHECK(GetGUIThreadInfo(window_thread,&gui) && gui.hwndCapture==window);
    CHECK(!change_modal(TRUE));
    CHECK(GetGUIThreadInfo(window_thread,&gui) && !gui.hwndCapture);
    CHECK(!change_modal(FALSE));
    CHECK(GetGUIThreadInfo(window_thread,&gui) && !gui.hwndCapture);
    CHECK(IsWindow(window));
    text.published_serial=2;
    CHECK(!send_video(&text));
    deadline=GetTickCount64()+5000;
    while(IsWindow(window) && GetTickCount64()<deadline)Sleep(10);
    CHECK(!IsWindow(window));
    EnterCriticalSection(&test_frontend->lock);
    CHECK(!read_owned(test_frontend,FALSE,TRUE,records,NULL,16,&count));
    LeaveCriticalSection(&test_frontend->lock);
    for(i=0;i<count;++i)if(records[i].EventType==KEY_EVENT &&
        records[i].Event.KeyEvent.wVirtualScanCode==0x1e && !records[i].Event.KeyEvent.bKeyDown)++up;
    CHECK(up==0);
    bind_reader(&owner_b,FALSE);
    bind_reader(&owner_a,TRUE);
    EnterCriticalSection(&test_frontend->lock);
    CHECK(!read_owned(test_frontend,FALSE,TRUE,records,NULL,16,&count));
    LeaveCriticalSection(&test_frontend->lock);
    for(i=0;i<count;++i)if(records[i].EventType==KEY_EVENT &&
        records[i].Event.KeyEvent.wVirtualScanCode==0x1e && !records[i].Event.KeyEvent.bKeyDown)++up;
    CHECK(up==1);
    CHECK(!frontend_video_begin(&video,1,&description));
    CHECK(!frontend_video_data(&video,1,0,pixels,sizeof(pixels)));
    CHECK(!send_video(&video));
    deadline=GetTickCount64()+5000;
    while(!(window=FindWindowW(L"LibKvmWindow",NULL)) && GetTickCount64()<deadline)Sleep(10);
    CHECK(window);
    /* An abandoned producer releases its channel, then management parks the
     * borrowed Console because there is no authorized successor. */
    bind_reader(&owner_a,FALSE);forget_reader(&owner_a);forget_reader(&owner_b);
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
    reader owner_a={0},owner_b={0};HANDLE input,output;DWORD written,count,total=0,i,a_up=0,b_up=0;
    INPUT_RECORD sent[8],got[16],returned[2];uint64_t ids[16],live[3],back[2];
    frontend_video video={0};console_video_description description={4,2,4,8,8,{0}};
    BYTE pixels[8]={0};HWND window=NULL;ULONGLONG deadline;
    const WORD vk[8]={'A','B','A','A','B','A','B','A'};
    const BOOL down[8]={TRUE,TRUE,FALSE,TRUE,FALSE,FALSE,TRUE,TRUE};
    CHECK(!frontend_session_console(test_frontend,&input,&output));
    bind_reader(&owner_a,TRUE);
    ZeroMemory(sent,sizeof(sent));
    for(i=0;i<8;++i) {
        sent[i].EventType=KEY_EVENT;sent[i].Event.KeyEvent.bKeyDown=down[i];
        sent[i].Event.KeyEvent.wRepeatCount=1;sent[i].Event.KeyEvent.wVirtualKeyCode=vk[i];
        sent[i].Event.KeyEvent.wVirtualScanCode=vk[i]=='A' ? 0x1e : 0x30;
    }
    CHECK(WriteConsoleInputW(input,sent,8,&written) && written==8);
    deadline=GetTickCount64()+5000;
    do {
        EnterCriticalSection(&test_frontend->lock);
        CHECK(!read_owned(test_frontend,FALSE,TRUE,got+total,ids+total,8-total,&count));
        LeaveCriticalSection(&test_frontend->lock);total+=count;
        if(total<8)Sleep(10);
    }while(total<8 && GetTickCount64()<deadline);
    CHECK(total==8);
    for(i=0;i<8;++i)CHECK(ids[i] && got[i].Event.KeyEvent.wVirtualKeyCode==vk[i] &&
        got[i].Event.KeyEvent.bKeyDown==down[i]);
    live[0]=ids[5];live[1]=ids[0];live[2]=ids[3]; /* deliberately unsorted */
    returned[0]=got[0];returned[1]=got[5];back[0]=ids[0];back[1]=ids[5];
    EnterCriticalSection(&test_frontend->lock);
    input_compact(&test_frontend->input,(const BYTE *)live,3*sizeof(uint64_t),TRUE);
    CHECK(!prepend(test_frontend,returned,back,2));
    LeaveCriticalSection(&test_frontend->lock);
    bind_reader(&owner_a,FALSE);
    bind_reader(&owner_b,TRUE);
    CHECK(!frontend_video_begin(&video,1,&description));
    CHECK(!frontend_video_data(&video,1,0,pixels,sizeof(pixels)));
    CHECK(!send_video(&video));
    deadline=GetTickCount64()+5000;
    while(!(window=FindWindowW(L"LibKvmWindow",NULL)) && GetTickCount64()<deadline)Sleep(10);
    CHECK(window);
    EnterCriticalSection(&test_frontend->lock);
    CHECK(!read_owned(test_frontend,FALSE,TRUE,got,NULL,16,&count));
    LeaveCriticalSection(&test_frontend->lock);
    CHECK(count>=2 && got[0].Event.KeyEvent.bKeyDown && !got[1].Event.KeyEvent.bKeyDown);
    bind_reader(&owner_b,FALSE);
    bind_reader(&owner_a,TRUE);
    EnterCriticalSection(&test_frontend->lock);
    CHECK(!read_owned(test_frontend,FALSE,TRUE,got,NULL,16,&count));
    LeaveCriticalSection(&test_frontend->lock);
    for(i=0;i<count;++i)if(got[i].EventType==KEY_EVENT && !got[i].Event.KeyEvent.bKeyDown) {
        if(got[i].Event.KeyEvent.wVirtualKeyCode=='A')++a_up;
        if(got[i].Event.KeyEvent.wVirtualKeyCode=='B')++b_up;
    }
    CHECK(a_up==1 && b_up==1);
    bind_reader(&owner_a,FALSE);
    forget_reader(&owner_a);forget_reader(&owner_b);frontend_video_dispose(&video);CloseHandle(input);CloseHandle(output);
    puts("PASS retained non-contiguous receipts preserve intermediate key transitions");
}
static void test_input_mixed_source_return(void)
{
    reader owner_a={0},owner_b={0};HANDLE input,output;DWORD written,count,i,found;
    INPUT_RECORD got[16],returned[2];uint64_t ids[16],back[2]={0};
    frontend_video video={0},text={0};console_video_description description={4,2,4,8,8,{0}};
    BYTE pixels[8]={0};HWND window=NULL;ULONGLONG deadline;BOOL saw_ctrl_up=FALSE,saw_a_up=FALSE;
    CHECK(!frontend_session_console(test_frontend,&input,&output));
    bind_reader(&owner_a,TRUE);
    INPUT_RECORD chord[]={console_key(VK_CONTROL,0x1d,TRUE,LEFT_CTRL_PRESSED),
        console_key('B',0x30,TRUE,LEFT_CTRL_PRESSED),console_key('B',0x30,FALSE,LEFT_CTRL_PRESSED)};
    CHECK(WriteConsoleInputW(input,chord,3,&written) && written==3);
    deadline=GetTickCount64()+5000;
    do {
        EnterCriticalSection(&test_frontend->lock);
        CHECK(!read_owned(test_frontend,FALSE,TRUE,got,ids,16,&count));
        LeaveCriticalSection(&test_frontend->lock);
        for(i=0;i<count;++i)if(got[i].EventType==KEY_EVENT && got[i].Event.KeyEvent.bKeyDown &&
            got[i].Event.KeyEvent.wVirtualScanCode==0x1d){returned[0]=got[i];back[0]=ids[i];}
        if(!back[0])Sleep(10);
    }while(!back[0] && GetTickCount64()<deadline);
    CHECK(back[0]);live_ids[0]=back[0];
    CHECK(!frontend_video_begin(&video,1,&description));
    CHECK(!frontend_video_data(&video,1,0,pixels,sizeof(pixels)));
    CHECK(!send_video(&video));
    deadline=GetTickCount64()+5000;
    while(!(window=FindWindowW(L"LibKvmWindow",NULL)) && GetTickCount64()<deadline)Sleep(10);
    CHECK(window && PostMessageW(window,WM_KEYDOWN,'A',0x001e0001));
    deadline=GetTickCount64()+5000;
    do {
        EnterCriticalSection(&test_frontend->lock);
        CHECK(!read_owned(test_frontend,FALSE,TRUE,got,ids,16,&count));
        LeaveCriticalSection(&test_frontend->lock);
        for(i=0;i<count;++i)if(got[i].EventType==KEY_EVENT) {
            if(got[i].Event.KeyEvent.wVirtualScanCode==0x1d && !got[i].Event.KeyEvent.bKeyDown)saw_ctrl_up=TRUE;
            if(got[i].Event.KeyEvent.wVirtualScanCode==0x1e && got[i].Event.KeyEvent.bKeyDown)
                {returned[1]=got[i];live_ids[1]=back[1]=ids[i];}
        }
        if(!back[1] || !saw_ctrl_up)Sleep(10);
    }while((!back[1] || !saw_ctrl_up) && GetTickCount64()<deadline);
    CHECK(back[1] && saw_ctrl_up);
    text.published_serial=2;
    CHECK(!send_video(&text));
    CHECK(!test_frontend->window);
    deadline=GetTickCount64()+5000;
    while(IsWindow(window) && GetTickCount64()<deadline)Sleep(10);
    CHECK(!IsWindow(window));
    deadline=GetTickCount64()+5000;
    do {
        EnterCriticalSection(&test_frontend->lock);
        CHECK(!read_owned(test_frontend,FALSE,TRUE,got,ids,16,&count));
        LeaveCriticalSection(&test_frontend->lock);
        for(i=0;i<count;++i)if(got[i].EventType==KEY_EVENT &&
            got[i].Event.KeyEvent.wVirtualScanCode==0x1e && !got[i].Event.KeyEvent.bKeyDown)saw_a_up=TRUE;
        if(!saw_a_up)Sleep(10);
    }while(!saw_a_up && GetTickCount64()<deadline);
    CHECK(saw_a_up);
    EnterCriticalSection(&test_frontend->lock);
    CHECK(!prepend(test_frontend,returned,back,2));
    LeaveCriticalSection(&test_frontend->lock);
    bind_reader(&owner_a,FALSE);
    bind_reader(&owner_b,TRUE);
    EnterCriticalSection(&test_frontend->lock);
    CHECK(!read_owned(test_frontend,FALSE,TRUE,got,NULL,16,&count));
    LeaveCriticalSection(&test_frontend->lock);
    found=0;
    for(i=0;i<count;++i)if(got[i].EventType==KEY_EVENT) {
        WORD scan=got[i].Event.KeyEvent.wVirtualScanCode;
        if((scan==0x1d || scan==0x1e) && found<4) {
            CHECK(scan==(found<2 ? 0x1d : 0x1e));
            CHECK(!!got[i].Event.KeyEvent.bKeyDown==!(found%2));++found;
        }
    }
    CHECK(found==4);
    bind_reader(&owner_b,FALSE);
    forget_reader(&owner_a);forget_reader(&owner_b);frontend_video_dispose(&video);CloseHandle(input);CloseHandle(output);
    puts("PASS late return of two retired input sources preserves ordered boundaries");
}
static void test_input_receipt_identity(void)
{
    reader owner={0};HANDLE input,output;DWORD written,count,i,keys;ULONGLONG deadline;
    INPUT_RECORD key[2]={0},peeked[16],read[16];uint64_t peek_ids[16],read_ids[16];
    CHECK(!frontend_session_console(test_frontend,&input,&output));
    bind_reader(&owner,TRUE);
    key[0].EventType=KEY_EVENT;key[0].Event.KeyEvent.bKeyDown=TRUE;
    key[0].Event.KeyEvent.wRepeatCount=1;key[0].Event.KeyEvent.wVirtualKeyCode='A';
    key[0].Event.KeyEvent.wVirtualScanCode=0x1e;key[1]=key[0];
    CHECK(WriteConsoleInputW(input,key,2,&written) && written==2);
    deadline=GetTickCount64()+5000;
    do {
        EnterCriticalSection(&test_frontend->lock);
        CHECK(!read_owned(test_frontend,TRUE,TRUE,peeked,peek_ids,16,&count));
        LeaveCriticalSection(&test_frontend->lock);
        keys=0;for(i=0;i<count;++i)if(peeked[i].EventType==KEY_EVENT)++keys;
        if(keys<2)Sleep(10);
    }while(keys<2 && GetTickCount64()<deadline);
    CHECK(keys==2 && count==2 && peek_ids[0] && peek_ids[1] && peek_ids[0]!=peek_ids[1]);
    CHECK(!memcmp(&peeked[0],&peeked[1],sizeof(INPUT_RECORD)));
    EnterCriticalSection(&test_frontend->lock);
    CHECK(!read_owned(test_frontend,FALSE,TRUE,read,read_ids,16,&count));
    LeaveCriticalSection(&test_frontend->lock);
    CHECK(count==2 && read_ids[0]==peek_ids[0] && read_ids[1]==peek_ids[1]);
    CHECK(!memcmp(read,peeked,2*sizeof(INPUT_RECORD)));
    {
        uint64_t duplicate[2]={read_ids[0],read_ids[0]},unknown=UINT64_MAX;
        EnterCriticalSection(&test_frontend->lock);
        CHECK(prepend(test_frontend,read,duplicate,2)==ERROR_INVALID_DATA);
        CHECK(prepend(test_frontend,read,&unknown,1)==ERROR_NOT_FOUND);
        CHECK(!read_owned(test_frontend,TRUE,TRUE,peeked,peek_ids,16,&count) && !count);
        LeaveCriticalSection(&test_frontend->lock);
    }
    /* Returning only the second identical make must preserve the first one. */
    EnterCriticalSection(&test_frontend->lock);
    CHECK(!prepend(test_frontend,&read[1],&read_ids[1],1));
    CHECK(!read_owned(test_frontend,TRUE,TRUE,peeked,peek_ids,16,&count));
    CHECK(count==1 && peek_ids[0]==read_ids[1] && !memcmp(&peeked[0],&read[1],sizeof(INPUT_RECORD)));
    CHECK(!read_owned(test_frontend,FALSE,TRUE,peeked,peek_ids,16,&count));
    CHECK(count==1 && peek_ids[0]==read_ids[1]);
    LeaveCriticalSection(&test_frontend->lock);
    /* An input record with no representable physical key identity must not
     * claim a receipt that the return ledger can never resolve. */
    key[0].Event.KeyEvent.wVirtualKeyCode='Q';key[0].Event.KeyEvent.wVirtualScanCode=0xe100;
    CHECK(WriteConsoleInputW(input,key,1,&written) && written==1);
    deadline=GetTickCount64()+5000;
    do {
        EnterCriticalSection(&test_frontend->lock);
        CHECK(!read_owned(test_frontend,FALSE,TRUE,read,read_ids,16,&count));
        LeaveCriticalSection(&test_frontend->lock);
        if(!count)Sleep(10);
    }while(!count && GetTickCount64()<deadline);
    CHECK(count==1 && !read_ids[0] && read[0].Event.KeyEvent.wVirtualScanCode==0xe100);
    EnterCriticalSection(&test_frontend->lock);
    CHECK(!prepend(test_frontend,read,read_ids,1));
    CHECK(!read_owned(test_frontend,FALSE,TRUE,peeked,peek_ids,16,&count));
    CHECK(count==1 && !peek_ids[0] && !memcmp(&peeked[0],&read[0],sizeof(INPUT_RECORD)));
    LeaveCriticalSection(&test_frontend->lock);
    bind_reader(&owner,FALSE);
    forget_reader(&owner);CloseHandle(input);CloseHandle(output);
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
static void verify_dos_input_queue(frontend_session *channel)
{
    INPUT_RECORD first[130]={0},second[130]={0},received[260];
    DWORD i,count,pending;HANDLE ready=frontend_session_ready(test_frontend);
    for(i=0;i<130;++i) {
        first[i].EventType=second[i].EventType=KEY_EVENT;
        first[i].Event.KeyEvent.wRepeatCount=second[i].Event.KeyEvent.wRepeatCount=1;
        first[i].Event.KeyEvent.uChar.UnicodeChar=(WCHAR)(0x100+i);
        second[i].Event.KeyEvent.uChar.UnicodeChar=(WCHAR)(0x200+i);
    }
    EnterCriticalSection(&test_frontend->lock);
    CHECK(WaitForSingleObject(ready,0)==WAIT_TIMEOUT);
    CHECK(!prepend(test_frontend,second,NULL,130));
    CHECK(!prepend(test_frontend,first,NULL,130));
    CHECK(WaitForSingleObject(ready,0)==WAIT_OBJECT_0);
    CHECK(!read_owned(test_frontend,TRUE,TRUE,received,NULL,260,&count) && count==260);
    CHECK(!memcmp(received,first,sizeof(first)) && !memcmp(received+130,second,sizeof(second)));
    CHECK(!read_owned(test_frontend,FALSE,TRUE,received,NULL,17,&count) && count==17);
    CHECK(!memcmp(received,first,17*sizeof(*first)));
    CHECK(WaitForSingleObject(ready,0)==WAIT_OBJECT_0);
    input_item *space;CHECK(input_space(test_frontend,MAXDWORD,TRUE,&space)==ERROR_ARITHMETIC_OVERFLOW);
    CHECK(!read_owned(test_frontend,FALSE,TRUE,received,NULL,260,&count) && count==243);
    CHECK(!memcmp(received,first+17,113*sizeof(*first)) && !memcmp(received+113,second,sizeof(second)));
    CHECK(WaitForSingleObject(ready,0)==WAIT_TIMEOUT);
    CHECK(FlushConsoleInputBuffer(channel->input_handle));
    CHECK(!prepend(test_frontend,first,NULL,3));
    LeaveCriticalSection(&test_frontend->lock);
    /* Both backend channels consume the same frontend-owned unsent queue.
     * Handoff must not inject these records into the visible Console. */
    ntcon_finish(channel);
    CHECK(WaitForSingleObject(ready,0)==WAIT_OBJECT_0);
    CHECK(GetNumberOfConsoleInputEvents(channel->input_handle,&pending) && pending==0);
    CHECK(!fixture_attach(channel));
    EnterCriticalSection(&test_frontend->lock);
    CHECK(!read_owned(test_frontend,FALSE,TRUE,received,NULL,3,&count) && count==3);
    CHECK(!memcmp(received,first,3*sizeof(*first)));
    LeaveCriticalSection(&test_frontend->lock);
    ntcon_finish(channel);
    CHECK(!fixture_attach(channel));
    EnterCriticalSection(&test_frontend->lock);
    CHECK(FlushConsoleInputBuffer(channel->input_handle));
    do { CHECK(!read_owned(test_frontend,FALSE,TRUE,received,NULL,260,&count)); } while(count);
    LeaveCriticalSection(&test_frontend->lock);
    /* Keep OS control-dispatch thread initialization outside the separate
     * steady-state channel handle-count experiment. The --input-output
     * process exercises actual delivery, not merely survival of the event. */
    if(input_output_only)CHECK(SetConsoleCtrlHandler(NULL,FALSE));
    for(i=0;input_output_only && i<2;++i) {
        CHECK(GenerateConsoleCtrlEvent(i ? CTRL_BREAK_EVENT : CTRL_C_EVENT,0));
        CHECK(WaitForSingleObject(ready,5000)==WAIT_OBJECT_0);
        EnterCriticalSection(&test_frontend->lock);
        CHECK(!read_owned(test_frontend,FALSE,TRUE,received,NULL,260,&count) && count==4);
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
        LeaveCriticalSection(&test_frontend->lock);
    }
    if(input_output_only)
        fprintf(private_report ? private_report : stdout,
            "PASS real Console Ctrl+C/Break reaches the active copied input queue as complete key gestures\n");
    puts("PASS DOS input growth, atomic prepend/order, peek, partial drain/readiness, overflow preservation and shared native-channel handoff");
}
static void run_case(unsigned mode,unsigned round)
{
    frontend_session_service scope={0};
    frontend_session *channel;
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
        DWORD flags;
        CHECK(channel->grid.cells && (input_output_only || channel->grid.cells[0].Char.UnicodeChar==L'K'));
        CHECK(GetHandleInformation(channel->original,&flags) && !(flags&HANDLE_FLAG_INHERIT));
        CHECK(GetHandleInformation(channel->input_handle,&flags) && !(flags&HANDLE_FLAG_INHERIT));
    }
    CHECK(channel->input.attached);
    if(mode<5)CHECK(!fixture_prepare(channel,(COORD){80,25}));
    CHECK(DuplicateHandle(GetCurrentProcess(),scope.base.reader,GetCurrentProcess(),
        &thread,0,FALSE,DUPLICATE_SAME_ACCESS));
    CHECK(DuplicateHandle(GetCurrentProcess(),attached_ready,GetCurrentProcess(),
        &ready,0,FALSE,DUPLICATE_SAME_ACCESS));
    {
        INPUT_RECORD stale[64];DWORD count;
        EnterCriticalSection(&test_frontend->lock);
        CHECK(FlushConsoleInputBuffer(channel->input_handle));
        do { CHECK(!read_owned(test_frontend,FALSE,TRUE,stale,NULL,64,&count)); } while(count);
        LeaveCriticalSection(&test_frontend->lock);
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
            CHECK(WriteConsoleInputW(channel->input_handle,keys,4,&written) && written==4);
            deadline=GetTickCount64()+5000;
            do {
                EnterCriticalSection(&test_frontend->lock);
                CHECK(!read_owned(test_frontend,source_unread,TRUE,received,NULL,16,&count));
                LeaveCriticalSection(&test_frontend->lock);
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
            EnterCriticalSection(&test_frontend->lock);
            CHECK(!read_owned(test_frontend,FALSE,TRUE,received,NULL,16,&count));
            LeaveCriticalSection(&test_frontend->lock);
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
            EnterCriticalSection(&test_frontend->lock);
            do { CHECK(!read_owned(test_frontend,FALSE,TRUE,records,NULL,64,&count)); } while(count);
            LeaveCriticalSection(&test_frontend->lock);
            physical.EventType=KEY_EVENT;physical.Event.KeyEvent.bKeyDown=TRUE;
            physical.Event.KeyEvent.wRepeatCount=1;physical.Event.KeyEvent.wVirtualKeyCode='Z';
            CHECK(WriteConsoleInputW(channel->input_handle,&physical,1,&written) && written==1);
            CHECK(PostMessageW(window,WM_KEYDOWN,'A',0x001e0001));
            CHECK(PostMessageW(window,WM_KEYUP,'A',(LPARAM)0xc01e0001));
            deadline=GetTickCount64()+5000;
            while(keys<2 && GetTickCount64()<deadline) {
                EnterCriticalSection(&test_frontend->lock);
                CHECK(!read_owned(test_frontend,FALSE,TRUE,records,NULL,64,&count));
                LeaveCriticalSection(&test_frontend->lock);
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
            EnterCriticalSection(&test_frontend->lock);
            CHECK(!read_owned(test_frontend,FALSE,TRUE,records,NULL,64,&count));
            LeaveCriticalSection(&test_frontend->lock);
            for(i=0;i<count;++i)if(records[i].EventType==KEY_EVENT) {
                CHECK(records[i].Event.KeyEvent.wVirtualKeyCode=='B');
                CHECK(records[i].Event.KeyEvent.bKeyDown==(keys==0));++keys;
            }
            CHECK(keys==2);
            puts("PASS Window retirement releases held DOS B before returning to Console");
        }
        if(!round)puts("PASS production channel complete graphics opens Window; partial/static frames and explicit TEXT retain correct mode");
        channel->grid.cells[0].Char.UnicodeChar=L'K';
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
        uint32_t serial=channel->video.serial;
        console_video_description stale={0};
        CHECK(serial && channel->video.pixels);
        CHECK(frontend_video_begin(&channel->video,serial,&stale)==ERROR_INVALID_DATA);
    }
    if(mode==0 && round<4) {
        ULONGLONG deadline;
        /* The next fixture starts in text mode. End the graphics scenario
         * explicitly, independently of closing this worker's channel. */
        ++request.sequence;request.operation=CONSOLE_IO_VIDEO_TEXT;
        request.state=(console_io_state){0};
        request.state.mode=channel->video.serial+1;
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
            CHECK(WriteConsoleInputW(channel->input_handle,&key,1,&written) && written==1);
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
            struct {console_native_frame frame; CHAR_INFO cells[80*25];} output={
                .frame={.state={.width=80,.height=25,.right=79,.bottom=24,.cursor_size=25,.cursor_visible=1,
                    .pointer_x=-1,.pointer_y=-1,.attribute=7},.rows={(1u<<25)-1}}};
            output.cells[0].Char.UnicodeChar='K';output.cells[1].Char.UnicodeChar='!';
            console_video_description d={.kind=CONSOLE_VIDEO_NATIVE,.width=80,.height=25,.stride=320,.depth=32,.bytes=sizeof output};
            request.sequence=round ? 4 : 8;request.operation=CONSOLE_IO_VIDEO_BEGIN;
            request.state=(console_io_state){.mode=1};request.data=(BYTE *)&d;request.bytes=sizeof d;
            peer_request(&request);peer_io(FALSE,&reply,CONSOLE_IO_REPLY_HEADER_BYTES);
            CHECK(reply.result && reply.sequence==request.sequence && !reply.bytes);
            ++request.sequence;request.operation=CONSOLE_IO_VIDEO_DATA;
            request.data=(BYTE *)&output;request.bytes=sizeof output;
            peer_request(&request);peer_io(FALSE,&reply,CONSOLE_IO_REPLY_HEADER_BYTES);
            CHECK(reply.result && reply.sequence==request.sequence && !reply.bytes && channel->video.published_serial==1);
            puts("PASS queued input is consumed and the following output completes on the real variable-record channel");
        }
    } else if(mode==2) {
        /* Real channel callback reads frontend policy under the I/O lock.
         * CAI switches the current text frame immediately. */
        unsigned selection;
        request.sequence=2;request.operation=CONSOLE_IO_PEEK_INPUT;
        for(selection=0;selection<3;++selection) {
            BOOL wanted=selection==1;
            ULONGLONG deadline=GetTickCount64()+5000;
            if(wanted) {
                const DWORD ctrl=LEFT_CTRL_PRESSED, both=ctrl|LEFT_ALT_PRESSED;
                INPUT_RECORD keys[]={
                    console_key(VK_CONTROL,0x1d,TRUE,ctrl),
                    console_key(VK_MENU,0x38,TRUE,both),
                    console_key('I',0x17,TRUE,both),
                    console_key('I',0x17,TRUE,both),
                    console_key('I',0x17,FALSE,both),
                    console_key(VK_MENU,0x38,FALSE,ctrl),
                    console_key(VK_CONTROL,0x1d,FALSE,0),
                    console_key('X',0x2d,TRUE,0)
                };
                console_io_input received[4];DWORD written;
                keys[7].Event.KeyEvent.uChar.UnicodeChar=L'x';
                CHECK(WriteConsoleInputW(channel->input_handle,keys,2,&written) && written==2);
                CHECK(WaitForSingleObject(frontend_session_ready(test_frontend),50)==WAIT_TIMEOUT);
                CHECK(WriteConsoleInputW(channel->input_handle,keys+2,6,&written) && written==6);
                CHECK(WaitForSingleObject(frontend_session_ready(test_frontend),5000)==WAIT_OBJECT_0);
                request.operation=CONSOLE_IO_PEEK_INPUT;request.state.mode=0;request.state.count=4;
                do {
                    peer_request(&request);
                    peer_io(FALSE,&reply,CONSOLE_IO_REPLY_HEADER_BYTES);
                    CHECK(reply.result && reply.state.count<=ARRAYSIZE(received) && reply.bytes==reply.state.count*sizeof(*received));
                    if(reply.bytes)peer_io(FALSE,received,reply.bytes);
                    if(reply.state.count>2 && private_report)for(unsigned i=0;i<reply.state.count;i++)
                        fprintf(private_report,"CAI round=%u event=%u type=%u key=%u down=%u action=%u\n",
                            round,i,received[i].type,received[i].event.key.virtual_key,
                            received[i].event.key.key_down,received[i].event.frame.action);
                    CHECK(reply.state.count<=2);
                    ++request.sequence;
                    if(reply.state.count==2)break;
                    Sleep(10);
                }while(GetTickCount64()<deadline);
                CHECK(reply.state.count==2);
                unsigned enter=received[0].type==CONSOLE_INPUT_FRAME_MOUSE?0:1;
                CHECK(received[enter].type==CONSOLE_INPUT_FRAME_MOUSE &&
                      received[enter].event.frame.action==CONSOLE_MOUSE_ENTER &&
                      received[enter].event.frame.width && received[enter].event.frame.height);
                CHECK(received[!enter].type==KEY_EVENT && received[!enter].event.key.virtual_key=='X' &&
                      received[!enter].event.key.character=='x');
                request.operation=CONSOLE_IO_READ_INPUT;
                peer_request(&request);
                peer_io(FALSE,&reply,CONSOLE_IO_REPLY_HEADER_BYTES);
                CHECK(reply.result && reply.state.count==2 && reply.bytes==2*sizeof(*received));
                peer_io(FALSE,received+2,reply.bytes);++request.sequence;
                CHECK(!memcmp(received,received+2,reply.bytes));
                CHECK(reply.state.input==1);
                request.operation=CONSOLE_IO_PEEK_INPUT;request.state.count=0;
            } else if(selection==2){HWND w=FindWindowW(L"LibKvmWindow",NULL);CHECK(w && PostMessageW(w,WM_CLOSE,0,0));}
            do {
                peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
                peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));
                CHECK(reply.result && !reply.bytes);++request.sequence;
                if(reply.state.input==wanted)break;
                Sleep(10);
            } while(GetTickCount64()<deadline);

            if(private_report)fprintf(private_report,"CAI selection=%u elapsed=%llu\n",selection,GetTickCount64()+5000-deadline);
            CHECK(reply.state.input==wanted && !!FindWindowW(L"LibKvmWindow",NULL)==wanted);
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
        CHECK(reply.result && channel->snapshot && reply.state.width>0 && reply.state.cursor_size);
        console_io_state header=reply.state;
        contender=CreateThread(NULL,0,snapshot_contender,acquired,0,NULL);CHECK(contender);
        CHECK(WaitForSingleObject(acquired,0)==WAIT_TIMEOUT);
        request.sequence=3;request.operation=CONSOLE_IO_READ_CELLS_W;
        request.state.width=request.state.height=1;
        peer_request(&request);peer_io(FALSE,&reply,CONSOLE_IO_REPLY_HEADER_BYTES);
        CHECK(reply.result && reply.bytes==sizeof(console_io_cell));
        console_io_cell first;
        peer_io(FALSE,&first,reply.bytes);
        CHECK(first.character=='K');
        request.state=(console_io_state){0};
        CHECK(WaitForSingleObject(acquired,0)==WAIT_TIMEOUT);
        request.sequence=4;request.operation=CONSOLE_IO_SNAPSHOT_END;
        peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));
        CHECK(reply.result && !channel->snapshot && !memcmp(&header,&reply.state,sizeof header));
        CHECK(WaitForSingleObject(acquired,5000)==WAIT_OBJECT_0);
        CHECK(WaitForSingleObject(contender,5000)==WAIT_OBJECT_0);
        CloseHandle(contender);ResetEvent(acquired);
        request.sequence=5;request.operation=CONSOLE_IO_SNAPSHOT_BEGIN;
        peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));
        CHECK(reply.result && channel->snapshot);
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
        CHECK(!channel->snapshot);
        if(!round)puts("PASS channel snapshot blocks concurrent screen owner until END; EOF and invalid activation release held lock");
    }
    if(mode==6) {
        console_io_cell replacement={'R',0x4f};
        request.sequence=2;request.operation=CONSOLE_IO_PUBLICATION_BEGIN;
        request.state=(console_io_state){.mode=1,.width=80,.height=25};
        peer_io(TRUE,&request,(DWORD)offsetof(console_io_request,data));
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));CHECK(reply.result);
        request.sequence=3;request.operation=CONSOLE_IO_WRITE_CELLS_W;
        request.state.width=request.state.height=1;request.bytes=sizeof(replacement);
        memcpy(request.data,&replacement,sizeof(replacement));
        peer_request(&request);
        peer_io(FALSE,&reply,(DWORD)offsetof(console_io_reply,data));CHECK(reply.result);
        CloseHandle(peer);peer=NULL;
        CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
        CHECK(!channel->grid.candidate);
        CHECK(channel->grid.cells && channel->grid.cells[0].Char.UnicodeChar==L'K');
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
    if(mode==4) { DWORD handles;
        CHECK(GetProcessHandleCount(GetCurrentProcess(),&handles));
        printf("completed graphics/channel round=%u handles=%lu tick=%llu\n",round,handles,GetTickCount64());
        test_frontend->grid.cells[0].Char.UnicodeChar='K'; }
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
    CHECK(!fixture_attach(frontend));
    description.palette[1]=0xffffff;
    CHECK(!fixture_publish(frontend,1,&description,pixels));
    CHECK(!fixture_drain(frontend));
    deadline=GetTickCount64()+10000;
    while(!(window=FindWindowW(L"LibKvmWindow",NULL)) && GetTickCount64()<deadline)Sleep(10);
    CHECK(window);
    CHECK(SetConsoleMode(input,before^ENABLE_ECHO_INPUT));
    CHECK(!frontend_session_return_console(frontend));
    CHECK(!IsWindow(window));
    CHECK(GetConsoleMode(input,&after) && after==before);
    CHECK(fixture_attach(frontend)==ERROR_INVALID_STATE);
    CHECK(!frontend_session_return_console(frontend));
    CHECK(!IsWindow(window));
    CHECK(!frontend_session_destroy(frontend));
    frontend_video_dispose(&video);CloseHandle(input);CloseHandle(output);
    fprintf(private_report ? private_report : stdout,
        "PASS management return restores mode, closes CAI, rejects late owner/video and permits terminal disposal\n");
    return 0;
}

static void cell_is(const CHAR_INFO *cells,WORD at,WCHAR want,WORD attr)
{
    CHECK(cells && cells[at].Char.UnicodeChar==want && cells[at].Attributes==attr);
}

static DWORD op(frontend_session *s,DWORD code,console_io_state state,void *p,DWORD bytes)
{
    BYTE scratch[CONSOLE_IO_TILE_BYTES];
    return fixture_send(s,&(console_io_request){.operation=code,.state=state,.bytes=bytes,.data=p},&(console_io_reply){.data=scratch});
}
static void test_standalone(unsigned step)
{
    frontend_session *s=test_frontend;
    console_video_description d={.kind=CONSOLE_VIDEO_TEXT_FRAME,.width=80,.height=25,.stride=80*step};
    d.bytes=sizeof(console_text_style)+d.stride*d.height;
    console_text_style *style=calloc(1,d.bytes);
    CHECK(style);
    style->font_height=16;style->cursor_visible=1;
    style->cursor_column=3;style->cursor_row=24;style->cursor_height=4;
    BYTE *text=(BYTE *)(style+1);
    for(unsigned i=0;i<80*25;i++){text[i*step]=' ';text[i*step+1]=7;}
    text[0]='K';text[1]=0x1e;
    if(step==3)text[2]=CONSOLE_TEXT_UNDERLINE;
    CHECK(!fixture_attach(s));
    CHECK(!fixture_publish(s,1,&d,style));
    CHECK(!fixture_drain(s));
    CHECK(s->video.published_serial==1 && !s->video.pending);
    CHECK(!op(s,CONSOLE_IO_SNAPSHOT_BEGIN,(console_io_state){0},NULL,0));
    CHECK(!op(s,CONSOLE_IO_SNAPSHOT_END,(console_io_state){0},NULL,0));
    CHAR_INFO *page=s->grid.cells;
    WORD attr=(WORD)(0x1e|(step==3 ? COMMON_LVB_UNDERSCORE : 0));
    cell_is(page,0,L'K',attr);
    DWORD next=2;
    if(step==3){
        text[2]=CONSOLE_TEXT_STYLE_MASK+1;
        CHECK(fixture_publish(s,next++,&d,style)==ERROR_INVALID_DATA);
        text[2]=CONSOLE_TEXT_UNDERLINE;
    }
    DWORD revision=s->video.configuration_serial;
    CHECK(revision);
    d.palette[1]=0x00ad34;
    text[0]='N';style->cursor_column=7;
    s->video.configuration_serial=MAXDWORD;
    CHECK(fixture_publish(s,next++,&d,style)==ERROR_ARITHMETIC_OVERFLOW);
    s->video.configuration_serial=revision;
    CHECK(!s->video.pending && s->video.published_serial==1 && s->grid.cells==page);
    CHECK(s->video.serial==next-1 && s->video.configuration.palette[1]==0);
    CHECK(fixture_publish(s,next-1,&d,style)==ERROR_INVALID_DATA);
    CHECK(s->grid.state.x==3 && s->grid.state.y==24);
    cell_is(page,0,L'K',attr);
    text[0]='M';
    CHECK(!fixture_publish(s,next++,&d,style));
    CHECK(s->grid.deferred && s->grid.cells==page && !s->grid.candidate);
    text[0]='N';
    CHECK(!fixture_publish(s,next,&d,style));
    CHECK(s->grid.deferred && s->grid.cells==page && !s->grid.candidate);
    cell_is(page,0,L'K',attr);
#ifdef NTCON_FRAME_FAILURE_TEST
    /* Display-only frames stay independent of handoff allocation. */
    fail_allocate=TRUE;
    CHECK(!fixture_drain(s) && fail_allocate);
    CHECK(op(s,CONSOLE_IO_SNAPSHOT_BEGIN,(console_io_state){0},NULL,0)==ERROR_OUTOFMEMORY && !fail_allocate);
    CHECK(s->grid.deferred && s->grid.cells==page && !s->grid.candidate && !s->snapshot);
    cell_is(page,0,L'K',attr);
#endif
    CHECK(!fixture_drain(s) && s->video.published_serial==next && s->video.configuration_serial==revision+1);
    CHECK(!op(s,CONSOLE_IO_SNAPSHOT_BEGIN,(console_io_state){0},NULL,0));
    CHECK(!op(s,CONSOLE_IO_SNAPSHOT_END,(console_io_state){0},NULL,0));
    cell_is(s->grid.cells,0,L'N',attr);
    CHECK(s->grid.state.x==7 && s->grid.state.y==24);
    text[0]='R';
    CHECK(!fixture_publish(s,++next,&d,style));
    CHECK(!op(s,CONSOLE_IO_SNAPSHOT_BEGIN,(console_io_state){0},NULL,0));
    CHECK(!op(s,CONSOLE_IO_SNAPSHOT_END,(console_io_state){0},NULL,0));
    cell_is(s->grid.cells,0,L'R',attr);
    text[0]='F';style->cursor_visible=0;style->cursor_column=12;
    CHECK(!fixture_publish(s,++next,&d,style));
    ntcon_finish(s);
    cell_is(s->grid.cells,0,L'F',attr);
    CHECK(!s->grid.state.cursor_visible && s->grid.state.x==12);
    free(style);
}
static void test_transactions(void)
{
    frontend_session *s=test_frontend;
    console_io_state empty={0};
    test_standalone(2);
    test_standalone(3);
    CHECK(!fixture_attach(s));
    CHECK(fixture_attach(s)==ERROR_BUSY);
    CHECK(fixture_prepare(s,(COORD){80,0})==ERROR_INVALID_DATA);
    char title[]="nested title",copy[CONSOLE_IO_TITLE_BYTES];
    CHECK(!op(s,CONSOLE_IO_PUBLISH_TITLE_A,empty,title,sizeof title));
    ntcon_finish(s);CHECK(!fixture_attach(s));
    console_io_reply r={.data=(BYTE *)copy};
    CHECK(!fixture_send(s,&(console_io_request){.operation=CONSOLE_IO_GET_HANDOFF_TITLE_A},&r));
    CHECK(r.bytes==sizeof title && !strcmp(title,copy));
    DWORD serial=0;
    for(int rows=25;rows<=28;rows+=3){
        CHECK(!fixture_prepare(s,(COORD){80,30}));
        CHAR_INFO *page=s->grid.cells;
        CHAR_INFO cells[80*30]={0};
        cells[161]=(CHAR_INFO){.Char.UnicodeChar='K',.Attributes=0x1e};
        console_io_state at={.width=80,.height=30,.bottom=29,.right=79};
        uint32_t palette[16]={0,0x11aa55+(DWORD)rows};
        console_io_state end={.width=80,.height=30,.x=7,.y=rows+1,.cursor_size=25,.cursor_visible=1,
            .pointer_x=-1,.pointer_y=-1,.right=79,.top=2,.bottom=rows+1,.attribute=7};
        /* A visible update carries only the changed rows. A snapshot must be complete. */
        struct {console_native_frame f;CHAR_INFO cells[80*28];} visible={.f.state=end};
        console_video_description d={.kind=CONSOLE_VIDEO_NATIVE,.width=80,.height=rows,.stride=320,.depth=32};
        visible.f.rows[0]=(1u<<rows)-1;
        visible.cells[1]=(CHAR_INFO){.Char.UnicodeChar='J',.Attributes=0x1e};
        visible.cells[80].Char.UnicodeChar='R';
        d.bytes=sizeof visible.f+rows*d.stride;
        visible.f.state.x=5;
        CHECK(!fixture_publish(s,++serial,&d,&visible) && !fixture_drain(s));
        CHECK(s->grid.deferred && s->grid.cells==page && s->grid.view.Top==2);
        visible.f.rows[0]=1;
        visible.cells[1]=cells[161];
        d.bytes=sizeof visible.f+d.stride;
        CHECK(!fixture_publish(s,++serial,&d,&visible));
        visible.f.state.x=7;
        visible.f.rows[0]=0;d.bytes=sizeof visible.f;
        CHECK(!fixture_publish(s,++serial,&d,&visible) && !fixture_drain(s));
        CHECK(s->grid.cells==page && s->grid.deferred && !s->grid.candidate);
        CHECK(!op(s,CONSOLE_IO_SNAPSHOT_BEGIN,empty,NULL,0));
        CHECK(!op(s,CONSOLE_IO_SNAPSHOT_END,empty,NULL,0));
        page=s->grid.cells;SMALL_RECT view=s->grid.view;
        cell_is(page,1,L'K',0x1e);cell_is(page,80,L'R',0);
        CHECK(s->grid.state.x==7 && s->grid.state.y==rows-1);
        for(unsigned pass=0;pass<5;++pass){
            console_io_state begin={.mode=1,.width=80,.height=30};
            CHECK(!op(s,CONSOLE_IO_PUBLICATION_BEGIN,begin,NULL,0));
            if(pass!=3)CHECK(!op(s,CONSOLE_IO_WRITE_CELLS_W,at,cells,sizeof cells));
            CHECK(s->grid.cells==page && !memcmp(&s->grid.view,&view,sizeof view));
            CHECK(fixture_drain(s)==ERROR_BUSY);
            end.mode=++serial;
            if(pass==1){
                end.right=80;
                CHECK(op(s,CONSOLE_IO_PUBLICATION_END,end,palette,sizeof palette)==ERROR_INVALID_DATA);
                end.right=79;
            }
            if(pass==2){
                DWORD revision=s->video.configuration_serial;
                s->video.configuration_serial=MAXDWORD;
                palette[1]++;
                CHECK(op(s,CONSOLE_IO_PUBLICATION_END,end,palette,sizeof palette)==ERROR_ARITHMETIC_OVERFLOW);
                s->video.configuration_serial=revision;
            }
            if(pass==3)CHECK(op(s,CONSOLE_IO_PUBLICATION_END,end,palette,sizeof palette)==ERROR_INVALID_DATA);
            if(pass==4){
                CHECK(!op(s,CONSOLE_IO_PUBLICATION_END,end,palette,sizeof palette));
                break;
            }
            CHECK(!op(s,CONSOLE_IO_PUBLICATION_ABORT,empty,NULL,0));
            CHECK(!s->grid.candidate && s->grid.cells==page);
        }
        CHECK(!fixture_drain(s));
        CHECK(s->video.published_serial==serial && !s->grid.candidate);
        cell_is(s->grid.cells,161,L'K',0x1e);
        CHECK(s->grid.state.height==30 && s->grid.state.y==rows+1);
        HANDLE in,out;
        CHECK(!frontend_session_console(s,&in,&out));
        CONSOLE_SCREEN_BUFFER_INFO b;
        CHAR_INFO projected;
        SMALL_RECT projected_region={1,0,1,0};
        CHECK(ReadConsoleOutputW(out,&projected,(COORD){1,1},(COORD){0},&projected_region) && projected_region.Right==1 && projected_region.Bottom==0);
        cell_is(&projected,0,L'K',0x1e);
        CHECK(GetConsoleScreenBufferInfo(out,&b) && b.dwCursorPosition.X==7 && b.dwCursorPosition.Y==rows-1);
        CHECK(!fixture_drain(s));
        CHECK(!fixture_prepare(s,(COORD){80,(SHORT)rows}));
        cell_is(s->grid.cells,1,L'K',0x1e);
        CHECK(s->grid.state.height==rows && s->grid.state.y==rows-1);
        CloseHandle(in);CloseHandle(out);
    }
    ntcon_finish(s);
    CHECK(!frontend_session_park(s) && !frontend_session_park(s));
    fprintf(private_report?private_report:stdout,"PASS standalone and native transactions, cursor projection, abort, title, geometry and serial checks\n");
}

int main(int argc,char **argv)
{
    unsigned round,mode;DWORD before=0,after;
    CONSOLE_CURSOR_INFO original_cursor={0};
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
            fprintf(private_report ? private_report : stdout,"private Console font=%dx%d maximum=%dx%d\n",
                font.dwFontSize.X,font.dwFontSize.Y,
                GetLargestConsoleWindowSize(fixture_output).X,
                GetLargestConsoleWindowSize(fixture_output).Y);
            CloseHandle(fixture_output);
        }
    }
    if(argc==2 && !strcmp(argv[1],"--worker-wait")) {Sleep(INFINITE);return 0;}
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
    BOOL source_only=FALSE;
    const WCHAR *flags[]={L"MVDM_TEST_SOURCE_OWNER",L"MVDM_TEST_SOURCE_WINDOW_OWNER",L"MVDM_TEST_INPUT_RECEIPT",
        L"MVDM_TEST_INPUT_COMPACTION",L"MVDM_TEST_INPUT_MIXED_SOURCES"};
    for(unsigned i=0;i<ARRAYSIZE(flags);i++)if(GetEnvironmentVariableW(flags[i],NULL,0))source_only=TRUE;
    if(GetEnvironmentVariableW(L"MVDM_TEST_SOURCE_HANDOFF",NULL,0)){
        CHECK(!fixture_attach(test_frontend));
        CHECK(!fixture_prepare(test_frontend,(COORD){80,25}));
        test_frontend->grid.cells[0].Char.UnicodeChar='K';
        ntcon_finish(test_frontend);
        run_case(0,0);
        source_only=TRUE;
    }
    if(source_only){
        CHECK(!frontend_session_destroy(test_frontend));CloseHandle(read_entered);
        if(private_report)fclose(private_report);
        return 0;
    }
    test_transactions();
#ifdef NTCON_FRAME_FAILURE_TEST
    test_projection_failure_pipe(FALSE);
    test_projection_failure_pipe(TRUE);
#endif
    if(cursor_only || (argc==3 && !strcmp(argv[1],"--geometry-child"))){
        CHECK(!frontend_session_destroy(test_frontend));
        CloseHandle(read_entered);
        if(private_report)fclose(private_report);
        return 0;
    }
    if(argc==2 && !strcmp(argv[1],"--stop-join")) {
        frontend_session_service scope={0};
        frontend_session *channel;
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
        CHECK(channel->input.attached);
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
    CHECK(!fixture_attach(test_frontend));
    CHECK(!fixture_prepare(test_frontend,(COORD){80,25}));
    test_frontend->grid.cells[0].Char.UnicodeChar='K';
    test_frontend->grid.state.x=1;test_frontend->grid.state.y=0;
    ntcon_finish(test_frontend);
    if(argc==2 && (!strcmp(argv[1],"--input-output") || !strcmp(argv[1],"--present-barrier"))){
        input_output_only=!strcmp(argv[1],"--input-output");
        run_case(input_output_only,0);
        CHECK(!frontend_session_destroy(test_frontend));CloseHandle(read_entered);
        return 0;
    }
    for(mode=0;mode<6;++mode)run_case(mode,0);
    run_case(6,0);run_case(6,1);
    wait_initial_window_resources();
    DWORD initial;
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&initial));
    /* A private desktop releases its initial UI objects asynchronously.
     * Measure all rounds for growth and the final four for exact balance. */
    for(round=1;round<=16;++round){
        if(round==13)CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
        for(mode=0;mode<6;++mode)run_case(mode,round);
    }
    wait_initial_window_resources();
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&after));
    fprintf(private_report ? private_report : stdout,
        "channel handles before=%lu after=%lu\n",before,after);
    fprintf(private_report ? private_report : stdout,"all rounds handles initial=%lu final=%lu\n",initial,after);
    CHECK(after<=initial && after==before);

    CHECK(!frontend_session_destroy(test_frontend));
    CloseHandle(read_entered);
    if(private_report) {fprintf(private_report,"PASS private Console handoff fixture\n");fclose(private_report);}
    return 0;
}
