#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../ntcon-exe/session_fixture.h"
#include "kvm/window/window_interface.h"
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"FAIL line %d error %lu: %s\n",__LINE__,GetLastError(),#x); fflush(stderr);return __LINE__; } } while(0)

static DWORD title(ntcon_exe_frontend_session *s,const char *text)
{
    compat_console_io_request q={.operation=COMPAT_CONSOLE_IO_PUBLISH_TITLE_A,.data=(BYTE *)text,.bytes=(DWORD)strlen(text)+1};
    return ntcon_exe_test_send(s,&q,&(compat_console_io_reply){0});
}
static DWORD modal(ntcon_exe_frontend_session *s,BOOL hold)
{
    compat_console_io_request q={.operation=COMPAT_CONSOLE_IO_WINDOW_MODAL,.state={.mode=hold,.count=1}};
    DWORD error=ntcon_exe_test_send(s,&q,&(compat_console_io_reply){0});
    return error?error:ntcon_exe_test_drain(s);
}
static DWORD graphics(ntcon_exe_frontend_session *s,BOOL enable)
{
    BYTE pixels[8]={0};
    compat_console_video_description d={4,2,4,8,8,{0}};
    DWORD id=s->video.serial+1;
    compat_console_io_request q={.operation=COMPAT_CONSOLE_IO_VIDEO_TEXT,.state.mode=id};
    DWORD error=enable?ntcon_exe_test_publish(s,id,&d,pixels):ntcon_exe_test_send(s,&q,&(compat_console_io_reply){0});
    return error?error:ntcon_exe_test_drain(s);
}
static DWORD enter_window(ntcon_exe_frontend_session *s)
{
    DWORD written;
    INPUT_RECORD key={.EventType=KEY_EVENT,.Event.KeyEvent={TRUE,1,'I',0x17,{0},LEFT_CTRL_PRESSED|LEFT_ALT_PRESSED}};
    if(!WriteConsoleInputW(s->input_handle,&key,1,&written) || written!=1)return ERROR_WRITE_FAULT;
    key.Event.KeyEvent.bKeyDown=FALSE;
    if(!WriteConsoleInputW(s->input_handle,&key,1,&written) || written!=1)return ERROR_WRITE_FAULT;
    for(unsigned i=0;i<300;++i){
        if(s->window)return ntcon_exe_test_drain(s);
        Sleep(10);
    }
    return ERROR_TIMEOUT;
}
static int keyboard(ntcon_exe_frontend_session *s,INPUT_RECORD *records,DWORD count)
{
    DWORD n=0;
    ULONGLONG deadline=GetTickCount64()+3000;
    while(n<count){
        compat_console_io_input data[16];
        compat_console_io_request q={.operation=COMPAT_CONSOLE_IO_READ_INPUT,.state.count=ARRAYSIZE(data)};
        compat_console_io_reply r={.data=(BYTE *)data};
        CHECK(!ntcon_exe_test_send(s,&q,&r));
        for(DWORD j=0;j<r.state.count;++j)if(data[j].type==KEY_EVENT){
            CHECK(n<count);
            records[n]=(INPUT_RECORD){KEY_EVENT};
            memcpy(&records[n++].Event,&data[j].event,sizeof(data[j].event));
        }
        if(n<count){
            ULONGLONG now=GetTickCount64();
            CHECK(now<deadline && WaitForSingleObject(s->input_ready,(DWORD)(deadline-now))==WAIT_OBJECT_0);
        }
    }
    CHECK(n==count);return 0;
}
typedef struct window_find { const char *title; HWND window; } window_find;
static BOOL CALLBACK find_window(HWND window,LPARAM parameter)
{
    window_find *found=(window_find *)parameter;
    DWORD pid;char title[128];
    GetWindowThreadProcessId(window,&pid);
    if(pid==GetCurrentProcessId() && GetWindowTextA(window,title,sizeof(title)) &&
        !strcmp(title,found->title)) { found->window=window;return FALSE; }
    return TRUE;
}
static HWND lookup(const char *title)
{
    window_find found={title,NULL};
    EnumWindows(find_window,(LPARAM)&found);return found.window;
}
static BOOL close_request(HWND window)
{
    DWORD_PTR result;
    return SendMessageTimeoutW(window,WM_CLOSE,0,0,SMTO_ABORTIFHUNG,3000,&result)!=0;
}
static HWND captured_window(HWND window)
{
    GUITHREADINFO info={sizeof(info)};
    DWORD thread=GetWindowThreadProcessId(window,NULL);
    return GetGUIThreadInfo(thread,&info) ? info.hwndCapture : NULL;
}
/* Test-only keyboard state injection on this process's private Window thread.
 * No SendInput, focus switch, production injection option or owner input. */
