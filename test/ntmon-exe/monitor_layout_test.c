/* Native Console fixture: exercises the product renderer in a private buffer.
 * No broker, guest session or visible screen-buffer switch is needed. */
#include <windows.h>
enum { NTMON_EXE_TEST_MONITOR_COLUMNS=80, NTMON_EXE_TEST_MONITOR_ROWS=25, NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE=0x17, NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE=0x71,
       NTMON_EXE_TEST_MONITOR_TAB_ATTRIBUTE=0x71, NTMON_EXE_TEST_MONITOR_STATUS_ATTRIBUTE=0x3f, NTMON_EXE_TEST_MONITOR_SCROLL_ATTRIBUTE=0x70, NTMON_EXE_TEST_MONITOR_THUMB_ATTRIBUTE=0 };
static DWORD ntmon_exe_test_virtual_mode;
static BOOL ntmon_exe_test_headless;
#define GetSystemTimeAsFileTime(p) (*(p)=(FILETIME){0,31000000})
#define GetStdHandle(id) (ntmon_exe_test_headless ? NULL : GetStdHandle(id))
#define GetConsoleMode(h,p) (ntmon_exe_test_headless ? (*(p)=ntmon_exe_test_virtual_mode,TRUE) : GetConsoleMode(h,p))
#define SetConsoleMode(h,m) (ntmon_exe_test_headless ? (ntmon_exe_test_virtual_mode=(m),TRUE) : SetConsoleMode(h,m))
static ULONGLONG WINAPI ntmon_exe_test_fixture_ticks(void);
static DWORD WINAPI ntmon_exe_test_fixture_wait(HANDLE,DWORD);
static BOOL WINAPI ntmon_exe_test_fixture_input(HANDLE,PINPUT_RECORD,DWORD,LPDWORD);
static BOOL WINAPI ntmon_exe_test_fixture_write(HANDLE,const CHAR_INFO *,COORD,COORD,PSMALL_RECT);
#define GetTickCount64 ntmon_exe_test_fixture_ticks
#define WaitForSingleObject ntmon_exe_test_fixture_wait
#define ReadConsoleInputW ntmon_exe_test_fixture_input
#define WriteConsoleOutputW ntmon_exe_test_fixture_write
#define common_base_srv_broker_rpc_capture_scope ntmon_exe_test_fixture_capture_scope
#define wmain ntmon_exe_test_monitor_product_main
#define common_rpc_task_snapshot ntmon_exe_test_fixture_task_snapshot
#define common_rpc_close_management_node ntmon_exe_test_fixture_close_node
#define common_rpc_worker_task_trace ntmon_exe_test_fixture_task_trace
#include "../../src/ntmon-exe/main.c"
#undef wmain
#undef common_base_srv_broker_rpc_capture_scope
#undef GetTickCount64
#undef WaitForSingleObject
#undef ReadConsoleInputW
#undef WriteConsoleOutputW
#include <assert.h>
#include <stddef.h>

/* The fixture owns an isolated scope and replaces all snapshot calls. */
DWORD common_base_srv_broker_run16_id;
BOOL ntmon_exe_test_fixture_capture_scope(common_base_srv_broker_rpc_scope *scope)
{
    ZeroMemory(scope,sizeof(*scope));scope->valid=TRUE;
    lstrcpyW(scope->endpoint,L"ntvdm-basesrv-0-00000000-00000000-1");
    return TRUE;
}

