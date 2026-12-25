/* Native Console fixture: exercises the product renderer in a private buffer.
 * No broker, guest session or visible screen-buffer switch is needed. */
#include <windows.h>
enum { MONITOR_COLUMNS=80, MONITOR_ROWS=25, MONITOR_NORMAL_ATTRIBUTE=0x17, MONITOR_SELECTED_ATTRIBUTE=0x71,
       MONITOR_TAB_ATTRIBUTE=0x71, MONITOR_STATUS_ATTRIBUTE=0x3f, MONITOR_SCROLL_ATTRIBUTE=0x70, MONITOR_THUMB_ATTRIBUTE=0 };
static DWORD virtual_mode;
static BOOL headless;
#define GetSystemTimeAsFileTime(p) (*(p)=(FILETIME){0,31000000})
#define GetStdHandle(id) (headless ? NULL : GetStdHandle(id))
#define GetConsoleMode(h,p) (headless ? (*(p)=virtual_mode,TRUE) : GetConsoleMode(h,p))
#define SetConsoleMode(h,m) (headless ? (virtual_mode=(m),TRUE) : SetConsoleMode(h,m))
static ULONGLONG WINAPI fixture_ticks(void);
static DWORD WINAPI fixture_wait(HANDLE,DWORD);
static BOOL WINAPI fixture_input(HANDLE,PINPUT_RECORD,DWORD,LPDWORD);
static BOOL WINAPI fixture_write(HANDLE,const CHAR_INFO *,COORD,COORD,PSMALL_RECT);
#define GetTickCount64 fixture_ticks
#define WaitForSingleObject fixture_wait
#define ReadConsoleInputW fixture_input
#define WriteConsoleOutputW fixture_write
#define common_base_srv_broker_rpc_capture_scope fixture_capture_scope
#define wmain monitor_product_main
#define common_rpc_task_snapshot fixture_task_snapshot
#define common_rpc_close_management_node fixture_close_node
#define common_rpc_worker_task_trace fixture_task_trace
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
BOOL fixture_capture_scope(common_base_srv_broker_rpc_scope *scope)
{
    ZeroMemory(scope,sizeof(*scope));scope->valid=TRUE;
    lstrcpyW(scope->endpoint,L"ntvdm-basesrv-0-00000000-00000000-1");
    return TRUE;
}

