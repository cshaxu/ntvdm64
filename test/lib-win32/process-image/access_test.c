#include "lib-win32/process-image/native_image_interface.h"
#include <stdio.h>
#define LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(x) do { if (!(x)) { fprintf(stderr,"IMAGE_ACCESS_FAIL line=%d error=%lu\n",__LINE__,GetLastError()); return 1; } } while (0)
int main(void)
{
    WCHAR path[MAX_PATH+32];
    DWORD machine, subsystem;
    HANDLE self=GetCurrentProcess();
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_native_process_path(NULL,path,ARRAYSIZE(path))==ERROR_INVALID_HANDLE && !*path);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_native_process_path(self,path,2)==ERROR_INSUFFICIENT_BUFFER && !*path);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_native_process_image(NULL,&machine,&subsystem)==ERROR_INVALID_HANDLE);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!machine && !subsystem);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!lib_win32_process_image_native_process_image(self,&machine,&subsystem));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(machine==(sizeof(void *)==8 ? IMAGE_FILE_MACHINE_AMD64 : IMAGE_FILE_MACHINE_I386));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(subsystem==IMAGE_SUBSYSTEM_WINDOWS_CUI);
    DWORD count=GetModuleFileNameW(GetModuleHandleW(L"kernel32.dll"),path,ARRAYSIZE(path));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(count && count<ARRAYSIZE(path));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_native_image(path,&machine,&subsystem)==ERROR_BAD_EXE_FORMAT);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!machine && !subsystem);
    puts("IMAGE_ACCESS_PASS");
    return 0;
}
