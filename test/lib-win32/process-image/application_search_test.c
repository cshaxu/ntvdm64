#include "lib-win32/process-image/application_search_interface.h"
#include "lib-win32/process-image/application_interface.h"
#include <stdio.h>
#include <wchar.h>

#define LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL line %d: %s error=%lu\n",__LINE__,#x,GetLastError());return 1;}}while(0)

static BOOL lib_win32_process_image_test_touch(PCWSTR directory,PCWSTR leaf)
{
    WCHAR path[MAX_PATH];HANDLE file;
    if(swprintf_s(path,ARRAYSIZE(path),L"%ls\\%ls",directory,leaf)<0)return FALSE;
    file=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    if(file==INVALID_HANDLE_VALUE)return FALSE;
    return CloseHandle(file);
}

static DWORD lib_win32_process_image_test_find_program(PCWSTR image,PWSTR output,DWORD count)
{
    static PCWSTR const suffixes[]={L".com",L".exe",L".bat",L".pif",NULL};
    return lib_win32_process_image_find_program(image,suffixes,output,count);
}

static BOOL lib_win32_process_image_test_selected(PCWSTR input,PCWSTR directory,PCWSTR leaf)
{
    WCHAR actual[MAX_PATH],expected[MAX_PATH];
    if(swprintf_s(expected,ARRAYSIZE(expected),L"%ls\\%ls",directory,leaf)<0)return FALSE;
    return !lib_win32_process_image_test_find_program(input,actual,ARRAYSIZE(actual)) &&
        !_wcsicmp(actual,expected);
}

int wmain(int argc,WCHAR **argv)
{
    WCHAR root[MAX_PATH],cwd[MAX_PATH],first[MAX_PATH],second[MAX_PATH];
    WCHAR paths[MAX_PATH*3],explicit_path[MAX_PATH],drive_relative[40],output[MAX_PATH],tiny[2];
    static WCHAR boundary[32768];
    wmemset(boundary,L'x',32767);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_find_program(boundary,output,ARRAYSIZE(output))==ERROR_FILENAME_EXCED_RANGE && !*output);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(argc==2);
    DWORD length=GetCurrentDirectoryW(ARRAYSIZE(cwd),cwd);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(length && length<ARRAYSIZE(cwd));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(swprintf_s(root,ARRAYSIZE(root),L"%ls\\search-fixture",cwd)>0);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!_wcsicmp(root,argv[1]));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(CreateDirectoryW(root,NULL));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(swprintf_s(cwd,ARRAYSIZE(cwd),L"%ls\\cwd",root)>0);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(swprintf_s(first,ARRAYSIZE(first),L"%ls\\path first",root)>0);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(swprintf_s(second,ARRAYSIZE(second),L"%ls\\path-\x4e8c",root)>0);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(CreateDirectoryW(cwd,NULL));LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(CreateDirectoryW(first,NULL));LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(CreateDirectoryW(second,NULL));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(SetCurrentDirectoryW(cwd));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(swprintf_s(paths,ARRAYSIZE(paths),L"%ls;%ls",first,second)>0);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(SetEnvironmentVariableW(L"PATH",paths));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_touch(cwd,L"cwd-first.exe"));LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_touch(first,L"cwd-first.com"));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_selected(L"cwd-first",cwd,L"cwd-first.exe"));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_touch(first,L"path-order.exe"));LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_touch(second,L"path-order.com"));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_selected(L"path-order",first,L"path-order.exe"));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_touch(cwd,L"suffix.com"));LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_touch(cwd,L"suffix.exe"));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_touch(cwd,L"suffix.bat"));LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_touch(cwd,L"suffix.pif"));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_selected(L"suffix",cwd,L"suffix.com"));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_selected(L"suffix.exe",cwd,L"suffix.exe"));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_touch(cwd,L"bat-first.bat"));LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_touch(cwd,L"bat-first.pif"));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_selected(L"bat-first",cwd,L"bat-first.bat"));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(swprintf_s(explicit_path,ARRAYSIZE(explicit_path),L"%ls\\path-order",second)>0);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_selected(explicit_path,second,L"path-order.com"));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_touch(first,L"missing.exe"));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_find_program(L".\\missing.exe",output,ARRAYSIZE(output))==ERROR_FILE_NOT_FOUND && !*output);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(swprintf_s(drive_relative,ARRAYSIZE(drive_relative),L"%lc:missing.exe",root[0])>0);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_find_program(drive_relative,output,ARRAYSIZE(output))==ERROR_FILE_NOT_FOUND && !*output);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(swprintf_s(drive_relative,ARRAYSIZE(drive_relative),L"%lc:suffix",root[0])>0);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_selected(drive_relative,cwd,L"suffix.com"));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_find_program(L"suffix",tiny,ARRAYSIZE(tiny))==ERROR_INSUFFICIENT_BUFFER && !*tiny);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(SetEnvironmentVariableW(L"PATH",NULL));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_selected(L"suffix",cwd,L"suffix.com"));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_find_program(L"path-order",output,ARRAYSIZE(output))==ERROR_FILE_NOT_FOUND && !*output);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(SetEnvironmentVariableW(L"PATH",L""));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_find_program(L"path-order",output,ARRAYSIZE(output))==ERROR_FILE_NOT_FOUND && !*output);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(swprintf_s(paths,ARRAYSIZE(paths),L";\"%ls\";;%ls;",second,first)>0);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(SetEnvironmentVariableW(L"PATH",paths));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!lib_win32_process_image_test_find_program(L"path-order",output,ARRAYSIZE(output)));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(swprintf_s(explicit_path,ARRAYSIZE(explicit_path),L"%ls\\path-order.com",second)>0);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!_wcsicmp(output,explicit_path));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_selected(L"path-order",second,L"path-order.com"));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_find_program(NULL,output,ARRAYSIZE(output))==ERROR_INVALID_PARAMETER && !*output);
    {
        static PCWSTR const reverse[]={L".exe",L".com",NULL};
        LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!lib_win32_process_image_find_program(L"suffix",reverse,output,ARRAYSIZE(output)));
        LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(wcsstr(output,L"suffix.exe")!=NULL);
        LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_touch(cwd,L"extensionless"));
        LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_selected(L"extensionless",cwd,L"extensionless"));
        LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_find_program(L"suffix.exe",tiny,ARRAYSIZE(tiny))==ERROR_INSUFFICIENT_BUFFER && !*tiny);
    }
    {
        static PCWSTR const extensions[]={L".com",L".exe",NULL};
        WCHAR normal[MAX_PATH];
        PCWSTR line=L"suffix/q \"a b\"";
        LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!lib_win32_process_image_resolve_command(&line,extensions,output,ARRAYSIZE(output),normal,ARRAYSIZE(normal)));
        LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(line==normal && !wcscmp(line,L"suffix /q \"a b\"") && wcsstr(output,L"suffix.com"));
        line=L"\"suffix.exe\" /q";
        LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!lib_win32_process_image_resolve_command(&line,extensions,output,ARRAYSIZE(output),normal,ARRAYSIZE(normal)));
        LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!wcscmp(line,L"\"suffix.exe\" /q") && wcsstr(output,L"suffix.exe"));
        line=L"unknown-verb abc";
        LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!lib_win32_process_image_resolve_command(&line,extensions,output,ARRAYSIZE(output),normal,ARRAYSIZE(normal)));
        LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!*output && !wcscmp(line,L"unknown-verb abc"));
    }
    puts("APPLICATION-SEARCH-PASS: directory-first suffix/explicit/drive/empty/Unicode/capacity");
    return 0;
}
