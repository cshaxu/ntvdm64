/* Run with CREATE_NO_WINDOW: real Windows Console operations, no user desktop. */
#include "session_test.h"
#include "console_geometry_fixture.h"
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL %d error=%lu\n",__LINE__,GetLastError()); return 1; } } while (0)
static console_io_request packet;
static console_io_reply reply;
static BYTE packet_data[CONSOLE_IO_TILE_BYTES],reply_data[CONSOLE_IO_TILE_BYTES];

static DWORD submit(frontend_session *owner)
{
    frontend_base_result result={TRUE};
    reply=(console_io_reply){.data=reply_data};
    return ntcon_dispatch(owner,NULL,&packet,&reply,&result);
}
static void operation(uint32_t op)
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
int main(void)
{
    frontend_session *owner=NULL;
    CONSOLE_CURSOR_INFO cursor;
    DWORD count,mode;
    char desktop[96];DWORD desktop_size;
    COORD position={0,0};
    char cells[8]={0};
    WORD attributes[3]={0};
    if(!GetUserObjectInformationA(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,
        desktop,sizeof(desktop),&desktop_size) || strncmp(desktop,"NTVDMConsoleTest-",17))
        return run_on_private_desktop();
    CHECK(GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE),&mode));
    CHECK(!frontend_session_create(&owner) && !fixture_attach(owner));
    CHECK(sizeof(console_io_state)==72 && CONSOLE_IO_REQUEST_HEADER_BYTES==96 &&
        CONSOLE_IO_REPLY_HEADER_BYTES==104);
    operation(CONSOLE_IO_SCREEN_INFO);
    packet.bytes=1;
    CHECK(submit(owner)==ERROR_INVALID_DATA);
    packet.bytes=0;
    CHECK(!submit(owner) && reply.result);
    CHECK(reply.state.width>=8 && reply.state.height>=4);
    CHECK(owner->grid.page==owner->original);
    operation(CONSOLE_IO_WINDOW_MODAL);
    packet.state.count=1;
    packet.state.mode=2;
    CHECK(submit(owner)==ERROR_INVALID_DATA && !owner->holds);
    operation(CONSOLE_IO_WINDOW_MODAL);
    packet.state.mode=1;
    CHECK(submit(owner)==ERROR_INVALID_DATA && !owner->holds);
    operation(CONSOLE_IO_WINDOW_MODAL);
    packet.state.count=1;
    packet.state.mode=1;
    CHECK(!submit(owner) && reply.result &&
        owner->holds==1);
    operation(CONSOLE_IO_WINDOW_MODAL);
    packet.state.count=2;
    CHECK(!submit(owner) && !reply.result &&
        reply.error==ERROR_INVALID_PARAMETER && owner->holds==1);
    operation(CONSOLE_IO_WINDOW_MODAL);
    packet.state.count=1;
    CHECK(!submit(owner) && reply.result &&
        !owner->holds);
    operation(CONSOLE_IO_SET_MODE);
    packet.state.mode=ENABLE_PROCESSED_OUTPUT|ENABLE_WRAP_AT_EOL_OUTPUT;
    CHECK(!submit(owner) && reply.result);
    CHECK(owner->grid.page!=owner->original && !owner->grid.spare);
    operation(CONSOLE_IO_GET_MODE);
    CHECK(!submit(owner) && reply.result);
    CHECK(reply.state.mode==(ENABLE_PROCESSED_OUTPUT|ENABLE_WRAP_AT_EOL_OUTPUT));
    operation(CONSOLE_IO_GET_MODE);packet.state.input=1;
    CHECK(!submit(owner) && reply.result);
    CHECK(mode==reply.state.mode);
    operation(CONSOLE_IO_CURSOR_POSITION);
    packet.state.x=40000;
    CHECK(submit(owner)==ERROR_INVALID_DATA);
    packet.state.x=0;
    CHECK(!submit(owner) && reply.result);
    operation(CONSOLE_IO_ATTRIBUTE);packet.state.attribute=0x1f;
    CHECK(!submit(owner) && reply.result);
    operation(CONSOLE_IO_WRITE);
    packet.bytes=CONSOLE_IO_MAX_DATA_BYTES+1;
    CHECK(submit(owner)==ERROR_INVALID_DATA);
    packet.bytes=4;memcpy(packet.data,"A\r\nB",4);
    CHECK(!submit(owner) && reply.result && reply.state.count==4);
    CHECK(ReadConsoleOutputCharacterA(owner->grid.page,cells,1,position,&count) && count==1 && cells[0]=='A');
    position.Y=1;
    CHECK(ReadConsoleOutputCharacterA(owner->grid.page,cells,1,position,&count) && count==1 && cells[0]=='B');
    operation(CONSOLE_IO_FILL_CHARACTER);
    packet.state.x=2;packet.state.y=1;packet.state.character='#';packet.state.count=3;
    CHECK(!submit(owner) && reply.result && reply.state.count==3);
    operation(CONSOLE_IO_FILL_ATTRIBUTE);
    packet.state.x=2;packet.state.y=1;packet.state.attribute=0x2e;packet.state.count=3;
    CHECK(!submit(owner) && reply.result && reply.state.count==3);
    operation(CONSOLE_IO_READ_CELLS_A);
    packet.state=(console_io_state){.width=3,.height=1,.left=2,.right=4,.top=1,.bottom=1};
    CHECK(!submit(owner) && reply.result && reply.bytes==3*sizeof(CHAR_INFO));
    packet.operation=CONSOLE_IO_WRITE_CELLS_A;
    packet.state.top=packet.state.bottom=2;
    packet.bytes=reply.bytes;
    memcpy(packet.data,reply.data,reply.bytes);
    CHECK(!submit(owner) && reply.result);
    position.X=2;position.Y=2;
    CHECK(ReadConsoleOutputCharacterA(owner->grid.page,cells,3,position,&count) && count==3 && !memcmp(cells,"###",3));
    CHECK(ReadConsoleOutputAttribute(owner->grid.page,attributes,3,position,&count) && count==3 &&
        attributes[0]==0x2e && attributes[1]==0x2e && attributes[2]==0x2e);
    operation(CONSOLE_IO_CURSOR_INFO);packet.state.cursor_size=20;
    CHECK(!submit(owner) && reply.result);
    CHECK(GetConsoleCursorInfo(owner->grid.page,&cursor) && cursor.dwSize==20 && !cursor.bVisible);
    operation(CONSOLE_IO_BARRIER);
    CHECK(!submit(owner) && reply.result);
    operation(CONSOLE_IO_PRESENT_BARRIER);
    CHECK(submit(owner)==ERROR_INVALID_DATA);
    packet.state.mode=1;
    CHECK(!submit(owner) && !reply.result && reply.error==ERROR_NOT_FOUND);
    operation(CONSOLE_IO_SET_TITLE_A);
    CHECK(submit(owner)==ERROR_INVALID_DATA);
    packet.bytes=3;memcpy(packet.data,"bad",3);
    CHECK(submit(owner)==ERROR_INVALID_DATA);
    packet.data[0]=0;packet.data[2]=0;
    CHECK(submit(owner)==ERROR_INVALID_DATA);
    {
        char original[CONSOLE_IO_TILE_BYTES],actual[CONSOLE_IO_TILE_BYTES];
        GetConsoleTitleA(original,sizeof(original));
        operation(CONSOLE_IO_SET_TITLE_A);
        packet.bytes=sizeof("S36-ATTACHED-CONSOLE");
        memcpy(packet.data,"S36-ATTACHED-CONSOLE",packet.bytes);
        CHECK(!submit(owner) && reply.result);
        CHECK(GetConsoleTitleA(actual,sizeof(actual))==sizeof("S36-ATTACHED-CONSOLE")-1 &&
            !strcmp(actual,"S36-ATTACHED-CONSOLE"));
        CHECK(SetConsoleTitleA(original));
        puts("PASS successful Console-title call notifies the attached frontend once");
    }
    CHECK(SetConsoleTitleA("host title"));
    operation(CONSOLE_IO_GET_HANDOFF_TITLE_A);
    CHECK(!submit(owner) && reply.result &&
        reply.bytes==sizeof("host title") && !strcmp((const char *)reply.data,"host title"));
    operation(CONSOLE_IO_PUBLISH_TITLE_A);
    packet.bytes=sizeof("handoff title");
    memcpy(packet.data,"handoff title",packet.bytes);
    CHECK(!submit(owner) && reply.result);
    operation(CONSOLE_IO_GET_HANDOFF_TITLE_A);
    CHECK(!submit(owner) && reply.result &&
        reply.bytes==sizeof("handoff title") && !strcmp((const char *)reply.data,"handoff title"));
    operation(CONSOLE_IO_PUBLISH_TITLE_A);
    packet.bytes=3;memcpy(packet.data,"bad",3);
    CHECK(submit(owner)==ERROR_INVALID_DATA &&
        strcmp(owner->caption,"bad"));
    operation(CONSOLE_IO_PUBLISH_TITLE_A);
    packet.bytes=sizeof("S36-NESTED-CMD");
    memcpy(packet.data,"S36-NESTED-CMD",packet.bytes);
    CHECK(!submit(owner) && reply.result &&
        !strcmp(owner->caption,"S36-NESTED-CMD"));
    {
        static const struct {DWORD op,bytes;console_io_state state;} invalid[]={
            {CONSOLE_IO_GET_TITLE_A,0,{.count=CONSOLE_IO_TILE_BYTES+1}},
            {7,0}, /* retired scroll request */
            {27,1},
            {CONSOLE_IO_READ_INPUT,1,{.mode=CONSOLE_IO_INPUT_RETURNABLE}},
            {CONSOLE_IO_READ_INPUT,(CONSOLE_IO_INPUT_LIVE_CAPACITY+1)*sizeof(uint64_t),
                {.mode=CONSOLE_IO_INPUT_RETURNABLE}},
            {CONSOLE_IO_READ_INPUT,sizeof(uint64_t)},
            {CONSOLE_IO_PEEK_INPUT,sizeof(uint64_t)},
            {CONSOLE_IO_CURRENT_FONT,0,{.mode=2}},
            {CONSOLE_IO_FONT_SIZE,1},
            {35,1},
            {36,1},
            {CONSOLE_IO_CODE_PAGE,0,{.input=2}},
            {CONSOLE_IO_CODE_PAGE,1},
            {CONSOLE_IO_READ_CELLS_W,1,{.width=1,.height=1}},
            {CONSOLE_IO_PREPARE_TEXT_REGION,1,{.width=1,.height=1}},
            {CONSOLE_IO_WRITE_CELLS_W,4,{.width=80,.height=50}},
            {CONSOLE_IO_WRITE_CELLS_W,4,{.width=32767,.height=32767}},
            {CONSOLE_IO_READ_CELLS_W,0,{.width=-1,.height=1}},
            {CONSOLE_IO_PREPEND_KEYS,1,{.count=1}},
            {CONSOLE_IO_PREPEND_KEYS,1,{.count=CONSOLE_IO_INPUT_CAPACITY+1}}
        };
        for(size_t i=0;i<ARRAYSIZE(invalid);++i) {
            operation(invalid[i].op);
            packet.state=invalid[i].state;packet.bytes=invalid[i].bytes;
            CHECK(submit(owner)==ERROR_INVALID_DATA);
        }
    }
    operation(CONSOLE_IO_CODE_PAGE);
    CHECK(!submit(owner) && reply.result &&
        reply.state.count==GetConsoleOutputCP());
    operation(CONSOLE_IO_CODE_PAGE);packet.state.input=1;
    CHECK(!submit(owner) && reply.result &&
        reply.state.count==GetConsoleCP());
    operation(CONSOLE_IO_PREPEND_KEYS);
    packet.state.count=1;packet.bytes=sizeof(console_io_input);
    memset(packet.data,0,packet.bytes); /* Not a KEY_EVENT: no partial write. */
    CHECK(!submit(owner) && !reply.result &&
        reply.error==ERROR_INVALID_DATA && reply.state.count==0);
    {
        INPUT_RECORD key={0};
        console_io_input wire;
        key.EventType=KEY_EVENT;key.Event.KeyEvent.bKeyDown=TRUE;
        key.Event.KeyEvent.wRepeatCount=1;key.Event.KeyEvent.wVirtualKeyCode='K';
        EnterCriticalSection(&owner->lock);
        owner->input.serial=UINT64_C(0x123456789abcdeef);
        CHECK(!input_keys(owner,&key.Event.KeyEvent,1,TRUE));
        operation(CONSOLE_IO_READ_INPUT);packet.state.count=1;
        packet.state.mode=CONSOLE_IO_INPUT_RETURNABLE;
        CHECK(!submit(owner) && reply.result && reply.state.count==1);
        memcpy(&wire,reply.data,sizeof(wire));
        CHECK(wire.receipt_low==0x9abcdef0u && wire.receipt_high==0x12345678u);

        console_io_input batch[]={wire,{.type=KEY_EVENT,.event.key={.key_down=1,.control=MAXDWORD,
            .repeat=65535,.virtual_key=65535,.scan=65535,.character=65535}}};
        for(unsigned j=0;j<3;j++){
            operation(CONSOLE_IO_PREPEND_KEYS);
            packet.state.count=2;packet.bytes=sizeof(batch);
            batch[1].reserved=j==0;batch[1].event.key.key_down=j==1 ? 2 : 1;
            memcpy(packet.data,batch,sizeof(batch));
            CHECK(!submit(owner));
            if(j<2)CHECK(!owner->input.count && !reply.result && reply.error==ERROR_INVALID_DATA && !reply.state.count);
            else CHECK(owner->input.count==2 && reply.result && reply.state.count==2);
        }
        operation(CONSOLE_IO_PEEK_INPUT);packet.state.count=2;
        CHECK(!submit(owner) && reply.result && reply.state.count==2);
        CHECK(!memcmp(reply.data,batch,sizeof(batch)));
        operation(CONSOLE_IO_READ_INPUT);packet.state.count=2;
        CHECK(!submit(owner) && reply.result && !memcmp(reply.data,batch,sizeof(batch)));
        LeaveCriticalSection(&owner->lock);
        CHECK(WriteConsoleInputW(owner->input_handle,&key,1,&count) && count==1);
        CHECK(WaitForSingleObject(owner->input_ready,5000)==WAIT_OBJECT_0);
        operation(CONSOLE_IO_PEEK_INPUT);packet.state.count=1;
        CHECK(!submit(owner) && reply.result && reply.state.count==1);
        memcpy(&wire,reply.data,sizeof(wire));
        CHECK(wire.type==KEY_EVENT && wire.event.key.virtual_key=='K');
        operation(CONSOLE_IO_READ_INPUT);packet.state.count=1;
        CHECK(!submit(owner) && reply.result && !memcmp(&wire,reply.data,sizeof(wire)));
    }
    {
        console_frame_mouse_input mouse={INT32_MIN,INT32_MAX,640,400,
            SHIFT_PRESSED|RIGHT_CTRL_PRESSED,3,CONSOLE_MOUSE_MOVE};
        CHECK(sizeof(mouse)<=sizeof(((INPUT_RECORD *)0)->Event));
        CHECK(console_frame_mouse_input_valid(&mouse));
        mouse.buttons=32;CHECK(!console_frame_mouse_input_valid(&mouse));
        mouse.buttons=0;mouse.dx=mouse.dy=0;mouse.action=CONSOLE_MOUSE_LEAVE;
        CHECK(!console_frame_mouse_input_valid(&mouse));
        mouse.width=mouse.height=0;CHECK(console_frame_mouse_input_valid(&mouse));
        mouse.width=640;mouse.height=400;mouse.action=CONSOLE_MOUSE_ENTER;
        CHECK(console_frame_mouse_input_valid(&mouse));
        mouse.action=255;CHECK(!console_frame_mouse_input_valid(&mouse));
        puts("PASS common frame mouse wire: signed motion, geometry, modifiers, button/action validation");
    }
    {
        CHECK(owner->frame);
        DWORD sequence=owner->frame->sequence;
        operation(CONSOLE_IO_SCREEN_INFO);
        CHECK(!submit(owner) && reply.result && owner->frame->sequence==sequence);
        operation(CONSOLE_IO_CURSOR_POSITION);packet.state.x=-1;
        CHECK(!submit(owner) && !reply.result && owner->frame->sequence==sequence);
        packet.state.x=3;
        CHECK(!submit(owner) && reply.result && owner->frame->sequence!=sequence);
        CHECK(!fixture_drain(owner));
    }
    {
        SMALL_RECT logical={0,10,119,49},tiny={0,0,0,0},saved;
        CONSOLE_SCREEN_BUFFER_INFO actual;
        COORD extent={120,60},cursor_at={99,50};
        SHORT heights[]={22,25,28,43,50};
        SHORT input_heights[]={23,24,26,27,30,35,36,46,47};
        SHORT output_heights[]={22,25,25,28,28,28,43,43,50};
        DWORD row,index;WCHAR cell;
        CHECK(SetConsoleWindowInfo(owner->grid.page,TRUE,&tiny));
        CHECK(SetConsoleScreenBufferSize(owner->grid.page,extent));
        for(row=0;row<60;++row)
            CHECK(FillConsoleOutputCharacterW(owner->grid.page,(WCHAR)('A'+row%26),120,
                (COORD){0,(SHORT)row},&count) && count==120);
        CHECK(SetConsoleCursorPosition(owner->grid.page,cursor_at));
        CHECK(!test_prepare_vga(&owner->grid.page,&logical));
        CHECK(GetConsoleScreenBufferInfo(owner->grid.page,&actual));
        CHECK(actual.dwSize.X==80 && actual.dwSize.Y==43 && logical.Right==79 && logical.Bottom==42);
        /* The retained cell-grid primitive wraps an out-of-range X to zero;
         * it clamps Y to the last retained row. Do not assert a new X policy. */
        CHECK(actual.dwCursorPosition.X==0 && actual.dwCursorPosition.Y==42);
        CHECK(ReadConsoleOutputCharacterW(owner->grid.page,&cell,1,(COORD){0,0},&count) && count==1 && cell=='I');
        CHECK(ReadConsoleOutputCharacterW(owner->grid.page,&cell,1,(COORD){79,42},&count) && count==1 && cell=='Y');

        for(index=0;index<ARRAYSIZE(heights);++index) {
            logical=(SMALL_RECT){0,0,79,heights[index]-1};
            CHECK(!test_prepare_vga(&owner->grid.page,&logical));
            owner->grid.view=logical;
            operation(CONSOLE_IO_SCREEN_INFO);
            CHECK(!submit(owner) && reply.result);
            CHECK(reply.state.width==80 && reply.state.height==heights[index] &&
                reply.state.right==79 && reply.state.bottom==heights[index]-1);
        }
        for(index=0;index<ARRAYSIZE(input_heights);++index) {
            logical=(SMALL_RECT){0,0,79,input_heights[index]-1};
            CHECK(!test_prepare_vga(&owner->grid.page,&logical));
            CHECK(logical.Right==79 && logical.Bottom==output_heights[index]-1);
        }
        logical=(SMALL_RECT){0,0,119,39};saved=logical;
        CHECK(test_prepare_vga(&(HANDLE){INVALID_HANDLE_VALUE},&logical)==ERROR_INVALID_HANDLE);
        CHECK(!memcmp(&logical,&saved,sizeof(saved)));
        CHECK(!test_prepare_vga(&owner->grid.page,&logical));
        CHECK(logical.Right==79 && logical.Bottom==42);
        CHECK(ntvdm_console_return_height(40)==43);
        /* The underlying storage operation must not round to VGA modes or
         * force 80 columns. Only the worker's compatibility selector does. */
        CHECK(!fixture_fit(&owner->grid.page,&logical,(COORD){100,35}));
        CHECK(GetConsoleScreenBufferInfo(owner->grid.page,&actual));
        CHECK(actual.dwSize.X==100 && actual.dwSize.Y==35 &&
            logical.Right==99 && logical.Bottom==34);
        CHECK(!fixture_fit(&owner->grid.page,&logical,(COORD){80,30}));
        CHECK(GetConsoleScreenBufferInfo(owner->grid.page,&actual));
        CHECK(actual.dwSize.X==80 && actual.dwSize.Y==30 &&
            logical.Right==79 && logical.Bottom==29);
        owner->grid.view=saved=logical;
        CHECK(fixture_fit(&owner->grid.page,&logical,(COORD){0,25})==ERROR_INVALID_PARAMETER);
        CHECK(fixture_fit(&owner->grid.page,&logical,(COORD){80,0})==ERROR_INVALID_PARAMETER);
        CHECK(fixture_fit(&owner->grid.page,&logical,(COORD){-1,25})==ERROR_INVALID_PARAMETER);
        CHECK(!memcmp(&logical,&saved,sizeof(saved)));
        CHECK(GetConsoleScreenBufferInfo(owner->grid.page,&actual) &&
            actual.dwSize.X==80 && actual.dwSize.Y==30);
        CHECK(fixture_fit(&(HANDLE){INVALID_HANDLE_VALUE},&logical,(COORD){80,28})==ERROR_INVALID_HANDLE);
        CHECK(!memcmp(&logical,&saved,sizeof(saved)));
        puts("PASS explicit text storage geometry: exact 100x35/80x30, invalid dimensions/handle preserve acknowledgement, no VGA selection");

        puts("PASS DOS geometry: original five return modes and midpoint boundaries, no reflow, cursor-visible rows, clamped cursor, failure does not acknowledge");
    }
    HANDLE page=owner->grid.page;owner->grid.page=INVALID_HANDLE_VALUE;
    operation(CONSOLE_IO_CURRENT_FONT);
    CHECK(!submit(owner) && !reply.result &&
        reply.error==ERROR_INVALID_HANDLE && !reply.state.count && !reply.bytes);
    operation(CONSOLE_IO_FONT_SIZE);
    CHECK(!submit(owner) && !reply.result &&
        reply.error==ERROR_INVALID_HANDLE && !reply.state.x && !reply.state.y);
    operation(CONSOLE_IO_SCREEN_INFO);
    CHECK(!submit(owner) && !reply.result && reply.error==ERROR_INVALID_HANDLE);
    owner->grid.page=page;
    ntcon_finish(owner);
    CHECK(!frontend_session_destroy(owner));
    puts("PASS: real Console stream/scroll/fill/cursor/mode, errors and payload bounds");
    return 0;
}
