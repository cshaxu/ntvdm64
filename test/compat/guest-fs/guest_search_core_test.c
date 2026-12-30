#define WIN32_LEAN_AND_MEAN
#include <nt.h>
#include <stdio.h>
#include <wchar.h>
#include "compat/guest-fs/guest_fs.c"
#define COMPAT_GUEST_FS_TEST_CHECK(x) do{if(!(x)){printf("FAIL line=%u error=%lu\n",__LINE__,GetLastError());goto done;}}while(0)
static BOOL compat_guest_fs_test_put(PCWSTR path,char value){
    DWORD n;BOOL ok;HANDLE f=compat_guest_fs_open_w(path,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    if(f==INVALID_HANDLE_VALUE)return FALSE;
    ok=WriteFile(f,&value,1,&n,NULL)&&n==1;CloseHandle(f);return ok;
}
static BOOL compat_guest_fs_test_get(PCWSTR path,char expected){
    DWORD n;char v;BOOL ok;HANDLE f=compat_guest_fs_open_w(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if(f==INVALID_HANDLE_VALUE)return FALSE;
    ok=ReadFile(f,&v,1,&n,NULL)&&n==1&&v==expected;CloseHandle(f);return ok;
}
int wmain(int argc,wchar_t **argv){
    WCHAR root[2048],moved[2048],ini[2048],out[2048],before[2048],after[2048],*part;
    WCHAR drive[2]={0};
    compat_guest_fs_drives *d=NULL;DWORD n;int result=1;BOOL renamed=FALSE;
    if(argc!=3 || !argv[2][0] || argv[2][1]!=L':')return 64;
    drive[0]=argv[2][0];
    unit_witness(argv[2]);
    swprintf_s(root,2048,L"%ls\\root",argv[1]);swprintf_s(ini,2048,L"%ls\\ntvdm64.ini",argv[1]);
    COMPAT_GUEST_FS_TEST_CHECK(GetFileAttributesW(argv[2])!=INVALID_FILE_ATTRIBUTES);
    COMPAT_GUEST_FS_TEST_CHECK(GetCurrentDirectoryW(2048,before));COMPAT_GUEST_FS_TEST_CHECK(CreateDirectoryW(root,NULL));
    COMPAT_GUEST_FS_TEST_CHECK(WritePrivateProfileStringW(L"Drives",L"C",root,ini));
    COMPAT_GUEST_FS_TEST_CHECK(WritePrivateProfileStringW(L"Drives",L"D",root,ini));
    COMPAT_GUEST_FS_TEST_CHECK(WritePrivateProfileStringW(L"Drives",drive,root,ini));
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_drives_open(ini,&d));
    compat_guest_fs_bind(d);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_create_directory_w(L"C:\\one",NULL));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_create_directory_w(L"C:\\two",NULL));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_put(L"C:\\one\\tool.exe",'A'));COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_put(L"C:\\two\\tool.exe",'B'));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_set_current_directory_w(L"C:\\two"));
    n=compat_guest_fs_search_path_w(L"C:\\absent;C:\\one;C:\\two",L"tool",L".exe",2048,out,&part);
    COMPAT_GUEST_FS_TEST_CHECK(n==15&&!wcscmp(out,L"C:\\one\\tool.exe")&&part==out+7&&compat_guest_fs_test_get(out,'A'));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_search_path_w(L"C:",L"tool",L".exe",2048,out,NULL));
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(out,L"C:\\two\\tool.exe")&&compat_guest_fs_test_get(out,'B'));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_search_path_w(L"D:\\one",L"tool.exe",L".ignored",2048,out,NULL));
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(out,L"D:\\one\\tool.exe")&&compat_guest_fs_test_get(out,'A'));
    n=compat_guest_fs_search_path_w(L"D:\\one",L"tool.exe",NULL,0,NULL,&part);
    COMPAT_GUEST_FS_TEST_CHECK(n==16&&part==NULL);out[0]=L'!';part=out;
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_search_path_w(L"D:\\one",L"tool.exe",NULL,1,out,&part)==n&&out[0]==L'!'&&part==NULL);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_create_directory_w(L"C:\\one\\directory.exe",NULL));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_search_path_w(L"C:\\one",L"directory.exe",NULL,2048,out,NULL));
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(out,L"C:\\one\\directory.exe"));
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_search_path_w(L"",L"tool.exe",NULL,2048,out,NULL));
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_search_path_w(L"C:\\absent;",L"tool.exe",NULL,2048,out,NULL));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_search_path_w(L";C:\\absent",L"tool.exe",NULL,2048,out,NULL)&&compat_guest_fs_test_get(out,'B'));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_search_path_w(L"C:\\absent;;C:\\one",L"tool.exe",NULL,2048,out,NULL)&&compat_guest_fs_test_get(out,'B'));
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_search_path_w(L"C:\\absent",L"one\\tool.exe",NULL,2048,out,NULL));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_search_path_w(L"C:\\",L"one\\tool",L".exe",2048,out,NULL)&&compat_guest_fs_test_get(out,'A'));
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_search_path_w(L"C:\\",argv[2],NULL,2048,out,NULL));
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_search_list(NULL,L"tool.exe",NULL,2048,out,NULL,FALSE)&&GetLastError()==ERROR_INVALID_PARAMETER);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_search_path_w(L"C:\\missing",L"C:\\one\\tool",L".exe",2048,out,NULL)&&compat_guest_fs_test_get(out,'A'));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_put(L"C:\\one\\" L"\x03a9.exe",'U'));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_search_path_w(L"C:\\one",L"\x03a9",L".exe",2048,out,NULL)&&compat_guest_fs_test_get(out,'U'));
    wcscpy_s(out,2048,L"C:\\two\\tool.exe");
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_search_path_w(L"C:\\one",out,NULL,2048,out,&part)&&compat_guest_fs_test_get(out,'B'));
    swprintf_s(moved,2048,L"%ls.off",root);
    COMPAT_GUEST_FS_TEST_CHECK(MoveFileW(root,moved));renamed=TRUE;
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_search_path_w(L"C:\\",argv[2],NULL,2048,out,NULL));
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_search_path_w(L"C:\\one",L"tool.exe",NULL,2048,out,NULL));
    COMPAT_GUEST_FS_TEST_CHECK(MoveFileW(moved,root));renamed=FALSE;
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_search_path_w(L"C:\\one",L"tool.exe",NULL,2048,out,NULL)&&compat_guest_fs_test_get(out,'A'));
    COMPAT_GUEST_FS_TEST_CHECK(GetCurrentDirectoryW(2048,after)&&!wcscmp(before,after));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_search_path_w(L"\"C:\\one\";C:\\one",L"tool.exe",NULL,2048,out,NULL)&&compat_guest_fs_test_get(out,'A'));
    puts("SEARCH_CORE explicit-list order guest-name capacity cwd hidden-host unicode overlap target-disappearance empty-items relative-name directory=PASS");result=0;
done:
    if(renamed && !MoveFileW(moved,root))result=2;
    compat_guest_fs_bind(NULL);
    compat_guest_fs_drives_close(d);return result;
}