static const DTASKMGR_WORKER *reply_items;
static ULONG reply_count,close_calls;
static DWORD reply_error,close_error;
static DTASKMGR_KEY closed_key;
static BOOL loop_test;
static CHAR_INFO screen[MONITOR_COLUMNS*MONITOR_ROWS];
static DWORD writes,last_writes,waits;
static ULONGLONG clock_value;
static unsigned loop_exit;
static ULONGLONG WINAPI fixture_ticks(void){return loop_test ? clock_value : GetTickCount64();}
static BOOL WINAPI fixture_write(HANDLE h,const CHAR_INFO *cells,COORD size,COORD at,PSMALL_RECT area)
{
    ++writes;
    assert(size.X==80 && size.Y==25 && !at.X && !at.Y);
    assert(!area->Left && !area->Top && area->Right==79 && area->Bottom==24);
    if(h)return WriteConsoleOutputW(h,cells,size,at,area);
    memcpy(screen,cells,sizeof(screen));
    return TRUE;
}
static BOOL WINAPI fixture_input(HANDLE h,PINPUT_RECORD record,DWORD count,LPDWORD read)
{
    if(!loop_test)return ReadConsoleInputW(h,record,count,read);
    if(loop_exit==1){SetLastError(ERROR_READ_FAULT);return FALSE;}
    ZeroMemory(record,sizeof(*record));record->EventType=KEY_EVENT;
    record->Event.KeyEvent.bKeyDown=TRUE;record->Event.KeyEvent.wVirtualKeyCode=VK_ESCAPE;
    *read=1;return TRUE;
}
static DWORD WINAPI fixture_wait(HANDLE h,DWORD timeout)
{
    if(!loop_test)return WaitForSingleObject(h,timeout);
    assert(timeout==1000);++waits;clock_value+=timeout;
    if(waits==2 || waits==5)assert(writes==last_writes); /* Same snapshot/error: no repaint. */
    else assert(writes==last_writes+1);
    last_writes=writes;
    if(waits==2)reply_count=0; /* Removal must paint on the next sample. */
    if(waits==3)reply_error=ERROR_ACCESS_DENIED;
    if(waits==5 && loop_exit==2){SetLastError(ERROR_INVALID_HANDLE);return WAIT_FAILED;}
    return waits==5 ? WAIT_OBJECT_0 : WAIT_TIMEOUT;
}
DWORD fixture_task_trace(const common_rpc_management *client,const DTASKMGR_KEY *key,
    ULONG *coverage,ULONG *count,WORKER_TRACE_NODE **nodes)
{
    assert(client->binding && client->process && key->category==COMMON_PROTOCOL_MANAGEMENT_WORKER);
    *coverage=COMMON_PROTOCOL_TASK_TRACE_GAP_OBSERVATION;*count=1;
    *nodes=MIDL_user_allocate(sizeof(**nodes));assert(*nodes);
    ZeroMemory(*nodes,sizeof(**nodes));(*nodes)->node=1;
    (*nodes)->relation=COMMON_PROTOCOL_TASK_TRACE_DIRECT;(*nodes)->source=COMMON_PROTOCOL_TASK_TRACE_SOURCE_RECORD;
    lstrcpyW((*nodes)->image,L"COMMAND.COM");return 0;
}
DWORD fixture_task_snapshot(const common_rpc_management *client,ULONG *count,DTASKMGR_WORKER **items)
{
    assert(client->binding && client->process);
    *count=0;*items=NULL;
    if(reply_error)return reply_error;
    if(reply_count) {
        *items=MIDL_user_allocate(reply_count*sizeof(**items));assert(*items);
        CopyMemory(*items,reply_items,reply_count*sizeof(**items));
    }
    *count=reply_count;return ERROR_SUCCESS;
}
DWORD fixture_close_node(const common_rpc_management *client,const DTASKMGR_KEY *key)
{
    assert(client->binding && client->process);
    ++close_calls;closed_key=*key;return close_error;
}
static void trace_navigation(void)
{
    MONITOR_STATE state={0};
    unsigned index;
    state.trace_key=(DTASKMGR_KEY){17,COMMON_PROTOCOL_MANAGEMENT_WORKER,9,0};
    state.trace_count=MONITOR_MODAL_ROWS+1;state.trace_limit=1;
    for(index=0;index<2;++index) {
        assert(key_event(&state,NULL,0,VK_DOWN,0)==(index?Idle:Paint) && state.trace_first==1);
        assert(key_event(&state,NULL,0,VK_RIGHT,0)==(index?Idle:Paint) && state.trace_offset==1);
    }
    for(index=0;index<2;++index) {
        assert(key_event(&state,NULL,0,VK_UP,0)==(index?Idle:Paint) && !state.trace_first);
        assert(key_event(&state,NULL,0,VK_LEFT,0)==(index?Idle:Paint) && !state.trace_offset);
    }
    assert(key_event(&state,NULL,0,VK_ESCAPE,0)==Sample && !state.trace_key.category);
}
static void selection_and_input(void)
{
    MONITOR_STATE state={0};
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
    reply_items=rows;reply_count=4;
    assert(!refresh(&state,&copy,&count) && count==4);
    accept_snapshot(&state,copy,count);
    assert(same_key(&state.selected_key,&rows[0].key));
    MIDL_user_free(copy);copy=NULL;
    assert(key_event(&state,rows,4,VK_UP,0)==Idle && state.selected_row==0);
    assert(key_event(&state,rows,4,VK_DOWN,0)==Paint && same_key(&state.selected_key,&rows[1].key));
    assert(key_event(&state,rows,4,VK_RETURN,0)==Sample && same_key(&state.trace_key,&rows[1].key));
    assert(key_event(&state,rows,4,VK_DELETE,0)!=Quit && !close_calls && !state.confirm_key.category);
    assert(key_event(&state,rows,4,VK_ESCAPE,0)==Sample && !state.trace_key.category);
    rows[1].kind=COMMON_PROTOCOL_MANAGEMENT_KIND_WIN16;
    assert(key_event(&state,rows,4,VK_RETURN,0)==Idle && !state.trace_key.category);
    rows[1].kind=COMMON_PROTOCOL_MANAGEMENT_KIND_DOS;
    assert(key_event(&state,rows,4,VK_DOWN,0)!=Quit && state.selected_row==2);
    assert(key_event(&state,rows,4,VK_DELETE,0)!=Quit && state.action_error==ERROR_NOT_SUPPORTED);
    assert(key_event(&state,rows,4,'Y',L'y')!=Quit && !close_calls && !state.confirm_key.category);
    assert(key_event(&state,rows,4,VK_DOWN,0)!=Quit && state.selected_row==3);
    assert(key_event(&state,rows,4,VK_RETURN,0)==Idle && !state.trace_key.category);
    assert(key_event(&state,rows,4,VK_DOWN,0)!=Quit && state.selected_row==3);
    assert(key_event(&state,rows,4,VK_DELETE,0)!=Quit && same_key(&state.confirm_key,&rows[3].key));
    assert(key_event(&state,rows,4,VK_ESCAPE,0)==Sample && !state.confirm_key.category && !close_calls);
    assert(key_event(&state,rows,4,VK_DELETE,0)!=Quit);
    assert(key_event(&state,rows,4,'N',L'n')!=Quit && !state.confirm_key.category && !close_calls);
    assert(key_event(&state,rows,4,VK_DELETE,0)!=Quit);
    close_error=ERROR_TIMEOUT;
    assert(key_event(&state,rows,4,'Y',L'Y')!=Quit && close_calls==1 &&
        same_key(&closed_key,&rows[3].key) && state.action_error==ERROR_TIMEOUT && !state.confirm_key.category);
    close_error=0;
    assert(key_event(&state,rows,4,VK_DELETE,0)!=Quit);
    assert(key_event(&state,rows,4,'Y',L'y')!=Quit && close_calls==2 && !state.action_error);
    reordered[0]=rows[3];reordered[1]=rows[0];reordered[2]=rows[1];reordered[3]=rows[2];
    accept_snapshot(&state,reordered,4);
    assert(state.selected_row==0 && same_key(&state.selected_key,&rows[3].key));
    assert(key_event(&state,reordered,4,VK_DOWN,0)!=Quit);
    assert(key_event(&state,reordered,4,VK_DELETE,0)!=Quit);
    assert(same_key(&state.confirm_key,&rows[0].key));
    reordered[1].actions=0;accept_snapshot(&state,reordered,4);
    assert(!state.confirm_key.category && close_calls==2);
    reordered[1].actions=COMMON_PROTOCOL_MANAGEMENT_CAN_CLOSE;
    assert(key_event(&state,reordered,4,VK_DELETE,0)!=Quit);
    ++reordered[1].key.generation; /* Same PID is a replacement, not a target. */
    accept_snapshot(&state,reordered,4);
    assert(!state.confirm_key.category && state.selected_row==1 &&
        same_key(&state.selected_key,&reordered[1].key));
    state.selected_key=rows[1].key;accept_snapshot(&state,rows,4);
    assert(state.selected_row==1);
    accept_snapshot(&state,rows+2,2); /* Removed row selects the nearest next row. */
    assert(state.selected_row==1 && same_key(&state.selected_key,&rows[3].key));
    accept_snapshot(&state,rows,1); /* Removed tail clamps to surviving last row. */
    assert(state.selected_row==0 && same_key(&state.selected_key,&rows[0].key));
    assert(key_event(&state,rows,1,VK_DELETE,0)!=Quit);
    reply_error=RPC_S_SERVER_UNAVAILABLE;reply_items=NULL;reply_count=0;
    copy=(DTASKMGR_WORKER *)(ULONG_PTR)1;count=1;
    assert(refresh(&state,&copy,&count)==reply_error && !copy && !count && !state.confirm_key.category);
    reply_error=0;
    assert(!refresh(&state,&copy,&count) && !count && !copy);
    accept_snapshot(&state,copy,count);
    assert(!state.selected_key.category);
    assert(key_event(&state,NULL,0,VK_DELETE,0)!=Quit && state.action_error==ERROR_NOT_SUPPORTED);
    assert(key_event(&state,NULL,0,VK_DOWN,0)!=Quit && !state.selected_key.category);
    assert(key_event(&state,NULL,0,VK_ESCAPE,0)==Quit);
    state.horizontal_limit=2;
    assert(key_event(&state,NULL,0,VK_RIGHT,0)!=Quit && state.horizontal_offset==1);
    assert(key_event(&state,NULL,0,VK_RIGHT,0)!=Quit && state.horizontal_offset==2);
    assert(key_event(&state,NULL,0,VK_RIGHT,0)!=Quit && state.horizontal_offset==2);
    assert(key_event(&state,NULL,0,VK_LEFT,0)!=Quit && state.horizontal_offset==1);
}

