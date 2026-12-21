#include "lib-win32/process-image/application_search.h"
#include "lib-win32/process-image/application.h"
#include <stdio.h>
#include <wchar.h>

#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL line %d: %s error=%lu\n",__LINE__,#x,GetLastError());return 1;}}while(0)

static BOOL touch(PCWSTR directory,PCWSTR leaf)
{
    WCHAR path[MAX_PATH];HANDLE file;
    if(swprintf_s(path,ARRAYSIZE(path),L"%ls\\%ls",directory,leaf)<0)return FALSE;
    file=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    if(file==INVALID_HANDLE_VALUE)return FALSE;
    return CloseHandle(file);
}

static DWORD find_program(PCWSTR image,PWSTR output,DWORD count)
{
    static PCWSTR const suffixes[]={L".com",L".exe",L".bat",L".pif",NULL};
    return win32_find_program(image,suffixes,output,count);
}

static BOOL selected(PCWSTR input,PCWSTR directory,PCWSTR leaf)
{
    WCHAR actual[MAX_PATH],expected[MAX_PATH];
    if(swprintf_s(expected,ARRAYSIZE(expected),L"%ls\\%ls",directory,leaf)<0)return FALSE;
    return !find_program(input,actual,ARRAYSIZE(actual)) &&
        !_wcsicmp(actual,expected);
}

