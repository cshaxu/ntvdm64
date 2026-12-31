/* Real production adapter, controlled input queue. No desktop or guest. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "conapi.h"
#include "compat/console/console_endpoint_interface.h"
#include "compat/console/console_file_interface.h"
#include "compat/console/console_win32_interface.h"
#include "compat/console/input_readiness_interface.h"
#include "compat/include/host_context.h"
#include "compat/console/console_mouse_interface.h"
#include "compat/include/mvdm_keyboard_history.h"
typedef BOOL (WINAPI *compat_console_test_xp_register_console_vdm)(DWORD, HANDLE, HANDLE, HANDLE,
    DWORD, LPDWORD, PVOID *, LPWSTR, DWORD, COORD, PVOID *);
_Static_assert(_Generic(&RegisterConsoleVDM, compat_console_test_xp_register_console_vdm: 1, default: 0),
    "XP RegisterConsoleVDM signature");
static INPUT_RECORD compat_console_test_queue[1024];
static DWORD compat_console_test_queued, compat_console_test_position, compat_console_test_reads;
static DWORD compat_console_test_mouse_capacity=256;
static BOOL compat_console_test_batch_read(HANDLE h,PINPUT_RECORD out,DWORD capacity,LPDWORD count)
{
    DWORD take=min(capacity,compat_console_test_queued-compat_console_test_position);
    ++compat_console_test_reads;
    if (h == INVALID_HANDLE_VALUE) { SetLastError(ERROR_BROKEN_PIPE); return FALSE; }
    memcpy(out,compat_console_test_queue+compat_console_test_position,take*sizeof(*out));compat_console_test_position+=take;*count=take;
    return TRUE;
}
#define compat_console_read_input compat_console_test_batch_read
#define compat_console_softpc_mouse_capacity compat_console_test_batch_mouse_capacity
#include "../../../src/compat/console/pc_input.c"
DWORD compat_console_test_batch_mouse_capacity(mvdm_mouse_bridge *state)
{ (void)state;return compat_console_test_mouse_capacity; }
#define COMPAT_CONSOLE_TEST_CHECK(x) do { if(!(x)) { printf("FAIL line=%d error=%lu\n",__LINE__,GetLastError());return 1; } } while(0)
static int compat_console_test_handoff(HANDLE output, BYTE *video)
{
    DWORD count;
    CONSOLE_CURSOR_INFO cursor = {32, TRUE};
    CONSOLE_SCREEN_BUFFER_INFO info;
    CONSOLE_FONT_INFO font;
    SMALL_RECT area = {1, 1, 3, 2};
    CHAR_INFO cells[3] = {0};
    COMPAT_CONSOLE_TEST_CHECK(GetConsoleCP()==437 && GetConsoleOutputCP()==936);
    COMPAT_CONSOLE_TEST_CHECK(GetCurrentConsoleFont(output,FALSE,&font) && font.dwFontSize.X==8 &&
        GetConsoleFontSize(output,font.nFont).Y==16);
    COMPAT_CONSOLE_TEST_CHECK(SetConsoleCursorInfo(output,&cursor));
    cursor = (CONSOLE_CURSOR_INFO){0};
    COMPAT_CONSOLE_TEST_CHECK(GetConsoleCursorInfo(output,&cursor) && cursor.dwSize==32 && cursor.bVisible);
    COMPAT_CONSOLE_TEST_CHECK(SetConsoleWindowInfo(output,TRUE,&area));
    COMPAT_CONSOLE_TEST_CHECK(SetConsoleCursorPosition(output,(COORD){3,2}));
    COMPAT_CONSOLE_TEST_CHECK(SetConsoleScreenBufferSize(output,(COORD){2,1}));
    COMPAT_CONSOLE_TEST_CHECK(!SetConsoleCursorPosition(output,(COORD){2,0}) && GetLastError()==ERROR_INVALID_PARAMETER);
    COMPAT_CONSOLE_TEST_CHECK(GetConsoleScreenBufferInfo(output,&info) && !info.dwCursorPosition.X &&
        !info.dwCursorPosition.Y && info.srWindow.Left==1 && info.srWindow.Right==1 &&
        !info.srWindow.Top && !info.srWindow.Bottom);

    /* The live VGA fill must not alter the inherited row selected by the shrink. */
    COMPAT_CONSOLE_TEST_CHECK(FillConsoleOutputCharacterA(output,'V',3,(COORD){1,0},&count) && count==1);
    COMPAT_CONSOLE_TEST_CHECK(FillConsoleOutputAttribute(output,7,2,(COORD){0,0},&count) && count==2);
    COMPAT_CONSOLE_TEST_CHECK(video[0]=='K' && video[1]==7 && video[4]=='V' && video[5]==7);
    area = (SMALL_RECT){0,0,3,1};
    COMPAT_CONSOLE_TEST_CHECK(ReadConsoleOutputA(output,cells,(COORD){3,1},(COORD){1,0},&area));
    COMPAT_CONSOLE_TEST_CHECK(area.Right==1 && !area.Bottom && !cells[0].Attributes &&
        cells[1].Char.AsciiChar=='H' && cells[1].Attributes==12 && cells[2].Char.AsciiChar=='I');
    return 0;
}
static int compat_console_test_channel(compat_console_ntcon_worker_client *channel,HANDLE event)
{
    INPUT_RECORD record={.EventType=MOUSE_EVENT};
    compat_console_io_reply reply={0};
    COMPAT_CONSOLE_TEST_CHECK(compat_console_ntcon_worker_client_init(channel,event,event,NULL,0)==ERROR_INVALID_PARAMETER);
    COMPAT_CONSOLE_TEST_CHECK(!compat_console_ntcon_worker_client_init(channel,event,event,NULL,1));
    COMPAT_CONSOLE_TEST_CHECK(compat_console_ntcon_worker_prepend_keys(channel,&record,1,&reply)==ERROR_INVALID_DATA);
    record.EventType=KEY_EVENT;
    COMPAT_CONSOLE_TEST_CHECK(compat_console_ntcon_worker_prepend_keys(channel,&record,
        COMPAT_CONSOLE_IO_INPUT_CAPACITY+1,&reply)==ERROR_INVALID_PARAMETER && channel->sequence==0);
    /* Fail before pipe transfer. A later failure must preserve this cause. */
    channel->sequence=MAXDWORD;
    COMPAT_CONSOLE_TEST_CHECK(compat_console_ntcon_worker_prepend_keys(channel,&record,1,&reply)==ERROR_ARITHMETIC_OVERFLOW);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_ntcon_worker_client_fail(channel,ERROR_BROKEN_PIPE)==ERROR_ARITHMETIC_OVERFLOW);
    return 0;
}

