#define WIN32_LEAN_AND_MEAN
#include <nt.h>
#include <winternl.h>
#include <stdio.h>
#include <wchar.h>
#include <stdlib.h>
#include "compat/include/guest_fs.h"
#include "compat/guest-fs/guest_device_map_interface.h"

#define COMPAT_GUEST_FS_TEST_CHECK(expression) do { if(!(expression)) { \
    printf("FAIL line=%u error=%lu\n",__LINE__,GetLastError()); goto done; } } while(0)

static BOOL compat_guest_fs_test_write_file(PCWSTR path,const void *data,DWORD size)
{
    HANDLE file=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,0,NULL);
    DWORD written=0;BOOL ok;
    if(file==INVALID_HANDLE_VALUE)return FALSE;
    ok=WriteFile(file,data,size,&written,NULL) && written==size;
    CloseHandle(file);return ok;
}

static BOOL compat_guest_fs_test_narrow_path_contract(compat_guest_fs_drives *owner)
{
    compat_guest_fs_drives *context=NULL;
    CHAR output[MAX_PATH],small[2]={'x','y'},*part=NULL;
    WCHAR host_before[MAX_PATH],host_after[MAX_PATH];
    DWORD length,serial;BOOL result=FALSE;
    COMPAT_GUEST_FS_TEST_CHECK(GetCurrentDirectoryW(MAX_PATH,host_before));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_drives_clone_context(owner,&context)==0);
    compat_guest_fs_bind(context);
    if(GetEnvironmentVariableA("SystemDrive",output,sizeof(output))==2 && !_stricmp(output,"C:")){
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_temp_env("SystemRoot",NULL,0)==4);
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_temp_env("SystemRoot",output,sizeof(output))==3 && !_stricmp(output,"C:\\"));
    }
    COMPAT_GUEST_FS_TEST_CHECK(compat_fs_SetCurrentDirectoryOem("C:\\sub"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_fs_GetCurrentDirectoryOem(MAX_PATH,output)==6 && !strcmp(output,"C:\\sub"));
    length=compat_fs_GetFullPathNameOem("..\\probe.txt",0,NULL,&part);
    COMPAT_GUEST_FS_TEST_CHECK(length==13 && part==NULL);
    COMPAT_GUEST_FS_TEST_CHECK(compat_fs_GetFullPathNameOem("..\\probe.txt",2,small,&part)==length);
    COMPAT_GUEST_FS_TEST_CHECK(small[0]=='x' && small[1]=='y' && part==NULL);
    strcpy_s(output,MAX_PATH,"..\\probe.txt");
    COMPAT_GUEST_FS_TEST_CHECK(compat_fs_GetFullPathNameOem(output,MAX_PATH,output,&part)==12);
    COMPAT_GUEST_FS_TEST_CHECK(!strcmp(output,"C:\\probe.txt") && part==output+3);
    COMPAT_GUEST_FS_TEST_CHECK(compat_fs_GetShortPathNameA("C:\\sub",output,MAX_PATH)==6);
    COMPAT_GUEST_FS_TEST_CHECK(!strcmp(output,"C:\\sub"));
    COMPAT_GUEST_FS_TEST_CHECK(!compat_fs_SetCurrentDirectoryOem("C:\\missing-dir"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_fs_GetCurrentDirectoryOem(MAX_PATH,output)==6 && !strcmp(output,"C:\\sub"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_volume_information_w(L"C:\\",NULL,0,&serial,NULL,NULL,NULL,0));
    COMPAT_GUEST_FS_TEST_CHECK(GetCurrentDirectoryW(MAX_PATH,host_after) && !wcscmp(host_before,host_after));
    puts("oem-ansi-path-results-sizing-alias-cwd-volume-and-host-cwd-preserved=PASS");
    result=TRUE;
done:
    compat_guest_fs_bind(NULL);compat_guest_fs_drives_close(context);return result;
}

static BOOL compat_guest_fs_test_temp_name_contract(compat_guest_fs_drives *drives)
{
    WCHAR first[MAX_PATH]={0},second[MAX_PATH]={0},named[MAX_PATH],short_name[MAX_PATH];
    CHAR narrow[MAX_PATH]={0},contents[4];DWORD count,flags;
    SECURITY_ATTRIBUTES security={sizeof(security),NULL,TRUE};
    HANDLE writer=INVALID_HANDLE_VALUE,reader=INVALID_HANDLE_VALUE;
    BOOL result=FALSE;
    compat_guest_fs_bind(drives);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_temp_file_name_w(L"C:\\sub",L"scs",0,first));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_temp_file_name_w(L"C:\\sub",L"scs",0,second));
    COMPAT_GUEST_FS_TEST_CHECK(wcscmp(first,second) && !wcsncmp(first,L"C:\\sub\\scs",10));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_temp_file_name_w(L"C:\\sub",L"scs",0x1234,named)==0x1234);
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(named,L"C:\\sub\\scs1234.tmp"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_file_attributes_w(named)==INVALID_FILE_ATTRIBUTES);
    writer=compat_guest_fs_open_w(first,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
        &security,OPEN_EXISTING,FILE_ATTRIBUTE_TEMPORARY,NULL);
    COMPAT_GUEST_FS_TEST_CHECK(writer!=INVALID_HANDLE_VALUE);
    COMPAT_GUEST_FS_TEST_CHECK(GetHandleInformation(writer,&flags) && (flags&HANDLE_FLAG_INHERIT));
    COMPAT_GUEST_FS_TEST_CHECK(WriteFile(writer,"CONF",4,&count,NULL) && count==4);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_short_path_name_w(first,short_name,MAX_PATH));
    reader=compat_guest_fs_open_w(short_name,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,
        NULL,OPEN_EXISTING,0,NULL);
    COMPAT_GUEST_FS_TEST_CHECK(reader!=INVALID_HANDLE_VALUE);
    COMPAT_GUEST_FS_TEST_CHECK(ReadFile(reader,contents,4,&count,NULL) && count==4 && !memcmp(contents,"CONF",4));
    CloseHandle(reader);reader=INVALID_HANDLE_VALUE;
    CloseHandle(writer);writer=INVALID_HANDLE_VALUE;
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_temp_file_name_a("C:\\sub","scs",0,narrow));
    COMPAT_GUEST_FS_TEST_CHECK(!strncmp(narrow,"C:\\sub\\scs",10));
    COMPAT_GUEST_FS_TEST_CHECK(compat_fs_DeleteFileA(narrow));narrow[0]=0;
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_delete_file_w(first));first[0]=0;
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_delete_file_w(second));second[0]=0;
    wcscpy_s(named,MAX_PATH,L"untouched");
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_get_temp_file_name_w(L"C:\\absent-temp-dir",L"scs",0,named));
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(named,L"untouched"));
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_get_temp_file_name_w(L"C:\\Windows",L"scs",0,named));
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(named,L"untouched"));
    puts("scratch-host-producer-guest-name-reader-short-path-delete=PASS");
    puts("scratch-missing-directory-no-host-fallback=PASS");
    puts("temp-name-ABI-create-name-only-short-reopen-and-missing-directory=PASS");
    result=TRUE;
