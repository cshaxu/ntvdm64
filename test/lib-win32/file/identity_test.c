#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include "lib-win32/file/identity_interface.h"
#include "lib-win32/file/native_path_interface.h"

static unsigned lib_win32_file_test_open_count;
static unsigned lib_win32_file_test_samples;
static PCWSTR lib_win32_file_test_image;

HANDLE WINAPI lib_win32_file_test_open(PCWSTR path,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES sa,
    DWORD mode,DWORD flags,HANDLE template_file)
{
    if(access!=FILE_READ_ATTRIBUTES || share!=(FILE_SHARE_READ|FILE_SHARE_DELETE) || sa ||
        mode!=OPEN_EXISTING || flags || template_file)abort();
    static const PCWSTR names[]={L"X:\\app.exe",L"alias",L"low",L"high",L"volume",L"denied"};
    for(unsigned i=0;i<ARRAYSIZE(names);++i)if(!wcscmp(path,names[i])){
        ++lib_win32_file_test_open_count;
        return (HANDLE)&names[i];
    }
    SetLastError(ERROR_FILE_NOT_FOUND);
    return INVALID_HANDLE_VALUE;
}

BOOL WINAPI lib_win32_file_test_close(HANDLE file)
{
    if(!file || !lib_win32_file_test_open_count)abort();
    --lib_win32_file_test_open_count;
    return TRUE;
}

BOOL WINAPI lib_win32_file_test_info(HANDLE file,LPBY_HANDLE_FILE_INFORMATION info)
{
    if(lib_win32_file_test_open_count!=2)abort();
    ++lib_win32_file_test_samples;
    PCWSTR path=*(PCWSTR *)file;
    if(!wcscmp(path,L"denied")){
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    info->dwVolumeSerialNumber=1+!wcscmp(path,L"volume");
    info->nFileIndexHigh=2+!wcscmp(path,L"high");
    info->nFileIndexLow=3+!wcscmp(path,L"low");
    return TRUE;
}

DWORD WINAPI lib_win32_file_test_final(HANDLE file,PWSTR output,DWORD capacity,DWORD flags)
{
    if(!file || flags || lib_win32_file_test_open_count!=1)abort();
    if(!lib_win32_file_test_image){
        SetLastError(ERROR_INVALID_NAME);
        return 0;
    }
    DWORD length=(DWORD)wcslen(lib_win32_file_test_image);
    if(capacity<=length)return length+1;
    wcscpy_s(output,capacity,lib_win32_file_test_image);
    return length;
}

#define LIB_WIN32_FILE_TEST_CHECK(x) do { ++checks; if(!(x)||lib_win32_file_test_open_count){fprintf(stderr,"file identity failure line %d\n",__LINE__);return 1;} } while(0)
int main(void)
{
    PCWSTR first=L"X:\\app.exe",alias=L"alias",missing=L"missing";
    BOOL same=TRUE;int checks=0;
    WCHAR resolved[MAX_PATH+32];
    lib_win32_file_test_image=L"\\\\?\\X:\\app.exe";
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(first,first,&same)==ERROR_SUCCESS && same);
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(first,alias,&same)==ERROR_SUCCESS && same);
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(first,L"low",&same)==ERROR_SUCCESS && !same);
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(first,L"high",&same)==ERROR_SUCCESS && !same);
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(first,L"volume",&same)==ERROR_SUCCESS && !same);
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_test_samples==10);
    same=TRUE;
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(L"denied",first,&same)==ERROR_ACCESS_DENIED && !same);
    same=TRUE;
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(first,L"denied",&same)==ERROR_ACCESS_DENIED && !same);
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_test_samples==13);
    LIB_WIN32_FILE_TEST_CHECK(!lib_win32_file_native_application_path(alias,resolved,ARRAYSIZE(resolved)) && !wcscmp(first,resolved));
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_native_application_path(first,resolved,2)==ERROR_INSUFFICIENT_BUFFER && !*resolved);
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_native_application_path(first,NULL,1)==ERROR_INVALID_PARAMETER);
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_native_application_path(first,resolved,0)==ERROR_INVALID_PARAMETER);
    lib_win32_file_test_image=L"\\\\?\\UNC\\host\\share\\app.exe";
    LIB_WIN32_FILE_TEST_CHECK(!lib_win32_file_native_application_path(alias,resolved,ARRAYSIZE(resolved)) &&
        !wcscmp(resolved,L"\\\\host\\share\\app.exe"));
    WCHAR extended[MAX_PATH+1]=L"\\\\?\\X:\\";
    wmemset(extended+7,L'a',MAX_PATH-7);
    lib_win32_file_test_image=extended;
    LIB_WIN32_FILE_TEST_CHECK(!lib_win32_file_native_application_path(alias,resolved,ARRAYSIZE(extended)) &&
        !wcscmp(resolved,extended));
    extended[MAX_PATH-1]=0;
    LIB_WIN32_FILE_TEST_CHECK(!lib_win32_file_native_application_path(alias,resolved,ARRAYSIZE(resolved)) &&
        !wcscmp(resolved,extended+4));
    lib_win32_file_test_image=NULL;
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_native_application_path(alias,resolved,ARRAYSIZE(resolved))==ERROR_INVALID_NAME && !*resolved);
    resolved[0]=L'?';
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_native_application_path(NULL,resolved,ARRAYSIZE(resolved))==ERROR_INVALID_PARAMETER && !*resolved);
    resolved[0]=L'?';
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_native_application_path(L"",resolved,ARRAYSIZE(resolved))==ERROR_INVALID_PARAMETER && !*resolved);
    resolved[0]=L'?';
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_native_application_path(L"?:\\invalid-image",resolved,ARRAYSIZE(resolved))!=ERROR_SUCCESS && !*resolved);
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(first,missing,&same)==ERROR_FILE_NOT_FOUND && !same);
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(NULL,first,&same)==ERROR_INVALID_PARAMETER && !same);
    same=TRUE;
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(first,NULL,&same)==ERROR_INVALID_PARAMETER && !same);
    same=TRUE;
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(missing,first,&same)==ERROR_FILE_NOT_FOUND && !same);
    LIB_WIN32_FILE_TEST_CHECK(lib_win32_file_same(first,first,NULL)==ERROR_INVALID_PARAMETER);
    printf("PASS Win32 file identity checks=%d\n",checks);
    return 0;
}
