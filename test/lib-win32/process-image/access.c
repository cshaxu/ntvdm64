#include "lib-win32/process-image/native_image.h"
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"IMAGE_ACCESS_FAIL line=%d error=%lu\n",__LINE__,GetLastError()); return 1; } } while (0)
int main(void)
{
    WCHAR path[MAX_PATH+32];
    DWORD machine, subsystem;
    HANDLE self=GetCurrentProcess();
    CHECK(win32_native_process_path(NULL,path,ARRAYSIZE(path))==ERROR_INVALID_HANDLE && !*path);
    CHECK(win32_native_process_path(self,path,2)==ERROR_INSUFFICIENT_BUFFER && !*path);
    CHECK(win32_native_process_image(NULL,&machine,&subsystem)==ERROR_INVALID_HANDLE);
    CHECK(!machine && !subsystem);
    CHECK(!win32_native_process_image(self,&machine,&subsystem));
    CHECK(machine==(sizeof(void *)==8 ? IMAGE_FILE_MACHINE_AMD64 : IMAGE_FILE_MACHINE_I386));
    CHECK(subsystem==IMAGE_SUBSYSTEM_WINDOWS_CUI);
    DWORD count=GetModuleFileNameW(GetModuleHandleW(L"kernel32.dll"),path,ARRAYSIZE(path));
    CHECK(count && count<ARRAYSIZE(path));
    CHECK(win32_native_image(path,&machine,&subsystem)==ERROR_BAD_EXE_FORMAT);
    CHECK(!machine && !subsystem);
    puts("IMAGE_ACCESS_PASS");
    return 0;
}