done:
    if(reader!=INVALID_HANDLE_VALUE)CloseHandle(reader);
    if(writer!=INVALID_HANDLE_VALUE)CloseHandle(writer);
    if(first[0])compat_guest_fs_delete_file_w(first);
    if(second[0])compat_guest_fs_delete_file_w(second);
    if(narrow[0])compat_fs_DeleteFileA(narrow);
    compat_guest_fs_bind(NULL);
    return result;
}

static BOOL compat_guest_fs_test_shared_map_contexts(compat_guest_fs_drives *owner)
{
    compat_guest_fs_drives *first=NULL,*second=NULL;
    WCHAR guest[MAX_PATH],host[MAX_PATH];BOOL result=FALSE;
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_drives_clone_context(owner,&first)==0);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_drives_clone_context(first,&second)==0);
    compat_guest_fs_bind(first);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_set_current_directory_w(L"C:\\sub"));
    compat_guest_fs_bind(second);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_set_current_directory_w(L"D:\\"));
    compat_guest_fs_bind(first);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_path_pair(L"probe.txt",guest,host));
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(guest,L"C:\\sub\\probe.txt"));
    compat_guest_fs_bind(second);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_path_pair(L"probe.txt",guest,host));
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(guest,L"D:\\probe.txt"));
    compat_guest_fs_drives_close(first);first=NULL;
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_path_pair(L"C:probe.txt",guest,host));
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(guest,L"C:\\probe.txt"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_set_current_directory_w(L"C:\\sub"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_set_current_directory_w(L"D:\\"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_path_pair(L"C:\\missing",guest,host));
    COMPAT_GUEST_FS_TEST_CHECK(!SetCurrentDirectoryW(host));
    DWORD expected=GetLastError();
    SetLastError(ERROR_SUCCESS);
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_set_current_directory_w(L"C:\\missing") && GetLastError()==expected);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_current_directory_w(MAX_PATH,guest) && !wcscmp(guest,L"D:\\"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_path_pair(L"C:probe.txt",guest,host));
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(guest,L"C:\\sub\\probe.txt"));
    puts("failed-set-preserves-default-and-drive-relative-path=PASS");
    puts("shared-map-independent-cwd-and-parent-context-retirement=PASS");
    result=TRUE;
done:
    compat_guest_fs_bind(NULL);
    compat_guest_fs_drives_close(first);compat_guest_fs_drives_close(second);
    return result;
}