static const DTASKMGR_WORKER *ntmon_exe_test_reply_items;
static ULONG ntmon_exe_test_reply_count,ntmon_exe_test_close_calls;
static DWORD ntmon_exe_test_reply_error,ntmon_exe_test_close_error;
static DTASKMGR_KEY ntmon_exe_test_closed_key;
static BOOL ntmon_exe_test_loop_test;
static CHAR_INFO ntmon_exe_test_screen[NTMON_EXE_TEST_MONITOR_COLUMNS*NTMON_EXE_TEST_MONITOR_ROWS];
static DWORD ntmon_exe_test_writes,ntmon_exe_test_last_writes,ntmon_exe_test_waits;
static ULONGLONG ntmon_exe_test_clock_value;
static unsigned ntmon_exe_test_loop_exit;
static ULONGLONG WINAPI ntmon_exe_test_fixture_ticks(void){return ntmon_exe_test_loop_test ? ntmon_exe_test_clock_value : GetTickCount64();}
static BOOL WINAPI ntmon_exe_test_fixture_write(HANDLE h,const CHAR_INFO *cells,COORD size,COORD at,PSMALL_RECT area)
{
    ++ntmon_exe_test_writes;
    assert(size.X==80 && size.Y==25 && !at.X && !at.Y);
    assert(!area->Left && !area->Top && area->Right==79 && area->Bottom==24);
    if(h)return WriteConsoleOutputW(h,cells,size,at,area);
    memcpy(ntmon_exe_test_screen,cells,sizeof(ntmon_exe_test_screen));
    return TRUE;
}
static BOOL WINAPI ntmon_exe_test_fixture_input(HANDLE h,PINPUT_RECORD record,DWORD count,LPDWORD read)
{
    if(!ntmon_exe_test_loop_test)return ReadConsoleInputW(h,record,count,read);
    if(ntmon_exe_test_loop_exit==1){SetLastError(ERROR_READ_FAULT);return FALSE;}
    ZeroMemory(record,sizeof(*record));record->EventType=KEY_EVENT;
    record->Event.KeyEvent.bKeyDown=TRUE;record->Event.KeyEvent.wVirtualKeyCode=VK_ESCAPE;
    *read=1;return TRUE;
}
static DWORD WINAPI ntmon_exe_test_fixture_wait(HANDLE h,DWORD timeout)
{
    if(!ntmon_exe_test_loop_test)return WaitForSingleObject(h,timeout);
    assert(timeout==1000);++ntmon_exe_test_waits;ntmon_exe_test_clock_value+=timeout;
    if(ntmon_exe_test_waits==2 || ntmon_exe_test_waits==5)assert(ntmon_exe_test_writes==ntmon_exe_test_last_writes); /* Same snapshot/error: no repaint. */
    else assert(ntmon_exe_test_writes==ntmon_exe_test_last_writes+1);
    ntmon_exe_test_last_writes=ntmon_exe_test_writes;
    if(ntmon_exe_test_waits==2)ntmon_exe_test_reply_count=0; /* Removal must paint on the next sample. */
    if(ntmon_exe_test_waits==3)ntmon_exe_test_reply_error=ERROR_ACCESS_DENIED;
    if(ntmon_exe_test_waits==5 && ntmon_exe_test_loop_exit==2){SetLastError(ERROR_INVALID_HANDLE);return WAIT_FAILED;}
    return ntmon_exe_test_waits==5 ? WAIT_OBJECT_0 : WAIT_TIMEOUT;
}
DWORD ntmon_exe_test_fixture_task_trace(const common_rpc_management *client,const DTASKMGR_KEY *key,
    ULONG *coverage,ULONG *count,WORKER_TRACE_NODE **nodes)
{
    assert(client->binding && client->process && key->category==COMMON_PROTOCOL_MANAGEMENT_WORKER);
    *coverage=COMMON_PROTOCOL_TASK_TRACE_GAP_OBSERVATION;*count=1;
    *nodes=MIDL_user_allocate(sizeof(**nodes));assert(*nodes);
    ZeroMemory(*nodes,sizeof(**nodes));(*nodes)->node=1;
    (*nodes)->relation=COMMON_PROTOCOL_TASK_TRACE_DIRECT;(*nodes)->source=COMMON_PROTOCOL_TASK_TRACE_SOURCE_RECORD;
    lstrcpyW((*nodes)->image,L"COMMAND.COM");return 0;
}
DWORD ntmon_exe_test_fixture_task_snapshot(const common_rpc_management *client,ULONG *count,DTASKMGR_WORKER **items)
{
    assert(client->binding && client->process);
    *count=0;*items=NULL;
    if(ntmon_exe_test_reply_error)return ntmon_exe_test_reply_error;
    if(ntmon_exe_test_reply_count) {
        *items=MIDL_user_allocate(ntmon_exe_test_reply_count*sizeof(**items));assert(*items);
        CopyMemory(*items,ntmon_exe_test_reply_items,ntmon_exe_test_reply_count*sizeof(**items));
    }
    *count=ntmon_exe_test_reply_count;return ERROR_SUCCESS;
}
DWORD ntmon_exe_test_fixture_close_node(const common_rpc_management *client,const DTASKMGR_KEY *key)
{
    assert(client->binding && client->process);
    ++ntmon_exe_test_close_calls;ntmon_exe_test_closed_key=*key;return ntmon_exe_test_close_error;
}
static void ntmon_exe_test_trace_navigation(void)
{
    ntmon_exe_monitor_state state={0};
    unsigned index;
    state.trace_key=(DTASKMGR_KEY){17,COMMON_PROTOCOL_MANAGEMENT_WORKER,9,0};
    state.trace_count=NTMON_EXE_MONITOR_MODAL_ROWS+1;state.trace_limit=1;
    for(index=0;index<2;++index) {
        assert(ntmon_exe_key_event(&state,NULL,0,VK_DOWN,0)==(index?NTMON_EXE_STATE_IDLE:NTMON_EXE_STATE_PAINT) && state.trace_first==1);
        assert(ntmon_exe_key_event(&state,NULL,0,VK_RIGHT,0)==(index?NTMON_EXE_STATE_IDLE:NTMON_EXE_STATE_PAINT) && state.trace_offset==1);
    }
    for(index=0;index<2;++index) {
        assert(ntmon_exe_key_event(&state,NULL,0,VK_UP,0)==(index?NTMON_EXE_STATE_IDLE:NTMON_EXE_STATE_PAINT) && !state.trace_first);
        assert(ntmon_exe_key_event(&state,NULL,0,VK_LEFT,0)==(index?NTMON_EXE_STATE_IDLE:NTMON_EXE_STATE_PAINT) && !state.trace_offset);
    }
    assert(ntmon_exe_key_event(&state,NULL,0,VK_ESCAPE,0)==NTMON_EXE_SAMPLE_T && !state.trace_key.category);
}
static void ntmon_exe_test_selection_and_input(void)
{
    ntmon_exe_monitor_state state={0};
    DTASKMGR_WORKER rows[4]={0},reordered[4],*copy=NULL;
    ULONG count=0,index;
    state.client.binding=(RPC_BINDING_HANDLE)(ULONG_PTR)1;state.client.process=(HANDLE)(ULONG_PTR)1;
    for(index=0;index<4;++index) {
        rows[index].key=(DTASKMGR_KEY){17,COMMON_PROTOCOL_MANAGEMENT_WORKER,index+1,0};
        rows[index].process_id=100+index;rows[index].actions=COMMON_PROTOCOL_MANAGEMENT_CAN_CLOSE;
    }
    rows[0].key.category=COMMON_PROTOCOL_MANAGEMENT_FRONTEND;
    rows[1].depth=1;rows[1].parent=rows[0].key;
    rows[2].key.category=COMMON_PROTOCOL_MANAGEMENT_WOW_TASK;rows[2].actions=0;
    rows[3].key.category=COMMON_PROTOCOL_MANAGEMENT_GUI_TARGET;rows[3].key.object=19;
    ntmon_exe_test_reply_items=rows;ntmon_exe_test_reply_count=4;
    assert(!ntmon_exe_refresh(&state,&copy,&count) && count==4);
    ntmon_exe_accept_snapshot(&state,copy,count);
    assert(ntmon_exe_same_key(&state.selected_key,&rows[0].key));
    MIDL_user_free(copy);copy=NULL;
    assert(ntmon_exe_key_event(&state,rows,4,VK_UP,0)==NTMON_EXE_STATE_IDLE && state.selected_row==0);
    assert(ntmon_exe_key_event(&state,rows,4,VK_DOWN,0)==NTMON_EXE_STATE_PAINT && ntmon_exe_same_key(&state.selected_key,&rows[1].key));
    assert(ntmon_exe_key_event(&state,rows,4,VK_RETURN,0)==NTMON_EXE_SAMPLE_T && ntmon_exe_same_key(&state.trace_key,&rows[1].key));
    assert(ntmon_exe_key_event(&state,rows,4,VK_DELETE,0)!=NTMON_EXE_STATE_QUIT && !ntmon_exe_test_close_calls && !state.confirm_key.category);
    assert(ntmon_exe_key_event(&state,rows,4,VK_ESCAPE,0)==NTMON_EXE_SAMPLE_T && !state.trace_key.category);
    rows[1].kind=COMMON_PROTOCOL_MANAGEMENT_KIND_WIN16;
    assert(ntmon_exe_key_event(&state,rows,4,VK_RETURN,0)==NTMON_EXE_STATE_IDLE && !state.trace_key.category);
    rows[1].kind=COMMON_PROTOCOL_MANAGEMENT_KIND_DOS;
    assert(ntmon_exe_key_event(&state,rows,4,VK_DOWN,0)!=NTMON_EXE_STATE_QUIT && state.selected_row==2);
    assert(ntmon_exe_key_event(&state,rows,4,VK_DELETE,0)!=NTMON_EXE_STATE_QUIT && state.action_error==ERROR_NOT_SUPPORTED);
    assert(ntmon_exe_key_event(&state,rows,4,'Y',L'y')!=NTMON_EXE_STATE_QUIT && !ntmon_exe_test_close_calls && !state.confirm_key.category);
    assert(ntmon_exe_key_event(&state,rows,4,VK_DOWN,0)!=NTMON_EXE_STATE_QUIT && state.selected_row==3);
    assert(ntmon_exe_key_event(&state,rows,4,VK_RETURN,0)==NTMON_EXE_STATE_IDLE && !state.trace_key.category);
    assert(ntmon_exe_key_event(&state,rows,4,VK_DOWN,0)!=NTMON_EXE_STATE_QUIT && state.selected_row==3);
    assert(ntmon_exe_key_event(&state,rows,4,VK_DELETE,0)!=NTMON_EXE_STATE_QUIT && ntmon_exe_same_key(&state.confirm_key,&rows[3].key));
    assert(ntmon_exe_key_event(&state,rows,4,VK_ESCAPE,0)==NTMON_EXE_SAMPLE_T && !state.confirm_key.category && !ntmon_exe_test_close_calls);
    assert(ntmon_exe_key_event(&state,rows,4,VK_DELETE,0)!=NTMON_EXE_STATE_QUIT);
    assert(ntmon_exe_key_event(&state,rows,4,'N',L'n')!=NTMON_EXE_STATE_QUIT && !state.confirm_key.category && !ntmon_exe_test_close_calls);
    assert(ntmon_exe_key_event(&state,rows,4,VK_DELETE,0)!=NTMON_EXE_STATE_QUIT);
    ntmon_exe_test_close_error=ERROR_TIMEOUT;
    assert(ntmon_exe_key_event(&state,rows,4,'Y',L'Y')!=NTMON_EXE_STATE_QUIT && ntmon_exe_test_close_calls==1 &&
        ntmon_exe_same_key(&ntmon_exe_test_closed_key,&rows[3].key) && state.action_error==ERROR_TIMEOUT && !state.confirm_key.category);
    ntmon_exe_test_close_error=0;
    assert(ntmon_exe_key_event(&state,rows,4,VK_DELETE,0)!=NTMON_EXE_STATE_QUIT);
    assert(ntmon_exe_key_event(&state,rows,4,'Y',L'y')!=NTMON_EXE_STATE_QUIT && ntmon_exe_test_close_calls==2 && !state.action_error);
    reordered[0]=rows[3];reordered[1]=rows[0];reordered[2]=rows[1];reordered[3]=rows[2];
    ntmon_exe_accept_snapshot(&state,reordered,4);
    assert(state.selected_row==0 && ntmon_exe_same_key(&state.selected_key,&rows[3].key));
    assert(ntmon_exe_key_event(&state,reordered,4,VK_DOWN,0)!=NTMON_EXE_STATE_QUIT);
    assert(ntmon_exe_key_event(&state,reordered,4,VK_DELETE,0)!=NTMON_EXE_STATE_QUIT);
    assert(ntmon_exe_same_key(&state.confirm_key,&rows[0].key));
    reordered[1].actions=0;ntmon_exe_accept_snapshot(&state,reordered,4);
    assert(!state.confirm_key.category && ntmon_exe_test_close_calls==2);
    reordered[1].actions=COMMON_PROTOCOL_MANAGEMENT_CAN_CLOSE;
    assert(ntmon_exe_key_event(&state,reordered,4,VK_DELETE,0)!=NTMON_EXE_STATE_QUIT);
    ++reordered[1].key.generation; /* Same PID is a replacement, not a target. */
    ntmon_exe_accept_snapshot(&state,reordered,4);
    assert(!state.confirm_key.category && state.selected_row==1 &&
        ntmon_exe_same_key(&state.selected_key,&reordered[1].key));
    state.selected_key=rows[1].key;ntmon_exe_accept_snapshot(&state,rows,4);
    assert(state.selected_row==1);
    ntmon_exe_accept_snapshot(&state,rows+2,2); /* Removed row selects the nearest next row. */
    assert(state.selected_row==1 && ntmon_exe_same_key(&state.selected_key,&rows[3].key));
    ntmon_exe_accept_snapshot(&state,rows,1); /* Removed tail clamps to surviving last row. */
    assert(state.selected_row==0 && ntmon_exe_same_key(&state.selected_key,&rows[0].key));
    assert(ntmon_exe_key_event(&state,rows,1,VK_DELETE,0)!=NTMON_EXE_STATE_QUIT);
    ntmon_exe_test_reply_error=RPC_S_SERVER_UNAVAILABLE;ntmon_exe_test_reply_items=NULL;ntmon_exe_test_reply_count=0;
    copy=(DTASKMGR_WORKER *)(ULONG_PTR)1;count=1;
    assert(ntmon_exe_refresh(&state,&copy,&count)==ntmon_exe_test_reply_error && !copy && !count && !state.confirm_key.category);
    ntmon_exe_test_reply_error=0;
    assert(!ntmon_exe_refresh(&state,&copy,&count) && !count && !copy);
    ntmon_exe_accept_snapshot(&state,copy,count);
    assert(!state.selected_key.category);
    assert(ntmon_exe_key_event(&state,NULL,0,VK_DELETE,0)!=NTMON_EXE_STATE_QUIT && state.action_error==ERROR_NOT_SUPPORTED);
    assert(ntmon_exe_key_event(&state,NULL,0,VK_DOWN,0)!=NTMON_EXE_STATE_QUIT && !state.selected_key.category);
    assert(ntmon_exe_key_event(&state,NULL,0,VK_ESCAPE,0)==NTMON_EXE_STATE_QUIT);
    state.horizontal_limit=2;
    assert(ntmon_exe_key_event(&state,NULL,0,VK_RIGHT,0)!=NTMON_EXE_STATE_QUIT && state.horizontal_offset==1);
    assert(ntmon_exe_key_event(&state,NULL,0,VK_RIGHT,0)!=NTMON_EXE_STATE_QUIT && state.horizontal_offset==2);
    assert(ntmon_exe_key_event(&state,NULL,0,VK_RIGHT,0)!=NTMON_EXE_STATE_QUIT && state.horizontal_offset==2);
    assert(ntmon_exe_key_event(&state,NULL,0,VK_LEFT,0)!=NTMON_EXE_STATE_QUIT && state.horizontal_offset==1);
}

