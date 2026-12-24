#include "compat/include/guest_fs.h"
#include <stdio.h>
#include <wchar.h>
#include <string.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %u: %s\n",__LINE__,#x);return 1;}}while(0)
/* Fail the first mapping only. A fallback to PATH would incorrectly find APP.EXE. */
static DWORD deny_once(void *context,compat_guest_drives **selected)
{
    compat_guest_fs_select_provider(NULL,NULL);
    (void)context;
    (void)selected;
    return ERROR_ACCESS_DENIED;
}

static int candidate_search(void)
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
        CHECK(guest_path_pair(cases[i].image,NULL,expected));
        CHECK(sprintf_s(line,sizeof line,"%s%s",cases[i].token,tail)>0);
        PCSTR args=guest_executable(line,"PATH=C:\\WORK;C:\\\0",CP_ACP,found);
        if(!args || _wcsicmp(found,expected) || strcmp(args,tail)){
            fprintf(stderr,"FAIL selection [%s] expected %ls, found %ls\n",line,expected,found);
            failed=1;
        }
    }
    /* Select the OEM-only PATH even when the command came from the ANSI VM path. */
    CHECK(WideCharToMultiByte(CP_OEMCP,0,L"PATH=C:\\\x00e9",-1,env,sizeof env-1,NULL,NULL));
    CHECK(MultiByteToWideChar(CP_OEMCP,0,env,-1,dir,ARRAYSIZE(dir)));
    if(!wcscmp(dir,L"PATH=C:\\\x00e9")){
        CHECK(guest_path_pair(L"C:\\\x00e9\\OEM.EXE",NULL,expected));
        if(!guest_executable("OEM",env,CP_ACP,found) || _wcsicmp(found,expected)){
            fprintf(stderr,"FAIL PATH ANSI=%u OEM=%u\n",GetACP(),GetOEMCP());
            failed=1;
        }
    }
    compat_guest_fs_select_provider(deny_once,NULL);
    CHECK(!guest_executable("APP","PATH=C:\\\0",CP_ACP,found) && GetLastError()==ERROR_ACCESS_DENIED && !*found);
    CHECK(!guest_executable("C:\\\"Program Files\\APP.EXE","",CP_ACP,found) && GetLastError()==ERROR_INVALID_NAME);
    return failed;
}

int wmain(int argc,WCHAR **argv)
{
    compat_guest_drives *drives=NULL;
    WCHAR output[32768];
    DWORD attributes;
    char command[1024];
    CHECK(argc==2 || argc==3);
    if(argc==3){
        CHECK(compat_guest_drives_open(argv[1],&drives)==ERROR_NO_UNICODE_TRANSLATION);
        CHECK(!drives);
        puts("PASS unsupported INI BOM rejected without context");
        return 0;
    }
    CHECK(!compat_guest_drives_open(argv[1],&drives));
    compat_guest_fs_bind(drives);
    CHECK(compat_fs_SetCurrentDirectoryW(L"C:\\WORK"));
    CHECK(guest_executable("C:\\APP.EXE","",CP_ACP,output));
    WCHAR logical[MAX_PATH];
    CHECK(compat_fs_SearchPathW(L"C:\\",L"APP",L".exe",MAX_PATH,logical,NULL));
    CHECK(!_wcsicmp(logical,L"C:\\APP.exe") && _wcsicmp(output,logical));
    attributes=GetFileAttributesW(output);
    CHECK(attributes!=INVALID_FILE_ATTRIBUTES && !(attributes&FILE_ATTRIBUTE_DIRECTORY));
    CHECK(guest_executable("APP","PATH=C:\\\0",CP_ACP,output));
    CHECK(guest_executable("APP","PATH=;\"C:\\WORK\";;\"C:\\\";\0",CP_ACP,output));
    CHECK(!guest_executable("APP","PATH=C:\\WORK\0",CP_ACP,output)&&GetLastError()==ERROR_FILE_NOT_FOUND && !*output);
    CHECK(!guest_executable("C:\\MISSING.EXE","PATH=C:\\\0",CP_ACP,output)&&GetLastError()==ERROR_FILE_NOT_FOUND && !*output);
    CHECK(!guest_executable("APP","",CP_ACP,output)&&GetLastError()==ERROR_FILE_NOT_FOUND && !*output);
    CHECK(!guest_map_command(" \t\"C:\\APP.EXE\"  \"arg with spaces\" C:\\data & x","",CP_ACP,command,sizeof(command)));
    CHECK(command[0]=='"' && strstr(command,"\"  \"arg with spaces\" C:\\data & x"));
    CHECK(!guest_map_command("APP /x","PATH=C:\\\0",CP_ACP,command,sizeof(command)));
    CHECK(strstr(command,"\" /x"));
    CHECK(!guest_map_command(" C:\\APP.EXE","",CP_ACP,command,sizeof(command)));
    CHECK(command[0]=='"' && strstr(command,"APP.EXE\""));
    CHECK(guest_map_command(" \t","",CP_ACP,command,sizeof(command))==ERROR_INVALID_NAME && !*command);
    CHECK(guest_map_command("C:\\MISSING.EXE untouched","",CP_ACP,command,sizeof(command))==ERROR_FILE_NOT_FOUND && !*command);
    CHECK(guest_map_command("\"C:\\APP.EXE","",CP_ACP,command,sizeof(command))==ERROR_INVALID_NAME && !*command);
    CHECK(GetFileAttributesW(L"C:\\Windows\\System32\\cmd.exe")!=INVALID_FILE_ATTRIBUTES);
    CHECK(guest_map_command("C:\\Windows\\System32\\cmd.exe /c echo hidden","",CP_ACP,command,sizeof(command))==ERROR_FILE_NOT_FOUND && !*command);
    int failed=candidate_search();
    compat_guest_fs_bind(NULL);
    compat_guest_drives_close(drives);
    if(failed)return 1;
    puts("PASS guest application explicit/PATH/extension/missing isolation");
    return 0;
}