static BOOL compat_guest_fs_test_path_api_contract(compat_guest_fs_drives *owner)
{
    compat_guest_fs_drives *context=NULL;
    WCHAR value[128]=L"unchanged",small[2]={L'X',0};PWSTR part=(PWSTR)1;
    DWORD need;BOOL result=FALSE;
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_drives_clone_context(owner,&context)==0);
    compat_guest_fs_bind(context);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_set_current_directory_w(L"C:\\sub"));
    need=compat_guest_fs_get_full_path_name_w(L"file.txt",0,NULL,&part);
    COMPAT_GUEST_FS_TEST_CHECK(need==16 && !part);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_full_path_name_w(L"file.txt",2,small,&part)==need);
    COMPAT_GUEST_FS_TEST_CHECK(small[0]==L'X' && !part);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_full_path_name_w(L"file.txt",128,value,&part)==15);
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(value,L"C:\\sub\\file.txt") && part==value+7);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_full_path_name_w(value,128,value,&part)==15);
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(value,L"C:\\sub\\file.txt"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_current_directory_w(0,NULL)==7);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_current_directory_w(128,value)==6 && !wcscmp(value,L"C:\\sub"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_full_path_name_w(L"C:\\",128,value,&part)==3 && !part);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_full_path_name_w(L"file.txt",128,NULL,&part)==0 && GetLastError()==ERROR_INVALID_PARAMETER);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_short_path_name_w(L"C:\\sub",value,128)==6 && !wcscmp(value,L"C:\\sub"));
    puts("path-api-sizing-aliasing-filepart-and-guest-only-output=PASS");
    result=TRUE;
done:
    compat_guest_fs_bind(NULL);compat_guest_fs_drives_close(context);return result;
}

static unsigned compat_guest_fs_test_provider_calls;
static WCHAR compat_guest_fs_test_provider_path[32768];
static DWORD compat_guest_fs_test_provider_first_access,compat_guest_fs_test_provider_second_access;
static BOOL compat_guest_fs_test_provider_same_path;
static HANDLE WINAPI compat_guest_fs_test_open_contract_provider(LPCWSTR name,DWORD access,DWORD share,
    LPSECURITY_ATTRIBUTES security,DWORD disposition,DWORD flags,HANDLE template_file)
{
    (void)share;(void)security;(void)disposition;(void)flags;(void)template_file;
    ++compat_guest_fs_test_provider_calls;
    if(compat_guest_fs_test_provider_calls==1){
        wcscpy_s(compat_guest_fs_test_provider_path,32768,name);compat_guest_fs_test_provider_first_access=access;
        /* Reentrant guest CWD change between OEM's access attempts. */
        if(!compat_guest_fs_set_current_directory_w(L"D:\\"))return INVALID_HANDLE_VALUE;
    }else{
        compat_guest_fs_test_provider_same_path=!wcscmp(compat_guest_fs_test_provider_path,name);compat_guest_fs_test_provider_second_access=access;
    }
    SetLastError(ERROR_ACCESS_DENIED);return INVALID_HANDLE_VALUE;
}

static BOOL compat_guest_fs_test_open_provider_contract(compat_guest_fs_drives *owner)
{
    compat_guest_fs_drives *context=NULL;BOOL result=FALSE;HANDLE file;
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_drives_clone_context(owner,&context)==0);
    compat_guest_fs_bind(context);compat_guest_fs_open_provider(compat_guest_fs_test_open_contract_provider);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_set_current_directory_w(L"C:\\sub"));
    compat_guest_fs_test_provider_calls=0;compat_guest_fs_test_provider_same_path=FALSE;
    file=compat_guest_file_create_oem("RETRY.TXT",GENERIC_READ,0,NULL,OPEN_EXISTING,0,NULL);
    COMPAT_GUEST_FS_TEST_CHECK(file==INVALID_HANDLE_VALUE && GetLastError()==ERROR_ACCESS_DENIED);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_provider_calls==2 && compat_guest_fs_test_provider_same_path);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_provider_first_access==(GENERIC_READ|FILE_WRITE_ATTRIBUTES) && compat_guest_fs_test_provider_second_access==GENERIC_READ);
    COMPAT_GUEST_FS_TEST_CHECK(wcsstr(compat_guest_fs_test_provider_path,L"\\sub\\RETRY.TXT")!=NULL);
    compat_guest_fs_test_provider_calls=0;
    file=compat_guest_fs_open_w(L"CONOUT$",GENERIC_WRITE,0,NULL,OPEN_EXISTING,0,NULL);
    COMPAT_GUEST_FS_TEST_CHECK(file==INVALID_HANDLE_VALUE && compat_guest_fs_test_provider_calls==1 && !wcscmp(compat_guest_fs_test_provider_path,L"CONOUT$"));
    compat_guest_fs_test_provider_calls=0;
    file=compat_guest_fs_open_w(L"\\\\.\\C:",GENERIC_READ,0,NULL,OPEN_EXISTING,0,NULL);
    COMPAT_GUEST_FS_TEST_CHECK(file==INVALID_HANDLE_VALUE && compat_guest_fs_test_provider_calls==0);
    compat_guest_fs_test_provider_calls=0;compat_guest_fs_test_provider_same_path=FALSE;
    file=compat_guest_file_create_oem("C:\\trusted-package\\ntdos.sys",GENERIC_READ,0,
        NULL,OPEN_EXISTING,0,NULL);
    COMPAT_GUEST_FS_TEST_CHECK(file==INVALID_HANDLE_VALUE && GetLastError()==ERROR_ACCESS_DENIED);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_provider_calls==2 && compat_guest_fs_test_provider_same_path);
    COMPAT_GUEST_FS_TEST_CHECK(wcscmp(compat_guest_fs_test_provider_path,L"C:\\trusted-package\\ntdos.sys")!=0);
    COMPAT_GUEST_FS_TEST_CHECK(wcsstr(compat_guest_fs_test_provider_path,L"\\trusted-package\\ntdos.sys")!=NULL);
    puts("package-named-file-uses-the-same-guest-map=PASS");
    puts("open-provider-endpoint-dispatch-stable-retry-and-raw-volume-denial=PASS");
    result=TRUE;
