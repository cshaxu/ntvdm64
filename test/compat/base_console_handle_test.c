#include <nt.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include "compat/include/base_transport.h"
#include <stdio.h>

#define CHECK(value) do { if (!(value)) { fprintf(stderr,"FAIL %d\n",__LINE__);return 1; } } while (0)

int main(void)
{
    HANDLE input=NULL,output=NULL,file,screen;
    WCHAR path[MAX_PATH];
    DWORD mode;
    BOOL owned_console=FALSE;
    SetLastError(0x1234);
    CHECK(OpenNtBaseIsConsoleHandle((HANDLE)(ULONG_PTR)7));
    CHECK(GetLastError()==0x1234);
    CHECK(!OpenNtBaseIsConsoleHandle((HANDLE)(ULONG_PTR)0x10000007));
    CHECK(GetLastError()==0x1234);
    CHECK(!OpenNtBaseIsConsoleHandle(NULL) && GetLastError()==0x1234);
    CHECK(!OpenNtBaseIsConsoleHandle(INVALID_HANDLE_VALUE) && GetLastError()==0x1234);
    CHECK(CreatePipe(&input,&output,NULL,0));
    CHECK(GetModuleFileNameW(NULL,path,MAX_PATH));
    file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE);
    SetLastError(0x1234);
    CHECK(!OpenNtBaseIsConsoleHandle(input) && GetLastError()==0x1234);
    CHECK(!OpenNtBaseIsConsoleHandle(output) && GetLastError()==0x1234);
    CHECK(!OpenNtBaseIsConsoleHandle(file) && GetLastError()==0x1234);
    CloseHandle(file);CloseHandle(input);CloseHandle(output);
    screen=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    if(screen==INVALID_HANDLE_VALUE) {
        CHECK(AllocConsole());owned_console=TRUE;
        ShowWindow(GetConsoleWindow(),SW_HIDE);
        screen=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    }
    CHECK(screen!=INVALID_HANDLE_VALUE && GetConsoleMode(screen,&mode));
    SetLastError(0x1234);
    CHECK(OpenNtBaseIsConsoleHandle(screen) && GetLastError()==0x1234);
    CloseHandle(screen);
    if(owned_console)CHECK(FreeConsole());
    puts("PASS: XP console mask, native console, pipe/file and LastError");
    return 0;
}
