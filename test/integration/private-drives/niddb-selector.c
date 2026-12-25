/* Production selector module + current original NIDDB object. */
#define wmain niddb_context_reference_main
#include "niddb-drive-context.c"
#undef wmain
#include "ntvdm-exe/softpc/guest_fs_instances.h"
DWORD fixture_select_context(compat_guest_fs_drives **);
DWORD compat_fs_GetFullPathNameOem(PCSTR,DWORD,PSTR,PSTR *);
static unsigned clone_calls,fail_clone;
static int fail_register,abnormal_exit,stale_search;
DWORD fixture_clone(compat_guest_fs_drives *source,compat_guest_fs_drives **output)
{
    if(++clone_calls==fail_clone){*output=NULL;return ERROR_NOT_ENOUGH_MEMORY;}
    return compat_guest_fs_drives_clone_context(source,output);
}
void **fixture_register(int bytes,void (*create)(void **),void (*retire)(void))
{
    return fail_register?NULL:NIDDB_Allocate_Instance_Data(bytes,create,retire);
}
static DWORD WINAPI foreign_selector(void *unused)
{
    char narrow[32];WCHAR path[32];(void)unused;
    if(compat_fs_GetFullPathNameOem("C:\\",32,narrow,NULL) || GetLastError()!=ERROR_ACCESS_DENIED)return 1;
    if(ntvdm_exe_guest_fs_instances_end(NTVDM_EXE_FS_IDLE_ONLY)!=ERROR_ACCESS_DENIED)return 2;
    if(compat_guest_fs_search_path_w(L"C:\\Windows",L"win.ini",NULL,32,path,NULL) || GetLastError()!=ERROR_ACCESS_DENIED)return 3;
    return 0;
}
static int search_current(char expected)
{
    WCHAR path[128];DWORD count;HANDLE file;char value;unsigned i;
    for(i=0;i<2;++i){
        if(!compat_guest_fs_search_path_w(i?L"Z:\\":NULL,L"relative.txt",NULL,128,path,NULL))return 0;
        if(path[0]!=(i?L'Z':L'C'))return 0;
        file=compat_guest_fs_open_w(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
        if(file==INVALID_HANDLE_VALUE)return 0;
        count=0;value=0;
        if(!ReadFile(file,&value,1,&count,NULL)){CloseHandle(file);return 0;}
        CloseHandle(file);if(count!=1 || value!=expected)return 0;
    }
    return 1;
}
int wmain(int argc,wchar_t **argv)
{
    compat_guest_fs_drives *base=NULL,*selected=NULL;
    char narrow[128];WCHAR root[2048],ini[2048],cwd[128];uint32_t a,b,reused;
    DWORD code;HANDLE thread=NULL;int result=1,active=0;
    if(argc<2 || argc>3)return 64;
    if(argc==3){
        if(!wcscmp(argv[2],L"--clone-fail"))fail_clone=2;
        else if(!wcscmp(argv[2],L"--register-fail"))fail_register=1;
        else if(!wcscmp(argv[2],L"--abnormal-exit"))abnormal_exit=1;
        else if(!wcscmp(argv[2],L"--stale-search"))stale_search=1;
        else return 64;
    }
    if(GetLogicalDrives()&(1u<<25))return 65;
    {
        WCHAR native[128];DWORD length,error;
        SetLastError(0);length=QueryDosDeviceW(L"Z:",native,128);error=GetLastError();
        printf("NIDDB_SELECTOR host-Z-query length=%lu error=%lu\n",length,error);
        if(length || error!=ERROR_FILE_NOT_FOUND)return 66;
    }
    swprintf_s(root,2048,L"%ls\\root",argv[1]);swprintf_s(ini,2048,L"%ls\\ntvdm64.ini",argv[1]);
    REQUIRE(CreateDirectoryW(root,NULL));REQUIRE(WritePrivateProfileStringW(L"Drives",L"C",root,ini));
    REQUIRE(compat_guest_fs_drives_open(ini,&base)==0);compat_guest_fs_bind(base);
    REQUIRE(compat_guest_fs_create_directory_w(L"C:\\one",NULL));REQUIRE(compat_guest_fs_create_directory_w(L"C:\\two",NULL));
    REQUIRE(compat_guest_fs_set_current_directory_w(L"C:\\"));
    code=ntvdm_exe_guest_fs_instances_begin(base);
    if(fail_register){
        REQUIRE(code==ERROR_NOT_ENOUGH_MEMORY);
        REQUIRE(!fixture_select_context(&selected) && selected==base);
        puts("NIDDB_SELECTOR registration-failure-no-publication=PASS");result=0;goto done;
    }
    REQUIRE(!code);REQUIRE(ntvdm_exe_guest_fs_instances_begin(base)==ERROR_ALREADY_INITIALIZED);
    thread=CreateThread(NULL,0,foreign_selector,NULL,0,NULL);REQUIRE(thread!=NULL);
    REQUIRE(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
    REQUIRE(GetExitCodeThread(thread,&code) && !code);CloseHandle(thread);thread=NULL;
    a=control(3,100);active=1;current_virtual_byte=(uint8_t)a;
    REQUIRE(ntvdm_exe_guest_fs_instances_end(NTVDM_EXE_FS_IDLE_ONLY)==ERROR_BUSY);
    REQUIRE(compat_guest_fs_set_current_directory_w(L"C:\\one") && write_current("A"));
    REQUIRE(compat_guest_fs_define_dos_device_w(0,L"Z:",L"C:\\one"));
    b=control(9,200);current_virtual_byte=(uint8_t)b;
    if(fail_clone){
        REQUIRE(!compat_fs_GetFullPathNameOem("C:\\",128,narrow,NULL) && GetLastError()==ERROR_NOT_ENOUGH_MEMORY);
        selected=base;REQUIRE(fixture_select_context(&selected)==ERROR_NOT_ENOUGH_MEMORY && !selected);
        REQUIRE(!compat_guest_fs_search_path_w(L"C:\\Windows",L"win.ini",NULL,128,cwd,NULL) && GetLastError()==ERROR_NOT_ENOUGH_MEMORY);
    }else{
        REQUIRE(compat_guest_fs_set_current_directory_w(L"C:\\two") && write_current("B"));
        REQUIRE(compat_guest_fs_define_dos_device_w(0,L"Z:",L"C:\\two"));
    }
    current_virtual_byte=(uint8_t)a;REQUIRE(read_alias('A') && search_current('A'));
    if(!fail_clone){current_virtual_byte=(uint8_t)b;REQUIRE(read_alias('B') && search_current('B'));}
    control(11,200);current_virtual_byte=(uint8_t)a;REQUIRE(read_alias('A'));
    if(stale_search){
        puts("NIDDB_SEARCH retired-slot must terminate before host lookup");fflush(stdout);
        current_virtual_byte=(uint8_t)b;
        compat_guest_fs_search_path_w(L"C:\\Windows",L"win.ini",NULL,128,cwd,NULL);
        puts("NIDDB_SEARCH INVALID_RETURN_FROM_RETIRED_SLOT");goto done;
    }
    reused=control(9,201);REQUIRE(reused==b);current_virtual_byte=(uint8_t)reused;
    REQUIRE(compat_fs_GetCurrentDirectoryOem(128,narrow)==3 && !strcmp(narrow,"C:\\"));
    REQUIRE(!fixture_select_context(&selected) && !(compat_guest_fs_drives_mask(selected)&(1u<<25)));
    REQUIRE(!compat_guest_fs_search_path_w(L"Z:\\",L"relative.txt",NULL,128,cwd,NULL));
    REQUIRE(!compat_guest_fs_search_path_w(L".",L"relative.txt",NULL,128,cwd,NULL));
    if(abnormal_exit){
        REQUIRE(!ntvdm_exe_guest_fs_instances_end(NTVDM_EXE_FS_WORKER_FINAL));
        REQUIRE(!NIDDB_is_active());
    }else control(5,100);
    active=0;
    REQUIRE(!ntvdm_exe_guest_fs_instances_end(NTVDM_EXE_FS_IDLE_ONLY));
    REQUIRE(!fixture_select_context(&selected) && selected==base);
    REQUIRE(!compat_guest_fs_search_path_w(L"C:\\Windows",L"win.ini",NULL,128,cwd,NULL));
    REQUIRE(!errors && !(GetLogicalDrives()&(1u<<25)));
    printf("NIDDB_SELECTOR automatic-switch=PASS actual-foreign-thread=PASS active-end-busy=PASS reuse=PASS clone-failure=%s\n",fail_clone?"PASS":"not-injected");
    if(abnormal_exit)puts("NIDDB_SELECTOR worker-final-active-retirement=PASS");
    puts("NIDDB_SEARCH per-instance-default-and-alias-readback foreign-thread clone-failure reuse-retirement=PASS");
    result=0;
done:
    if(thread)CloseHandle(thread);
    if(active)control(5,100);
    ntvdm_exe_guest_fs_instances_end(NTVDM_EXE_FS_IDLE_ONLY);compat_guest_fs_bind(NULL);compat_guest_fs_drives_close(base);
    return result;
}
