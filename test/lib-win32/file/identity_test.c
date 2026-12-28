#include <windows.h>
#include <stdio.h>
#include "lib-win32/file/identity_interface.h"
#include "lib-win32/file/native_path_interface.h"
#define LIB_WIN32_FILE_TEST_CHECK(x) do { ++checks; if(!(x)){fprintf(stderr,"file identity failure line %d error=%lu\n",__LINE__,GetLastError());result=1;goto done;} } while(0)
int main(void)
{
    WCHAR directory[MAX_PATH]={0},first[MAX_PATH]={0},second[MAX_PATH]={0},alias[MAX_PATH]={0};
    BOOL same=TRUE;int checks=0,result=0;
    WCHAR resolved[MAX_PATH+32];
    DWORD before,after;
    LIB_WIN32_FILE_TEST_CHECK(GetTempPathW(MAX_PATH,directory)>0);
    LIB_WIN32_FILE_TEST_CHECK(GetTempFileNameW(directory,L"f1",0,first)!=0);
    LIB_WIN32_FILE_TEST_CHECK(GetTempFileNameW(directory,L"f2",0,second)!=0);
    LIB_WIN32_FILE_TEST_CHECK(GetTempFileNameW(directory,L"fa",0,alias)!=0);
    LIB_WIN32_FILE_TEST_CHECK(DeleteFileW(alias));
    LIB_WIN32_FILE_TEST_CHECK(CreateHardLinkW(alias,first,NULL));
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(first,first,&same)==ERROR_SUCCESS && same);
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(first,alias,&same)==ERROR_SUCCESS && same);
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(first,second,&same)==ERROR_SUCCESS && !same);
    LIB_WIN32_FILE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    LIB_WIN32_FILE_TEST_CHECK(!lib_win32_file_native_application_path(alias,resolved,ARRAYSIZE(resolved)));
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(first,resolved,&same)==ERROR_SUCCESS && same);
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_native_application_path(first,resolved,2)==ERROR_INSUFFICIENT_BUFFER && !*resolved);
    resolved[0]=L'?';
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_native_application_path(NULL,resolved,ARRAYSIZE(resolved))==ERROR_INVALID_PARAMETER && !*resolved);
    resolved[0]=L'?';
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_native_application_path(L"",resolved,ARRAYSIZE(resolved))==ERROR_INVALID_PARAMETER && !*resolved);
    resolved[0]=L'?';
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_native_application_path(L"?:\\invalid-image",resolved,ARRAYSIZE(resolved))!=ERROR_SUCCESS && !*resolved);
    LIB_WIN32_FILE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && after==before);
    LIB_WIN32_FILE_TEST_CHECK(DeleteFileW(alias));alias[0]=0;
    LIB_WIN32_FILE_TEST_CHECK(DeleteFileW(second));
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(first,second,&same)!=ERROR_SUCCESS && !same);
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(NULL,first,&same)==ERROR_INVALID_PARAMETER && !same);
    same=TRUE;
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(first,NULL,&same)==ERROR_INVALID_PARAMETER && !same);
    same=TRUE;
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(second,first,&same)!=ERROR_SUCCESS && !same);
    second[0]=0;
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(first,first,NULL)==ERROR_INVALID_PARAMETER);
done:
    if(alias[0])DeleteFileW(alias);
    if(second[0])DeleteFileW(second);
    if(first[0])DeleteFileW(first);
    if(!result)printf("PASS Win32 file identity checks=%d\n",checks);
    return result;
}
