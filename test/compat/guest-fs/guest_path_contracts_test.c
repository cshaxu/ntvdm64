#include <nt.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "compat/include/guest_fs.h"
#define COMPAT_GUEST_FS_TEST_CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL %u: %s\n",__LINE__,#x);return 1;} } while(0)

static BOOL WINAPI compat_guest_fs_test_volume(PCWSTR path,PWSTR root,DWORD length)
{
    if(wcscmp(path,L"O:\\VA")){ SetLastError(ERROR_PATH_NOT_FOUND);return FALSE; }
    return !wcscpy_s(root,length,L"O:\\");
}

static BOOL WINAPI compat_guest_fs_test_info(PCWSTR root,PWSTR volume,DWORD cap,PDWORD id,PDWORD max_len,PDWORD flags,PWSTR name,DWORD size)
{
    (void)volume;(void)cap;(void)max_len;(void)flags;(void)name;(void)size;
    SetLastError(ERROR_NOT_READY);
    *id=7;
    return !wcscmp(root,L"O:\\");
}

static BOOL WINAPI compat_guest_fs_test_space(PCWSTR root,PDWORD sectors,PDWORD bytes,PDWORD unused,PDWORD count)
{
    *sectors=4; *bytes=512; *unused=2; *count=10;
    return !wcscmp(root,L"O:\\");
}

#define GetVolumePathNameW compat_guest_fs_test_volume
#define GetVolumeInformationW compat_guest_fs_test_info
#define GetDiskFreeSpaceW compat_guest_fs_test_space
#include "../../../src/compat/guest-fs/guest_fs.c"

static compat_guest_fs_drive_environment *compat_guest_fs_test_current;
static compat_guest_fs_drive_environment *compat_guest_fs_test_select_drive(void) { return compat_guest_fs_test_current; }

static int compat_guest_fs_test_directories(void)
{
    compat_guest_fs_drive_environment pair[2] = {0};
    WCHAR path[MAX_PATH];
    char value[8],before[32768],after[32768];
    DWORD prior=GetEnvironmentVariableA("=O:",before,sizeof before);
    compat_guest_fs_drive_provider(compat_guest_fs_test_select_drive);
    compat_guest_fs_test_current=&pair[0];
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_env_set("=O:","O:\\VA"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_env_set("=P:","P:\\ONE"));
    compat_guest_fs_test_current=&pair[1];
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_env_set("=o:","O:\\VB"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_directory(14,path) && !wcscmp(path,L"O:\\VB"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_env_get("=O:",NULL,0)==6);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_env_get("=O:",value,5)==6);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_env_get("=O:",value,6)==5 && !strcmp(value,"O:\\VB"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_env_set("=O:",NULL));
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_env_get("=O:",value,sizeof value) && GetLastError()==ERROR_ENVVAR_NOT_FOUND);
    compat_guest_fs_test_current=&pair[0];
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_env_get("=O:",value,sizeof value)==5 && !strcmp(value,"O:\\VA"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_directory(14,path) && !wcscmp(path,L"O:\\VA"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_env_get("=P:",value,sizeof value)==6 && !strcmp(value,"P:\\ONE"));
    COMPAT_GUEST_FS_TEST_CHECK(GetEnvironmentVariableA("=O:",after,sizeof after)==prior && (!prior || !strcmp(before,after)));
    compat_guest_fs_drive_provider(NULL);
    for(unsigned i=0;i<ARRAYSIZE(pair);i++)
        for(unsigned j=0;j<ARRAYSIZE(pair[i].value);j++)
            if(pair[i].value[j])HeapFree(GetProcessHeap(),0,pair[i].value[j]);
    return 0;
}

static unsigned compat_guest_fs_test_opens;
static HANDLE WINAPI compat_guest_fs_test_open(PCWSTR name,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES sa,DWORD mode,DWORD flags,HANDLE tmpl)
{
    ++compat_guest_fs_test_opens;
    if(wcscmp(name,L"CONOUT$") || access!=GENERIC_WRITE || share || sa || mode!=OPEN_EXISTING || flags || tmpl)return NULL;
    SetLastError(ERROR_ACCESS_DENIED);
    return INVALID_HANDLE_VALUE;
}

int main(void)
{
    DWORD id=0,sectors,bytes,unused,count;
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_test_directories());
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_define_dos_device_w(0,L"Q:",L"C:\\DATA") && GetLastError()==ERROR_NOT_SUPPORTED);
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_define_dos_device_w(DDD_REMOVE_DEFINITION,L"Q:",NULL) && GetLastError()==ERROR_NOT_SUPPORTED);
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_define_dos_device_w(0,L"Q",NULL) && GetLastError()==ERROR_INVALID_NAME);
    SetLastError(ERROR_ALREADY_EXISTS);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_volume_information_w(L"O:\\VA",NULL,0,&id,NULL,NULL,NULL,0) && id==7 && GetLastError()==ERROR_ALREADY_EXISTS);
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_get_volume_information_w(L"O:\\MISSING",NULL,0,&id,NULL,NULL,NULL,0) && GetLastError()==ERROR_PATH_NOT_FOUND);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_disk_free_space_w(L"O:\\VA",&sectors,&bytes,&unused,&count) && sectors==4 && bytes==512 && unused==2 && count==10);
    compat_guest_fs_open_provider(compat_guest_fs_test_open);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_open_w(L"CONOUT$",GENERIC_WRITE,0,NULL,OPEN_EXISTING,0,NULL)==INVALID_HANDLE_VALUE && GetLastError()==ERROR_ACCESS_DENIED);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_create_file_a("CONOUT$",GENERIC_WRITE,0,NULL,OPEN_EXISTING,0,NULL)==INVALID_HANDLE_VALUE && GetLastError()==ERROR_ACCESS_DENIED);
    compat_guest_fs_open_provider(NULL);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_opens==2);
    return 0;
}