done:
    compat_guest_fs_open_provider(NULL);compat_guest_fs_bind(NULL);
    compat_guest_fs_drives_close(context);return result;
}

static BOOL compat_guest_fs_test_ansi_fs_contract(compat_guest_fs_drives *owner)
{
    compat_guest_fs_drives *context=NULL;HANDLE file=INVALID_HANDLE_VALUE;
    BOOL ansi=AreFileApisANSI(),result=FALSE;unsigned mode;
    CHAR narrow[64];WCHAR wide[64],guest_path[96];DWORD count;
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_drives_clone_context(owner,&context)==0);
    compat_guest_fs_bind(context);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_create_directory_a("C:\\ANSITEST",NULL));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_set_current_directory_a("C:\\ANSITEST"));
    for(mode=0;mode<2;++mode){
        if(mode)SetFileApisToOEM();else SetFileApisToANSI();
        /* Construct the Unicode witness from the selected code page, rather
         * than assuming this machine has a particular ANSI/OEM encoding. */
        strcpy_s(narrow,64,"name-\x82.txt");
        COMPAT_GUEST_FS_TEST_CHECK(MultiByteToWideChar(mode?CP_OEMCP:CP_ACP,0,narrow,-1,wide,64));
        swprintf_s(guest_path,96,L"C:\\ANSITEST\\%ls",wide);
        file=compat_guest_fs_create_file_a(narrow,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
        COMPAT_GUEST_FS_TEST_CHECK(file!=INVALID_HANDLE_VALUE && WriteFile(file,"ANSI",4,&count,NULL) && count==4);
        CloseHandle(file);file=INVALID_HANDLE_VALUE;
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_file_attributes_w(guest_path)!=INVALID_FILE_ATTRIBUTES);
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_move_file_ex_w(wide,L"renamed.txt",0));
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_file_attributes_a("renamed.txt")!=INVALID_FILE_ATTRIBUTES);
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_set_file_attributes_w(L"renamed.txt",FILE_ATTRIBUTE_NORMAL));
        COMPAT_GUEST_FS_TEST_CHECK(compat_fs_DeleteFileA("renamed.txt"));
    }
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_set_current_directory_w(L"C:\\"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_remove_directory_w(L"C:\\ANSITEST"));
    puts("ansi-oem-file-api-mode-common-wide-file-identity=PASS");
    result=TRUE;
done:
    if(ansi)SetFileApisToANSI();else SetFileApisToOEM();
    if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
    compat_guest_fs_bind(NULL);compat_guest_fs_drives_close(context);return result;
}

