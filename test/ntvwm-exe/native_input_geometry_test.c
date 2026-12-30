/* Extracted production input function; fake boundaries force a changing output
 * snapshot. This is not a real Console/lifecycle acceptance replacement. */
#include <windows.h>
#include <stdio.h>
#include <limits.h>
#include <string.h>
#include "compat/console/console_services_interface.h"
#include "ntvwm-exe/console_state.h"
#include "ntvwm-exe/native_text.h"
typedef struct ntvwm_exe_presentation {
    struct {DWORD failure;} channel;
    CRITICAL_SECTION lock;
    ntvwm_exe_mouse mouse;
    int handoff_rows;
    compat_console_text_style handoff_font;
} ntvwm_exe_presentation;
static compat_console_io_input ntvwm_exe_test_events[3];
static unsigned ntvwm_exe_test_captures,ntvwm_exe_test_viewport_reads,ntvwm_exe_test_opens,ntvwm_exe_test_closes,ntvwm_exe_test_writes,ntvwm_exe_test_failed;
static DWORD ntvwm_exe_test_read_error,ntvwm_exe_test_write_error;
#define NTVWM_EXE_TEST_CHECK(x) do {if(!(x)){++ntvwm_exe_test_failed;printf("FAIL %d: %s\n",__LINE__,#x);}}while(0)
static DWORD ntvwm_exe_presentation_exchange(ntvwm_exe_presentation *client,compat_console_io_request *request,compat_console_io_reply *reply)
{
    (void)client;NTVWM_EXE_TEST_CHECK(request->operation==COMPAT_CONSOLE_IO_READ_INPUT);
    memset(reply,0,sizeof(*reply));reply->state.count=3;
    reply->bytes=sizeof(ntvwm_exe_test_events);reply->data=(BYTE *)ntvwm_exe_test_events;return 0;
}
DWORD ntvwm_exe_capture_begin(ntvwm_exe_capture *capture)
{(void)capture;++ntvwm_exe_test_captures;return ERROR_RETRY;}
void ntvwm_exe_capture_end(ntvwm_exe_capture *capture){(void)capture;}
static HANDLE ntvwm_exe_test_fake_open(LPCWSTR path,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES security,DWORD creation,DWORD flags,HANDLE template_file)
{
    (void)access;(void)share;(void)security;(void)creation;(void)flags;(void)template_file;
    NTVWM_EXE_TEST_CHECK(!wcscmp(path,L"CONOUT$"));++ntvwm_exe_test_opens;return (HANDLE)17;
}
static BOOL ntvwm_exe_test_fake_info(HANDLE output,PCONSOLE_SCREEN_BUFFER_INFO info)
{
    NTVWM_EXE_TEST_CHECK(output==(HANDLE)17);++ntvwm_exe_test_viewport_reads;
    if(ntvwm_exe_test_read_error){SetLastError(ntvwm_exe_test_read_error);return FALSE;}
    memset(info,0,sizeof(*info));info->srWindow=(SMALL_RECT){0,(SHORT)ntvwm_exe_test_viewport_reads,79,(SHORT)(ntvwm_exe_test_viewport_reads+24)};return TRUE;
}
static BOOL ntvwm_exe_test_fake_close(HANDLE output){NTVWM_EXE_TEST_CHECK(output==(HANDLE)17);++ntvwm_exe_test_closes;return TRUE;}
DWORD ntvwm_exe_mouse_geometry(ntvwm_exe_mouse *mouse,SMALL_RECT view,DWORD height)
{mouse->viewport=view;mouse->font_height=height;mouse->ready=TRUE;return 0;}
DWORD ntvwm_exe_mouse_input(ntvwm_exe_mouse *mouse,const compat_console_frame_mouse_input *frame,INPUT_RECORD records[2],DWORD *count)
{(void)mouse;(void)frame;memset(records,0,sizeof(*records));records[0].EventType=MOUSE_EVENT;*count=1;return 0;}
DWORD ntvwm_exe_input_write(HANDLE input,const INPUT_RECORD *records,DWORD count,DWORD *accepted)
{
    NTVWM_EXE_TEST_CHECK(input==(HANDLE)19);NTVWM_EXE_TEST_CHECK(count==3);++ntvwm_exe_test_writes;
    NTVWM_EXE_TEST_CHECK(records[0].EventType==KEY_EVENT && records[0].Event.KeyEvent.uChar.UnicodeChar=='a');
    *accepted=ntvwm_exe_test_write_error ? 1 : count;return ntvwm_exe_test_write_error;
}
#define CreateFileW ntvwm_exe_test_fake_open
#define GetConsoleScreenBufferInfo ntvwm_exe_test_fake_info
#define CloseHandle ntvwm_exe_test_fake_close
#include "native_input_geometry.inc"
static void ntvwm_exe_test_decode_input(void)
{
    compat_console_io_input wire={0},saved;INPUT_RECORD record;
    compat_console_frame_mouse_input frame;
    wire.type=COMPAT_CONSOLE_INPUT_FRAME_MOUSE;wire.event.frame.action=COMPAT_CONSOLE_MOUSE_MOVE;
    wire.event.frame.width=640;wire.event.frame.height=400;wire.event.frame.control=SHIFT_PRESSED|LEFT_ALT_PRESSED;
    wire.event.frame.dx=INT_MIN;wire.event.frame.dy=INT_MAX;wire.event.frame.buttons=3;saved=wire;
    NTVWM_EXE_TEST_CHECK(compat_console_ntcon_worker_decode_input(&wire,&record));
    memcpy(&frame,&record.Event,sizeof(frame));
    NTVWM_EXE_TEST_CHECK(record.EventType==COMPAT_CONSOLE_INPUT_FRAME_MOUSE && frame.dx==INT_MIN &&
        frame.dy==INT_MAX && frame.width==640 && frame.height==400 &&
        frame.buttons==3 && frame.control==wire.event.frame.control);
    wire.event.frame.height=0;NTVWM_EXE_TEST_CHECK(!compat_console_ntcon_worker_decode_input(&wire,&record));
    wire=saved;wire.event.frame.control=0x200;NTVWM_EXE_TEST_CHECK(!compat_console_ntcon_worker_decode_input(&wire,&record));
    wire=saved;wire.event.frame.width=0;NTVWM_EXE_TEST_CHECK(!compat_console_ntcon_worker_decode_input(&wire,&record));
    wire=saved;wire.reserved=1;NTVWM_EXE_TEST_CHECK(!compat_console_ntcon_worker_decode_input(&wire,&record));
    wire=saved;wire.event.frame.action=CONSOLE_MOUSE_ENTER;NTVWM_EXE_TEST_CHECK(!compat_console_ntcon_worker_decode_input(&wire,&record));
    wire.event.frame.dx=wire.event.frame.dy=wire.event.frame.buttons=0;NTVWM_EXE_TEST_CHECK(compat_console_ntcon_worker_decode_input(&wire,&record));
    wire.event.frame.action=CONSOLE_MOUSE_LEAVE;NTVWM_EXE_TEST_CHECK(!compat_console_ntcon_worker_decode_input(&wire,&record));
    wire.event.frame.width=wire.event.frame.height=0;NTVWM_EXE_TEST_CHECK(compat_console_ntcon_worker_decode_input(&wire,&record));
    wire.type=0x8002;NTVWM_EXE_TEST_CHECK(!compat_console_ntcon_worker_decode_input(&wire,&record));
    wire=(compat_console_io_input){.type=KEY_EVENT,.event.key={1,USHRT_MAX,USHRT_MAX,USHRT_MAX,USHRT_MAX,MAXDWORD}};
    NTVWM_EXE_TEST_CHECK(compat_console_ntcon_worker_decode_input(&wire,&record) && record.Event.KeyEvent.wRepeatCount==USHRT_MAX &&
        record.Event.KeyEvent.wVirtualKeyCode==USHRT_MAX && record.Event.KeyEvent.wVirtualScanCode==USHRT_MAX &&
        record.Event.KeyEvent.uChar.UnicodeChar==USHRT_MAX && record.Event.KeyEvent.dwControlKeyState==MAXDWORD);
    wire.event.key.key_down=2;NTVWM_EXE_TEST_CHECK(!compat_console_ntcon_worker_decode_input(&wire,&record));
    wire=(compat_console_io_input){.type=MOUSE_EVENT,.event.mouse={SHRT_MIN,SHRT_MAX,3,RIGHT_CTRL_PRESSED,MOUSE_MOVED}};
    NTVWM_EXE_TEST_CHECK(compat_console_ntcon_worker_decode_input(&wire,&record) && record.Event.MouseEvent.dwMousePosition.X==SHRT_MIN &&
        record.Event.MouseEvent.dwMousePosition.Y==SHRT_MAX && record.Event.MouseEvent.dwButtonState==3 &&
        record.Event.MouseEvent.dwControlKeyState==RIGHT_CTRL_PRESSED && record.Event.MouseEvent.dwEventFlags==MOUSE_MOVED);
}

