#include <nt.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include "compat/base/base_transport_interface.h"
#include <stdio.h>

#define COMPAT_BASE_TEST_CHECK(value) do { if (!(value)) { fprintf(stderr,"FAIL %d\n",__LINE__);return 1; } } while (0)

int main(void)
{
    HANDLE input=NULL,output=NULL,file,screen;
    WCHAR path[MAX_PATH];
    DWORD mode;
    BOOL owned_console=FALSE;
    SetLastError(0x1234);
    COMPAT_BASE_TEST_CHECK(compat_base_is_console_handle((HANDLE)(ULONG_PTR)7));
    COMPAT_BASE_TEST_CHECK(GetLastError()==0x1234);
    COMPAT_BASE_TEST_CHECK(!compat_base_is_console_handle((HANDLE)(ULONG_PTR)0x10000007));
    COMPAT_BASE_TEST_CHECK(GetLastError()==0x1234);
    COMPAT_BASE_TEST_CHECK(!compat_base_is_console_handle(NULL) && GetLastError()==0x1234);
    COMPAT_BASE_TEST_CHECK(!compat_base_is_console_handle(INVALID_HANDLE_VALUE) && GetLastError()==0x1234);
    COMPAT_BASE_TEST_CHECK(CreatePipe(&input,&output,NULL,0));
    COMPAT_BASE_TEST_CHECK(GetModuleFileNameW(NULL,path,MAX_PATH));
    file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    COMPAT_BASE_TEST_CHECK(file!=INVALID_HANDLE_VALUE);
    SetLastError(0x1234);
    COMPAT_BASE_TEST_CHECK(!compat_base_is_console_handle(input) && GetLastError()==0x1234);
    COMPAT_BASE_TEST_CHECK(!compat_base_is_console_handle(output) && GetLastError()==0x1234);
    COMPAT_BASE_TEST_CHECK(!compat_base_is_console_handle(file) && GetLastError()==0x1234);
    CloseHandle(file);CloseHandle(input);CloseHandle(output);
    screen=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    if(screen==INVALID_HANDLE_VALUE) {
        COMPAT_BASE_TEST_CHECK(AllocConsole());owned_console=TRUE;
        ShowWindow(GetConsoleWindow(),SW_HIDE);
        screen=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    }
    COMPAT_BASE_TEST_CHECK(screen!=INVALID_HANDLE_VALUE && GetConsoleMode(screen,&mode));
    SetLastError(0x1234);
    COMPAT_BASE_TEST_CHECK(compat_base_is_console_handle(screen) && GetLastError()==0x1234);
    CloseHandle(screen);
    if(owned_console)COMPAT_BASE_TEST_CHECK(FreeConsole());
    puts("PASS: XP console mask, native console, pipe/file and LastError");
    return 0;
}