static BOOL compat_guest_fs_test_bound_fs_contract(compat_guest_fs_drives *owner)
{
    compat_guest_fs_drives *context=NULL;HANDLE file=INVALID_HANDLE_VALUE;
    HANDLE find=INVALID_HANDLE_VALUE;WIN32_FIND_DATAW data;
    WCHAR before[32768],after[32768],path[128];DWORD written;
    BOOL result=FALSE;
    COMPAT_GUEST_FS_TEST_CHECK(GetCurrentDirectoryW(32768,before));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_drives_clone_context(owner,&context)==0);
    compat_guest_fs_bind(context);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_create_directory_w(L"C:\\ABITEST",NULL));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_set_current_directory_w(L"C:\\ABITEST"));
    file=compat_guest_file_create_oem("ABI.TXT",GENERIC_WRITE,
        FILE_SHARE_READ,NULL,CREATE_NEW,0,NULL);
    COMPAT_GUEST_FS_TEST_CHECK(file!=INVALID_HANDLE_VALUE && WriteFile(file,"ABI",3,&written,NULL) && written==3);
    CloseHandle(file);file=INVALID_HANDLE_VALUE;
    {
        char bytes[3];DWORD count;
        file=compat_guest_fs_open_w(L"ABI.TXT",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
        COMPAT_GUEST_FS_TEST_CHECK(file!=INVALID_HANDLE_VALUE && ReadFile(file,bytes,3,&count,NULL));
        COMPAT_GUEST_FS_TEST_CHECK(count==3 && !memcmp(bytes,"ABI",3));
        CloseHandle(file);file=INVALID_HANDLE_VALUE;
    }
    {
        typedef ULONG (NTAPI *compat_guest_fs_test_full_path_fn)(PCWSTR,ULONG,PWSTR,PWSTR *);
        compat_guest_fs_test_full_path_fn native=(compat_guest_fs_test_full_path_fn)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"RtlGetFullPathName_U");
        WCHAR actual[128],expected[128],*actual_part,*expected_part;
        ULONG capacity,got,want;
        COMPAT_GUEST_FS_TEST_CHECK(native!=NULL);
        for(capacity=0;capacity<64;++capacity){
            memset(actual,0x5a,sizeof(actual));memset(expected,0x5a,sizeof(expected));
            actual_part=expected_part=NULL;
            want=native(L"C:\\ABITEST\\ABI.TXT",capacity,expected,&expected_part);
            got=compat_guest_fs_get_full_path_name_u(L"ABI.TXT",capacity,actual,&actual_part);
            COMPAT_GUEST_FS_TEST_CHECK(got==want);
            if(got && got<capacity){
                COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(actual,expected));
                COMPAT_GUEST_FS_TEST_CHECK(actual_part && expected_part && actual_part-actual==expected_part-expected);
            }
            COMPAT_GUEST_FS_TEST_CHECK(actual[(capacity+1)/2]==(WCHAR)0x5a5a);
        }
        puts("RTL-full-path-byte-capacity-guest-cwd-and-file-part=PASS");
    }
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_file_attributes_w(L"ABI.TXT")!=INVALID_FILE_ATTRIBUTES);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_move_file_ex_w(L"ABI.TXT",L"MOVED.TXT",0));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_file_attributes_w(L"ABI.TXT")==INVALID_FILE_ATTRIBUTES);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_move_file_ex_w(L"MOVED.TXT",L"RENAMED.TXT",0));
    find=compat_guest_fs_find_first_file_w(L"*.TXT",&data);
    COMPAT_GUEST_FS_TEST_CHECK(find!=INVALID_HANDLE_VALUE && !wcscmp(data.cFileName,L"RENAMED.TXT"));
    FindClose(find);find=INVALID_HANDLE_VALUE;
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_full_path_name_u(L"RENAMED.TXT",sizeof(path),path,NULL)>0);
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(path,L"C:\\ABITEST\\RENAMED.TXT"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_set_file_attributes_w(path,FILE_ATTRIBUTE_READONLY));
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_delete_file_w(path) && GetLastError()==ERROR_ACCESS_DENIED);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_set_file_attributes_w(path,FILE_ATTRIBUTE_NORMAL));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_delete_file_w(path));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_set_current_directory_w(L"C:\\"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_remove_directory_w(L"C:\\ABITEST"));
    COMPAT_GUEST_FS_TEST_CHECK(GetCurrentDirectoryW(32768,after) && !wcscmp(before,after));
    compat_guest_fs_bind(NULL);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_full_path_name_u(L".",sizeof(after),after,NULL)==
        GetFullPathNameW(L".",32768,before,NULL)*sizeof(WCHAR));
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(before,after));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_full_path_name_u(L"native-relative.txt",sizeof(after),after,NULL)==
        GetFullPathNameW(L"native-relative.txt",32768,before,NULL)*sizeof(WCHAR));
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(after,before));
    puts("bound-fs-oem-write-wide-query-rename-find-delete-host-cwd=PASS");
    result=TRUE;
done:
    if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
    if(find!=INVALID_HANDLE_VALUE)FindClose(find);
    compat_guest_fs_bind(NULL);compat_guest_fs_drives_close(context);return result;
}

