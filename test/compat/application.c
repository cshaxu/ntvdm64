#include "compat/include/guest_fs.h"
#include <stdio.h>
#include <wchar.h>
#include <string.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %u: %s\n",__LINE__,#x);return 1;}}while(0)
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
    compat_guest_fs_bind(NULL);
    compat_guest_drives_close(drives);
    puts("PASS guest application explicit/PATH/extension/missing isolation");
    return 0;
}