static int compat_console_test_devices(compat_host_context *context, HANDLE event, BYTE *video)
{
    compat_console_endpoint ep = {.input_identity=event, .inherited_rows=3,
        .dos={.width=4,.height=3,.count=437,.mode=936,.pointer_y=16}};
    SECURITY_ATTRIBUTES attrs = {sizeof(attrs),NULL,TRUE};
    DWORD flags, mode;
    COMPAT_CONSOLE_TEST_CHECK(MvdmCreateFileA("CON",GENERIC_READ,0,NULL,OPEN_EXISTING,0,NULL)==INVALID_HANDLE_VALUE &&
        GetLastError()==ERROR_INVALID_HANDLE);
    ep.output_identity=CreateEventW(NULL,TRUE,FALSE,NULL);
    COMPAT_CONSOLE_TEST_CHECK(ep.output_identity);
    ep.inherited.cells[160]=(compat_console_io_cell){'H',12};
    ep.inherited.cells[161]=(compat_console_io_cell){'I',13};
    context->console_endpoint=&ep;
    SetLastError(ERROR_SUCCESS);
    COMPAT_CONSOLE_TEST_CHECK(!ConsoleMenuControl(ep.output_identity,1,2) && GetLastError()==ERROR_CALL_NOT_IMPLEMENTED);
    SetLastError(ERROR_SUCCESS);
    COMPAT_CONSOLE_TEST_CHECK(!SetConsoleKeyShortcuts(TRUE,0,NULL,0) && GetLastError()==ERROR_CALL_NOT_IMPLEMENTED);
    compat_console_video_description frame={.bytes=1};
    COMPAT_CONSOLE_TEST_CHECK(compat_console_send_video_copy(&ep,&frame,sizeof(frame))==ERROR_INVALID_DATA);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_send_video_copy(&ep,&frame,sizeof(frame)-1)==ERROR_INVALID_DATA);
    COMPAT_CONSOLE_TEST_CHECK(MvdmCreateFileW(L"con",GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL)==INVALID_HANDLE_VALUE &&
        GetLastError()==ERROR_INVALID_PARAMETER);
    HANDLE input=MvdmCreateFileA("Con",GENERIC_READ|GENERIC_WRITE,0,&attrs,OPEN_EXISTING,0,NULL);
    HANDLE output=MvdmCreateFileW(L"CON",GENERIC_WRITE,0,NULL,OPEN_EXISTING,0,NULL);
    COMPAT_CONSOLE_TEST_CHECK(GetHandleInformation(input,&flags) && (flags&HANDLE_FLAG_INHERIT));
    COMPAT_CONSOLE_TEST_CHECK(GetHandleInformation(output,&flags) && !(flags&HANDLE_FLAG_INHERIT));
    COMPAT_CONSOLE_TEST_CHECK(SetConsoleMode(input,5) && SetConsoleMode(output,3));
    COMPAT_CONSOLE_TEST_CHECK(CloseHandle(input) && CloseHandle(output));
    input=MvdmCreateFileW(L"conin$",GENERIC_WRITE,0,NULL,OPEN_EXISTING,0,NULL);
    output=MvdmCreateFileA("conout$",GENERIC_READ,0,NULL,OPEN_EXISTING,0,NULL);
    COMPAT_CONSOLE_TEST_CHECK(GetConsoleMode(input,&mode) && mode==5 && ep.dos.input==5);
    COMPAT_CONSOLE_TEST_CHECK(GetConsoleMode(output,&mode) && mode==3 && ep.dos.character==3);
    if (compat_console_test_handoff(output,video)) return 1;
    if (compat_console_test_channel(&ep.channel,event)) return 1;
    COMPAT_CONSOLE_TEST_CHECK(!SetConsoleMode(input,9) && GetLastError()==ERROR_ARITHMETIC_OVERFLOW && ep.dos.input==5);
    compat_console_ntcon_worker_client_dispose(&ep.channel);
    COMPAT_CONSOLE_TEST_CHECK(!ep.channel.event && !ep.channel.failure && !ep.channel.sequence);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_ntcon_worker_client_fail(&ep.channel,ERROR_BROKEN_PIPE)==ERROR_BROKEN_PIPE);
    COMPAT_CONSOLE_TEST_CHECK(!SetConsoleMode(input,9) && GetLastError()==ERROR_BROKEN_PIPE && ep.dos.input==5);
    context->console_endpoint=NULL;
    COMPAT_CONSOLE_TEST_CHECK(CloseHandle(input) && CloseHandle(output) && CloseHandle(ep.output_identity));
    return 0;
}
static int compat_console_test_verify_registration(void)
{
    compat_host_context context = {0};
    SMALL_RECT rect = {0, 0, 1, 0};
    COORD extent = {2, 1};
    PVOID state = NULL, buffer = NULL, original;
    DWORD bytes = 99;
    HANDLE error_event;
    BOOL registered;

    COMPAT_CONSOLE_TEST_CHECK(!InvalidateConsoleDIBits(INVALID_HANDLE_VALUE, &rect));
    COMPAT_CONSOLE_TEST_CHECK(GetLastError() == ERROR_INVALID_HANDLE);
    COMPAT_CONSOLE_TEST_CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&context));
    COMPAT_CONSOLE_TEST_CHECK(!RegisterConsoleVDM(CONSOLE_REGISTER_VDM, NULL, NULL, NULL, 0,
        &bytes, &state, NULL, 0, extent, &buffer));
    COMPAT_CONSOLE_TEST_CHECK(GetLastError() == ERROR_INVALID_HANDLE);

    context.state = COMPAT_WORKER_HOST_CONTEXT_ACTIVE;
    error_event = CreateEventW(NULL, TRUE, FALSE, NULL);
    COMPAT_CONSOLE_TEST_CHECK(error_event != NULL);
    compat_console_input_readiness readiness = {.wake = error_event, .error = ERROR_OPERATION_ABORTED};
    InitializeCriticalSection(&readiness.lock);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_input_readiness_ack(NULL) == ERROR_INVALID_PARAMETER);
    COMPAT_CONSOLE_TEST_CHECK(SetEvent(error_event));
    COMPAT_CONSOLE_TEST_CHECK(compat_console_input_readiness_ack(&readiness) == ERROR_OPERATION_ABORTED);
    COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(error_event, 0) == WAIT_OBJECT_0);
    DeleteCriticalSection(&readiness.lock);
    COMPAT_CONSOLE_TEST_CHECK(ResetEvent(error_event));
    registered = RegisterConsoleVDM(CONSOLE_REGISTER_VDM, NULL, NULL, error_event, 0,
        &bytes, &state, NULL, 0, extent, &buffer);
    COMPAT_CONSOLE_TEST_CHECK(registered);
    COMPAT_CONSOLE_TEST_CHECK(bytes == 0 && state == NULL && buffer != NULL);
    original = buffer;
    ((BYTE *)buffer)[0] = 'K';
    COMPAT_CONSOLE_TEST_CHECK(RegisterConsoleVDM(CONSOLE_UNREGISTER_VDM, NULL, NULL, NULL, 0,
        &bytes, &state, NULL, 0, extent, &buffer));
    COMPAT_CONSOLE_TEST_CHECK(RegisterConsoleVDM(CONSOLE_REGISTER_VDM, NULL, NULL, NULL, 0,
        &bytes, &state, NULL, 0, extent, &buffer));
    COMPAT_CONSOLE_TEST_CHECK(buffer == original && ((BYTE *)buffer)[0] == 'K');
    if (compat_console_test_devices(&context,error_event,buffer)) return 1;
    COMPAT_CONSOLE_TEST_CHECK(CloseHandle(error_event));

    COMPAT_CONSOLE_TEST_CHECK(!InvalidateConsoleDIBits(INVALID_HANDLE_VALUE, &rect));
    COMPAT_CONSOLE_TEST_CHECK(GetLastError() == ERROR_CALL_NOT_IMPLEMENTED);
    SetLastError(ERROR_SUCCESS);
    SetLastConsoleEventActive();
    COMPAT_CONSOLE_TEST_CHECK(GetLastError() == ERROR_CALL_NOT_IMPLEMENTED);
    COMPAT_CONSOLE_TEST_CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&context));
    compat_worker_host_context_dispose(&context);
    puts("PASS registration, unregister backing lifetime and invalidation fallback");
    return 0;
}
static void compat_console_test_reset(DWORD count)
{
    ZeroMemory(compat_console_test_queue,sizeof(compat_console_test_queue));compat_console_test_queued=count;compat_console_test_position=compat_console_test_reads=0;
}
static int compat_console_test_rejections(HANDLE input, INPUT_RECORD *out)
{
    DWORD got = 99;
    const DWORD limit = NTVDM_PC_INPUT_RECORDS;
    compat_console_test_reset(1);
    COMPAT_CONSOLE_TEST_CHECK(!ntvdm_console_read_pc_input(input,NULL,limit,&got,CONSOLE_READ_NOWAIT));
    COMPAT_CONSOLE_TEST_CHECK(GetLastError()==ERROR_INVALID_PARAMETER);
    COMPAT_CONSOLE_TEST_CHECK(!ntvdm_console_read_pc_input(input,out,limit,NULL,CONSOLE_READ_NOWAIT));
    COMPAT_CONSOLE_TEST_CHECK(GetLastError()==ERROR_INVALID_PARAMETER);
    COMPAT_CONSOLE_TEST_CHECK(!ntvdm_console_read_pc_input(input,out,limit,&got,0));
    COMPAT_CONSOLE_TEST_CHECK(GetLastError()==ERROR_INVALID_PARAMETER && !compat_console_test_reads);
    COMPAT_CONSOLE_TEST_CHECK(!ntvdm_console_read_pc_input(INVALID_HANDLE_VALUE,out,limit,&got,CONSOLE_READ_NOWAIT));
    COMPAT_CONSOLE_TEST_CHECK(GetLastError()==ERROR_BROKEN_PIPE && !got && compat_console_test_reads==1 &&
        !compat_console_test_position && !nt_keyboard_history.issued);
    return 0;
}
static int compat_console_test_mouse_batches(HANDLE input)
{
    INPUT_RECORD out[NTVDM_PC_INPUT_RECORDS+1];
    DWORD got;
    for (DWORD start=0;start<1000;start+=5) {
        memset(out,0x55,sizeof(out));
        COMPAT_CONSOLE_TEST_CHECK(ntvdm_console_read_pc_input(input,out,NTVDM_PC_INPUT_RECORDS,&got,CONSOLE_READ_NOWAIT));
        COMPAT_CONSOLE_TEST_CHECK(got==5 && !memcmp(out,compat_console_test_queue+start,5*sizeof(*out)));
        COMPAT_CONSOLE_TEST_CHECK(out[NTVDM_PC_INPUT_RECORDS].EventType==0x5555);
    }
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_reads==200 && compat_console_test_position==1000);
    return 0;
}
int main(void)
{
    INPUT_RECORD out[NTVDM_PC_INPUT_RECORDS+1];
    DWORD got,i;
    HANDLE input=(HANDLE)1;
    if (compat_console_test_rejections(input, out)) return 1;
    compat_console_test_reset(5);
    for(i=0;i<5;++i)compat_console_test_queue[i].EventType=MOUSE_EVENT;
    compat_console_test_mouse_capacity=0;
    COMPAT_CONSOLE_TEST_CHECK(ntvdm_console_read_pc_input(input,out,NTVDM_PC_INPUT_RECORDS,&got,CONSOLE_READ_NOWAIT));
    COMPAT_CONSOLE_TEST_CHECK(!got && !compat_console_test_position && !compat_console_test_reads);
    compat_console_test_mouse_capacity=2;
    COMPAT_CONSOLE_TEST_CHECK(ntvdm_console_read_pc_input(input,out,NTVDM_PC_INPUT_RECORDS,&got,CONSOLE_READ_NOWAIT));
    COMPAT_CONSOLE_TEST_CHECK(got==2 && compat_console_test_position==2 && compat_console_test_reads==1);
    compat_console_test_mouse_capacity=256;
    COMPAT_CONSOLE_TEST_CHECK(ntvdm_console_read_pc_input(input,out,NTVDM_PC_INPUT_RECORDS,&got,CONSOLE_READ_NOWAIT));
    COMPAT_CONSOLE_TEST_CHECK(got==3 && compat_console_test_position==5);
    printf("BATCH-PRESSURE full queue consumes nothing; partial capacity and recovery PASS\n");
    compat_console_test_reset(1000);
    for(i=0;i<compat_console_test_queued;++i) {
        compat_console_test_queue[i].EventType=MOUSE_EVENT;
        compat_console_test_queue[i].Event.MouseEvent.dwMousePosition.X=(SHORT)i;
        compat_console_test_queue[i].Event.MouseEvent.dwButtonState=(i%3==1) ? 1 : 0;
        compat_console_test_queue[i].Event.MouseEvent.dwEventFlags=MOUSE_MOVED;
    }
    if (compat_console_test_mouse_batches(input)) return 1;
    printf("BATCH-MOUSE 1000 records / 200 reads; order, buttons, bounds PASS\n");
    COMPAT_CONSOLE_TEST_CHECK(ntvdm_console_read_pc_input(input,out,NTVDM_PC_INPUT_RECORDS,&got,CONSOLE_READ_NOWAIT) && got==0);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_reads==201);
    compat_console_test_reset(1000);
    for(i=0;i<compat_console_test_queued;++i) {
        compat_console_mouse_input mouse={0};
        mouse.width=640;mouse.height=400;
        mouse.action=COMPAT_CONSOLE_MOUSE_MOVE;
        mouse.dx=(int)i-500;mouse.dy=500-(int)i;mouse.buttons=(WORD)(i%4);
        if(!i) {mouse.action=CONSOLE_MOUSE_ENTER;mouse.dx=mouse.dy=mouse.buttons=0;}
        if(i==compat_console_test_queued-1) {ZeroMemory(&mouse,sizeof(mouse));mouse.action=CONSOLE_MOUSE_LEAVE;}
        COMPAT_CONSOLE_TEST_CHECK(compat_console_mouse_input_valid(&mouse));
        compat_console_test_queue[i].EventType=CONSOLE_INPUT_RELATIVE_MOUSE;
        memcpy(&compat_console_test_queue[i].Event,&mouse,sizeof(mouse));
    }
    if (compat_console_test_mouse_batches(input)) return 1;
    printf("BATCH-RELATIVE 1000 records / 200 reads; signed motion, buttons, enter/leave PASS\n");
    compat_console_test_reset(5);
    for(i=0;i<5;++i) {
        compat_console_test_queue[i].EventType=KEY_EVENT;
        compat_console_test_queue[i].Event.KeyEvent.bKeyDown=TRUE;
        compat_console_test_queue[i].Event.KeyEvent.wRepeatCount=1;
        compat_console_test_queue[i].Event.KeyEvent.uChar.UnicodeChar=L'a';
    }
    COMPAT_CONSOLE_TEST_CHECK(!ntvdm_console_read_pc_input(input,out,NTVDM_PC_INPUT_RECORDS-1,&got,CONSOLE_READ_NOWAIT));
    COMPAT_CONSOLE_TEST_CHECK(GetLastError()==ERROR_INVALID_PARAMETER && compat_console_test_position==0);
    COMPAT_CONSOLE_TEST_CHECK(ntvdm_console_read_pc_input(input,out,NTVDM_PC_INPUT_RECORDS,&got,CONSOLE_READ_NOWAIT));
    COMPAT_CONSOLE_TEST_CHECK(got==10 && compat_console_test_position==5 && compat_console_test_reads==1);
    for(i=0;i<got;i+=2) {
        COMPAT_CONSOLE_TEST_CHECK(out[i].Event.KeyEvent.bKeyDown && !out[i+1].Event.KeyEvent.bKeyDown);
        COMPAT_CONSOLE_TEST_CHECK(out[i].Event.KeyEvent.wVirtualScanCode && out[i].Event.KeyEvent.wVirtualScanCode==out[i+1].Event.KeyEvent.wVirtualScanCode);
    }
    compat_console_test_reset(5);
    compat_console_test_queue[0].EventType=MOUSE_EVENT;compat_console_test_queue[0].Event.MouseEvent.dwButtonState=1;
    compat_console_test_queue[1].EventType=KEY_EVENT;compat_console_test_queue[1].Event.KeyEvent.bKeyDown=TRUE;compat_console_test_queue[1].Event.KeyEvent.uChar.UnicodeChar=L'a';
    compat_console_test_queue[2].EventType=FOCUS_EVENT;compat_console_test_queue[2].Event.FocusEvent.bSetFocus=FALSE;
    compat_console_test_queue[3].EventType=MOUSE_EVENT;
    compat_console_test_queue[4].EventType=KEY_EVENT;compat_console_test_queue[4].Event.KeyEvent.wVirtualScanCode=0x1e;compat_console_test_queue[4].Event.KeyEvent.wVirtualKeyCode='A';
    COMPAT_CONSOLE_TEST_CHECK(ntvdm_console_read_pc_input(input,out,NTVDM_PC_INPUT_RECORDS,&got,CONSOLE_READ_NOWAIT));
    COMPAT_CONSOLE_TEST_CHECK(got==6 && out[0].Event.MouseEvent.dwButtonState==1);
    COMPAT_CONSOLE_TEST_CHECK(out[1].Event.KeyEvent.bKeyDown && !out[2].Event.KeyEvent.bKeyDown);
    COMPAT_CONSOLE_TEST_CHECK(out[3].EventType==FOCUS_EVENT && out[4].EventType==MOUSE_EVENT && !out[4].Event.MouseEvent.dwButtonState);
    COMPAT_CONSOLE_TEST_CHECK(out[5].EventType==KEY_EVENT &&
        !memcmp(&out[5].Event.KeyEvent,&compat_console_test_queue[4].Event.KeyEvent,sizeof(KEY_EVENT_RECORD)));
    compat_console_test_reset(5);
    compat_console_test_queue[0].EventType=KEY_EVENT;compat_console_test_queue[0].Event.KeyEvent.bKeyDown=TRUE;
    compat_console_test_queue[0].Event.KeyEvent.wVirtualKeyCode=VK_RETURN;compat_console_test_queue[0].Event.KeyEvent.dwControlKeyState=LEFT_ALT_PRESSED;
    compat_console_test_queue[0].Event.KeyEvent.wVirtualScanCode=0x1c;
    compat_console_test_queue[1]=compat_console_test_queue[0];compat_console_test_queue[1].Event.KeyEvent.bKeyDown=FALSE;compat_console_test_queue[1].Event.KeyEvent.dwControlKeyState=0;
    for(i=2;i<5;++i) {compat_console_test_queue[i].EventType=MOUSE_EVENT;compat_console_test_queue[i].Event.MouseEvent.dwMousePosition.X=(SHORT)i;}
    ZeroMemory(out,sizeof(out));
    COMPAT_CONSOLE_TEST_CHECK(ntvdm_console_read_pc_input(input,out,NTVDM_PC_INPUT_RECORDS,&got,CONSOLE_READ_NOWAIT) && got==5 && compat_console_test_reads==1);
    for(i=0;i<got;++i) COMPAT_CONSOLE_TEST_CHECK(!memcmp(&out[i],&compat_console_test_queue[i],sizeof(out[i])));
    compat_console_test_reset(4);
    for(i=0;i<4;++i) {
        compat_console_test_queue[i].EventType=KEY_EVENT;
        compat_console_test_queue[i].Event.KeyEvent.bKeyDown=(i%2u)==0u;
        compat_console_test_queue[i].Event.KeyEvent.wVirtualKeyCode=VK_RETURN;
        compat_console_test_queue[i].Event.KeyEvent.wVirtualScanCode=0x1c;
        compat_console_test_queue[i].Event.KeyEvent.dwControlKeyState=RIGHT_ALT_PRESSED |
            (i>=2u ? LEFT_CTRL_PRESSED : 0u);
    }
    ZeroMemory(out,sizeof(out));
    COMPAT_CONSOLE_TEST_CHECK(ntvdm_console_read_pc_input(input,out,NTVDM_PC_INPUT_RECORDS,&got,CONSOLE_READ_NOWAIT) && got==4 && compat_console_test_reads==1);
    for(i=0;i<got;++i) COMPAT_CONSOLE_TEST_CHECK(!memcmp(&out[i],&compat_console_test_queue[i],sizeof(out[i])));
    compat_console_test_reset(4);
    for(i=0;i<4;++i) {
        compat_console_test_queue[i].EventType=KEY_EVENT;compat_console_test_queue[i].Event.KeyEvent.wRepeatCount=1;
        compat_console_test_queue[i].Event.KeyEvent.bKeyDown=i<2;
        compat_console_test_queue[i].Event.KeyEvent.wVirtualKeyCode=(i==0 || i==3) ? VK_MENU : VK_RETURN;
        compat_console_test_queue[i].Event.KeyEvent.wVirtualScanCode=(i==0 || i==3) ? 0x38 : 0x1c;
        compat_console_test_queue[i].Event.KeyEvent.dwControlKeyState=i==3 ? 0 : LEFT_ALT_PRESSED;
    }
    COMPAT_CONSOLE_TEST_CHECK(ntvdm_console_read_pc_input(input,out,NTVDM_PC_INPUT_RECORDS,&got,CONSOLE_READ_NOWAIT));
    COMPAT_CONSOLE_TEST_CHECK(got==4 && !memcmp(out,compat_console_test_queue,4*sizeof(*out)));
    /* Character-bearing scanless records must retain text semantics even
     * when Console/RDP supplies an ordinary virtual key instead of VK_PACKET. */
    {
        HKL prior=GetKeyboardLayout(0),us=LoadKeyboardLayoutW(L"00000409",0);
        const WCHAR chars[]=L":;!?_+Aa";
        COMPAT_CONSOLE_TEST_CHECK(us && ActivateKeyboardLayout(us,0));
        memset(&nt_keyboard_history,0,sizeof(nt_keyboard_history));
        compat_console_test_reset(5);
        memset(out,0x55,sizeof(out));
        for(i=0;i<5;++i) {
            compat_console_test_queue[i].EventType=KEY_EVENT;
            compat_console_test_queue[i].Event.KeyEvent=(KEY_EVENT_RECORD){TRUE,3,VK_PACKET,0,L'A',0};
        }
        COMPAT_CONSOLE_TEST_CHECK(ntvdm_console_read_pc_input(input,out,NTVDM_PC_INPUT_RECORDS,&got,CONSOLE_READ_NOWAIT));
        COMPAT_CONSOLE_TEST_CHECK(got==20 && nt_keyboard_history.issued==got && out[got].EventType==0x5555);
        for(i=0;i<got;++i)COMPAT_CONSOLE_TEST_CHECK(out[i].EventType==KEY_EVENT);
        memset(&nt_keyboard_history,0,sizeof(nt_keyboard_history));
        for(i=0;chars[i];++i) {
            SHORT mapping=VkKeyScanExW(chars[i],us);
            DWORD j,character_down=0;
            compat_console_test_reset(1);compat_console_test_queue[0].EventType=KEY_EVENT;
            compat_console_test_queue[0].Event.KeyEvent.bKeyDown=TRUE;
            compat_console_test_queue[0].Event.KeyEvent.wVirtualKeyCode=(WORD)(mapping&255);compat_console_test_queue[0].Event.KeyEvent.wRepeatCount=3;
            compat_console_test_queue[0].Event.KeyEvent.uChar.UnicodeChar=chars[i];
            COMPAT_CONSOLE_TEST_CHECK(ntvdm_console_read_pc_input(input,out,NTVDM_PC_INPUT_RECORDS,&got,CONSOLE_READ_NOWAIT));
            for(j=0;j<got;++j)if(out[j].Event.KeyEvent.bKeyDown &&
                out[j].Event.KeyEvent.wVirtualKeyCode==(WORD)(mapping&255)) {
                COMPAT_CONSOLE_TEST_CHECK(!!(out[j].Event.KeyEvent.dwControlKeyState&SHIFT_PRESSED)==!!(mapping&0x100));
                COMPAT_CONSOLE_TEST_CHECK(out[j].Event.KeyEvent.uChar.UnicodeChar==chars[i]);COMPAT_CONSOLE_TEST_CHECK(out[j].Event.KeyEvent.wRepeatCount==3);
                ++character_down;
            }
            COMPAT_CONSOLE_TEST_CHECK(character_down==1);
            compat_console_test_queue[0].Event.KeyEvent.bKeyDown=FALSE;compat_console_test_position=0;
            COMPAT_CONSOLE_TEST_CHECK(ntvdm_console_read_pc_input(input,out,NTVDM_PC_INPUT_RECORDS,&got,CONSOLE_READ_NOWAIT));
            COMPAT_CONSOLE_TEST_CHECK(got==0);
        }
        const DWORD modifiers[]={LEFT_CTRL_PRESSED,RIGHT_CTRL_PRESSED,LEFT_ALT_PRESSED,RIGHT_ALT_PRESSED};
        for(DWORD m=0;m<ARRAYSIZE(modifiers);++m) {
            DWORD modifier=modifiers[m];
            KEY_EVENT_RECORD key={TRUE,1,'X',0,L'x',modifier};
            COMPAT_CONSOLE_TEST_CHECK(compat_console_nt_rdp_normalize_key(&key,out)==1);
            COMPAT_CONSOLE_TEST_CHECK(out[0].Event.KeyEvent.wVirtualKeyCode=='X' &&
                out[0].Event.KeyEvent.dwControlKeyState==modifier &&
                out[0].Event.KeyEvent.wVirtualScanCode!=0);
        }
        COMPAT_CONSOLE_TEST_CHECK(ActivateKeyboardLayout(prior,0));
    }
    printf("BATCH-SCANLESS-TEXT punctuation/case/modifiers/key-up PASS\n");
    printf("BATCH-KEY expansion/mixed-order/capacity/Alt-Enter PASS\n");
    memset(&nt_keyboard_history,0,sizeof(nt_keyboard_history));compat_console_test_reset(2);
    compat_console_test_queue[0].EventType=KEY_EVENT;compat_console_test_queue[0].Event.KeyEvent.bKeyDown=TRUE;
    compat_console_test_queue[0].Event.KeyEvent.wRepeatCount=1;compat_console_test_queue[0].Event.KeyEvent.wVirtualKeyCode='A';
    compat_console_test_queue[0].Event.KeyEvent.wVirtualScanCode=0x1e;compat_console_test_queue[1]=compat_console_test_queue[0];
    COMPAT_CONSOLE_TEST_CHECK(ntvdm_console_read_pc_input(input,out,NTVDM_PC_INPUT_RECORDS,&got,CONSOLE_READ_NOWAIT));
    COMPAT_CONSOLE_TEST_CHECK(got==2 && nt_keyboard_history.issued==2);
    COMPAT_CONSOLE_TEST_CHECK(mvdm_keyboard_history_begin(&nt_keyboard_history) && nt_keyboard_history.active==1);
    mvdm_keyboard_history_end(&nt_keyboard_history);
    COMPAT_CONSOLE_TEST_CHECK(mvdm_keyboard_history_begin(&nt_keyboard_history) && nt_keyboard_history.active==2);
    mvdm_keyboard_history_end(&nt_keyboard_history);
    compat_console_keyboard_history_select_begin(&nt_keyboard_history);
    compat_console_keyboard_history_select(&nt_keyboard_history,1);compat_console_keyboard_history_select(&nt_keyboard_history,2);
    COMPAT_CONSOLE_TEST_CHECK(mvdm_keyboard_history_age(&nt_keyboard_history,1)==1 &&
        mvdm_keyboard_history_age(&nt_keyboard_history,2)==2);
    compat_console_test_reset(1);compat_console_test_queue[0].EventType=MOUSE_EVENT;
    COMPAT_CONSOLE_TEST_CHECK(ntvdm_console_read_pc_input(input,out,NTVDM_PC_INPUT_RECORDS,&got,CONSOLE_READ_NOWAIT));
    COMPAT_CONSOLE_TEST_CHECK(got==1 && nt_keyboard_history.issued==2);
    printf("BATCH-KEY identical keys remain distinct through normalization and original history PASS\n");
    return compat_console_test_verify_registration();
}