/* S29 fixed-clock pages, every glyph and attribute in row-major order. */
static const DWORD ntmon_exe_test_expected_pages[]={
    0x8b44def0u,0x60183919u,0x86537139u,0x00052519u,
    0xb10adda5u,0xe1e92c6bu,0x048273a4u,0xd64ab803u,
    0x6562612eu,0x3dfea3a7u,0xce756334u,0x264094e5u
};
static unsigned ntmon_exe_test_page_index;
static void ntmon_exe_test_capture(HANDLE output)
{
    SMALL_RECT area={0,0,79,24};
    if(output)assert(ReadConsoleOutputW(output,ntmon_exe_test_screen,(COORD){80,25},(COORD){0,0},&area));
    DWORD hash=2166136261u;
    for(unsigned i=0;i<ARRAYSIZE(ntmon_exe_test_screen);++i){
        hash=(hash^ntmon_exe_test_screen[i].Char.UnicodeChar)*16777619u;
        hash=(hash^ntmon_exe_test_screen[i].Attributes)*16777619u;
    }
    assert(ntmon_exe_test_page_index<ARRAYSIZE(ntmon_exe_test_expected_pages) && hash==ntmon_exe_test_expected_pages[ntmon_exe_test_page_index]);
    ++ntmon_exe_test_page_index;
}
static void ntmon_exe_test_cell(int x,int y,WCHAR glyph,WORD attribute)
{
    if(ntmon_exe_test_screen[y*80+x].Char.UnicodeChar!=glyph || ntmon_exe_test_screen[y*80+x].Attributes!=attribute)
        fprintf(stderr,"CELL x=%d y=%d actual=%04x/%04x expected=%04x/%04x\n",x,y,
            ntmon_exe_test_screen[y*80+x].Char.UnicodeChar,ntmon_exe_test_screen[y*80+x].Attributes,glyph,attribute);
    assert(ntmon_exe_test_screen[y*80+x].Char.UnicodeChar==glyph);
    assert(ntmon_exe_test_screen[y*80+x].Attributes==attribute);
}
static void ntmon_exe_test_monitor_logic(void)
{
    ntmon_exe_monitor_state state={0};
    assert(sizeof(DTASKMGR_KEY)==24 && offsetof(DTASKMGR_KEY,object)==16);
    assert(sizeof(DTASKMGR_WORKER)==616 && offsetof(DTASKMGR_WORKER,image)==88);
    {
        DTASKMGR_KEY a={0x1234567887654321LL,COMMON_PROTOCOL_MANAGEMENT_WORKER,0xfedcba98u,0x100000123LL};
        DTASKMGR_KEY b=a;
        assert(ntmon_exe_same_key(&a,&b));b.object+=0x100000000LL;
        assert(!ntmon_exe_same_key(&a,&b));b=a;b.instance+=0x100000000LL;
        assert(!ntmon_exe_same_key(&a,&b));
    }
    {
        DTASKMGR_WORKER native={0};FILETIME now;WCHAR line[512];
        GetSystemTimeAsFileTime(&now);
        native.kind=2;native.process_id=1234;
        native.key=(DTASKMGR_KEY){17,COMMON_PROTOCOL_MANAGEMENT_WORKER,1234,0};
        native.state=8;native.stack_depth=2;
        native.started_filetime=((uint64_t)now.dwHighDateTime<<32)|now.dwLowDateTime;
        lstrcpyW(native.image,L"ntvwm.exe");
        ntmon_exe_task_line(line,ARRAYSIZE(line),&state,&native,&now);
        assert(wcsstr(line,L"WIN32") && wcsstr(line,L"1234") &&
            wcsstr(line,L"2") && !wcsstr(line,L"MEMBERS=") && wcsstr(line,L"ntvwm.exe"));
        state.confirm_pid=1234;state.confirm_key=native.key;
        ntmon_exe_confirmation_text(line,ARRAYSIZE(line),&state);
        assert(wcsstr(line,L"End worker 1234") && !wcsstr(line,L"members"));
        ZeroMemory(&state,sizeof(state));
    }
    {
        DTASKMGR_WORKER vm={0},changed;FILETIME now;WCHAR line[512];
        ntmon_exe_monitor_state selected={0};ULONG before=ntmon_exe_test_close_calls;
        GetSystemTimeAsFileTime(&now);
        vm.key=(DTASKMGR_KEY){17,COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND,1234,0x100000001LL};
        vm.process_id=1234;vm.frontend_vm=UINT64_MAX;
        lstrcpyW(vm.image,L"MUST-NOT-DISPLAY-PAYLOAD");
        ntmon_exe_task_line(line,ARRAYSIZE(line),&selected,&vm,&now);
        assert(wcsstr(line,L"1234-18446744073709551615") && wcsstr(line,L"VM") &&
            !wcsstr(line,L"MUST-NOT-DISPLAY") && !wcsstr(line,L"CONSOLE"));
        changed=vm;assert(ntmon_exe_same_rows(&vm,1,&changed,1));
        changed.frontend_vm=1;assert(!ntmon_exe_same_rows(&vm,1,&changed,1));
        assert(ntmon_exe_key_event(&selected,&vm,1,VK_DELETE,0)!=NTMON_EXE_STATE_QUIT &&
            selected.action_error==ERROR_NOT_SUPPORTED && !selected.confirm_key.category && ntmon_exe_test_close_calls==before);
        vm.actions=COMMON_PROTOCOL_MANAGEMENT_CAN_CLOSE; /* VM rows stay read-only even with a bad action bit. */
        assert(ntmon_exe_key_event(&selected,&vm,1,VK_DELETE,0)!=NTMON_EXE_STATE_QUIT && !selected.confirm_key.category && ntmon_exe_test_close_calls==before);
        vm.actions=0;
        changed=vm;++changed.key.object;
        ntmon_exe_accept_snapshot(&selected,&changed,1);
        assert(ntmon_exe_same_key(&selected.selected_key,&changed.key));
        vm.key.category=COMMON_PROTOCOL_MANAGEMENT_WORKER;vm.parent=changed.key;vm.kind=COMMON_PROTOCOL_MANAGEMENT_KIND_DOS;
        selected.selected_key=vm.key;
        assert(ntmon_exe_key_event(&selected,&vm,1,VK_RETURN,0)==NTMON_EXE_SAMPLE_T && ntmon_exe_same_key(&selected.trace_key,&vm.key));
    }
    {
        ntmon_exe_monitor_state probe={0};DTASKMGR_WORKER native={0},*copy=NULL;ULONG count=0;
        probe.client.binding=(RPC_BINDING_HANDLE)(ULONG_PTR)1;probe.client.process=(HANDLE)(ULONG_PTR)1;
        native.key=(DTASKMGR_KEY){17,COMMON_PROTOCOL_MANAGEMENT_WORKER,1234,0};
        native.kind=COMMON_PROTOCOL_MANAGEMENT_KIND_WIN64;native.process_id=1234;
        ntmon_exe_test_reply_items=&native;ntmon_exe_test_reply_count=1;
        assert(!ntmon_exe_refresh(&probe,&copy,&count) && count==1 && ntmon_exe_same_key(&copy[0].key,&native.key));
        MIDL_user_free(copy);ntmon_exe_test_reply_items=NULL;ntmon_exe_test_reply_count=0;
    }
    ntmon_exe_test_selection_and_input();
    ntmon_exe_test_trace_navigation();
}

