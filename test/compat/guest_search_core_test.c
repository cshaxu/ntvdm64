#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include "compat/include/guest_files.h"
#define CHECK(x) do{if(!(x)){printf("FAIL line=%u error=%lu\n",__LINE__,GetLastError());goto done;}}while(0)
static BOOL put(compat_guest_drives *d,PCWSTR path,char value){
    DWORD n;BOOL ok;HANDLE f=compat_guest_file_open(d,NULL,path,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL,FALSE);
    if(f==INVALID_HANDLE_VALUE)return FALSE;
    ok=WriteFile(f,&value,1,&n,NULL)&&n==1;CloseHandle(f);return ok;
}
static BOOL get(compat_guest_drives *d,PCWSTR path,char expected){
    DWORD n;char v;BOOL ok;HANDLE f=compat_guest_file_open(d,NULL,path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL,FALSE);
    if(f==INVALID_HANDLE_VALUE)return FALSE;
    ok=ReadFile(f,&v,1,&n,NULL)&&n==1&&v==expected;CloseHandle(f);return ok;
}
int wmain(int argc,wchar_t **argv){
    WCHAR root[2048],moved[2048],ini[2048],out[2048],before[2048],after[2048],*part;
    WCHAR drive[2]={0};
    compat_guest_drives *d=NULL;DWORD n;int result=1;BOOL renamed=FALSE;
    if(argc!=3 || !argv[2][0] || argv[2][1]!=L':')return 64;
    drive[0]=argv[2][0];
    swprintf_s(root,2048,L"%ls\\root",argv[1]);swprintf_s(ini,2048,L"%ls\\ntvdm64.ini",argv[1]);
    CHECK(GetFileAttributesW(argv[2])!=INVALID_FILE_ATTRIBUTES);
    CHECK(GetCurrentDirectoryW(2048,before));CHECK(CreateDirectoryW(root,NULL));
    CHECK(WritePrivateProfileStringW(L"Drives",L"C",root,ini));
    CHECK(WritePrivateProfileStringW(L"Drives",L"D",root,ini));
    CHECK(WritePrivateProfileStringW(L"Drives",drive,root,ini));
    CHECK(!compat_guest_drives_open(ini,&d));
    CHECK(compat_guest_directory_create(d,L"C:\\one",NULL));
    CHECK(compat_guest_directory_create(d,L"C:\\two",NULL));
    CHECK(put(d,L"C:\\one\\tool.exe",'A'));CHECK(put(d,L"C:\\two\\tool.exe",'B'));
    CHECK(!compat_guest_drives_set_directory(d,L"C:\\two"));
    n=compat_guest_search_path_list(d,L"C:\\absent;C:\\one;C:\\two",L"tool",L".exe",2048,out,&part);
    CHECK(n==15&&!wcscmp(out,L"C:\\one\\tool.exe")&&part==out+7&&get(d,out,'A'));
    CHECK(compat_guest_search_path_list(d,L"C:",L"tool",L".exe",2048,out,NULL));
    CHECK(!wcscmp(out,L"C:\\two\\tool.exe")&&get(d,out,'B'));
    CHECK(compat_guest_search_path_list(d,L"D:\\one",L"tool.exe",L".ignored",2048,out,NULL));
    CHECK(!wcscmp(out,L"D:\\one\\tool.exe")&&get(d,out,'A'));
    n=compat_guest_search_path_list(d,L"D:\\one",L"tool.exe",NULL,0,NULL,&part);
    CHECK(n==16&&part==NULL);out[0]=L'!';part=out;
    CHECK(compat_guest_search_path_list(d,L"D:\\one",L"tool.exe",NULL,1,out,&part)==n&&out[0]==L'!'&&part==NULL);
    CHECK(compat_guest_directory_create(d,L"C:\\one\\directory.exe",NULL));
    CHECK(compat_guest_search_path_list(d,L"C:\\one",L"directory.exe",NULL,2048,out,NULL));
    CHECK(!wcscmp(out,L"C:\\one\\directory.exe"));
    CHECK(!compat_guest_search_path_list(d,L"",L"tool.exe",NULL,2048,out,NULL));
    CHECK(!compat_guest_search_path_list(d,L"C:\\absent;",L"tool.exe",NULL,2048,out,NULL));
    CHECK(compat_guest_search_path_list(d,L";C:\\absent",L"tool.exe",NULL,2048,out,NULL)&&get(d,out,'B'));
    CHECK(compat_guest_search_path_list(d,L"C:\\absent;;C:\\one",L"tool.exe",NULL,2048,out,NULL)&&get(d,out,'B'));
    CHECK(!compat_guest_search_path_list(d,L"C:\\absent",L"one\\tool.exe",NULL,2048,out,NULL));
    CHECK(compat_guest_search_path_list(d,L"C:\\",L"one\\tool",L".exe",2048,out,NULL)&&get(d,out,'A'));
    CHECK(!compat_guest_search_path_list(d,L"C:\\",argv[2],NULL,2048,out,NULL));
    CHECK(!compat_guest_search_path_list(d,NULL,L"tool.exe",NULL,2048,out,NULL)&&GetLastError()==ERROR_INVALID_PARAMETER);
    CHECK(compat_guest_search_path_list(d,L"C:\\missing",L"C:\\one\\tool",L".exe",2048,out,NULL)&&get(d,out,'A'));
    CHECK(put(d,L"C:\\one\\" L"\x03a9.exe",'U'));
    CHECK(compat_guest_search_path_list(d,L"C:\\one",L"\x03a9",L".exe",2048,out,NULL)&&get(d,out,'U'));
    wcscpy_s(out,2048,L"C:\\two\\tool.exe");
    CHECK(compat_guest_search_path_list(d,L"C:\\one",out,NULL,2048,out,&part)&&get(d,out,'B'));
    swprintf_s(moved,2048,L"%ls.off",root);
    CHECK(MoveFileW(root,moved));renamed=TRUE;
    CHECK(!compat_guest_search_path_list(d,L"C:\\",argv[2],NULL,2048,out,NULL));
    CHECK(!compat_guest_search_path_list(d,L"C:\\one",L"tool.exe",NULL,2048,out,NULL));
    CHECK(MoveFileW(moved,root));renamed=FALSE;
    CHECK(compat_guest_search_path_list(d,L"C:\\one",L"tool.exe",NULL,2048,out,NULL)&&get(d,out,'A'));
    CHECK(GetCurrentDirectoryW(2048,after)&&!wcscmp(before,after));
    CHECK(compat_guest_search_path_list(d,L"\"C:\\one\";C:\\one",L"tool.exe",NULL,2048,out,NULL)&&get(d,out,'A'));
    puts("SEARCH_CORE explicit-list order guest-name capacity cwd hidden-host unicode overlap target-disappearance empty-items relative-name directory=PASS");result=0;
done:
    if(renamed && !MoveFileW(moved,root))result=2;
    compat_guest_drives_close(d);return result;
}