/* S29 fixed-clock pages, every glyph and attribute in row-major order. */
static const DWORD expected_pages[]={
    0x8b44def0u,0x60183919u,0x86537139u,0x00052519u,
    0xb10adda5u,0xe1e92c6bu,0x048273a4u,0xd64ab803u,
    0x6562612eu,0x3dfea3a7u,0xce756334u,0x264094e5u
};
static unsigned page_index;
static void capture(HANDLE output)
{
    SMALL_RECT area={0,0,79,24};
    if(output)assert(ReadConsoleOutputW(output,screen,(COORD){80,25},(COORD){0,0},&area));
    DWORD hash=2166136261u;
    for(unsigned i=0;i<ARRAYSIZE(screen);++i){
        hash=(hash^screen[i].Char.UnicodeChar)*16777619u;
        hash=(hash^screen[i].Attributes)*16777619u;
    }
    assert(page_index<ARRAYSIZE(expected_pages) && hash==expected_pages[page_index]);
    ++page_index;
}
static void cell(int x,int y,WCHAR glyph,WORD attribute)
{
    if(screen[y*80+x].Char.UnicodeChar!=glyph || screen[y*80+x].Attributes!=attribute)
        fprintf(stderr,"CELL x=%d y=%d actual=%04x/%04x expected=%04x/%04x\n",x,y,
            screen[y*80+x].Char.UnicodeChar,screen[y*80+x].Attributes,glyph,attribute);
    assert(screen[y*80+x].Char.UnicodeChar==glyph);
    assert(screen[y*80+x].Attributes==attribute);
}
static void monitor_logic(void)
{
    MONITOR_STATE state={0};
    assert(sizeof(DTASKMGR_KEY)==24 && offsetof(DTASKMGR_KEY,object)==16);
    assert(sizeof(DTASKMGR_WORKER)==616 && offsetof(DTASKMGR_WORKER,image)==88);
    {
        DTASKMGR_KEY a={0x1234567887654321LL,COMMON_PROTOCOL_MANAGEMENT_WORKER,0xfedcba98u,0x100000123LL};
        DTASKMGR_KEY b=a;
        assert(same_key(&a,&b));b.object+=0x100000000LL;
        assert(!same_key(&a,&b));b=a;b.instance+=0x100000000LL;
        assert(!same_key(&a,&b));
    }
    {
        DTASKMGR_WORKER native={0};FILETIME now;WCHAR line[512];
        GetSystemTimeAsFileTime(&now);
        native.kind=2;native.process_id=1234;
        native.key=(DTASKMGR_KEY){17,COMMON_PROTOCOL_MANAGEMENT_WORKER,1234,0};
        native.state=8;native.stack_depth=2;
        native.started_filetime=((uint64_t)now.dwHighDateTime<<32)|now.dwLowDateTime;
        lstrcpyW(native.image,L"ntvwm.exe");
        task_line(line,ARRAYSIZE(line),&state,&native,&now);
        assert(wcsstr(line,L"WIN32") && wcsstr(line,L"1234") &&
            wcsstr(line,L"2") && !wcsstr(line,L"MEMBERS=") && wcsstr(line,L"ntvwm.exe"));
        state.confirm_pid=1234;state.confirm_key=native.key;
        confirmation_text(line,ARRAYSIZE(line),&state);
        assert(wcsstr(line,L"End worker 1234") && !wcsstr(line,L"members"));
        ZeroMemory(&state,sizeof(state));
    }
    {
        DTASKMGR_WORKER vm={0},changed;FILETIME now;WCHAR line[512];
        MONITOR_STATE selected={0};ULONG before=close_calls;
        GetSystemTimeAsFileTime(&now);
        vm.key=(DTASKMGR_KEY){17,COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND,1234,0x100000001LL};
        vm.process_id=1234;vm.frontend_vm=UINT64_MAX;
        lstrcpyW(vm.image,L"MUST-NOT-DISPLAY-PAYLOAD");
        task_line(line,ARRAYSIZE(line),&selected,&vm,&now);
        assert(wcsstr(line,L"1234-18446744073709551615") && wcsstr(line,L"VM") &&
            !wcsstr(line,L"MUST-NOT-DISPLAY") && !wcsstr(line,L"CONSOLE"));
        changed=vm;assert(same_rows(&vm,1,&changed,1));
        changed.frontend_vm=1;assert(!same_rows(&vm,1,&changed,1));
        assert(key_event(&selected,&vm,1,VK_DELETE,0)!=Quit &&
            selected.action_error==ERROR_NOT_SUPPORTED && !selected.confirm_key.category && close_calls==before);
        vm.actions=COMMON_PROTOCOL_MANAGEMENT_CAN_CLOSE; /* VM rows stay read-only even with a bad action bit. */
        assert(key_event(&selected,&vm,1,VK_DELETE,0)!=Quit && !selected.confirm_key.category && close_calls==before);
        vm.actions=0;
        changed=vm;++changed.key.object;
        accept_snapshot(&selected,&changed,1);
        assert(same_key(&selected.selected_key,&changed.key));
        vm.key.category=COMMON_PROTOCOL_MANAGEMENT_WORKER;vm.parent=changed.key;vm.kind=COMMON_PROTOCOL_MANAGEMENT_KIND_DOS;
        selected.selected_key=vm.key;
        assert(key_event(&selected,&vm,1,VK_RETURN,0)==Sample && same_key(&selected.trace_key,&vm.key));
    }
    {
        MONITOR_STATE probe={0};DTASKMGR_WORKER native={0},*copy=NULL;ULONG count=0;
        probe.client.binding=(RPC_BINDING_HANDLE)(ULONG_PTR)1;probe.client.process=(HANDLE)(ULONG_PTR)1;
        native.key=(DTASKMGR_KEY){17,COMMON_PROTOCOL_MANAGEMENT_WORKER,1234,0};
        native.kind=COMMON_PROTOCOL_MANAGEMENT_KIND_WIN64;native.process_id=1234;
        reply_items=&native;reply_count=1;
        assert(!refresh(&probe,&copy,&count) && count==1 && same_key(&copy[0].key,&native.key));
        MIDL_user_free(copy);reply_items=NULL;reply_count=0;
    }
    selection_and_input();
    trace_navigation();
}

