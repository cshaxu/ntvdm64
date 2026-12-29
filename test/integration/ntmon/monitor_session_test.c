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
static BOOL read_page(HANDLE output,WCHAR *text)
{
    /* NTMON paints an 80-column rectangle. Leave the host's scrollback
     * dimensions alone and read that rectangle even on a wider buffer. */
    CHAR_INFO cells[80*25];
    SMALL_RECT area={0,0,79,24};
    if(!ReadConsoleOutputW(output,cells,(COORD){80,25},(COORD){0,0},&area) ||
       area.Right!=79 || area.Bottom!=24)return FALSE;
    for(unsigned n=0;n<ARRAYSIZE(cells);++n)text[n]=cells[n].Char.UnicodeChar;
    text[ARRAYSIZE(cells)]=0;return TRUE;
}
static BOOL contains(HANDLE output,const WCHAR *needle)
{
    WCHAR text[80*25+1];
    return read_page(output,text) && wcsstr(text,needle)!=NULL;
}
static BOOL select_worker(HANDLE input,HANDLE output,HANDLE monitor,DWORD pid)
{
    /* Only advance after the monitor paints the preceding key. Tree snapshots
       from another RPC can have a different row order. */
    WCHAR page[80*25+1];
    ULONGLONG deadline=GetTickCount64()+10000;
    int previous=-1;
    do {
        if(!read_page(output,page))return FALSE;
        for(int row=4;row<=22;++row){
            WCHAR *line=page+80*row+1;
            if(*line!=L'>')continue;
            if(wcstoul(line+1,NULL,10)==pid)return TRUE;
            if(row!=previous && !key(input,VK_DOWN))return FALSE;
            previous=row;
            break;
        }
    }while(GetTickCount64()<deadline && WaitForSingleObject(monitor,10)==WAIT_TIMEOUT);
    for(int row=4;row<13;++row)fprintf(stderr,"NTMON %d %.60ls\n",row,page+80*row+1);
    return FALSE;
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
    /* Keep the controller pipes, but never share console input with the runner. */
    DWORD peers[2];
    BOOL allocated=FALSE;
    DWORD count=GetConsoleProcessList(peers,ARRAYSIZE(peers));
    if(count)REQUIRE(FreeConsole());
    allocated=AllocConsole();
    REQUIRE(allocated);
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
    REQUIRE(select_worker(input,output,monitor.hProcess,wcstoul(argv[3],NULL,10)));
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
