#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include <string.h>
#include "lib-win32/pipe/pipe_pair_interface.h"
#include "lib-win32/pipe/pipe_transfer_interface.h"
#define LIB_WIN32_PIPE_TEST_CHECK(x) do { ++checks; if(!(x)){fprintf(stderr,"pipe pair failure line %d error=%lu\n",__LINE__,GetLastError());result=1;goto done;} } while(0)
// A failed client open must release the sole listener before a retry.
static BOOL lib_win32_pipe_test_deny;
static HANDLE WINAPI lib_win32_pipe_test_open(PCWSTR name,DWORD access,DWORD sharing,
    LPSECURITY_ATTRIBUTES security,DWORD disposition,DWORD flags,HANDLE template_file)
{
    if (!lib_win32_pipe_test_deny)
        return CreateFileW(name,access,sharing,security,disposition,flags,template_file);
    SetLastError(ERROR_ACCESS_DENIED);
    return INVALID_HANDLE_VALUE;
}
#define CreateFileW lib_win32_pipe_test_open
#include "lib-win32/pipe/pipe_pair.c"

int main(void)
{
    HANDLE server=INVALID_HANDLE_VALUE,client=INVALID_HANDLE_VALUE,a=NULL,b=NULL,event=NULL,peer=NULL;
    WCHAR name[96];char send[]="pipe-pair",receive[sizeof(send)]={0};DWORD pid=0;
    int checks=0,result=0;
    event=CreateEventW(NULL,TRUE,FALSE,NULL);LIB_WIN32_PIPE_TEST_CHECK(event!=NULL);
    peer=OpenProcess(SYNCHRONIZE,FALSE,GetCurrentProcessId());LIB_WIN32_PIPE_TEST_CHECK(peer!=NULL);
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_pair_create(NULL,&a,&b)==ERROR_INVALID_PARAMETER);
    LIB_WIN32_PIPE_TEST_CHECK(a==INVALID_HANDLE_VALUE && b==INVALID_HANDLE_VALUE);
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_pair_create(L"x",&a,&a)==ERROR_INVALID_PARAMETER);
    LIB_WIN32_PIPE_TEST_CHECK(swprintf_s(name,96,L"\\\\.\\pipe\\ntvdm-pair-test-%lu",GetCurrentProcessId())>0);
    lib_win32_pipe_test_deny=TRUE;
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_pair_create(name,&a,&b)==ERROR_ACCESS_DENIED);
    LIB_WIN32_PIPE_TEST_CHECK(a==INVALID_HANDLE_VALUE && b==INVALID_HANDLE_VALUE);
    lib_win32_pipe_test_deny=FALSE;
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_pair_create(name,&server,&client)==ERROR_SUCCESS);
    LIB_WIN32_PIPE_TEST_CHECK(GetNamedPipeClientProcessId(server,&pid) && pid==GetCurrentProcessId());
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_pair_create(name,&a,&b)!=ERROR_SUCCESS);
    LIB_WIN32_PIPE_TEST_CHECK(a==INVALID_HANDLE_VALUE && b==INVALID_HANDLE_VALUE);
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer(client,peer,NULL,event,TRUE,send,sizeof(send),NULL,NULL)==ERROR_SUCCESS);
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer(server,peer,NULL,event,FALSE,receive,sizeof(receive),NULL,NULL)==ERROR_SUCCESS);
    LIB_WIN32_PIPE_TEST_CHECK(!memcmp(send,receive,sizeof(send)));
done:
    if(client!=INVALID_HANDLE_VALUE)CloseHandle(client);
    if(server!=INVALID_HANDLE_VALUE)CloseHandle(server);
    if(peer)CloseHandle(peer);
    if(event)CloseHandle(event);
    if(!result)printf("PASS Win32 local pipe pair checks=%d\n",checks);
    return result;
}
