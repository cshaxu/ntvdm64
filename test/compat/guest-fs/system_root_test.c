#include "compat/include/system_root.h"
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#define COMPAT_GUEST_FS_TEST_CHECK(x) do { if(!(x)) { \
    fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1; } } while(0)

int main(int argc,char **argv)
{
    WCHAR image[32768],root[32768],path[32768],tiny_wide[2];
    CHAR ansi[32768],tiny[2];
    PWSTR slash;
    DWORD count;
    size_t length;
    static PCWSTR invalid[]={NULL,L"",L"..",L"a\\..\\b",L".\\a",
        L"\\a",L"C:\\a",L"a\\",L"a//b"};
    unsigned int index;
    count=GetModuleFileNameW(NULL,image,ARRAYSIZE(image));
    COMPAT_GUEST_FS_TEST_CHECK(count && count<ARRAYSIZE(image));
    slash=wcsrchr(image,L'\\');COMPAT_GUEST_FS_TEST_CHECK(slash);
    if(slash==image+2 && image[1]==L':')slash[1]=0;else *slash=0;
    slash=wcsrchr(image,L'\\');COMPAT_GUEST_FS_TEST_CHECK(slash);
    if(slash==image+2 && image[1]==L':')slash[1]=0;else *slash=0;
    COMPAT_GUEST_FS_TEST_CHECK(SetEnvironmentVariableW(L"NtvdmSystemRoot",L"C:\\not-the-product"));
    COMPAT_GUEST_FS_TEST_CHECK(SetCurrentDirectoryW(L"C:\\"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_system_root_w(root,ARRAYSIZE(root))==ERROR_SUCCESS);
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(root,image));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_product_path_w(L"system32\\krnl386",path,ARRAYSIZE(path))==0);
    length=wcslen(root);
    COMPAT_GUEST_FS_TEST_CHECK(!wcsncmp(path,root,length));
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(path+length+(root[length-1]!=L'\\'),L"system32\\krnl386"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_system_root_w(tiny_wide,ARRAYSIZE(tiny_wide))==ERROR_INSUFFICIENT_BUFFER);
    COMPAT_GUEST_FS_TEST_CHECK(tiny_wide[0]==0);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_product_path_w(L"ntvdm.exe",tiny_wide,ARRAYSIZE(tiny_wide))==ERROR_INSUFFICIENT_BUFFER);
    COMPAT_GUEST_FS_TEST_CHECK(tiny_wide[0]==0);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_system_root_a(ansi,sizeof(ansi))==0);
    COMPAT_GUEST_FS_TEST_CHECK(NtvdmGetWindowsDirectoryA(ansi,sizeof(ansi))==strlen(ansi));
    COMPAT_GUEST_FS_TEST_CHECK(NtvdmGetWindowsDirectoryA(NULL,0)==strlen(ansi)+1);
    COMPAT_GUEST_FS_TEST_CHECK(NtvdmGetWindowsDirectoryA(tiny,sizeof(tiny))==strlen(ansi)+1 && tiny[0]==0);
    COMPAT_GUEST_FS_TEST_CHECK(NtvdmGetWindowsDirectoryW(path,ARRAYSIZE(path))==wcslen(root));
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(path,root));
    COMPAT_GUEST_FS_TEST_CHECK(argc==1 || (argc==2 && !_stricmp(ansi,argv[1])));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_product_path_a(L"ntvdm.exe",ansi,sizeof(ansi))==0);
    COMPAT_GUEST_FS_TEST_CHECK(strstr(ansi,"ntvdm.exe")!=NULL);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_product_path_a(L"ntvdm.exe",tiny,sizeof(tiny))==ERROR_INSUFFICIENT_BUFFER);
    COMPAT_GUEST_FS_TEST_CHECK(tiny[0]==0);
    count=NtvdmGetSystemDirectoryW(NULL,0);
    COMPAT_GUEST_FS_TEST_CHECK(count>0 && count<=ARRAYSIZE(path) && GetLastError()==ERROR_INSUFFICIENT_BUFFER);
    COMPAT_GUEST_FS_TEST_CHECK(NtvdmGetSystemDirectoryW(path,count)==count-1);
    COMPAT_GUEST_FS_TEST_CHECK(!wcsncmp(path,root,length) && !wcscmp(path+length+(root[length-1]!=L'\\'),L"system32"));
    count=NtvdmGetSystemDirectoryA(NULL,0);
    COMPAT_GUEST_FS_TEST_CHECK(count>0 && count<=sizeof(ansi) && GetLastError()==ERROR_INSUFFICIENT_BUFFER);
    COMPAT_GUEST_FS_TEST_CHECK(NtvdmGetSystemDirectoryA(ansi,count-1)==count && !ansi[0]);
    COMPAT_GUEST_FS_TEST_CHECK(NtvdmGetSystemDirectoryA(ansi,count)==count-1 && strlen(ansi)==count-1);
    for(index=0;index<ARRAYSIZE(invalid);++index) {
        path[0]=L'x';ansi[0]='x';
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_product_path_w(invalid[index],path,ARRAYSIZE(path))==ERROR_INVALID_PARAMETER);
        COMPAT_GUEST_FS_TEST_CHECK(path[0]==0);
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_product_path_a(invalid[index],ansi,sizeof(ansi))==ERROR_INVALID_PARAMETER);
        COMPAT_GUEST_FS_TEST_CHECK(ansi[0]==0);
    }
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_system_root_w(NULL,1)==ERROR_INVALID_PARAMETER);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_system_root_a(NULL,1)==ERROR_INVALID_PARAMETER);
    puts("COMMON-SYSTEM-ROOT-PASS");
    return 0;
}