static HHOOK keyboard_hook;
static BYTE chord_control;
static BYTE chord_alt=1;
static LRESULT CALLBACK set_chord_state(int code,WPARAM wparam,LPARAM lparam)
{
    if(code>=0) {
        const CWPSTRUCT *message=(const CWPSTRUCT *)lparam;
        if(message->message==WM_KEYDOWN || message->message==WM_SYSKEYDOWN ||
            message->message==WM_KEYUP || message->message==WM_SYSKEYUP) {
            BYTE state[256]={0};
            if(chord_alt)state[VK_MENU]=0x80;
            if(chord_control)state[VK_CONTROL]=0x80;
            SetKeyboardState(state);
        }
    }
    return CallNextHookEx(keyboard_hook,code,wparam,lparam);
}
static BOOL chord_request(HWND window,UINT key)
{
    DWORD_PTR result;DWORD thread=GetWindowThreadProcessId(window,NULL);
    BOOL sent;
    chord_control=key!=VK_RETURN;
    chord_alt=1;
    keyboard_hook=SetWindowsHookExW(WH_CALLWNDPROC,set_chord_state,NULL,thread);
    if(!keyboard_hook)return FALSE;
    sent=chord_control || SendMessageTimeoutW(window,WM_SYSKEYDOWN,VK_MENU,
        1|(0x38L<<16)|(1L<<29),SMTO_ABORTIFHUNG,3000,&result)!=0;
    if(sent)sent=SendMessageTimeoutW(window,WM_SYSKEYDOWN,key,
        1|((LPARAM)(MapVirtualKeyW(key,MAPVK_VK_TO_VSC))<<16)|(1L<<29),SMTO_ABORTIFHUNG,3000,&result)!=0;
    if(sent)sent=SendMessageTimeoutW(window,WM_SYSKEYUP,key,
        1|((LPARAM)(MapVirtualKeyW(key,MAPVK_VK_TO_VSC))<<16)|(1L<<29)|(1L<<30)|(1L<<31),
        SMTO_ABORTIFHUNG,3000,&result)!=0;
    if(sent && key==VK_RETURN)sent=SendMessageTimeoutW(window,WM_SYSKEYUP,VK_MENU,
        1|(0x38L<<16)|(1L<<29)|(1L<<30)|(1L<<31),SMTO_ABORTIFHUNG,3000,&result)!=0;
    if(!UnhookWindowsHookEx(keyboard_hook))sent=FALSE;
    keyboard_hook=NULL;return sent;
}
static BOOL text_key(HWND window,WPARAM key,unsigned scan)
{
    DWORD_PTR result;BOOL sent;DWORD thread=GetWindowThreadProcessId(window,NULL);
    chord_control=chord_alt=0;
    keyboard_hook=SetWindowsHookExW(WH_CALLWNDPROC,set_chord_state,NULL,thread);
    if(!keyboard_hook)return FALSE;
    sent=SendMessageTimeoutW(window,WM_KEYDOWN,key,1|((LPARAM)scan<<16),SMTO_ABORTIFHUNG,3000,&result)!=0;
    if(sent)sent=SendMessageTimeoutW(window,WM_KEYUP,key,
        (LPARAM)(1u|(scan<<16)|(1u<<30)|(1u<<31)),SMTO_ABORTIFHUNG,3000,&result)!=0;
    if(!UnhookWindowsHookEx(keyboard_hook))sent=FALSE;
    keyboard_hook=NULL;return sent;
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
    if(!desktop) {
        DWORD error=GetLastError();
        fprintf(stderr,"CreateDesktop failed error=%lu\n",error);
        return (int)error;
    }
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
    fprintf(stderr,"private Window controller test exit=%lu\n",code);
    return (int)code;
}

