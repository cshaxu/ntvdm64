#include "lib-win32/process-image/image_interface.h"
#include <stdio.h>
#include <wchar.h>
#include "lib-win32/process-image/native_image_interface.h"
#define LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(x) do{if(!(x)){fprintf(stderr,"IMAGE TEST FAIL line=%d error=%lu\n",__LINE__,GetLastError());return 1;}}while(0)
#ifdef _WIN64
/* A suspended process must stay queryable at either width before its
 * first instruction. Repeated lookups must not leak process handles. */
static BOOL lib_win32_process_image_test_suspended(PCWSTR application, DWORD expected)
{
    STARTUPINFOW startup={.cb=sizeof(startup)};
    PROCESS_INFORMATION child={0};
    WCHAR path[MAX_PATH+32];
    DWORD before,after,machine,subsystem;
    if (!CreateProcessW(application,NULL,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
            NULL,NULL,&startup,&child)) return FALSE;
    BOOL valid=GetProcessHandleCount(GetCurrentProcess(),&before) &&
        !lib_win32_process_image_native_process_path(child.hProcess,path,ARRAYSIZE(path)) &&
        !lib_win32_process_image_native_image(path,&machine,&subsystem) && machine==expected &&
        lib_win32_process_image_native_process_path(child.hProcess,path,2)==ERROR_INSUFFICIENT_BUFFER && !path[0];
    for (unsigned i=0; valid && i<32; ++i)
        valid=!lib_win32_process_image_native_process_image(child.hProcess,&machine,&subsystem) &&
            machine==expected && subsystem==IMAGE_SUBSYSTEM_WINDOWS_CUI;
    valid=valid && GetProcessHandleCount(GetCurrentProcess(),&after) && before==after &&
        WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT;
    if (!TerminateProcess(child.hProcess,0) || WaitForSingleObject(child.hProcess,10000)!=WAIT_OBJECT_0) valid=FALSE;
    CloseHandle(child.hThread);
    CloseHandle(child.hProcess);
    return valid;
}
#endif
int main(void)
{
    WCHAR self[MAX_PATH];WORD machine=0; DWORD image_machine=0,subsystem=0;
    WORD expected=sizeof(void *)==8?IMAGE_FILE_MACHINE_AMD64:IMAGE_FILE_MACHINE_I386;
    WORD other=sizeof(void *)==8?IMAGE_FILE_MACHINE_I386:IMAGE_FILE_MACHINE_AMD64;
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(GetModuleFileNameW(NULL,self,MAX_PATH));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_machine(NULL,&machine)==ERROR_INVALID_PARAMETER);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_machine(GetCurrentProcess(),NULL)==ERROR_INVALID_PARAMETER);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!lib_win32_process_image_machine(GetCurrentProcess(),&machine) && machine==expected);
    DWORD before,after;
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!lib_win32_process_image_native_image(self,&image_machine,&subsystem));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(image_machine==expected && image_machine!=other);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(subsystem==IMAGE_SUBSYSTEM_WINDOWS_CUI);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_native_image(L"?:\\invalid\\missing.exe",&image_machine,&subsystem)!=ERROR_SUCCESS);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!image_machine && !subsystem);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_native_image(NULL,&image_machine,&subsystem)==ERROR_INVALID_PARAMETER);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_native_image(L"",&image_machine,&subsystem)==ERROR_INVALID_PARAMETER);
#ifdef _WIN64
    /* Examine the installed PE headers without launching either program. */
    WCHAR image[MAX_PATH];
    UINT count=GetSystemDirectoryW(image,ARRAYSIZE(image));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(count && count<ARRAYSIZE(image) && !wcscat_s(image,ARRAYSIZE(image),L"\\notepad.exe"));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!lib_win32_process_image_native_image(image,&image_machine,&subsystem));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(image_machine==IMAGE_FILE_MACHINE_AMD64 && subsystem==IMAGE_SUBSYSTEM_WINDOWS_GUI);
    count=GetSystemWow64DirectoryW(image,ARRAYSIZE(image));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(count && count<ARRAYSIZE(image) && !wcscat_s(image,ARRAYSIZE(image),L"\\cmd.exe"));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!lib_win32_process_image_native_image(image,&image_machine,&subsystem));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(image_machine==IMAGE_FILE_MACHINE_I386 && subsystem==IMAGE_SUBSYSTEM_WINDOWS_CUI);
#endif
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && after==before);
#ifdef _WIN64
    /* Process creation initializes OS handles outside the image-query contract.
     * Each child has its own repeated-query handle baseline. */
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_suspended(image,IMAGE_FILE_MACHINE_I386));
    count=GetSystemDirectoryW(image,ARRAYSIZE(image));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(count && count<ARRAYSIZE(image) && !wcscat_s(image,ARRAYSIZE(image),L"\\cmd.exe"));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_suspended(image,IMAGE_FILE_MACHINE_AMD64));
#endif
    HANDLE file=CreateFileW(self,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,0,NULL);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(file!=INVALID_HANDLE_VALUE);
    HANDLE mapping=CreateFileMappingW(file,NULL,PAGE_READONLY|SEC_IMAGE,0,0,NULL);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(mapping!=NULL);CloseHandle(mapping);CloseHandle(file);
    printf("PROCESS_IMAGE_PASS bits=%u subsystem=%u\n",(unsigned)(sizeof(void *)*8),subsystem);
    return 0;
}
