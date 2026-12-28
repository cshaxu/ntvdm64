/* Run with CREATE_NO_WINDOW: real Windows Console operations, no user desktop. */
#include "../../ntcon-exe/session_fixture.h"
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL %d error=%lu\n",__LINE__,GetLastError()); return 1; } } while (0)
static compat_console_io_request packet;
static compat_console_io_reply reply;
static BYTE packet_data[COMPAT_CONSOLE_IO_TILE_BYTES],reply_data[COMPAT_CONSOLE_IO_TILE_BYTES];

static DWORD submit(ntcon_exe_frontend_session *owner)
{
    frontend_base_result result={TRUE};
    reply=(compat_console_io_reply){.data=reply_data};
    return ntcon_exe_dispatch(owner,NULL,&packet,&reply,&result);
}
static void ntcon_exe_operation(uint32_t op)
{
    ZeroMemory(&packet,sizeof(packet));
    packet.data=packet_data;reply.data=reply_data;
    packet.operation=op;
}
static int run_on_private_desktop(void)
{
    char name[64],image[MAX_PATH],command[MAX_PATH+3];
    STARTUPINFOA start={sizeof(start)};
    PROCESS_INFORMATION child={0};
    HDESK desktop;
    DWORD code=ERROR_GEN_FAILURE;
    sprintf_s(name,sizeof(name),"NTVDMConsoleTest-%lu",GetCurrentProcessId());
    desktop=CreateDesktopA(name,NULL,NULL,0,GENERIC_ALL,NULL);
    if(!desktop)return (int)GetLastError();
    if(!GetModuleFileNameA(NULL,image,sizeof(image))) { CloseDesktop(desktop);return (int)GetLastError(); }
    sprintf_s(command,sizeof(command),"\"%s\"",image);
    start.lpDesktop=name;
    start.dwFlags=STARTF_USESHOWWINDOW;start.wShowWindow=SW_HIDE;
    if(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_NEW_CONSOLE,NULL,NULL,&start,&child)) {
        if(WaitForSingleObject(child.hProcess,120000)==WAIT_OBJECT_0)
            GetExitCodeProcess(child.hProcess,&code);
        else { TerminateProcess(child.hProcess,ERROR_TIMEOUT);code=ERROR_TIMEOUT; }
        CloseHandle(child.hThread);CloseHandle(child.hProcess);
    } else code=GetLastError();
    CloseDesktop(desktop);
    fprintf(stderr,"private Console frontend test exit=%lu\n",code);
    return (int)code;
}
/* Observe an NTCON native frame through the active Console after manual scrolling. */
static int check_viewport(ntcon_exe_frontend_session *owner)
{
    struct {compat_console_native_frame f;CHAR_INFO cells[80*28];} frame={
        .f={.state={.width=80,.height=28,.right=79,.bottom=27,.cursor_size=12,.cursor_visible=1,
            .x=7,.y=8,.pointer_x=-1,.pointer_y=-1,.attribute=7},.rows={0x0fffffff}}};
    for(unsigned i=0;i<ARRAYSIZE(frame.cells);i++)frame.cells[i]=(CHAR_INFO){.Char.UnicodeChar=L'.',.Attributes=7};
    compat_console_video_description d={.kind=COMPAT_CONSOLE_VIDEO_NATIVE,.width=80,.height=28,.depth=32,
        .stride=320,.bytes=sizeof frame};
    CHECK(!ntcon_exe_test_publish(owner,5,&d,&frame) && !ntcon_exe_test_drain(owner));
    HANDLE input,raw;
    CHECK(!ntcon_exe_test_session_console(owner,&input,&raw));
    CONSOLE_SCREEN_BUFFER_INFO info;
    CHECK(GetConsoleScreenBufferInfo(raw, &info));
    COORD extent = {(SHORT)max(info.dwSize.X, 100), (SHORT)max(info.dwSize.Y, 40)};
    SMALL_RECT view = {3, 4, 62, 23};
    CHECK(SetConsoleScreenBufferSize(raw, extent));
    CHECK(SetConsoleWindowInfo(raw, TRUE, &view));
    CHECK(GetConsoleScreenBufferInfo(raw, &info) && !memcmp(&info.srWindow, &view, sizeof(view)));
    for (int pass = 0; pass < 3; ++pass) {
        frame.cells[1].Char.UnicodeChar=(WCHAR)(L'K'+pass);
        frame.f.state.y=pass?27:8;
        if (pass == 2) {
            /* Scroll back manually. A different frame with an unchanged cursor must not undo this. */
            CHECK(SetConsoleWindowInfo(raw, TRUE, &view));
            CHECK(GetConsoleScreenBufferInfo(raw, &info) && info.srWindow.Top == 4 && info.dwCursorPosition.Y == 27);
        }
        CHECK(!ntcon_exe_test_publish(owner,6+pass,&d,&frame) && !ntcon_exe_test_drain(owner));
        WCHAR origin, projected;
        DWORD n;
        CONSOLE_CURSOR_INFO cursor;
        CHECK(ReadConsoleOutputCharacterW(raw, &origin, 1, ((COORD){1, 0}), &n) && n == 1);
        CHECK(ReadConsoleOutputCharacterW(raw, &projected, 1, ((COORD){4, 4}), &n) && n == 1);
        CHECK(GetConsoleScreenBufferInfo(raw, &info) && GetConsoleCursorInfo(raw, &cursor));
        COORD pos = info.dwCursorPosition;
        CHECK(origin == frame.cells[1].Char.UnicodeChar && projected == L'.');
        CHECK(cursor.bVisible && pos.X == 7 && pos.Y == frame.f.state.y);
        CHECK(info.srWindow.Left == view.Left && info.srWindow.Top == (pass == 1 ? 8 : 4));
    }
    CloseHandle(input);
    CloseHandle(raw);
    return 0;
}