static int peer(HANDLE stop)
{
    ntcon_exe_frontend_session *s=NULL;
    CHECK(!ntcon_exe_frontend_session_create(&s) && !ntcon_exe_test_attach(s));
    CHECK(!title(s,"Frontend controller B") && !enter_window(s));
    CHECK(WaitForSingleObject(stop,60000)==WAIT_OBJECT_0);
    ntcon_exe_finish(s);
    CHECK(!ntcon_exe_frontend_session_destroy(s));
    return 0;
}
static int fifo_test(void)
{
    /* Window events belong to a live session now. Exercise producer growth
       without a consumer, preserving every accepted key beyond the old cap. */
    ntcon_exe_frontend_session s={0};
    kvm_types_input_event e={.type=KVM_TYPES_EVENT_KEY,.origin={77,KVM_TYPES_INPUT_WINDOW}};
    s.wake=CreateEventW(NULL,FALSE,FALSE,NULL);CHECK(s.wake);
    for(unsigned i=0;i<1025;++i){
        e.data.key.scan_code=(lib_u16)i;
        CHECK(ntcon_exe_receive(&s,&e));
    }
    e.origin.identity=78;
    CHECK(ntcon_exe_receive(&s,&e) && s.used==1025);
    for(unsigned i=0;i<s.used;++i){
        CHECK(s.queue[i].event.origin.identity==77 && s.queue[i].event.data.key.scan_code==i);
        CHECK(s.queue[i].event.origin.source==KVM_TYPES_INPUT_WINDOW && s.queue[i].layout==GetKeyboardLayout(0));
    }
    free(s.queue);CloseHandle(s.wake);return 0;
}
int main(int argc,char **argv)
{
    char desktop[96];DWORD size;
    if(!GetUserObjectInformationA(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,
        desktop,sizeof(desktop),&size) || strncmp(desktop,"NTVDMConsoleTest-",17))
        return run_on_private_desktop();
    if(argc==2)return peer((HANDLE)(uintptr_t)_strtoui64(argv[1],NULL,10));
    CHECK(argc==1 && !fifo_test());
    ntcon_exe_frontend_session *a=NULL;
    CHECK(!ntcon_exe_frontend_session_create(&a) && !ntcon_exe_test_attach(a));
    CHECK(!a->window && !title(a,"Frontend controller A"));
    /* A hotkey between readers has no attached mouse to synthesize ENTER. */
    ntcon_exe_finish(a);
    CHECK(!modal(a,TRUE) && !enter_window(a));
    CHECK(WaitForSingleObject(a->input_ready,0)==WAIT_OBJECT_0);
    compat_console_io_input event;
    compat_console_io_reply route={.data=(BYTE *)&event};
    compat_console_io_request read={.operation=COMPAT_CONSOLE_IO_READ_INPUT,.state.count=1};
    CHECK(!ntcon_exe_test_send(a,&read,&route) && route.state.input && !route.state.count);
    CHECK(WaitForSingleObject(a->input_ready,0)==WAIT_TIMEOUT);
    CHECK(!ntcon_exe_test_attach(a));
    HWND wa=lookup("Frontend controller A");
    CHECK(wa && IsWindowVisible(wa));
    {
        char actual[KVM_WINDOW_TITLE_CAPACITY];
        char too_long[KVM_WINDOW_TITLE_CAPACITY+1];
        unsigned attempt;
        CHECK(!title(a,"Console title changed"));
        for(attempt=0;attempt<100;++attempt) {
            GetWindowTextA(wa,actual,sizeof(actual));
            if(!strcmp(actual,"Console title changed"))break;
            Sleep(10);
        }
        CHECK(attempt<100 && IsWindow(wa));
        CHECK(!title(a,"") && !title(a,"Frontend controller A"));
        for(attempt=0;attempt<100;++attempt) {
            GetWindowTextA(wa,actual,sizeof(actual));
            if(!strcmp(actual,"Frontend controller A"))break;
            Sleep(10);
        }
        CHECK(attempt<100 && IsWindow(wa));
        memset(too_long,'x',sizeof(too_long));too_long[sizeof(too_long)-1]=0;
        CHECK(title(a,too_long)==ERROR_INVALID_DATA);
        puts("PASS live Window caption update, empty title, capacity guard and unchanged HWND");
    }
    {
        DWORD_PTR result;unsigned attempt;
        chord_control=chord_alt=0;
        CHECK(SendMessageTimeoutW(wa,WM_LBUTTONDOWN,MK_LBUTTON,
            MAKELPARAM(16,16),SMTO_ABORTIFHUNG,3000,&result));
        CHECK(captured_window(wa)!=wa); /* inherited hold */
        CHECK(!modal(a,FALSE));
        CHECK(SendMessageTimeoutW(wa,WM_LBUTTONDOWN,MK_LBUTTON,
            MAKELPARAM(16,16),SMTO_ABORTIFHUNG,3000,&result));
        CHECK(captured_window(wa)==wa);
        CHECK(!ntcon_exe_test_drain(a));
        CHECK(captured_window(wa)==wa);
        CHECK(!modal(a,TRUE));
        CHECK(captured_window(wa)!=wa);
        CHECK(!modal(a,TRUE));
        CHECK(!modal(a,FALSE));
        CHECK(SendMessageTimeoutW(wa,WM_LBUTTONDOWN,MK_LBUTTON,
            MAKELPARAM(16,16),SMTO_ABORTIFHUNG,3000,&result));
        CHECK(captured_window(wa)!=wa);
        CHECK(!modal(a,FALSE));
        CHECK(SendMessageTimeoutW(wa,WM_LBUTTONDOWN,MK_LBUTTON,
            MAKELPARAM(16,16),SMTO_ABORTIFHUNG,3000,&result));
        CHECK(captured_window(wa)==wa);
        puts("PASS inherited and nested holds, frame ACK preserves capture and freeze");
        chord_control=chord_alt=1;
        keyboard_hook=SetWindowsHookExW(WH_CALLWNDPROC,set_chord_state,NULL,
            GetWindowThreadProcessId(wa,NULL));
        CHECK(keyboard_hook);
        CHECK(SendMessageTimeoutW(wa,WM_SYSKEYDOWN,'M',
            1|(0x32L<<16)|(1L<<29),SMTO_ABORTIFHUNG,3000,&result));
        CHECK(UnhookWindowsHookEx(keyboard_hook));keyboard_hook=NULL;
        for(attempt=0;attempt<100 && captured_window(wa)==wa;++attempt)Sleep(10);
        CHECK(captured_window(wa)!=wa && IsWindowVisible(wa) &&
            a->window);
        puts("PASS Ctrl+Alt+M releases Window pointer without changing display or closing Window");
    }

    INPUT_RECORD records[8];
    DWORD_PTR result;
    CHECK(SendMessageTimeoutW(wa,WM_KEYDOWN,'A',1|(0x1eL<<16),SMTO_ABORTIFHUNG,3000,&result));
    CHECK(!keyboard(a,records,1));
    LONG64 identity=a->source[1];
    CHECK(SendMessageTimeoutW(wa,WM_KILLFOCUS,0,0,SMTO_ABORTIFHUNG,3000,&result));
    CHECK(SendMessageTimeoutW(wa,WM_ACTIVATEAPP,FALSE,0,SMTO_ABORTIFHUNG,3000,&result));
    CHECK(!keyboard(a,records+1,1));
    CHECK(records[0].Event.KeyEvent.bKeyDown && !records[1].Event.KeyEvent.bKeyDown &&
        records[0].Event.KeyEvent.wVirtualScanCode==0x1e && records[1].Event.KeyEvent.wVirtualScanCode==0x1e);
    CHECK(identity && a->source[1]==identity && IsWindow(wa));
    CHECK(text_key(wa,'A',0x1e) && text_key(wa,'B',0x30) && text_key(wa,VK_RETURN,0x1c));
    CHECK(!keyboard(a,records,6));

    /* A real second session owns a different Console and Window. */
    SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};
    HANDLE stop=CreateEventW(&sa,TRUE,FALSE,NULL);
    char image[MAX_PATH],cmd[MAX_PATH+32];
    CHECK(stop && GetModuleFileNameA(NULL,image,sizeof(image)));
    sprintf_s(cmd,sizeof(cmd),"\"%s\" %llu",image,(unsigned long long)(uintptr_t)stop);
    STARTUPINFOA si={sizeof(si)};PROCESS_INFORMATION pi;
    si.lpDesktop=desktop;
    si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;
    CHECK(CreateProcessA(NULL,cmd,NULL,NULL,TRUE,CREATE_NEW_CONSOLE,NULL,NULL,&si,&pi));
    HWND wb=NULL;
    DWORD pid;
    for(unsigned i=0;i<500;i++){
        wb=FindWindowA(NULL,"Frontend controller B");
        if(wb && IsWindowVisible(wb) && GetWindowThreadProcessId(wb,&pid) && pid==pi.dwProcessId)break;
        if(WaitForSingleObject(pi.hProcess,10)!=WAIT_TIMEOUT)break;
    }
    CHECK(wb && IsWindowVisible(wb) && GetWindowThreadProcessId(wb,&pid) && pid==pi.dwProcessId);
    CHECK(!a->broker && !kvm_session_console(a->kvm));
    CHECK(close_request(wa));
    for(unsigned i=0;i<300 && IsWindow(wa);i++)Sleep(10);
    CHECK(!ntcon_exe_test_drain(a) && !IsWindow(wa) && !a->window && !a->source[1]);
    CHECK(*kvm_session_get_selection(a->kvm)==KVM_TYPES_SESSION_CONSOLE);
    CHECK(a->broker && kvm_session_console(a->kvm));
    INPUT_RECORD pair[2]={{KEY_EVENT,.Event.KeyEvent={TRUE,1,'Y',0x15,{L'y'},0}}};
    pair[1]=pair[0];pair[1].Event.KeyEvent.bKeyDown=FALSE;
    DWORD sent;
    CHECK(WriteConsoleInputW(a->input_handle,pair,2,&sent) && sent==2);
    CHECK(!keyboard(a,pair,2));
    for(unsigned i=0;i<2;i++){
        CHECK(pair[i].Event.KeyEvent.wVirtualKeyCode=='Y' && !!pair[i].Event.KeyEvent.bKeyDown==!i);
        CHECK(!(pair[i].Event.KeyEvent.dwControlKeyState & (LEFT_CTRL_PRESSED|LEFT_ALT_PRESSED)));
    }
    CHECK(!graphics(a,FALSE) && !a->window && !lookup("Frontend controller A"));
    CHECK(IsWindowVisible(wb));
    CHECK(!enter_window(a));wa=lookup("Frontend controller A");CHECK(wa);
    CHECK(chord_request(wa,VK_RETURN));
    INPUT_RECORD chord[4];
    CHECK(!keyboard(a,chord,4));
    for(unsigned i=0;i<4;i++){
        CHECK(chord[i].Event.KeyEvent.wVirtualScanCode==((i==0 || i==3)?0x38:0x1c));
        CHECK(!!chord[i].Event.KeyEvent.bKeyDown==(i<2));
    }
    MONITORINFO monitor={sizeof(monitor)};
    RECT bounds,original;
    CHECK(GetMonitorInfoW(MonitorFromWindow(wa,MONITOR_DEFAULTTONEAREST),&monitor));
    CHECK(GetWindowRect(wa,&original));
    for(int enter=1;enter>=0;--enter){
        CHECK(chord_request(wa,'F'));
        for(unsigned i=0;i<300;i++){
            CHECK(GetWindowRect(wa,&bounds));
            if(EqualRect(&bounds,enter?&monitor.rcMonitor:&original))break;
            Sleep(10);
        }
        CHECK(EqualRect(&bounds,enter?&monitor.rcMonitor:&original));
        CHECK(!!(GetWindowLongW(wa,GWL_STYLE)&WS_POPUP)==enter);
    }
    CHECK(chord_request(wa,'I'));
    for(unsigned i=0;i<300 && IsWindow(wa);i++)Sleep(10);
    CHECK(!ntcon_exe_test_drain(a) && !IsWindow(wa) && !a->window);
    CHECK(!graphics(a,TRUE));
    wa=lookup("Frontend controller A");CHECK(wa && a->frame && a->frame->graphics);
    CHECK(close_request(wa) && !ntcon_exe_test_drain(a) && IsWindowVisible(wa));
    CHECK(*kvm_session_get_selection(a->kvm)==KVM_TYPES_SESSION_CONSOLE);
    CHECK(!graphics(a,FALSE) && !a->window && !IsWindow(wa));
    CHECK(!enter_window(a));
    wa=lookup("Frontend controller A");CHECK(wa);
    identity=a->source[1];
    CHECK(!graphics(a,TRUE) && !graphics(a,FALSE));
    CHECK(wa==lookup("Frontend controller A") && a->source[1]==identity);
    {
        char ansi[KVM_WINDOW_TITLE_CAPACITY];WCHAR expected[KVM_WINDOW_TITLE_CAPACITY],actual[KVM_WINDOW_TITLE_CAPACITY];
        unsigned attempt;DWORD error;
        CHECK(WideCharToMultiByte(CP_ACP,0,L"caf\x00e9",-1,ansi,sizeof(ansi),NULL,NULL));
        CHECK(MultiByteToWideChar(CP_ACP,0,ansi,-1,expected,ARRAYSIZE(expected)));
        wa=lookup("Frontend controller A");CHECK(wa);
        error=title(a,ansi);
        if(error)fprintf(stderr,"ACP title rejected: codepage=%u error=%lu\n",GetACP(),error);
        CHECK(!error);
        for(attempt=0;attempt<100;++attempt){
            GetWindowTextW(wa,actual,ARRAYSIZE(actual));
            if(!wcscmp(actual,expected))break;
            Sleep(10);
        }
        CHECK(attempt<100);
        puts("PASS native ACP title preserved through UTF-8 library boundary");
        {
            /* Independent UTF-16 oracle: shorten whole characters until their
             * UTF-8 representation fits. Include exact ASCII and 2/3-byte cuts. */
            const WCHAR glyphs[]={L'A',L'\x00e9',L'\x20ac'};
            char source[128];WCHAR wide[128];unsigned scenario;
            unsigned length=127,i;int bytes,utf8_bytes;
            for(scenario=0;scenario<ARRAYSIZE(glyphs);++scenario) {
                length=127;
                for(i=0;i<length;++i)wide[i]=glyphs[scenario];
                wide[length]=0;
                while((bytes=WideCharToMultiByte(CP_ACP,0,wide,-1,NULL,0,NULL,NULL))>(int)sizeof(source))
                    wide[--length]=0;
                CHECK(bytes>0 && WideCharToMultiByte(CP_ACP,0,wide,-1,source,sizeof(source),NULL,NULL));
                CHECK(MultiByteToWideChar(CP_ACP,0,source,-1,expected,ARRAYSIZE(expected)));
                utf8_bytes=WideCharToMultiByte(CP_UTF8,0,expected,-1,NULL,0,NULL,NULL);
                CHECK(utf8_bytes>0);
                error=title(a,source);
                while(utf8_bytes>(int)KVM_WINDOW_TITLE_CAPACITY) {
                    expected[wcslen(expected)-1]=0;
                    utf8_bytes=WideCharToMultiByte(CP_UTF8,0,expected,-1,NULL,0,NULL,NULL);
                    CHECK(utf8_bytes>0);
                }
                CHECK(!error);
                for(attempt=0;attempt<100;++attempt) {
                    GetWindowTextW(wa,actual,ARRAYSIZE(actual));
                    if(!wcscmp(actual,expected))break;
                    Sleep(10);
                }
                CHECK(attempt<100);
                CHECK(WideCharToMultiByte(CP_ACP,0,wide,-1,ansi,sizeof(ansi),NULL,NULL));
                CHECK(!strcmp(source,ansi)); /* Source remains caller-owned. */
            }
        }
    }

    CHECK(SetEvent(stop) && WaitForSingleObject(pi.hProcess,10000)==WAIT_OBJECT_0);
    DWORD exit_code;
    CHECK(GetExitCodeProcess(pi.hProcess,&exit_code) && !exit_code && !IsWindow(wb));
    CloseHandle(pi.hThread);CloseHandle(pi.hProcess);CloseHandle(stop);
    ntcon_exe_finish(a);CHECK(!ntcon_exe_frontend_session_destroy(a) && !IsWindow(wa));
    HANDLE in=GetStdHandle(STD_INPUT_HANDLE);DWORD count;WCHAR line[16];
    CHECK(SetConsoleMode(in,ENABLE_LINE_INPUT|ENABLE_PROCESSED_INPUT));
    CHECK(FlushConsoleInputBuffer(in) && WriteConsoleInputW(in,records,6,&count) && count==6);
    CHECK(ReadConsoleW(in,line,16,&count,NULL));
    CHECK(count==4 && !memcmp(line,L"ab\r\n",4*sizeof(WCHAR)));
    puts("PASS actual KVM Window keys, loss, cooked text, title, captures, CAF, CAI, graphics and independent sessions");
    return 0;
}