int wmain(int argc,WCHAR **argv)
{
    WCHAR root[MAX_PATH],cwd[MAX_PATH],first[MAX_PATH],second[MAX_PATH];
    WCHAR paths[MAX_PATH*3],explicit_path[MAX_PATH],drive_relative[40],output[MAX_PATH],tiny[2];
    static WCHAR boundary[32768];
    wmemset(boundary,L'x',32767);
    CHECK(find_program(boundary,output,ARRAYSIZE(output))==ERROR_FILENAME_EXCED_RANGE && !*output);
    CHECK(argc==2);
    CHECK(GetFullPathNameW(argv[1],ARRAYSIZE(root),root,NULL));
    CHECK(wcsstr(root,L"\\build\\")!=NULL);
    CHECK(CreateDirectoryW(root,NULL));
    CHECK(swprintf_s(cwd,ARRAYSIZE(cwd),L"%ls\\cwd",root)>0);
    CHECK(swprintf_s(first,ARRAYSIZE(first),L"%ls\\path first",root)>0);
    CHECK(swprintf_s(second,ARRAYSIZE(second),L"%ls\\path-\x4e8c",root)>0);
    CHECK(CreateDirectoryW(cwd,NULL));CHECK(CreateDirectoryW(first,NULL));CHECK(CreateDirectoryW(second,NULL));
    CHECK(SetCurrentDirectoryW(cwd));
    CHECK(swprintf_s(paths,ARRAYSIZE(paths),L"%ls;%ls",first,second)>0);
    CHECK(SetEnvironmentVariableW(L"PATH",paths));
    CHECK(touch(cwd,L"cwd-first.exe"));CHECK(touch(first,L"cwd-first.com"));
    CHECK(selected(L"cwd-first",cwd,L"cwd-first.exe"));
    CHECK(touch(first,L"path-order.exe"));CHECK(touch(second,L"path-order.com"));
    CHECK(selected(L"path-order",first,L"path-order.exe"));
    CHECK(touch(cwd,L"suffix.com"));CHECK(touch(cwd,L"suffix.exe"));
    CHECK(touch(cwd,L"suffix.bat"));CHECK(touch(cwd,L"suffix.pif"));
    CHECK(selected(L"suffix",cwd,L"suffix.com"));
    CHECK(selected(L"suffix.exe",cwd,L"suffix.exe"));
    CHECK(touch(cwd,L"bat-first.bat"));CHECK(touch(cwd,L"bat-first.pif"));
    CHECK(selected(L"bat-first",cwd,L"bat-first.bat"));
    CHECK(swprintf_s(explicit_path,ARRAYSIZE(explicit_path),L"%ls\\path-order",second)>0);
    CHECK(selected(explicit_path,second,L"path-order.com"));
    CHECK(touch(first,L"missing.exe"));
    CHECK(find_program(L".\\missing.exe",output,ARRAYSIZE(output))==ERROR_FILE_NOT_FOUND && !*output);
    CHECK(swprintf_s(drive_relative,ARRAYSIZE(drive_relative),L"%lc:missing.exe",root[0])>0);
    CHECK(find_program(drive_relative,output,ARRAYSIZE(output))==ERROR_FILE_NOT_FOUND && !*output);
    CHECK(swprintf_s(drive_relative,ARRAYSIZE(drive_relative),L"%lc:suffix",root[0])>0);
    CHECK(selected(drive_relative,cwd,L"suffix.com"));
    CHECK(find_program(L"suffix",tiny,ARRAYSIZE(tiny))==ERROR_INSUFFICIENT_BUFFER && !*tiny);
    CHECK(SetEnvironmentVariableW(L"PATH",NULL));
    CHECK(selected(L"suffix",cwd,L"suffix.com"));
    CHECK(find_program(L"path-order",output,ARRAYSIZE(output))==ERROR_FILE_NOT_FOUND && !*output);
    CHECK(SetEnvironmentVariableW(L"PATH",L""));
    CHECK(find_program(L"path-order",output,ARRAYSIZE(output))==ERROR_FILE_NOT_FOUND && !*output);
    CHECK(swprintf_s(paths,ARRAYSIZE(paths),L";\"%ls\";;%ls;",second,first)>0);
    CHECK(SetEnvironmentVariableW(L"PATH",paths));
    CHECK(!find_program(L"path-order",output,ARRAYSIZE(output)));
    CHECK(swprintf_s(explicit_path,ARRAYSIZE(explicit_path),L"%ls\\path-order.com",second)>0);
    CHECK(!_wcsicmp(output,explicit_path));
    CHECK(selected(L"path-order",second,L"path-order.com"));
    CHECK(find_program(NULL,output,ARRAYSIZE(output))==ERROR_INVALID_PARAMETER && !*output);
    {
        static PCWSTR const reverse[]={L".exe",L".com",NULL};
        CHECK(!win32_find_program(L"suffix",reverse,output,ARRAYSIZE(output)));
        CHECK(wcsstr(output,L"suffix.exe")!=NULL);
        CHECK(touch(cwd,L"extensionless"));
        CHECK(selected(L"extensionless",cwd,L"extensionless"));
        CHECK(find_program(L"suffix.exe",tiny,ARRAYSIZE(tiny))==ERROR_INSUFFICIENT_BUFFER && !*tiny);
    }
    {
        static PCWSTR const extensions[]={L".com",L".exe",NULL};
        WCHAR normal[MAX_PATH];
        PCWSTR line=L"suffix/q \"a b\"";
        CHECK(!win32_resolve_command(&line,extensions,output,ARRAYSIZE(output),normal,ARRAYSIZE(normal)));
        CHECK(line==normal && !wcscmp(line,L"suffix /q \"a b\"") && wcsstr(output,L"suffix.com"));
        line=L"\"suffix.exe\" /q";
        CHECK(!win32_resolve_command(&line,extensions,output,ARRAYSIZE(output),normal,ARRAYSIZE(normal)));
        CHECK(!wcscmp(line,L"\"suffix.exe\" /q") && wcsstr(output,L"suffix.exe"));
        line=L"unknown-verb abc";
        CHECK(!win32_resolve_command(&line,extensions,output,ARRAYSIZE(output),normal,ARRAYSIZE(normal)));
        CHECK(!*output && !wcscmp(line,L"unknown-verb abc"));
    }
    puts("APPLICATION-SEARCH-PASS: directory-first suffix/explicit/drive/empty/Unicode/capacity");
    return 0;
}
