#include "compat/include/guest_fs.h"
#include <stdio.h>
#include <wchar.h>
#include <string.h>
#define COMPAT_GUEST_FS_TEST_CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %u: %s\n",__LINE__,#x);return 1;}}while(0)
/* Fail the first mapping only. A fallback to PATH would incorrectly find APP.EXE. */
static DWORD compat_guest_fs_test_deny_once(void *context,compat_guest_fs_drives **selected)
{
    compat_guest_fs_select_provider(NULL,NULL);
    (void)context;
    (void)selected;
    return ERROR_ACCESS_DENIED;
}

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
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_path_pair(cases[i].image,NULL,expected));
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
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_path_pair(L"C:\\\x00e9\\OEM.EXE",NULL,expected));
        if(!compat_guest_fs_executable("OEM",env,CP_ACP,found) || _wcsicmp(found,expected)){
            fprintf(stderr,"FAIL PATH ANSI=%u OEM=%u\n",GetACP(),GetOEMCP());
            failed=1;
        }
    }
    compat_guest_fs_select_provider(compat_guest_fs_test_deny_once,NULL);
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_executable("APP","PATH=C:\\\0",CP_ACP,found) && GetLastError()==ERROR_ACCESS_DENIED && !*found);
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_executable("C:\\\"Program Files\\APP.EXE","",CP_ACP,found) && GetLastError()==ERROR_INVALID_NAME);
    return failed;
}

int wmain(int argc,WCHAR **argv)
{
    compat_guest_fs_drives *drives=NULL;
    WCHAR output[32768];
    DWORD attributes;
    char command[1024];
    COMPAT_GUEST_FS_TEST_CHECK(argc==2 || argc==3);
    if(argc==3){
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_drives_open(argv[1],&drives)==ERROR_NO_UNICODE_TRANSLATION);
        COMPAT_GUEST_FS_TEST_CHECK(!drives);
        puts("PASS unsupported INI BOM rejected without context");
        return 0;
    }
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_drives_open(argv[1],&drives));
    compat_guest_fs_bind(drives);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_set_current_directory_w(L"C:\\WORK"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_executable("C:\\APP.EXE","",CP_ACP,output));
    WCHAR logical[MAX_PATH];
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_search_path_w(L"C:\\",L"APP",L".exe",MAX_PATH,logical,NULL));
    COMPAT_GUEST_FS_TEST_CHECK(!_wcsicmp(logical,L"C:\\APP.exe") && _wcsicmp(output,logical));
    attributes=GetFileAttributesW(output);
    COMPAT_GUEST_FS_TEST_CHECK(attributes!=INVALID_FILE_ATTRIBUTES && !(attributes&FILE_ATTRIBUTE_DIRECTORY));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_executable("APP","PATH=C:\\\0",CP_ACP,output));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_executable("APP","PATH=;\"C:\\WORK\";;\"C:\\\";\0",CP_ACP,output));
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_executable("APP","PATH=C:\\WORK\0",CP_ACP,output)&&GetLastError()==ERROR_FILE_NOT_FOUND && !*output);
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_executable("C:\\MISSING.EXE","PATH=C:\\\0",CP_ACP,output)&&GetLastError()==ERROR_FILE_NOT_FOUND && !*output);
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_executable("APP","",CP_ACP,output)&&GetLastError()==ERROR_FILE_NOT_FOUND && !*output);
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_map_command(" \t\"C:\\APP.EXE\"  \"arg with spaces\" C:\\data & x","",CP_ACP,command,sizeof(command)));
    COMPAT_GUEST_FS_TEST_CHECK(command[0]=='"' && strstr(command,"\"  \"arg with spaces\" C:\\data & x"));
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_map_command("APP /x","PATH=C:\\\0",CP_ACP,command,sizeof(command)));
    COMPAT_GUEST_FS_TEST_CHECK(strstr(command,"\" /x"));
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_map_command(" C:\\APP.EXE","",CP_ACP,command,sizeof(command)));
    COMPAT_GUEST_FS_TEST_CHECK(command[0]=='"' && strstr(command,"APP.EXE\""));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_map_command(" \t","",CP_ACP,command,sizeof(command))==ERROR_INVALID_NAME && !*command);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_map_command("C:\\MISSING.EXE untouched","",CP_ACP,command,sizeof(command))==ERROR_FILE_NOT_FOUND && !*command);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_map_command("\"C:\\APP.EXE","",CP_ACP,command,sizeof(command))==ERROR_INVALID_NAME && !*command);
    COMPAT_GUEST_FS_TEST_CHECK(GetFileAttributesW(L"C:\\Windows\\System32\\cmd.exe")!=INVALID_FILE_ATTRIBUTES);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_map_command("C:\\Windows\\System32\\cmd.exe /c echo hidden","",CP_ACP,command,sizeof(command))==ERROR_FILE_NOT_FOUND && !*command);
    int failed=compat_guest_fs_test_candidate_search();
    compat_guest_fs_bind(NULL);
    compat_guest_fs_drives_close(drives);
    if(failed)return 1;
    puts("PASS guest application explicit/PATH/extension/missing isolation");
    return 0;
}