typedef struct compat_guest_fs_test_selection_case {compat_guest_fs_drives *context;DWORD error;unsigned calls;} compat_guest_fs_test_selection_case;
static unsigned compat_guest_fs_test_selection_native_opens;
static DWORD compat_guest_fs_test_select_case(void *argument,compat_guest_fs_drives **output)
{
    compat_guest_fs_test_selection_case *test=argument;++test->calls;*output=test->context;return test->error;
}
static HANDLE WINAPI compat_guest_fs_test_selection_open(LPCWSTR name,DWORD access,DWORD share,
    LPSECURITY_ATTRIBUTES security,DWORD disposition,DWORD flags,HANDLE template_file)
{
    (void)name;(void)access;(void)share;(void)security;(void)disposition;(void)flags;(void)template_file;
    ++compat_guest_fs_test_selection_native_opens;SetLastError(ERROR_GEN_FAILURE);return INVALID_HANDLE_VALUE;
}
static BOOL compat_guest_fs_test_selection_contract(compat_guest_fs_drives *owner)
{
    compat_guest_fs_test_selection_case test={owner,ERROR_NOT_READY,0};
    const DWORD failures[]={ERROR_NOT_READY,ERROR_NOT_ENOUGH_MEMORY,ERROR_ACCESS_DENIED};
    WCHAR wide[256];CHAR narrow[256];WIN32_FIND_DATAW data;unsigned i;
    BOOL result=FALSE;
    compat_guest_fs_bind(owner);
    compat_guest_fs_select_provider(compat_guest_fs_test_select_case,&test);
    compat_guest_fs_open_provider(compat_guest_fs_test_selection_open);compat_guest_fs_test_selection_native_opens=0;
    PROCESS_DEVICEMAP_INFORMATION info={0};
    ULONG needed=0;
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_query_process_information(GetCurrentProcess(),ProcessDeviceMap,
        &info,0,&needed)==STATUS_INFO_LENGTH_MISMATCH && needed==sizeof(info.Query));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_query_process_information(GetCurrentProcess(),ProcessDeviceMap,
        NULL,needed,NULL)==STATUS_INVALID_PARAMETER && !test.calls);
    for(i=0;i<sizeof(failures)/sizeof(failures[0]);++i){
        test.error=failures[i];
#define COMPAT_GUEST_FS_TEST_REJECT(call,sentinel) do { test.calls=0; \
    COMPAT_GUEST_FS_TEST_CHECK((call)==(sentinel) && GetLastError()==test.error); \
    COMPAT_GUEST_FS_TEST_CHECK(test.calls==1); } while(0)
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_active());
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_query_process_information(GetCurrentProcess(),ProcessDeviceMap,
            &info,needed,NULL),STATUS_ACCESS_DENIED);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_open_w(L"C:\\Windows\\win.ini",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL),INVALID_HANDLE_VALUE);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_file_create_oem("C:\\Windows\\win.ini",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL),INVALID_HANDLE_VALUE);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_get_file_attributes_w(NULL),INVALID_FILE_ATTRIBUTES);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_delete_file_w(NULL),FALSE);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_set_file_attributes_w(NULL,0),FALSE);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_create_directory_w(NULL,NULL),FALSE);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_remove_directory_w(NULL),FALSE);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_find_first_file_w(NULL,&data),INVALID_HANDLE_VALUE);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_move_file_ex_w(NULL,NULL,0),FALSE);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_get_short_path_name_w(L"C:\\",wide,256),0);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_set_current_directory_w(NULL),FALSE);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_get_drive_type_w(L"C:\\"),DRIVE_UNKNOWN);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_get_drive_type_a("C:\\"),DRIVE_UNKNOWN);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_get_compressed_file_size_w(L"C:\\file",NULL),INVALID_FILE_SIZE);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_get_disk_free_space_w(NULL,NULL,NULL,NULL,NULL),FALSE);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_get_volume_information_w(NULL,NULL,0,NULL,NULL,NULL,NULL,0),FALSE);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_get_temp_file_name_w(L"C:\\",L"tmp",1,wide),0);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_get_temp_file_name_a("C:\\","tmp",1,narrow),0);
        {
            LPSTR part=(LPSTR)1;
            COMPAT_GUEST_FS_TEST_REJECT(compat_fs_GetFullPathNameOem("C:\\",256,narrow,&part),0);
            COMPAT_GUEST_FS_TEST_CHECK(!part);
        }
        COMPAT_GUEST_FS_TEST_REJECT(compat_fs_GetShortPathNameA("C:\\",narrow,256),0);
        COMPAT_GUEST_FS_TEST_REJECT(compat_fs_GetCurrentDirectoryOem(256,narrow),0);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_get_full_path_name_u(L"C:\\",sizeof(wide),wide,NULL),0);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_query_dos_device_w(L"C:",wide,256),0);
        {
            UNICODE_STRING converted={2,2,(PWSTR)1};PWSTR part=(PWSTR)1;
            COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_dos_path_name_to_nt_path_name_u(L"C:\\",&converted,&part,NULL),FALSE);
            COMPAT_GUEST_FS_TEST_CHECK(!converted.Buffer && !converted.Length && !part);
        }
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_define_dos_device_w(0,NULL,NULL),FALSE);
        COMPAT_GUEST_FS_TEST_REJECT(compat_guest_fs_raw_disk_allowed(2),FALSE);