int wmain(int argc,WCHAR **argv)
{
    HANDLE output;
    ntmon_exe_monitor_state state={0};
    DTASKMGR_WORKER items[24]={0};
    ULONG i;
    BOOL allocated=FALSE;
    if(argc==2 && !wcscmp(argv[1],L"--logic")) {
        ntmon_exe_test_monitor_logic();
        output=NULL;
    } else {
        if(argc!=1)return 2;
        allocated=AllocConsole();
        output=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
        assert(output!=INVALID_HANDLE_VALUE);
        assert(SetConsoleWindowInfo(output,TRUE,&(SMALL_RECT){0,0,0,0}));
        assert(SetConsoleScreenBufferSize(output,(COORD){80,25}));
    }
    state.status=RPC_S_SERVER_UNAVAILABLE;
    ntmon_exe_render(output,&state,NULL,0,NULL,0,0);
    ntmon_exe_test_capture(output);
    assert(ntmon_exe_test_writes==1);
    ntmon_exe_test_cell(0,0,L' ',NTMON_EXE_TEST_MONITOR_TAB_ATTRIBUTE);
    ntmon_exe_test_cell(31,0,L'N',NTMON_EXE_TEST_MONITOR_TAB_ATTRIBUTE);
    for (i=0;i<18;++i)
        ntmon_exe_test_cell(31+i,0,L"NTVDM Task Monitor"[i],NTMON_EXE_TEST_MONITOR_TAB_ATTRIBUTE);
    ntmon_exe_test_cell(79,0,L' ',NTMON_EXE_TEST_MONITOR_TAB_ATTRIBUTE);
    ntmon_exe_test_cell(0,1,L'\x250c',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE);
    ntmon_exe_test_cell(79,1,L'\x2510',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE);
    ntmon_exe_test_cell(0,3,L'\x251c',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE);
    ntmon_exe_test_cell(79,3,L'\x2191',NTMON_EXE_TEST_MONITOR_SCROLL_ATTRIBUTE);
    ntmon_exe_test_cell(79,4,L' ',NTMON_EXE_TEST_MONITOR_THUMB_ATTRIBUTE);
    ntmon_exe_test_cell(79,5,L'\x2591',NTMON_EXE_TEST_MONITOR_SCROLL_ATTRIBUTE);
    ntmon_exe_test_cell(79,6,L'\x2591',NTMON_EXE_TEST_MONITOR_SCROLL_ATTRIBUTE);
    ntmon_exe_test_cell(79,22,L'\x2193',NTMON_EXE_TEST_MONITOR_SCROLL_ATTRIBUTE);
    ntmon_exe_test_cell(0,23,L'\x2502',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE);
    ntmon_exe_test_cell(79,23,L'\x2502',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE);
    ntmon_exe_test_cell(1,23,L'\x2190',NTMON_EXE_TEST_MONITOR_SCROLL_ATTRIBUTE);
    ntmon_exe_test_cell(2,23,L' ',NTMON_EXE_TEST_MONITOR_THUMB_ATTRIBUTE);
    ntmon_exe_test_cell(3,23,L'\x2591',NTMON_EXE_TEST_MONITOR_SCROLL_ATTRIBUTE);
    ntmon_exe_test_cell(78,23,L'\x2192',NTMON_EXE_TEST_MONITOR_SCROLL_ATTRIBUTE);
    ntmon_exe_test_cell(57,24,L'B',NTMON_EXE_TEST_MONITOR_STATUS_ATTRIBUTE);
    for (i=0;i<24;++i) {
        items[i].process_id=i+1;
        items[i].key=(DTASKMGR_KEY){17,COMMON_PROTOCOL_MANAGEMENT_WORKER,i+1,0};
        items[i].kind=0;
        lstrcpyW(items[i].image,L"COMMAND.COM");
    }
    for (i=0;i<200;++i) items[23].image[i]=L'X';
    items[23].image[200]=0;
    state.status=ERROR_SUCCESS;
    state.selected_key=items[0].key;
    ntmon_exe_render(output,&state,items,3,NULL,0,0);
    ntmon_exe_test_capture(output);
    ntmon_exe_test_cell(79,4,L' ',NTMON_EXE_TEST_MONITOR_THUMB_ATTRIBUTE);
    state.selected_key=items[1].key;
    ntmon_exe_render(output,&state,items,3,NULL,0,0);
    ntmon_exe_test_capture(output);
    assert(state.first_visible==0);
    ntmon_exe_test_cell(1,6,L'>',NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE);
    ntmon_exe_test_cell(79,4,L'\x2591',NTMON_EXE_TEST_MONITOR_SCROLL_ATTRIBUTE);
    ntmon_exe_test_cell(79,6,L' ',NTMON_EXE_TEST_MONITOR_THUMB_ATTRIBUTE);
    state.selected_key=items[2].key;
    ntmon_exe_render(output,&state,items,3,NULL,0,0);
    ntmon_exe_test_capture(output);
    ntmon_exe_test_cell(79,5,L'\x2591',NTMON_EXE_TEST_MONITOR_SCROLL_ATTRIBUTE);
    ntmon_exe_test_cell(79,8,L' ',NTMON_EXE_TEST_MONITOR_THUMB_ATTRIBUTE);
    state.selected_key=items[1].key;
    ntmon_exe_render(output,&state,items,24,NULL,0,0);
    ntmon_exe_test_capture(output);
    assert(state.first_visible==0);
    ntmon_exe_test_cell(79,6,L' ',NTMON_EXE_TEST_MONITOR_THUMB_ATTRIBUTE);
    ntmon_exe_test_cell(79,7,L'\x2591',NTMON_EXE_TEST_MONITOR_SCROLL_ATTRIBUTE);
    state.selected_key=items[23].key;
    ntmon_exe_render(output,&state,items,24,NULL,0,0);
    ntmon_exe_test_capture(output);
    assert(state.first_visible==28); /* 24 roots plus 23 blank separators. */
    assert(state.horizontal_limit>0);
    ntmon_exe_test_cell(1,22,L'>',NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE);
    ntmon_exe_test_cell(79,21,L' ',NTMON_EXE_TEST_MONITOR_THUMB_ATTRIBUTE);
    state.horizontal_offset=state.horizontal_limit;
    ntmon_exe_render(output,&state,items,24,NULL,0,0);
    ntmon_exe_test_capture(output);
    ntmon_exe_test_cell(77,23,L' ',NTMON_EXE_TEST_MONITOR_THUMB_ATTRIBUTE);
    ntmon_exe_test_cell(78,22,L'X',NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE);
    state.selected_key=items[0].key;
    state.confirm_pid=1;
    state.confirm_key=items[0].key;
    ntmon_exe_render(output,&state,items,1,NULL,0,0);
    ntmon_exe_test_capture(output);
    assert(state.first_visible==0 && state.horizontal_offset==0);
    ntmon_exe_test_cell(1,4,L'>',NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE);
    ntmon_exe_test_cell(79,3,L'\x2191',NTMON_EXE_TEST_MONITOR_SCROLL_ATTRIBUTE);
    ntmon_exe_test_cell(79,4,L' ',NTMON_EXE_TEST_MONITOR_THUMB_ATTRIBUTE);
    ntmon_exe_test_cell(1,24,L'E',NTMON_EXE_TEST_MONITOR_STATUS_ATTRIBUTE);
    state.confirm_pid=0;
    ZeroMemory(&state.confirm_key,sizeof(state.confirm_key));
    ntmon_exe_render(output,&state,NULL,0,NULL,0,0);
    ntmon_exe_test_capture(output);
    ntmon_exe_test_cell(3,4,L'N',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE);
    ntmon_exe_test_cell(57,24,L'R',NTMON_EXE_TEST_MONITOR_STATUS_ATTRIBUTE);
    {
        const WCHAR footer[]=L"UP/DOWN=Select Task DEL=End Task ESC=EXIT";
        DTASKMGR_WORKER mixed[6]={0};
        for(i=0;i<ARRAYSIZE(footer)-1;++i)ntmon_exe_test_cell(1+i,24,footer[i],NTMON_EXE_TEST_MONITOR_STATUS_ATTRIBUTE);
        for(i=0;i<6;++i) {
            mixed[i].key=(DTASKMGR_KEY){17,COMMON_PROTOCOL_MANAGEMENT_WORKER,i+1,0};
            mixed[i].process_id=i+100;mixed[i].display_state=COMMON_PROTOCOL_MANAGEMENT_BUSY;
        }
        mixed[0].key.category=COMMON_PROTOCOL_MANAGEMENT_FRONTEND;
        mixed[0].display_state=COMMON_PROTOCOL_MANAGEMENT_MISSING;
        mixed[1].depth=1;mixed[1].process_id=MAXDWORD;
        mixed[2].kind=1;
        mixed[3].depth=1;mixed[3].kind=1;mixed[3].process_id=0;
        mixed[3].key.category=COMMON_PROTOCOL_MANAGEMENT_WOW_TASK;
        mixed[4].kind=2;mixed[4].key.category=COMMON_PROTOCOL_MANAGEMENT_GUI_TARGET;
        mixed[5].depth=1;mixed[5].kind=2;
        lstrcpyW(mixed[0].image,L"NTCON.EXE");
        lstrcpyW(mixed[2].image,L"NTVDM.EXE");
        lstrcpyW(mixed[1].image,L"COMMAND.COM");
        lstrcpyW(mixed[4].image,L"NOTEPAD.EXE");
        lstrcpyW(mixed[5].image,L"CMD.EXE");
        lstrcpyW(mixed[3].image,L"WINMINE.EXE");
        ZeroMemory(&state,sizeof(state));state.selected_key=mixed[3].key;
        ntmon_exe_render(output,&state,mixed,6,NULL,0,0);ntmon_exe_test_capture(output);
        ntmon_exe_test_cell(16,2,L'K',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE); /* Fixed KIND column. */
        ntmon_exe_test_cell(16,4,L'C',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE);
        ntmon_exe_test_cell(16,5,L'D',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE);
        ntmon_exe_test_cell(16,6,L' ',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE); /* One gap between blocks. */
        ntmon_exe_test_cell(16,7,L'W',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE);
        ntmon_exe_test_cell(16,8,L'W',NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE);
        ntmon_exe_test_cell(16,9,L' ',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE);
        ntmon_exe_test_cell(16,10,L'W',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE);
        ntmon_exe_test_cell(16,11,L'W',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE);
        ntmon_exe_test_cell(24,4,L'M',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE);
        ntmon_exe_test_cell(3,5,L' ',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE);
        ntmon_exe_test_cell(5,5,L'4',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE); /* Full 10-digit PID fits. */
        ntmon_exe_test_cell(5,8,L'-',NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE);
        ntmon_exe_test_cell(32,8,L'-',NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE); /* Unknown WOW elapsed. */
        ntmon_exe_test_cell(43,8,L'-',NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE); /* No invented stack. */
        ntmon_exe_test_cell(49,4,L'-',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE); /* Frontend is not a task. */
        ntmon_exe_test_cell(49,7,L'-',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE); /* WOW worker is not a task. */
        ntmon_exe_test_cell(49,5,L'C',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE);
        ntmon_exe_test_cell(49,8,L'W',NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE);
        ntmon_exe_test_cell(49,10,L'N',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE);
        ntmon_exe_test_cell(49,11,L'C',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE);
        mixed[5].kind=3;
        state.selected_key=mixed[5].key;
        ntmon_exe_render(output,&state,mixed,6,NULL,0,0);ntmon_exe_test_capture(output);
        {
            const WCHAR label[]=L"WIN64";
            for(i=0;i<ARRAYSIZE(label)-1;++i)
                ntmon_exe_test_cell(16+i,11,label[i],NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE);
        }
        ntmon_exe_test_cell(16,10,L'W',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE); /* GUI32 remains WIN32. */
    }
    {
        WCHAR line[512];FILETIME now;
        DTASKMGR_WORKER native={0};
        GetSystemTimeAsFileTime(&now);native.key.category=COMMON_PROTOCOL_MANAGEMENT_NATIVE_TASK;
        native.process_id=1234;native.kind=COMMON_PROTOCOL_MANAGEMENT_KIND_WIN64;
        for(ULONG depth=1;depth<16;++depth) {
            native.depth=depth;ntmon_exe_task_line(line,ARRAYSIZE(line),&state,&native,&now);
            assert(!wcsncmp(line+2,L"  1234",6)); /* Exactly two, never recursive indentation. */
        }
        DTASKMGR_WORKER child={0};
        GetSystemTimeAsFileTime(&now);
        child.key=(DTASKMGR_KEY){17,COMMON_PROTOCOL_MANAGEMENT_WOW_TASK,9,12};
        child.parent=(DTASKMGR_KEY){17,COMMON_PROTOCOL_MANAGEMENT_WORKER,9,0};
        child.depth=1;child.kind=1;child.display_state=COMMON_PROTOCOL_MANAGEMENT_BUSY;
        lstrcpyW(child.image,L"WINMINE.EXE");
        state.selected_key=child.key;
        ntmon_exe_task_line(line,ARRAYSIZE(line),&state,&child,&now);
        assert(line[0]==L'>' && wcsstr(line,L"WIN16") && wcsstr(line,L"BUSY") &&
            wcsstr(line,L"--:--:--") && !wcsstr(line,L"UNBOUND"));
        ++state.selected_key.object;
        ntmon_exe_task_line(line,ARRAYSIZE(line),&state,&child,&now);
        assert(line[0]==L' '); /* Same PID/task owner is not same node identity. */
    }
    state.client.binding=(RPC_BINDING_HANDLE)(ULONG_PTR)1;state.client.process=(HANDLE)(ULONG_PTR)1;
    state.trace_key=(DTASKMGR_KEY){17,COMMON_PROTOCOL_MANAGEMENT_WORKER,9,0};
    {
        WORKER_TRACE_NODE *nodes=NULL;ULONG coverage=0,count=0;
        DWORD error=ntmon_exe_test_fixture_task_trace(&state.client,&state.trace_key,&coverage,&count,&nodes);
        ntmon_exe_test_last_writes=ntmon_exe_test_writes;ntmon_exe_render(output,&state,items,3,nodes,count,error);assert(ntmon_exe_test_writes==ntmon_exe_test_last_writes+1);ntmon_exe_test_capture(output);
        MIDL_user_free(nodes);
    }
    ntmon_exe_test_cell(0,1,L'\x250c',NTMON_EXE_TEST_MONITOR_NORMAL_ATTRIBUTE); /* Original page remains. */
    ntmon_exe_test_cell(3,8,L'\x250c',NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE);
    ntmon_exe_test_cell(6,9,L'W',NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE);
    ntmon_exe_test_cell(6,10,L' ',NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE); /* Gap below uppercase title. */
    ntmon_exe_test_cell(8,12,L'1',NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE);
    ntmon_exe_test_cell(10,12,L'D',NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE);
    ntmon_exe_test_cell(19,12,L'D',NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE); /* Separate DOS TYPE. */
    ntmon_exe_test_cell(10,13,L' ',NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE); /* Gap before modal footer. */
    ntmon_exe_test_cell(6,14,L'E',NTMON_EXE_TEST_MONITOR_SELECTED_ATTRIBUTE);
    ntmon_exe_test_cell(1,24,L'U',NTMON_EXE_TEST_MONITOR_STATUS_ATTRIBUTE); /* Original footer remains. */
    assert(ntmon_exe_test_page_index==ARRAYSIZE(ntmon_exe_test_expected_pages));
    assert(state.trace_count==1);
    {
        DTASKMGR_WORKER copy=items[0];WORKER_TRACE_NODE trace={0},other={0};
        ntmon_exe_monitor_state view={0};
        assert(ntmon_exe_same_rows(items,1,&copy,1));++copy.key.generation;
        assert(!ntmon_exe_same_rows(items,1,&copy,1));copy=items[0];++copy.actions;
        assert(!ntmon_exe_same_rows(items,1,&copy,1));
        assert(ntmon_exe_same_trace(&trace,1,&other,1));other.reserved=99;
        assert(ntmon_exe_same_trace(&trace,1,&other,1));++other.node;
        assert(!ntmon_exe_same_trace(&trace,1,&other,1));
        view.horizontal_limit=1;
        assert(ntmon_exe_key_event(&view,NULL,0,VK_LEFT,0)==NTMON_EXE_STATE_IDLE && !view.horizontal_offset);
        assert(ntmon_exe_key_event(&view,NULL,0,VK_RIGHT,0)==NTMON_EXE_STATE_PAINT && view.horizontal_offset==1);
        ntmon_exe_test_headless=!output;
        HANDLE input=GetStdHandle(STD_INPUT_HANDLE);DWORD original,expected,after;
        assert(GetConsoleMode(input,&original));
        WCHAR *command[]={L"ntmon",L"--id=001",NULL};
        assert(ntmon_exe_test_monitor_product_main(3,command)==ERROR_INVALID_PARAMETER);
        for(unsigned enabled=0;enabled<2;++enabled)for(ntmon_exe_test_loop_exit=0;ntmon_exe_test_loop_exit<3;++ntmon_exe_test_loop_exit) {
            expected=(original&~ENABLE_WINDOW_INPUT)|(enabled ? ENABLE_WINDOW_INPUT : 0);
            assert(SetConsoleMode(input,expected));
            ntmon_exe_test_reply_items=items;ntmon_exe_test_reply_count=1;ntmon_exe_test_reply_error=0;ntmon_exe_test_loop_test=TRUE;
            ntmon_exe_test_writes=ntmon_exe_test_last_writes=ntmon_exe_test_waits=0;ntmon_exe_test_clock_value=0;
            assert(!ntmon_exe_test_monitor_product_main(2,command) && common_base_srv_broker_run16_id==1 && ntmon_exe_test_waits==5);
            assert(GetConsoleMode(input,&after) && after==expected);
        }
        assert(SetConsoleMode(input,original));
        ntmon_exe_test_loop_test=FALSE;ntmon_exe_test_reply_error=0;
        puts("PASS monitor input-mode restoration cases=6 ESC/read-failure/wait-failure");
    }
    if(!output)puts("PASS monitor logic: formatting, selection, trace and management actions, full page");
    else CloseHandle(output);
    if (allocated) FreeConsole();
    puts("PASS: aligned mixed tree, exact title/footer, EDIT ntmon_exe_frame/colors/25 rows, scrolling and stable ntmon_exe_refresh");
    return 0;
}