int main(void)
{
    ntcon_exe_frontend_session *owner=NULL;
    DWORD mode,count;
    char desktop[96];DWORD desktop_size;
    if(!GetUserObjectInformationA(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,
        desktop,sizeof(desktop),&desktop_size) || strncmp(desktop,"NTVDMConsoleTest-",17))
        return run_on_private_desktop();
    CHECK(GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE),&mode));
    CHECK(!ntcon_exe_frontend_session_create(&owner) && !ntcon_exe_test_attach(owner));
    CHECK(sizeof(compat_console_io_state)==72 && COMPAT_CONSOLE_IO_REQUEST_HEADER_BYTES==96 &&
        COMPAT_CONSOLE_IO_REPLY_HEADER_BYTES==104);
    ntcon_exe_operation(COMPAT_CONSOLE_IO_SNAPSHOT_BEGIN);
    packet.bytes=1;
    CHECK(submit(owner)==ERROR_INVALID_DATA);
    packet.bytes=0;
    CHECK(!submit(owner) && reply.result);
    CHECK(reply.state.width>=8 && reply.state.height>=4);
    CHECK(!owner->grid.cells);
    ntcon_exe_operation(COMPAT_CONSOLE_IO_SNAPSHOT_END);CHECK(!submit(owner) && reply.result);
    ntcon_exe_operation(COMPAT_CONSOLE_IO_WINDOW_MODAL);
    packet.state.count=1;
    packet.state.mode=2;
    CHECK(submit(owner)==ERROR_INVALID_DATA && !owner->holds);
    ntcon_exe_operation(COMPAT_CONSOLE_IO_WINDOW_MODAL);
    packet.state.mode=1;
    CHECK(submit(owner)==ERROR_INVALID_DATA && !owner->holds);
    ntcon_exe_operation(COMPAT_CONSOLE_IO_WINDOW_MODAL);
    packet.state.count=1;
    packet.state.mode=1;
    CHECK(!submit(owner) && reply.result &&
        owner->holds==1);
    ntcon_exe_operation(COMPAT_CONSOLE_IO_WINDOW_MODAL);
    packet.state.count=2;
    CHECK(!submit(owner) && !reply.result &&
        reply.error==ERROR_INVALID_PARAMETER && owner->holds==1);
    ntcon_exe_operation(COMPAT_CONSOLE_IO_WINDOW_MODAL);
    packet.state.count=1;
    CHECK(!submit(owner) && reply.result &&
        !owner->holds);
    /* Character operations belong to the producer. A frame carries the result. */
    const DWORD retired[]={COMPAT_CONSOLE_IO_SET_MODE,COMPAT_CONSOLE_IO_GET_MODE,COMPAT_CONSOLE_IO_CURSOR_POSITION,
        COMPAT_CONSOLE_IO_ATTRIBUTE,1,COMPAT_CONSOLE_IO_FILL_CHARACTER,COMPAT_CONSOLE_IO_FILL_ATTRIBUTE,
        COMPAT_CONSOLE_IO_WRITE_CELLS_A,COMPAT_CONSOLE_IO_CURSOR_INFO,COMPAT_CONSOLE_IO_SCREEN_INFO,COMPAT_CONSOLE_IO_BUFFER_SIZE,
        COMPAT_CONSOLE_IO_WINDOW_RECT,COMPAT_CONSOLE_IO_GET_CURSOR_INFO,30,31,
        COMPAT_CONSOLE_IO_CODE_PAGE,COMPAT_CONSOLE_IO_PREPARE_TEXT_REGION};
    for(unsigned i=0;i<ARRAYSIZE(retired);i++){ntcon_exe_operation(retired[i]);CHECK(submit(owner)==ERROR_INVALID_DATA);}
    struct {compat_console_native_frame f;CHAR_INFO cells[16];} frame={
        .f={.state={.width=120,.height=60,.left=3,.top=8,.right=10,.bottom=9,.cursor_size=20,
            .x=4,.y=9,.pointer_x=-1,.pointer_y=-1,.attribute=0x1f},.rows={3}}};
    frame.cells[0]=(CHAR_INFO){.Char.UnicodeChar=L'A',.Attributes=7};
    frame.cells[8]=(CHAR_INFO){.Char.UnicodeChar=L'B',.Attributes=7};
    for(int i=10;i<13;i++)frame.cells[i]=(CHAR_INFO){.Char.UnicodeChar=L'#',.Attributes=0x2e};
    compat_console_video_description d={.kind=COMPAT_CONSOLE_VIDEO_NATIVE,.width=8,.height=2,.depth=32,.stride=32,.bytes=sizeof frame};
    CHECK(!ntcon_exe_test_publish(owner,1,&d,&frame));
    DWORD seq=owner->frame->sequence;
    CHECK(owner->grid.deferred && owner->grid.view.Left==3 && owner->grid.view.Top==8);
    frame.f.rows[0]=4;d.bytes=sizeof frame.f;
    CHECK(ntcon_exe_test_publish(owner,2,&d,&frame)==ERROR_INVALID_DATA && seq==owner->frame->sequence);
    frame.f.rows[0]=0;frame.f.state.x=6;
    CHECK(!ntcon_exe_test_publish(owner,3,&d,&frame) && seq!=owner->frame->sequence);
    CHECK(!ntcon_exe_grid_materialize(owner));
    CHECK(owner->grid.cells[0].Char.UnicodeChar=='A' && owner->grid.cells[8].Char.UnicodeChar=='B');
    for(int i=10;i<13;i++)CHECK(owner->grid.cells[i].Char.UnicodeChar=='#' && owner->grid.cells[i].Attributes==0x2e);
    CHECK(owner->grid.state.x==3 && owner->grid.state.cursor_size==20 && !owner->grid.state.cursor_visible);
    ntcon_exe_operation(COMPAT_CONSOLE_IO_BARRIER);
    CHECK(!submit(owner) && reply.result);
    ntcon_exe_operation(COMPAT_CONSOLE_IO_PRESENT_BARRIER);
    CHECK(submit(owner)==ERROR_INVALID_DATA);
    packet.state.mode=1;
    CHECK(!submit(owner) && !reply.result && reply.error==ERROR_NOT_FOUND);
    ntcon_exe_operation(COMPAT_CONSOLE_IO_SET_TITLE_A);
    CHECK(submit(owner)==ERROR_INVALID_DATA);
    packet.bytes=3;memcpy(packet.data,"bad",3);
    CHECK(submit(owner)==ERROR_INVALID_DATA);
    packet.data[0]=0;packet.data[2]=0;
    CHECK(submit(owner)==ERROR_INVALID_DATA);
    {
        char original[COMPAT_CONSOLE_IO_TILE_BYTES],actual[COMPAT_CONSOLE_IO_TILE_BYTES];
        GetConsoleTitleA(original,sizeof(original));
        ntcon_exe_operation(COMPAT_CONSOLE_IO_SET_TITLE_A);
        packet.bytes=sizeof("S36-ATTACHED-CONSOLE");
        memcpy(packet.data,"S36-ATTACHED-CONSOLE",packet.bytes);
        CHECK(!submit(owner) && reply.result);
        CHECK(GetConsoleTitleA(actual,sizeof(actual))==sizeof("S36-ATTACHED-CONSOLE")-1 &&
            !strcmp(actual,"S36-ATTACHED-CONSOLE"));
        CHECK(SetConsoleTitleA(original));
        puts("PASS successful Console-title call notifies the attached frontend once");
    }
    CHECK(SetConsoleTitleA("host title"));
    ntcon_exe_operation(COMPAT_CONSOLE_IO_GET_HANDOFF_TITLE_A);
    CHECK(!submit(owner) && reply.result &&
        reply.bytes==sizeof("host title") && !strcmp((const char *)reply.data,"host title"));
    ntcon_exe_operation(COMPAT_CONSOLE_IO_PUBLISH_TITLE_A);
    packet.bytes=sizeof("handoff title");
    memcpy(packet.data,"handoff title",packet.bytes);
    CHECK(!submit(owner) && reply.result);
    ntcon_exe_operation(COMPAT_CONSOLE_IO_GET_HANDOFF_TITLE_A);
    CHECK(!submit(owner) && reply.result &&
        reply.bytes==sizeof("handoff title") && !strcmp((const char *)reply.data,"handoff title"));
    ntcon_exe_operation(COMPAT_CONSOLE_IO_PUBLISH_TITLE_A);
    packet.bytes=3;memcpy(packet.data,"bad",3);
    CHECK(submit(owner)==ERROR_INVALID_DATA &&
        strcmp(owner->caption,"bad"));
    ntcon_exe_operation(COMPAT_CONSOLE_IO_PUBLISH_TITLE_A);
    packet.bytes=sizeof("S36-NESTED-CMD");
    memcpy(packet.data,"S36-NESTED-CMD",packet.bytes);
    CHECK(!submit(owner) && reply.result &&
        !strcmp(owner->caption,"S36-NESTED-CMD"));
    {
        static const struct {DWORD op,bytes;compat_console_io_state state;} invalid[]={
            {COMPAT_CONSOLE_IO_GET_TITLE_A,0,{.count=COMPAT_CONSOLE_IO_TILE_BYTES+1}},
            {7,0}, /* retired scroll request */
            {27,1},
            {COMPAT_CONSOLE_IO_READ_INPUT,1},
            {COMPAT_CONSOLE_IO_READ_INPUT,0,{.mode=1}},
            {COMPAT_CONSOLE_IO_READ_INPUT,0,{.count=COMPAT_CONSOLE_IO_INPUT_CAPACITY+1}},
            {COMPAT_CONSOLE_IO_READ_INPUT,sizeof(uint64_t)},
            {30,0,{.mode=2}},
            {31,1},
            {35,1},
            {36,1},
            {COMPAT_CONSOLE_IO_CODE_PAGE,0,{.input=2}},
            {COMPAT_CONSOLE_IO_CODE_PAGE,1},
            {COMPAT_CONSOLE_IO_READ_CELLS_W,1,{.width=1,.height=1}},
            {COMPAT_CONSOLE_IO_PREPARE_TEXT_REGION,1,{.width=1,.height=1}},
            {COMPAT_CONSOLE_IO_WRITE_CELLS_W,4,{.width=80,.height=50}},
            {COMPAT_CONSOLE_IO_WRITE_CELLS_W,4,{.width=32767,.height=32767}},
            {COMPAT_CONSOLE_IO_READ_CELLS_W,0,{.width=-1,.height=1}},
            {COMPAT_CONSOLE_IO_PREPEND_KEYS,1,{.count=1}},
            {COMPAT_CONSOLE_IO_PREPEND_KEYS,1,{.count=COMPAT_CONSOLE_IO_INPUT_CAPACITY+1}}
        };
        for(size_t i=0;i<ARRAYSIZE(invalid);++i) {
            ntcon_exe_operation(invalid[i].op);
            packet.state=invalid[i].state;packet.bytes=invalid[i].bytes;
            CHECK(submit(owner)==ERROR_INVALID_DATA);
        }
    }
    ntcon_exe_operation(COMPAT_CONSOLE_IO_DOS_SNAPSHOT);
    CHECK(!submit(owner) && reply.result && reply.state.mode==GetConsoleOutputCP() &&
          reply.state.count==GetConsoleCP() && mode==reply.state.input && !owner->snapshot);
    CHECK(reply.state.width==80 && reply.state.height>=2 && reply.state.height<=50 &&
          reply.bytes==COMPAT_CONSOLE_DOS_SNAPSHOT_BYTES(reply.state.height));
    const compat_console_dos_snapshot *dos=(const void *)reply.data;
    for(int i=82;i<85;i++)CHECK(dos->cells[i].character=='#' && dos->cells[i].attribute==0x2e);
    /* Complete handoff keeps the original UTF-16/LVB words, including offscreen cells. */
    CHAR_INFO raw[3]={{{0x4e2d},COMMON_LVB_LEADING_BYTE|7},{{0x4e2d},COMMON_LVB_TRAILING_BYTE|7},{{'Z'},COMMON_LVB_REVERSE_VIDEO|4}};
    compat_console_video_description snapshot={.kind=COMPAT_CONSOLE_VIDEO_SNAPSHOT,.width=3,.height=1,.depth=32,
        .stride=sizeof raw,.bytes=sizeof raw};
    ntcon_exe_operation(COMPAT_CONSOLE_IO_VIDEO_BEGIN);packet.state.mode=4;
    memcpy(packet.data,&snapshot,sizeof snapshot);packet.bytes=sizeof snapshot;
    CHECK(!submit(owner) && reply.result);
    ntcon_exe_operation(COMPAT_CONSOLE_IO_VIDEO_DATA);packet.state=(compat_console_io_state){.width=3,.height=1,.right=1,.mode=4,
        .pointer_x=-1,.pointer_y=-1,.cursor_size=30};
    memcpy(packet.data,raw,sizeof raw);packet.bytes=sizeof raw;
    CHECK(!submit(owner) && reply.result);
    ntcon_exe_operation(COMPAT_CONSOLE_IO_SNAPSHOT_BEGIN);CHECK(!submit(owner) && reply.result && reply.state.right==1);
    ntcon_exe_operation(COMPAT_CONSOLE_IO_READ_CELLS_W);packet.state=(compat_console_io_state){.width=3,.height=1,.right=2};
    CHECK(!submit(owner) && reply.result && reply.bytes==sizeof raw && !memcmp(raw,reply.data,sizeof raw));
    ntcon_exe_operation(COMPAT_CONSOLE_IO_SNAPSHOT_END);CHECK(!submit(owner) && reply.result);
    UINT cp=GetConsoleOutputCP();
    CHECK(SetConsoleOutputCP(936));
    ntcon_exe_operation(COMPAT_CONSOLE_IO_DOS_SNAPSHOT);
    CHECK(!submit(owner) && reply.result);
    CHECK(SetConsoleOutputCP(cp));
    CHECK(dos->cells[0].character==0xd6 && dos->cells[1].character==0xd0 &&
          dos->cells[0].attribute==7 && dos->cells[1].attribute==7 && dos->cells[2].character==' ');
    CHECK(!memcmp(owner->grid.cells,raw,sizeof raw));
    ntcon_exe_operation(COMPAT_CONSOLE_IO_PREPEND_KEYS);
    packet.state.count=1;packet.bytes=sizeof(compat_console_io_input);
    memset(packet.data,0,packet.bytes); /* Not a KEY_EVENT: no partial write. */
    CHECK(!submit(owner) && !reply.result &&
        reply.error==ERROR_INVALID_DATA && reply.state.count==0);
    {
        INPUT_RECORD key={0};
        compat_console_io_input wire;
        key.EventType=KEY_EVENT;key.Event.KeyEvent.bKeyDown=TRUE;
        key.Event.KeyEvent.wRepeatCount=1;key.Event.KeyEvent.wVirtualKeyCode='K';
        EnterCriticalSection(&owner->lock);
        CHECK(!ntcon_exe_input_emit(owner,compat_console_encode_key(&key.Event.KeyEvent)));
        ntcon_exe_operation(COMPAT_CONSOLE_IO_READ_INPUT);packet.state.count=1;
        CHECK(!submit(owner) && reply.result && reply.state.count==1);
        memcpy(&wire,reply.data,sizeof(wire));
        CHECK(wire.type==KEY_EVENT && wire.event.key.virtual_key=='K');

        compat_console_io_input batch[]={wire,{.type=KEY_EVENT,.event.key={.key_down=1,.control=MAXDWORD,
            .repeat=65535,.virtual_key=65535,.scan=65535,.character=65535}}};
        for(unsigned j=0;j<3;j++){
            ntcon_exe_operation(COMPAT_CONSOLE_IO_PREPEND_KEYS);
            packet.state.count=2;packet.bytes=sizeof(batch);
            batch[1].reserved=j==0;batch[1].event.key.key_down=j==1 ? 2 : 1;
            memcpy(packet.data,batch,sizeof(batch));
            CHECK(!submit(owner));
            if(j<2)CHECK(!owner->input.count && !reply.result && reply.error==ERROR_INVALID_DATA && !reply.state.count);
            else CHECK(owner->input.count==2 && reply.result && reply.state.count==2);
        }
        ntcon_exe_operation(COMPAT_CONSOLE_IO_READ_INPUT);packet.state.count=2;
        CHECK(!submit(owner) && reply.result && reply.state.count==2);
        CHECK(!memcmp(reply.data,batch,sizeof(batch)));
        LeaveCriticalSection(&owner->lock);
        CHECK(WriteConsoleInputW(owner->input_handle,&key,1,&count) && count==1);
        CHECK(WaitForSingleObject(owner->input_ready,5000)==WAIT_OBJECT_0);
        ntcon_exe_operation(COMPAT_CONSOLE_IO_READ_INPUT);packet.state.count=1;
        CHECK(!submit(owner) && reply.result && reply.state.count==1);
        memcpy(&wire,reply.data,sizeof(wire));
        CHECK(wire.type==KEY_EVENT && wire.event.key.virtual_key=='K');
    }
    {
        compat_console_frame_mouse_input mouse={INT32_MIN,INT32_MAX,640,400,
            SHIFT_PRESSED|RIGHT_CTRL_PRESSED,3,COMPAT_CONSOLE_MOUSE_MOVE};
        CHECK(sizeof(mouse)<=sizeof(((INPUT_RECORD *)0)->Event));
        CHECK(compat_console_frame_mouse_input_valid(&mouse));
        mouse.buttons=32;CHECK(!compat_console_frame_mouse_input_valid(&mouse));
        mouse.buttons=0;mouse.dx=mouse.dy=0;mouse.action=CONSOLE_MOUSE_LEAVE;
        CHECK(!compat_console_frame_mouse_input_valid(&mouse));
        mouse.width=mouse.height=0;CHECK(compat_console_frame_mouse_input_valid(&mouse));
        mouse.width=640;mouse.height=400;mouse.action=CONSOLE_MOUSE_ENTER;
        CHECK(compat_console_frame_mouse_input_valid(&mouse));
        mouse.action=255;CHECK(!compat_console_frame_mouse_input_valid(&mouse));
        puts("PASS common frame mouse wire: signed motion, geometry, modifiers, button/action validation");
    }
    SHORT heights[]={22,23,24,25,26,27,28,30,35,36,40,43,46,47,50};
    SHORT expected[]={22,22,25,25,25,28,28,28,28,43,43,43,43,50,50};
    for(unsigned i=0;i<ARRAYSIZE(heights);i++)CHECK(compat_console_return_height(heights[i])==expected[i]);
    CHECK(!ntcon_exe_test_prepare(owner,(COORD){120,60}));
    ntcon_exe_frontend_grid *g=&owner->grid;
    for(int row=0;row<60;row++)for(int x=0;x<120;x++)g->cells[row*120+x].Char.UnicodeChar='A'+row%26;
    g->state.x=99;g->state.y=50;
    CHECK(!ntcon_exe_test_prepare(owner,(COORD){80,43}));
    CHECK(g->state.x==0 && g->state.y==42 && g->cells[0].Char.UnicodeChar=='I' && g->cells[80*43-1].Char.UnicodeChar=='Y');
    CHECK(!ntcon_exe_test_prepare(owner,(COORD){100,35}) && g->view.Right==99 && g->view.Bottom==34);
    CHECK(!ntcon_exe_test_prepare(owner,(COORD){80,30}));
    CHECK(ntcon_exe_test_prepare(owner,(COORD){0,25})==ERROR_INVALID_DATA);
    CHECK(ntcon_exe_test_prepare(owner,(COORD){80,0})==ERROR_INVALID_DATA);
    CHECK(ntcon_exe_test_prepare(owner,(COORD){-1,25})==ERROR_INVALID_DATA);
    CHECK(g->state.width==80 && g->state.height==30);
    CHECK(!check_viewport(owner));
    ntcon_exe_finish(owner);
    CHECK(!ntcon_exe_frontend_session_destroy(owner));
    puts("PASS: snapshot geometry, native sparse frames, input, titles, errors and payload bounds");
    return 0;
}