#undef COMPAT_GUEST_FS_TEST_REJECT
    }
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_selection_native_opens==0);
    test.error=0;test.context=NULL;
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_file_attributes_w(NULL)==INVALID_FILE_ATTRIBUTES && GetLastError()==ERROR_INVALID_STATE);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_selection_native_opens==0);
    test.context=owner;
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_full_path_name_u(L"C:\\",sizeof(wide),wide,NULL)==3*sizeof(WCHAR) && !wcscmp(wide,L"C:\\"));
    test.calls=0;
    COMPAT_GUEST_FS_TEST_CHECK(compat_fs_GetFullPathNameOem("C:\\sub",256,narrow,NULL)==6);
    COMPAT_GUEST_FS_TEST_CHECK(!strcmp(narrow,"C:\\sub") && test.calls==1);
    COMPAT_GUEST_FS_TEST_CHECK(compat_fs_GetShortPathNameA("C:\\sub",narrow,256)==6 && test.calls==2);
    COMPAT_GUEST_FS_TEST_CHECK(compat_fs_GetCurrentDirectoryOem(256,narrow) && test.calls==3);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_get_temp_file_name_a("C:\\sub","tmp",0x1234,narrow)==0x1234 && test.calls==4);
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_raw_disk_allowed(2) && GetLastError()==ERROR_NOT_SUPPORTED);
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_raw_disk_allowed(26) && GetLastError()==ERROR_INVALID_DRIVE);
    test.error=ERROR_ACCESS_DENIED;
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_open_w(L"trusted-resource",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL)==INVALID_HANDLE_VALUE);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_selection_native_opens==0);
    puts("selector-not-ready-OOM-wrong-thread-errors-no-native-fallback-null-rejected=PASS");
    result=TRUE;
done:
    compat_guest_fs_select_provider(NULL,NULL);compat_guest_fs_open_provider(NULL);compat_guest_fs_bind(NULL);
    return result;
}

static BOOL compat_guest_fs_test_alias_disk_policy(compat_guest_fs_drives *owner)
{
    compat_guest_fs_drives *context=NULL;
    DWORD error=ERROR_ALREADY_EXISTS;
    unsigned drive=4;
    BOOL result=FALSE;
    WCHAR guest[MAX_PATH],host[MAX_PATH],root[MAX_PATH],direct[MAX_PATH];
    WCHAR path[]=L"?:\\sub\\..\\probe.txt";
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_drives_clone_context(owner,&context));
    for(;drive<26 && error==ERROR_ALREADY_EXISTS;++drive)
        error=compat_guest_fs_drives_subst(context,drive,L"C:\\",0);
    COMPAT_GUEST_FS_TEST_CHECK(error==ERROR_SUCCESS);
    --drive;
    path[0]=(WCHAR)(L'A'+drive);
    compat_guest_fs_bind(context);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_drives_mask(context)==(compat_guest_fs_drives_mask(owner)|(1u<<drive)));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_path_pair(path,guest,host));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_path_pair(L"C:\\probe.txt",root,direct));
    COMPAT_GUEST_FS_TEST_CHECK(guest!=host && guest[0]==path[0] && !wcscmp(guest+1,L":\\probe.txt"));
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(host,direct));
    guest[0]=0;
    COMPAT_GUEST_FS_TEST_CHECK(!wcscmp(host,direct));
    compat_guest_fs_bind(context);
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_raw_disk_allowed(drive) && GetLastError()==ERROR_NOT_SUPPORTED);
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_drives_subst(context,drive,NULL,DDD_REMOVE_DEFINITION));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_drives_mask(context)==compat_guest_fs_drives_mask(owner));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_raw_disk_allowed(drive));
    result=TRUE;
done:
    compat_guest_fs_bind(NULL);
    compat_guest_fs_drives_close(context);
    return result;
}

static compat_guest_fs_drive_environment *compat_guest_fs_test_current;
static compat_guest_fs_drive_environment *compat_guest_fs_test_select_drive(void) { return compat_guest_fs_test_current; }

