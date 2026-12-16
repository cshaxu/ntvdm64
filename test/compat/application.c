#include "compat/include/guest_application.h"
#include <stdio.h>
#include <wchar.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %u: %s\n",__LINE__,#x);return 1;}}while(0)
int wmain(int argc,WCHAR **argv)
{
    compat_guest_drives *drives=NULL;
    WCHAR output[32768];
    DWORD attributes;
    PWSTR command=NULL;
    CHECK(argc==2 || argc==3);
    if(argc==3){
        CHECK(compat_guest_drives_open(argv[1],&drives)==ERROR_NO_UNICODE_TRANSLATION);
        CHECK(!drives);
        puts("PASS unsupported INI BOM rejected without context");
        return 0;
    }
    CHECK(!compat_guest_drives_open(argv[1],&drives));
    CHECK(!compat_guest_drives_set_directory(drives,L"C:\\WORK"));
    CHECK(!compat_guest_application_resolve(drives,L"C:\\APP.EXE",NULL,output,ARRAYSIZE(output)));
    attributes=GetFileAttributesW(output);
    CHECK(attributes!=INVALID_FILE_ATTRIBUTES && !(attributes&FILE_ATTRIBUTE_DIRECTORY));
    CHECK(!compat_guest_application_resolve(drives,L"APP",L"C:\\",output,ARRAYSIZE(output)));
    CHECK(!compat_guest_application_resolve(drives,L"APP",L";\"C:\\WORK\";;\"C:\\\";",output,ARRAYSIZE(output)));
    CHECK(compat_guest_application_resolve(drives,L"APP",L"C:\\WORK",output,ARRAYSIZE(output))==ERROR_FILE_NOT_FOUND && !*output);
    CHECK(compat_guest_application_resolve(drives,L"C:\\MISSING.EXE",L"C:\\",output,ARRAYSIZE(output))==ERROR_FILE_NOT_FOUND);
    CHECK(!*output);
    CHECK(compat_guest_application_resolve(drives,L"APP",NULL,output,ARRAYSIZE(output))==ERROR_FILE_NOT_FOUND);
    CHECK(!*output);
    CHECK(!compat_guest_application_command(drives,L" \t\"C:\\APP.EXE\"  \"arg with spaces\" C:\\data & x",NULL,&command));
    CHECK(command[0]==L'"' && wcsstr(command,L"\"  \"arg with spaces\" C:\\data & x"));
    compat_guest_drives_free(command);command=NULL;
    CHECK(!compat_guest_application_command(drives,L"APP /x",L"C:\\",&command));
    CHECK(wcsstr(command,L"\" /x"));
    compat_guest_drives_free(command);command=NULL;
    CHECK(!compat_guest_application_command(drives,L" C:\\APP.EXE",NULL,&command));
    CHECK(command[0]==L'"' && wcsstr(command,L"APP.EXE\""));
    compat_guest_drives_free(command);command=NULL;
    CHECK(compat_guest_application_command(drives,L" \t",NULL,&command)==ERROR_INVALID_NAME && !command);
    CHECK(compat_guest_application_command(drives,L"C:\\MISSING.EXE untouched",NULL,&command)==ERROR_FILE_NOT_FOUND && !command);
    CHECK(compat_guest_application_command(drives,L"\"C:\\APP.EXE",NULL,&command)==ERROR_INVALID_NAME && !command);
    CHECK(GetFileAttributesW(L"C:\\Windows\\System32\\cmd.exe")!=INVALID_FILE_ATTRIBUTES);
    CHECK(compat_guest_application_command(drives,L"C:\\Windows\\System32\\cmd.exe /c echo hidden",NULL,&command)==ERROR_FILE_NOT_FOUND && !command);
    compat_guest_drives_close(drives);
    puts("PASS guest application explicit/PATH/extension/missing isolation");
    return 0;
}
