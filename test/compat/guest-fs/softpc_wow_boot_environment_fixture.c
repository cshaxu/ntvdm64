#include <windows.h>
#include "compat/include/guest_environment.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMPAT_GUEST_FS_TEST_CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;} } while(0)

static DWORD compat_guest_fs_test_module(HMODULE module, WCHAR *buf,DWORD cap)
{
    static const WCHAR image[]=L"D:\\Long Name\\SYSTEM32\\ntvdm.exe";
    if(module || cap<ARRAYSIZE(image))return 0;
    memcpy(buf,image,sizeof(image));
    return ARRAYSIZE(image)-1;
}
static DWORD compat_guest_fs_test_short_error;
static DWORD compat_guest_fs_test_short(PCSTR input,char *buf,DWORD cap)
{
    static const char root[]="D:\\LONGNA~1";
    if(compat_guest_fs_test_short_error){SetLastError(compat_guest_fs_test_short_error);return 0;}
    if(strcmp(input,"D:\\Long Name") || cap<sizeof(root))return 0;
    memcpy(buf,root,sizeof(root));
    return sizeof(root)-1;
}
#define GetModuleFileNameW compat_guest_fs_test_module
#define GetShortPathNameA compat_guest_fs_test_short
#define SetEnvironmentVariableA(...) abort()
#define SetEnvironmentVariableW(...) abort()
#include "../../../src/compat/guest-fs/roots.c"
#include "../../../src/compat/guest-fs/guest_environment.c"

int main(void)
{
    static const char input[]="PATH=C:\\Windows\0SYSTEMROOT=C:\\Windows\0";
    static const char expected[]="SYSTEMROOT=D:\\LONGNA~1";
    char *block,*original;
    WORD bytes, projected;
    bytes=sizeof(input);block=malloc(bytes);COMPAT_GUEST_FS_TEST_CHECK(block);
    memcpy(block,input,bytes);
    COMPAT_GUEST_FS_TEST_CHECK(mvdm_softpc_project_wow_initial_environment(&block,&bytes,0));
    COMPAT_GUEST_FS_TEST_CHECK(!strcmp(block,"PATH=C:\\Windows"));
    COMPAT_GUEST_FS_TEST_CHECK(!strcmp(block+strlen(block)+1,expected));
    COMPAT_GUEST_FS_TEST_CHECK(bytes==strlen("PATH=C:\\Windows")+1+strlen(expected)+2);
    COMPAT_GUEST_FS_TEST_CHECK(block[bytes-1]==0 && block[bytes-2]==0);
    projected=bytes;
    /* The replacement is CRT-owned, as cmdmisc's original free requires. */
    free(block);
    bytes=sizeof(input);block=malloc(bytes);COMPAT_GUEST_FS_TEST_CHECK(block);original=block;
    memcpy(block,input,bytes);
    compat_guest_fs_test_short_error=ERROR_PATH_NOT_FOUND;
    COMPAT_GUEST_FS_TEST_CHECK(!mvdm_softpc_project_wow_initial_environment(&block,&bytes,0));
    COMPAT_GUEST_FS_TEST_CHECK(GetLastError()==ERROR_PATH_NOT_FOUND && block==original && bytes==sizeof(input));
    COMPAT_GUEST_FS_TEST_CHECK(!memcmp(block,input,sizeof(input)));
    compat_guest_fs_test_short_error=0;
    --bytes;
    COMPAT_GUEST_FS_TEST_CHECK(!mvdm_softpc_project_wow_initial_environment(&block,&bytes,0));
    COMPAT_GUEST_FS_TEST_CHECK(GetLastError()==ERROR_INVALID_PARAMETER && block==original && bytes==sizeof(input)-1);
    COMPAT_GUEST_FS_TEST_CHECK(!memcmp(block,input,sizeof(input)));
    ++bytes;
    COMPAT_GUEST_FS_TEST_CHECK(!mvdm_softpc_project_wow_initial_environment(&block,NULL,0));
    COMPAT_GUEST_FS_TEST_CHECK(GetLastError()==ERROR_INVALID_PARAMETER && block==original);
    COMPAT_GUEST_FS_TEST_CHECK(!mvdm_softpc_project_wow_initial_environment(&block,&bytes,(WORD)(0x8000u-projected)));
    COMPAT_GUEST_FS_TEST_CHECK(GetLastError()==ERROR_BUFFER_OVERFLOW && block==original && bytes==sizeof(input));
    COMPAT_GUEST_FS_TEST_CHECK(!memcmp(block,input,sizeof(input)));
    COMPAT_GUEST_FS_TEST_CHECK(mvdm_softpc_project_wow_initial_environment(&block,&bytes,(WORD)(0x7fffu-projected)));
    COMPAT_GUEST_FS_TEST_CHECK(bytes==projected && !strcmp(block+strlen(block)+1,expected));
    free(block);
    puts("WOW-BOOT-ENVIRONMENT-PASS");
    return 0;
}