int main(void)
{
    ntvwm_exe_presentation client={0};DWORD accepted,error;unsigned i;
    ntvwm_exe_test_decode_input();
    InitializeCriticalSection(&client.lock);
    for(i=0;i<3;++i){ntvwm_exe_test_events[i].type=KEY_EVENT;ntvwm_exe_test_events[i].event.key.character=(WORD)('a'+i);}
    error=ntvwm_exe_presentation_input(&client,(HANDLE)19,&accepted);
    NTVWM_EXE_TEST_CHECK(!error && accepted==3 && ntvwm_exe_test_writes==1);
    NTVWM_EXE_TEST_CHECK(!ntvwm_exe_test_captures && !ntvwm_exe_test_viewport_reads && !ntvwm_exe_test_opens && !ntvwm_exe_test_closes && !client.channel.failure);
    ntvwm_exe_test_events[1].type=MOUSE_EVENT;
    client.handoff_rows=50;client.handoff_font.font_height=8;
    ntvwm_exe_test_events[2]=(compat_console_io_input){.type=COMPAT_CONSOLE_INPUT_FRAME_MOUSE,.event.frame={.width=80,.height=25,.action=CONSOLE_MOUSE_ENTER}};
    error=ntvwm_exe_presentation_input(&client,(HANDLE)19,&accepted);
    NTVWM_EXE_TEST_CHECK(!error && accepted==3 && ntvwm_exe_test_writes==2);
    NTVWM_EXE_TEST_CHECK(client.mouse.font_height==16);
    NTVWM_EXE_TEST_CHECK(!ntvwm_exe_test_captures && ntvwm_exe_test_viewport_reads==1 && ntvwm_exe_test_opens==1 && ntvwm_exe_test_closes==1);
    ntvwm_exe_test_read_error=ERROR_INVALID_HANDLE;
    NTVWM_EXE_TEST_CHECK(ntvwm_exe_presentation_input(&client,(HANDLE)19,&accepted)==ntvwm_exe_test_read_error && !accepted);
    NTVWM_EXE_TEST_CHECK(client.channel.failure==ntvwm_exe_test_read_error && ntvwm_exe_test_writes==2 && ntvwm_exe_test_closes==2);
    ntvwm_exe_test_read_error=0;client.channel.failure=0;ntvwm_exe_test_write_error=ERROR_WRITE_FAULT;
    NTVWM_EXE_TEST_CHECK(ntvwm_exe_presentation_input(&client,(HANDLE)19,&accepted)==ntvwm_exe_test_write_error && accepted==1);
    NTVWM_EXE_TEST_CHECK(client.channel.failure==ntvwm_exe_test_write_error && ntvwm_exe_test_writes==3 && !ntvwm_exe_test_captures);
    DeleteCriticalSection(&client.lock);
    printf("native input geometry failures=%u captures=%u viewport-reads=%u\n",ntvwm_exe_test_failed,ntvwm_exe_test_captures,ntvwm_exe_test_viewport_reads);
    return ntvwm_exe_test_failed ? 1 : 0;
}
