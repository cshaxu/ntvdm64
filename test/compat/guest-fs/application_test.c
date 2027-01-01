#include <nt.h>
#include <stdio.h>
#include <wchar.h>
#include <string.h>
#include "compat/include/guest_fs.h"
#define COMPAT_GUEST_FS_TEST_CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %u: %s\n",__LINE__,#x);return 1;}}while(0)

/* Resolve against a fixed working directory without changing the process. */
static DWORD WINAPI compat_guest_fs_test_full(PCWSTR name,DWORD cap,PWSTR path,PWSTR *leaf)
{
    WCHAR full[MAX_PATH];
    if(name[1]!=L':'){
        if(swprintf_s(full,MAX_PATH,L"C:\\WORK\\%ls",name)<0)return 0;
        name=full;
    }
    return GetFullPathNameW(name,cap,path,leaf);
}

static DWORD WINAPI compat_guest_fs_test_attributes(PCWSTR path)
{
    static PCWSTR const images[]={
        L"C:\\APP.EXE",L"C:\\WORK\\ORDER.COM",L"C:\\WORK\\ORDER.EXE",L"C:\\WORK\\LOCAL.PIF",L"C:\\LOCAL.COM",
        L"C:\\BATCH.BAT",L"C:\\SHORT.PIF",L"C:\\WORK\\RAW",L"C:\\WORK\\LATE",L"C:\\LATE.COM",L"C:\\SKIP.EXE",
        L"C:\\WORK\\HERE.EXE",L"C:\\BIN.1\\FILE.EXE",L"C:\\Program Files\\APP.EXE",L"C:\\\x00e9\\OEM.EXE",
        L"C:\\DENIED.COM"
    };
    if(!_wcsicmp(path,L"C:\\WORK\\SKIP.EXE"))return FILE_ATTRIBUTE_DIRECTORY;
    for(unsigned i=0;i<ARRAYSIZE(images);i++)
        if(!_wcsicmp(path,images[i]))return FILE_ATTRIBUTE_NORMAL;
    SetLastError(!_wcsicmp(path,L"C:\\WORK\\DENIED.COM")?ERROR_ACCESS_DENIED:ERROR_FILE_NOT_FOUND);
    return INVALID_FILE_ATTRIBUTES;
}

#define GetFullPathNameW compat_guest_fs_test_full
#define GetFileAttributesW compat_guest_fs_test_attributes
#include "../../../src/compat/guest-fs/guest_fs.c"

static int compat_guest_fs_test_candidate_search(void)
{
    static const struct { PCSTR token; PCWSTR image; } cases[]={
        {"ORDER",L"C:\\WORK\\ORDER.COM"},
        {"ORDER.EXE",L"C:\\WORK\\ORDER.EXE"},
        {"LOCAL",L"C:\\WORK\\LOCAL.PIF"},
        {"BATCH",L"C:\\BATCH.BAT"},
        {"SHORT",L"C:\\SHORT.PIF"},
        {"RAW",L"C:\\WORK\\RAW"},
        {"LATE",L"C:\\LATE.COM"},
        {"SKIP",L"C:\\SKIP.EXE"},
        {".\\HERE",L"C:\\WORK\\HERE.EXE"},
        {"..\\APP",L"C:\\APP.EXE"},
        {"C:\\BIN.1\\FILE",L"C:\\BIN.1\\FILE.EXE"},
        {"C:\\\"Program Files\"\\APP.EXE",L"C:\\Program Files\\APP.EXE"},
        {"\"C:\\Program Files\"\\APP.EXE",L"C:\\Program Files\\APP.EXE"}
    };
    static const char tail[]="\t /x \"keep  spaces\"";
    char line[MAX_PATH],env[80]={0};
    WCHAR found[MAX_PATH],expected[MAX_PATH],dir[80];
    int failed=0;
    for(unsigned i=0;i<ARRAYSIZE(cases);i++){
        COMPAT_GUEST_FS_TEST_CHECK(!wcscpy_s(expected,MAX_PATH,cases[i].image));
        COMPAT_GUEST_FS_TEST_CHECK(sprintf_s(line,sizeof line,"%s%s",cases[i].token,tail)>0);
        PCSTR args=compat_guest_fs_executable(line,"PATH=C:\\WORK;C:\\\0",CP_ACP,found);
        if(!args || _wcsicmp(found,expected) || strcmp(args,tail)){
            fprintf(stderr,"FAIL selection [%s] expected %ls, found %ls\n",line,expected,found);
            failed=1;
        }
    }
    /* Select the OEM-only PATH even when the command came from the ANSI VM path. */
    COMPAT_GUEST_FS_TEST_CHECK(WideCharToMultiByte(CP_OEMCP,0,L"PATH=C:\\\x00e9",-1,env,sizeof env-1,NULL,NULL));
    COMPAT_GUEST_FS_TEST_CHECK(MultiByteToWideChar(CP_OEMCP,0,env,-1,dir,ARRAYSIZE(dir)));
    if(!wcscmp(dir,L"PATH=C:\\\x00e9")){
        COMPAT_GUEST_FS_TEST_CHECK(!wcscpy_s(expected,MAX_PATH,L"C:\\\x00e9\\OEM.EXE"));
        if(!compat_guest_fs_executable("OEM",env,CP_ACP,found) || _wcsicmp(found,expected)){
            fprintf(stderr,"FAIL PATH ANSI=%u OEM=%u\n",GetACP(),GetOEMCP());
            failed=1;
        }
    }
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_executable("DENIED","PATH=C:\\\0",CP_ACP,found) && GetLastError()==ERROR_ACCESS_DENIED && !*found);
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_executable("C:\\\"Program Files\\APP.EXE","",CP_ACP,found) && GetLastError()==ERROR_INVALID_NAME);
    return failed;
}

int main(void)
{
    WCHAR output[MAX_PATH];
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_executable("C:\\APP.EXE","",CP_ACP,output) && !_wcsicmp(output,L"C:\\APP.EXE"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_executable("APP","PATH=;\"C:\\WORK\";;\"C:\\\";\0",CP_ACP,output));
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_executable("APP","PATH=C:\\WORK\0",CP_ACP,output)&&GetLastError()==ERROR_FILE_NOT_FOUND && !*output);
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_executable("C:\\MISSING.EXE","PATH=C:\\\0",CP_ACP,output)&&GetLastError()==ERROR_FILE_NOT_FOUND && !*output);
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_executable("APP","",CP_ACP,output)&&GetLastError()==ERROR_FILE_NOT_FOUND && !*output);
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_executable(" \t","",CP_ACP,output)&&GetLastError()==ERROR_INVALID_NAME && !*output);
    return compat_guest_fs_test_candidate_search();
}