int wmain(int argc,WCHAR **argv)
{
    HANDLE output;
    MONITOR_STATE state={0};
    DTASKMGR_WORKER items[24]={0};
    ULONG i;
    BOOL allocated=FALSE;
    if(argc==2 && !wcscmp(argv[1],L"--logic")) {
        monitor_logic();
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
    render(output,&state,NULL,0,NULL,0,0);
    capture(output);
    assert(writes==1);
    cell(0,0,L' ',MONITOR_TAB_ATTRIBUTE);
    cell(31,0,L'N',MONITOR_TAB_ATTRIBUTE);
    for (i=0;i<18;++i)
        cell(31+i,0,L"NTVDM Task Monitor"[i],MONITOR_TAB_ATTRIBUTE);
    cell(79,0,L' ',MONITOR_TAB_ATTRIBUTE);
    cell(0,1,L'\x250c',MONITOR_NORMAL_ATTRIBUTE);
    cell(79,1,L'\x2510',MONITOR_NORMAL_ATTRIBUTE);
    cell(0,3,L'\x251c',MONITOR_NORMAL_ATTRIBUTE);
    cell(79,3,L'\x2191',MONITOR_SCROLL_ATTRIBUTE);
    cell(79,4,L' ',MONITOR_THUMB_ATTRIBUTE);
    cell(79,5,L'\x2591',MONITOR_SCROLL_ATTRIBUTE);
    cell(79,6,L'\x2591',MONITOR_SCROLL_ATTRIBUTE);
    cell(79,22,L'\x2193',MONITOR_SCROLL_ATTRIBUTE);
    cell(0,23,L'\x2502',MONITOR_NORMAL_ATTRIBUTE);
    cell(79,23,L'\x2502',MONITOR_NORMAL_ATTRIBUTE);
    cell(1,23,L'\x2190',MONITOR_SCROLL_ATTRIBUTE);
    cell(2,23,L' ',MONITOR_THUMB_ATTRIBUTE);
    cell(3,23,L'\x2591',MONITOR_SCROLL_ATTRIBUTE);
    cell(78,23,L'\x2192',MONITOR_SCROLL_ATTRIBUTE);
    cell(57,24,L'B',MONITOR_STATUS_ATTRIBUTE);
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
    render(output,&state,items,3,NULL,0,0);
    capture(output);
    cell(79,4,L' ',MONITOR_THUMB_ATTRIBUTE);
    state.selected_key=items[1].key;
    render(output,&state,items,3,NULL,0,0);
    capture(output);
    assert(state.first_visible==0);
    cell(1,6,L'>',MONITOR_SELECTED_ATTRIBUTE);
    cell(79,4,L'\x2591',MONITOR_SCROLL_ATTRIBUTE);
    cell(79,6,L' ',MONITOR_THUMB_ATTRIBUTE);
    state.selected_key=items[2].key;
    render(output,&state,items,3,NULL,0,0);
    capture(output);
    cell(79,5,L'\x2591',MONITOR_SCROLL_ATTRIBUTE);
    cell(79,8,L' ',MONITOR_THUMB_ATTRIBUTE);
    state.selected_key=items[1].key;
    render(output,&state,items,24,NULL,0,0);
    capture(output);
    assert(state.first_visible==0);
    cell(79,6,L' ',MONITOR_THUMB_ATTRIBUTE);
    cell(79,7,L'\x2591',MONITOR_SCROLL_ATTRIBUTE);
    state.selected_key=items[23].key;
    render(output,&state,items,24,NULL,0,0);
    capture(output);
    assert(state.first_visible==28); /* 24 roots plus 23 blank separators. */
    assert(state.horizontal_limit>0);
    cell(1,22,L'>',MONITOR_SELECTED_ATTRIBUTE);
    cell(79,21,L' ',MONITOR_THUMB_ATTRIBUTE);
    state.horizontal_offset=state.horizontal_limit;
    render(output,&state,items,24,NULL,0,0);
    capture(output);
    cell(77,23,L' ',MONITOR_THUMB_ATTRIBUTE);
    cell(78,22,L'X',MONITOR_SELECTED_ATTRIBUTE);
    state.selected_key=items[0].key;
    state.confirm_pid=1;
    state.confirm_key=items[0].key;
    render(output,&state,items,1,NULL,0,0);
    capture(output);
    assert(state.first_visible==0 && state.horizontal_offset==0);
    cell(1,4,L'>',MONITOR_SELECTED_ATTRIBUTE);
    cell(79,3,L'\x2191',MONITOR_SCROLL_ATTRIBUTE);
    cell(79,4,L' ',MONITOR_THUMB_ATTRIBUTE);
    cell(1,24,L'E',MONITOR_STATUS_ATTRIBUTE);
    state.confirm_pid=0;
    ZeroMemory(&state.confirm_key,sizeof(state.confirm_key));
    render(output,&state,NULL,0,NULL,0,0);
    capture(output);
    cell(3,4,L'N',MONITOR_NORMAL_ATTRIBUTE);
    cell(57,24,L'R',MONITOR_STATUS_ATTRIBUTE);
    {
        const WCHAR footer[]=L"UP/DOWN=Select Task DEL=End Task ESC=EXIT";
        DTASKMGR_WORKER mixed[6]={0};
        for(i=0;i<ARRAYSIZE(footer)-1;++i)cell(1+i,24,footer[i],MONITOR_STATUS_ATTRIBUTE);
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
        render(output,&state,mixed,6,NULL,0,0);capture(output);
        cell(16,2,L'K',MONITOR_NORMAL_ATTRIBUTE); /* Fixed KIND column. */
        cell(16,4,L'C',MONITOR_NORMAL_ATTRIBUTE);
        cell(16,5,L'D',MONITOR_NORMAL_ATTRIBUTE);
        cell(16,6,L' ',MONITOR_NORMAL_ATTRIBUTE); /* One gap between blocks. */
        cell(16,7,L'W',MONITOR_NORMAL_ATTRIBUTE);
        cell(16,8,L'W',MONITOR_SELECTED_ATTRIBUTE);
        cell(16,9,L' ',MONITOR_NORMAL_ATTRIBUTE);
        cell(16,10,L'W',MONITOR_NORMAL_ATTRIBUTE);
        cell(16,11,L'W',MONITOR_NORMAL_ATTRIBUTE);
        cell(24,4,L'M',MONITOR_NORMAL_ATTRIBUTE);
        cell(3,5,L' ',MONITOR_NORMAL_ATTRIBUTE);
        cell(5,5,L'4',MONITOR_NORMAL_ATTRIBUTE); /* Full 10-digit PID fits. */
        cell(5,8,L'-',MONITOR_SELECTED_ATTRIBUTE);
        cell(32,8,L'-',MONITOR_SELECTED_ATTRIBUTE); /* Unknown WOW elapsed. */
        cell(43,8,L'-',MONITOR_SELECTED_ATTRIBUTE); /* No invented stack. */
        cell(49,4,L'-',MONITOR_NORMAL_ATTRIBUTE); /* Frontend is not a task. */
        cell(49,7,L'-',MONITOR_NORMAL_ATTRIBUTE); /* WOW worker is not a task. */
        cell(49,5,L'C',MONITOR_NORMAL_ATTRIBUTE);
        cell(49,8,L'W',MONITOR_SELECTED_ATTRIBUTE);
        cell(49,10,L'N',MONITOR_NORMAL_ATTRIBUTE);
        cell(49,11,L'C',MONITOR_NORMAL_ATTRIBUTE);
        mixed[5].kind=3;
        state.selected_key=mixed[5].key;
        render(output,&state,mixed,6,NULL,0,0);capture(output);
        {
            const WCHAR label[]=L"WIN64";
            for(i=0;i<ARRAYSIZE(label)-1;++i)
                cell(16+i,11,label[i],MONITOR_SELECTED_ATTRIBUTE);
        }
        cell(16,10,L'W',MONITOR_NORMAL_ATTRIBUTE); /* GUI32 remains WIN32. */
    }
    {
        WCHAR line[512];FILETIME now;
        DTASKMGR_WORKER native={0};
        GetSystemTimeAsFileTime(&now);native.key.category=COMMON_PROTOCOL_MANAGEMENT_NATIVE_TASK;
        native.process_id=1234;native.kind=COMMON_PROTOCOL_MANAGEMENT_KIND_WIN64;
        for(ULONG depth=1;depth<16;++depth) {
            native.depth=depth;task_line(line,ARRAYSIZE(line),&state,&native,&now);
            assert(!wcsncmp(line+2,L"  1234",6)); /* Exactly two, never recursive indentation. */
        }
        DTASKMGR_WORKER child={0};
        GetSystemTimeAsFileTime(&now);
        child.key=(DTASKMGR_KEY){17,COMMON_PROTOCOL_MANAGEMENT_WOW_TASK,9,12};
        child.parent=(DTASKMGR_KEY){17,COMMON_PROTOCOL_MANAGEMENT_WORKER,9,0};
        child.depth=1;child.kind=1;child.display_state=COMMON_PROTOCOL_MANAGEMENT_BUSY;
        lstrcpyW(child.image,L"WINMINE.EXE");
        state.selected_key=child.key;
        task_line(line,ARRAYSIZE(line),&state,&child,&now);
        assert(line[0]==L'>' && wcsstr(line,L"WIN16") && wcsstr(line,L"BUSY") &&
            wcsstr(line,L"--:--:--") && !wcsstr(line,L"UNBOUND"));
        ++state.selected_key.object;
        task_line(line,ARRAYSIZE(line),&state,&child,&now);
        assert(line[0]==L' '); /* Same PID/task owner is not same node identity. */
    }
    state.client.binding=(RPC_BINDING_HANDLE)(ULONG_PTR)1;state.client.process=(HANDLE)(ULONG_PTR)1;
    state.trace_key=(DTASKMGR_KEY){17,COMMON_PROTOCOL_MANAGEMENT_WORKER,9,0};
    {
        WORKER_TRACE_NODE *nodes=NULL;ULONG coverage=0,count=0;
        DWORD error=fixture_task_trace(&state.client,&state.trace_key,&coverage,&count,&nodes);
        last_writes=writes;render(output,&state,items,3,nodes,count,error);assert(writes==last_writes+1);capture(output);
        MIDL_user_free(nodes);
    }
    cell(0,1,L'\x250c',MONITOR_NORMAL_ATTRIBUTE); /* Original page remains. */
    cell(3,8,L'\x250c',MONITOR_SELECTED_ATTRIBUTE);
    cell(6,9,L'W',MONITOR_SELECTED_ATTRIBUTE);
    cell(6,10,L' ',MONITOR_SELECTED_ATTRIBUTE); /* Gap below uppercase title. */
    cell(8,12,L'1',MONITOR_SELECTED_ATTRIBUTE);
    cell(10,12,L'D',MONITOR_SELECTED_ATTRIBUTE);
    cell(19,12,L'D',MONITOR_SELECTED_ATTRIBUTE); /* Separate DOS TYPE. */
    cell(10,13,L' ',MONITOR_SELECTED_ATTRIBUTE); /* Gap before modal footer. */
    cell(6,14,L'E',MONITOR_SELECTED_ATTRIBUTE);
    cell(1,24,L'U',MONITOR_STATUS_ATTRIBUTE); /* Original footer remains. */
    assert(page_index==ARRAYSIZE(expected_pages));
    assert(state.trace_count==1);
    {
        DTASKMGR_WORKER copy=items[0];WORKER_TRACE_NODE trace={0},other={0};
        MONITOR_STATE view={0};
        assert(same_rows(items,1,&copy,1));++copy.key.generation;
        assert(!same_rows(items,1,&copy,1));copy=items[0];++copy.actions;
        assert(!same_rows(items,1,&copy,1));
        assert(same_trace(&trace,1,&other,1));other.reserved=99;
        assert(same_trace(&trace,1,&other,1));++other.node;
        assert(!same_trace(&trace,1,&other,1));
        view.horizontal_limit=1;
        assert(key_event(&view,NULL,0,VK_LEFT,0)==Idle && !view.horizontal_offset);
        assert(key_event(&view,NULL,0,VK_RIGHT,0)==Paint && view.horizontal_offset==1);
        headless=!output;
        HANDLE input=GetStdHandle(STD_INPUT_HANDLE);DWORD original,expected,after;
        assert(GetConsoleMode(input,&original));
        WCHAR *command[]={L"ntmon",L"--id=001",NULL};
        assert(monitor_product_main(3,command)==ERROR_INVALID_PARAMETER);
        for(unsigned enabled=0;enabled<2;++enabled)for(loop_exit=0;loop_exit<3;++loop_exit) {
            expected=(original&~ENABLE_WINDOW_INPUT)|(enabled ? ENABLE_WINDOW_INPUT : 0);
            assert(SetConsoleMode(input,expected));
            reply_items=items;reply_count=1;reply_error=0;loop_test=TRUE;
            writes=last_writes=waits=0;clock_value=0;
            assert(!monitor_product_main(2,command) && common_base_srv_broker_run16_id==1 && waits==5);
            assert(GetConsoleMode(input,&after) && after==expected);
        }
        assert(SetConsoleMode(input,original));
        loop_test=FALSE;reply_error=0;
        puts("PASS monitor input-mode restoration cases=6 ESC/read-failure/wait-failure");
    }
    if(!output)puts("PASS monitor logic: formatting, selection, trace and management actions, full page");
    else CloseHandle(output);
    if (allocated) FreeConsole();
    puts("PASS: aligned mixed tree, exact title/footer, EDIT frame/colors/25 rows, scrolling and stable refresh");
    return 0;
}
