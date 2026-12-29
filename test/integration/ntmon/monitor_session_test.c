/* Observe the mixed WOW recovery session from a separate hidden Console. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <io.h>
#define REQUIRE(x) do{if(!(x)){fprintf(stderr,"FAIL line=%u error=%lu\n",(unsigned)__LINE__,GetLastError());result=1;goto done;}}while(0)
static BOOL key(HANDLE input,WORD code)
{
    INPUT_RECORD pair[2]={0};DWORD written;
    pair[0].EventType=KEY_EVENT;
    KEY_EVENT_RECORD *event=&pair[0].Event.KeyEvent;
    event->bKeyDown=TRUE;event->wRepeatCount=1;event->wVirtualKeyCode=code;
    event->wVirtualScanCode=(WORD)MapVirtualKeyW(code,MAPVK_VK_TO_VSC);
    if(code==VK_ESCAPE)event->uChar.UnicodeChar=27;
    pair[1]=pair[0];pair[1].Event.KeyEvent.bKeyDown=FALSE;
    return WriteConsoleInputW(input,pair,2,&written) && written==2;
}
static BOOL announce(const char *stage,char expected)
{
    char command;
    puts(stage);fflush(stdout);
    return _read(_fileno(stdin),&command,1)==1 && command==expected;
}
static BOOL contains(HANDLE output,const WCHAR *needle)
{
    /* NTMON paints an 80-column rectangle. Leave the host's scrollback
     * dimensions alone and read that rectangle even on a wider buffer. */
    CHAR_INFO cells[80*25];WCHAR text[80*25+1];
    SMALL_RECT area={0,0,79,24};
    if(!ReadConsoleOutputW(output,cells,(COORD){80,25},(COORD){0,0},&area) ||
       area.Right!=79 || area.Bottom!=24)return FALSE;
    for(unsigned n=0;n<ARRAYSIZE(cells);++n)text[n]=cells[n].Char.UnicodeChar;
    text[ARRAYSIZE(cells)]=0;return wcsstr(text,needle)!=NULL;
}
static BOOL wait_text(HANDLE output,HANDLE monitor,const WCHAR *text)
{
    ULONGLONG deadline=GetTickCount64()+10000;
    do {
        if(contains(output,text))return TRUE;
        if(WaitForSingleObject(monitor,10)!=WAIT_TIMEOUT)return FALSE;
    }while(GetTickCount64()<deadline);
    return FALSE;
}
static BOOL stop_child(PROCESS_INFORMATION *child)
{
    if(!child->hProcess)return TRUE;
    if(WaitForSingleObject(child->hProcess,0)==WAIT_TIMEOUT && !TerminateProcess(child->hProcess,0))return FALSE;
    if(WaitForSingleObject(child->hProcess,5000)!=WAIT_OBJECT_0)return FALSE;
    CloseHandle(child->hThread);CloseHandle(child->hProcess);ZeroMemory(child,sizeof(*child));
    return TRUE;
}
int wmain(int argc,WCHAR **argv)
{
    PROCESS_INFORMATION monitor={0};
    STARTUPINFOW start={sizeof(start)};
    HANDLE output=INVALID_HANDLE_VALUE,input=INVALID_HANDLE_VALUE;
    DWORD code,input_mode,restored_mode;
    int result=0;
    WCHAR command[MAX_PATH+32];
    SECURITY_ATTRIBUTES inherit={sizeof(inherit),NULL,TRUE};
    BOOL allocated=AllocConsole();
    REQUIRE(argc==4 && _wtoi(argv[2])>0 && _wtoi(argv[3])>0);
    output=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&inherit,OPEN_EXISTING,0,NULL);
    input=CreateFileW(L"CONIN$",GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&inherit,OPEN_EXISTING,0,NULL);
    REQUIRE(output!=INVALID_HANDLE_VALUE && input!=INVALID_HANDLE_VALUE);
    REQUIRE(FlushConsoleInputBuffer(input));
    REQUIRE(GetConsoleMode(input,&input_mode));
    input_mode&=~ENABLE_WINDOW_INPUT;
    REQUIRE(SetConsoleMode(input,input_mode));
    REQUIRE(swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" --id=%ls",argv[1],argv[2])>0);
    start.dwFlags=STARTF_USESHOWWINDOW|STARTF_USESTDHANDLES;start.wShowWindow=SW_HIDE;
    start.hStdInput=input;start.hStdOutput=start.hStdError=output;
    REQUIRE(CreateProcessW(argv[1],command,NULL,NULL,TRUE,0,NULL,NULL,&start,&monitor));
    REQUIRE(wait_text(output,monitor.hProcess,L"WIN64"));
    REQUIRE(contains(output,L"NTVDM Task Monitor") && contains(output,L"UP/DOWN=Select Task DEL=End Task ESC=EXIT"));
    REQUIRE(contains(output,L"CONSOLE") && contains(output,L"WIN16") && !contains(output,L"UNBOUND") && !contains(output,L"MEMBERS="));
    for(int i=0;i<_wtoi(argv[3]);++i)REQUIRE(key(input,VK_DOWN));
    REQUIRE(key(input,VK_RETURN) && wait_text(output,monitor.hProcess,L"WORKER TASKS"));
    REQUIRE(contains(output,L"METHOD") && contains(output,L"TYPE") && contains(output,L"ELAPSED") && contains(output,L"DIRECT"));
    REQUIRE(key(input,VK_DELETE));
    REQUIRE(announce("ready",'L'));
    /* Leaving detail requests an immediate snapshot of the now-lost service. */
    REQUIRE(key(input,VK_ESCAPE));
    REQUIRE(wait_text(output,monitor.hProcess,L"BaseSrv not connected"));
    REQUIRE(announce("lost",'R'));
    REQUIRE(wait_text(output,monitor.hProcess,L"WIN16") && contains(output,L"Ready"));
    REQUIRE(key(input,VK_ESCAPE));
    REQUIRE(WaitForSingleObject(monitor.hProcess,10000)==WAIT_OBJECT_0);
    REQUIRE(GetExitCodeProcess(monitor.hProcess,&code) && code==0);
    REQUIRE(GetConsoleMode(input,&restored_mode) && restored_mode==input_mode);
    puts("restored");fflush(stdout);
done:
    if(!stop_child(&monitor))result=1;
    if(input!=INVALID_HANDLE_VALUE)CloseHandle(input);
    if(output!=INVALID_HANDLE_VALUE)CloseHandle(output);
    if(allocated)FreeConsole();
    return result;
}