static BOOL compat_guest_fs_test_drive_environment_contract(compat_guest_fs_drives *map,PCWSTR root)
{
    compat_guest_fs_drive_environment pair[2] = {0};
    WCHAR logical[MAX_PATH],physical[MAX_PATH],expected[MAX_PATH];
    char path[32], saved[32768], after[32768];
    DWORD prior = GetEnvironmentVariableA("=O:", saved, sizeof(saved));
    BOOL ok = FALSE;
    unsigned vm, drive;
    compat_guest_fs_bind(map);
    compat_guest_fs_drive_provider(compat_guest_fs_test_select_drive);
    compat_guest_fs_test_current = &pair[0];
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_env_set("=O:", "O:\\VA"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_env_set("=P:", "P:\\ONE"));
    compat_guest_fs_test_current = &pair[1];
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_env_set("=o:", "O:\\VB"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_directory_pair(14,logical,physical) && !wcscmp(logical,L"O:\\VB"));
    COMPAT_GUEST_FS_TEST_CHECK(swprintf_s(expected,MAX_PATH,L"%ls\\VB",root)>0 && !wcscmp(physical,expected));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_env_get("=O:", NULL, 0) == 6);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_env_get("=O:", path, 5) == 6);
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_env_get("=O:", path, 6) == 5 && !strcmp(path,"O:\\VB"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_env_set("=O:", NULL));
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_env_get("=O:", path, sizeof(path)) && GetLastError() == ERROR_ENVVAR_NOT_FOUND);
    compat_guest_fs_test_current = &pair[0];
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_env_get("=O:", path, sizeof(path)) == 5 && !strcmp(path,"O:\\VA"));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_directory_pair(14,logical,physical) && !wcscmp(logical,L"O:\\VA"));
    COMPAT_GUEST_FS_TEST_CHECK(swprintf_s(expected,MAX_PATH,L"%ls\\VA",root)>0 && !wcscmp(physical,expected));
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_env_get("=P:", path, sizeof(path)) == 6 && !strcmp(path,"P:\\ONE"));
    COMPAT_GUEST_FS_TEST_CHECK(GetEnvironmentVariableA("=O:", after, sizeof(after)) == prior && (!prior || !strcmp(saved,after)));
    ok = TRUE;
done:
    compat_guest_fs_drive_provider(NULL);
    compat_guest_fs_bind(NULL);
    compat_guest_fs_test_current = NULL;
    for(vm=0;vm<2;vm++)for(drive=0;drive<26;drive++)
        if(pair[vm].value[drive])HeapFree(GetProcessHeap(),0,pair[vm].value[drive]);
    return ok;
}

int wmain(int argc, WCHAR **argv)
{
    WCHAR ini[2048], sub[2048], config[8192];
    compat_guest_fs_drives *drives = NULL;
    int length, status = 1;
    if (argc != 3) return 64;
    COMPAT_GUEST_FS_TEST_CHECK(CreateDirectoryW(argv[1],NULL));
    COMPAT_GUEST_FS_TEST_CHECK(swprintf_s(ini, ARRAYSIZE(ini), L"%ls\\ntvdm64.ini", argv[1]) > 0);
    if (wcscmp(argv[2], L"files")) {
        COMPAT_GUEST_FS_TEST_CHECK(swprintf_s(sub, ARRAYSIZE(sub), L"%ls\\sub", argv[1]) > 0);
        COMPAT_GUEST_FS_TEST_CHECK(CreateDirectoryW(sub, NULL));
    }
    length = swprintf_s(config, ARRAYSIZE(config), L"\xfeff[Drives]\r\nC=%ls\r\nD=%ls\r\n", argv[1], argv[1]);
    COMPAT_GUEST_FS_TEST_CHECK(length > 0);
    if (!wcscmp(argv[2], L"provider")) {
        COMPAT_GUEST_FS_TEST_CHECK(swprintf_s(sub, ARRAYSIZE(sub), L"%ls\\\u6d4b\u8bd5", argv[1]) > 0);
        COMPAT_GUEST_FS_TEST_CHECK(CreateDirectoryW(sub, NULL));
        int added = swprintf_s(config + length, ARRAYSIZE(config) - length, L"O=%ls\r\n", sub);
        COMPAT_GUEST_FS_TEST_CHECK(added > 0);
        length += added;
    }
    COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_write_file(ini, config, (DWORD)length * sizeof(WCHAR)));
    COMPAT_GUEST_FS_TEST_CHECK(!compat_guest_fs_drives_open(ini, &drives) && drives);
    if (!wcscmp(argv[2], L"paths")) {
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_shared_map_contexts(drives));
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_path_api_contract(drives));
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_narrow_path_contract(drives));
    } else if (!wcscmp(argv[2], L"temp")) {
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_temp_name_contract(drives));
    } else if (!wcscmp(argv[2], L"files")) {
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_ansi_fs_contract(drives));
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_bound_fs_contract(drives));
    } else if (!wcscmp(argv[2], L"provider")) {
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_drive_environment_contract(drives,sub));
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_selection_contract(drives));
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_open_provider_contract(drives));
        COMPAT_GUEST_FS_TEST_CHECK(compat_guest_fs_test_alias_disk_policy(drives));
    } else {
        fprintf(stderr, "Unknown guest path profile\n");
        goto done;
    }
    status = 0;
done:
    compat_guest_fs_drives_close(drives);
    return status;
}
