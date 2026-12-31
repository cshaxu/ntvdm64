#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <wchar.h>
#include <stdlib.h>
#include "lib-win32/handle/duplicate_interface.h"
#define LIB_WIN32_HANDLE_TEST_CHECK(x) do {if(!(x)){fprintf(stderr,"handle check failed line %d error=%lu\n",__LINE__,GetLastError());result=1;goto cleanup;}++checks;}while(0)
int main(int argc,char **argv)
{
    HANDLE stop=NULL,source=NULL,local=NULL,remote=NULL,readback=NULL;
    PROCESS_INFORMATION child={0};STARTUPINFOW startup={0};SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};
    WCHAR image[MAX_PATH],command[MAX_PATH+80];int checks=0,result=0;
    lib_win32_handle_compare_fn compare=lib_win32_handle_compare_provider();
    if(argc==3){HANDLE gate=(HANDLE)(UINT_PTR)_strtoui64(argv[2],NULL,10);return WaitForSingleObject(gate,20000)==WAIT_OBJECT_0?0:2;}
    LIB_WIN32_HANDLE_TEST_CHECK(lib_win32_handle_duplicate(GetCurrentProcess(),NULL,GetCurrentProcess(),NULL)==ERROR_INVALID_PARAMETER);
    source=CreateEventW(&sa,TRUE,FALSE,NULL);LIB_WIN32_HANDLE_TEST_CHECK(source!=NULL);
    LIB_WIN32_HANDLE_TEST_CHECK(lib_win32_handle_duplicate(GetCurrentProcess(),source,GetCurrentProcess(),&local)==ERROR_SUCCESS && local!=NULL);
    DWORD flags;
    LIB_WIN32_HANDLE_TEST_CHECK(GetHandleInformation(local,&flags) && !(flags & HANDLE_FLAG_INHERIT));
    LIB_WIN32_HANDLE_TEST_CHECK(compare!=NULL);
    LIB_WIN32_HANDLE_TEST_CHECK(compare(source,local));
    LIB_WIN32_HANDLE_TEST_CHECK(SetHandleInformation(source,HANDLE_FLAG_INHERIT,0));
    stop=CreateEventW(&sa,TRUE,FALSE,NULL);LIB_WIN32_HANDLE_TEST_CHECK(stop!=NULL);
    LIB_WIN32_HANDLE_TEST_CHECK(!compare(source,stop));
    LIB_WIN32_HANDLE_TEST_CHECK(SetEvent(local) && WaitForSingleObject(source,0)==WAIT_OBJECT_0);
    HANDLE original=local;
    lib_win32_handle_discard(&local);
    LIB_WIN32_HANDLE_TEST_CHECK(!local && !GetHandleInformation(original,&flags) && GetLastError()==ERROR_INVALID_HANDLE);
    SetLastError(ERROR_SUCCESS);
    lib_win32_handle_discard(&local);
    lib_win32_handle_discard(NULL);
    LIB_WIN32_HANDLE_TEST_CHECK(GetLastError()==ERROR_SUCCESS);
    HANDLE failed=source;
    LIB_WIN32_HANDLE_TEST_CHECK(lib_win32_handle_duplicate(GetCurrentProcess(),NULL,GetCurrentProcess(),&failed)==ERROR_INVALID_HANDLE && failed==NULL);
    LIB_WIN32_HANDLE_TEST_CHECK(GetModuleFileNameW(NULL,image,MAX_PATH)>0);
    LIB_WIN32_HANDLE_TEST_CHECK(swprintf_s(command,_countof(command),L"\"%ls\" child %llu",image,(unsigned long long)(UINT_PTR)stop)>0);
    startup.cb=sizeof(startup);
    LIB_WIN32_HANDLE_TEST_CHECK(CreateProcessW(image,command,NULL,NULL,TRUE,DETACHED_PROCESS,NULL,NULL,&startup,&child));
    LIB_WIN32_HANDLE_TEST_CHECK(lib_win32_handle_duplicate(GetCurrentProcess(),source,child.hProcess,&remote)==ERROR_SUCCESS && remote!=NULL);
    LIB_WIN32_HANDLE_TEST_CHECK(DuplicateHandle(child.hProcess,remote,GetCurrentProcess(),&readback,0,FALSE,DUPLICATE_SAME_ACCESS));
    LIB_WIN32_HANDLE_TEST_CHECK(WaitForSingleObject(readback,0)==WAIT_OBJECT_0);CloseHandle(readback);readback=NULL;
    lib_win32_handle_close_remote(child.hProcess,remote);
    LIB_WIN32_HANDLE_TEST_CHECK(!DuplicateHandle(child.hProcess,remote,GetCurrentProcess(),&readback,0,FALSE,DUPLICATE_SAME_ACCESS));
    remote=NULL;
    SetLastError(ERROR_SUCCESS);
    lib_win32_handle_close_remote(child.hProcess,NULL);
    LIB_WIN32_HANDLE_TEST_CHECK(GetLastError()==ERROR_SUCCESS);
cleanup:
    if(remote && child.hProcess)lib_win32_handle_close_remote(child.hProcess,remote);
    if(readback)CloseHandle(readback);
    if(local)CloseHandle(local);
    if(source)CloseHandle(source);
    if(stop)SetEvent(stop);
    if(child.hProcess){if(WaitForSingleObject(child.hProcess,5000)!=WAIT_OBJECT_0){TerminateProcess(child.hProcess,1);WaitForSingleObject(child.hProcess,5000);result=1;}CloseHandle(child.hProcess);}
    if(child.hThread)CloseHandle(child.hThread);
    if(stop)CloseHandle(stop);
    if(!result)printf("PASS Win32 handle local/remote lifecycle checks=%d\n",checks);
    return result;
}
