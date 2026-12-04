#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winternl.h>
#include <stdio.h>
#include <wchar.h>
#include <stdlib.h>
#include "compat/include/guest_drives.h"
#include "compat/include/guest_files.h"
#include "compat/include/guest_oem.h"
#include "compat/include/guest_fs.h"
#include "compat/include/guest_nt_path.h"

#define CHECK(expression) do { if(!(expression)) { \
    printf("FAIL line=%u error=%lu\n",__LINE__,GetLastError()); goto done; } } while(0)

static BOOL write_file(PCWSTR path,const void *data,DWORD size)
{
    HANDLE file=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,0,NULL);
    DWORD written=0;BOOL ok;
    if(file==INVALID_HANDLE_VALUE)return FALSE;
    ok=WriteFile(file,data,size,&written,NULL) && written==size;
    CloseHandle(file);return ok;
}

static DWORD config(PCWSTR ini,PCWSTR root,PCWSTR entries)
{
    WCHAR text[4096];
    int length=swprintf_s(text,4096,L"\xfeff[Drives]\r\nC=%ls\r\nD=%ls\r\n%ls",root,root,entries);
    return length>0 && write_file(ini,text,(DWORD)length*sizeof(WCHAR))?0:GetLastError();
}

static BOOL narrow_path_contract(compat_guest_drives *owner)
{
    compat_guest_drives *context=NULL;
    CHAR output[MAX_PATH],small[2]={'x','y'},*part=NULL;
    WCHAR host_before[MAX_PATH],host_after[MAX_PATH];
    DWORD length,serial;BOOL result=FALSE;
    CHECK(GetCurrentDirectoryW(MAX_PATH,host_before));
    CHECK(compat_guest_drives_clone_context(owner,&context)==0);
    compat_guest_fs_bind(context);
    CHECK(compat_fs_SetCurrentDirectoryOem("C:\\sub"));
    CHECK(compat_fs_GetCurrentDirectoryOem(MAX_PATH,output)==6 && !strcmp(output,"C:\\sub"));
    CHECK(compat_fs_GetCurrentDirectoryA(MAX_PATH,output)==6 && !strcmp(output,"C:\\sub"));
    length=compat_fs_GetFullPathNameOem("..\\probe.txt",0,NULL,&part);
    CHECK(length==13 && part==NULL);
    CHECK(compat_fs_GetFullPathNameOem("..\\probe.txt",2,small,&part)==length);
    CHECK(small[0]=='x' && small[1]=='y' && part==NULL);
    strcpy_s(output,MAX_PATH,"..\\probe.txt");
    CHECK(compat_fs_GetFullPathNameOem(output,MAX_PATH,output,&part)==12);
    CHECK(!strcmp(output,"C:\\probe.txt") && part==output+3);
    CHECK(compat_fs_GetFullPathNameA("..\\probe.txt",MAX_PATH,output,&part)==12);
    CHECK(!strcmp(output,"C:\\probe.txt") && part==output+3);
    CHECK(compat_fs_GetShortPathNameA("C:\\sub",output,MAX_PATH)==6);
    CHECK(!strcmp(output,"C:\\sub"));
    CHECK(!compat_fs_SetCurrentDirectoryOem("C:\\missing-dir"));
    CHECK(compat_fs_GetCurrentDirectoryOem(MAX_PATH,output)==6 && !strcmp(output,"C:\\sub"));
    CHECK(compat_fs_GetVolumeInformationW(L"C:\\",NULL,0,&serial,NULL,NULL,NULL,0));
    CHECK(GetCurrentDirectoryW(MAX_PATH,host_after) && !wcscmp(host_before,host_after));
    puts("oem-ansi-path-results-sizing-alias-cwd-volume-and-host-cwd-preserved=PASS");
    result=TRUE;
done:
    compat_guest_fs_bind(NULL);compat_guest_drives_close(context);return result;
}

static BOOL temp_name_contract(compat_guest_drives *drives)
{
    WCHAR first[MAX_PATH]={0},second[MAX_PATH]={0},named[MAX_PATH],short_name[MAX_PATH];
    CHAR narrow[MAX_PATH]={0},contents[4];DWORD count;
    HANDLE writer=INVALID_HANDLE_VALUE,reader=INVALID_HANDLE_VALUE;
    BOOL result=FALSE;
    compat_guest_fs_bind(drives);
    CHECK(compat_fs_GetTempFileNameW(L"C:\\sub",L"scs",0,first));
    CHECK(compat_fs_GetTempFileNameW(L"C:\\sub",L"scs",0,second));
    CHECK(wcscmp(first,second) && !wcsncmp(first,L"C:\\sub\\scs",10));
    CHECK(compat_fs_GetTempFileNameW(L"C:\\sub",L"scs",0x1234,named)==0x1234);
    CHECK(!wcscmp(named,L"C:\\sub\\scs1234.tmp"));
    CHECK(compat_fs_GetFileAttributesW(named)==INVALID_FILE_ATTRIBUTES);
    writer=compat_fs_CreateFileW(first,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
        NULL,OPEN_EXISTING,FILE_ATTRIBUTE_TEMPORARY,NULL);
    CHECK(writer!=INVALID_HANDLE_VALUE);
    CHECK(WriteFile(writer,"CONF",4,&count,NULL) && count==4);
    CHECK(compat_fs_GetShortPathNameW(first,short_name,MAX_PATH));
    reader=compat_fs_CreateFileW(short_name,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,
        NULL,OPEN_EXISTING,0,NULL);
    CHECK(reader!=INVALID_HANDLE_VALUE);
    CHECK(ReadFile(reader,contents,4,&count,NULL) && count==4 && !memcmp(contents,"CONF",4));
    CloseHandle(reader);reader=INVALID_HANDLE_VALUE;
    CloseHandle(writer);writer=INVALID_HANDLE_VALUE;
    CHECK(compat_fs_GetTempFileNameA("C:\\sub","scs",0,narrow));
    CHECK(!strncmp(narrow,"C:\\sub\\scs",10));
    CHECK(compat_fs_DeleteFileA(narrow));narrow[0]=0;
    CHECK(compat_fs_DeleteFileW(first));first[0]=0;
    CHECK(compat_fs_DeleteFileW(second));second[0]=0;
    wcscpy_s(named,MAX_PATH,L"untouched");
    CHECK(!compat_fs_GetTempFileNameW(L"C:\\absent-temp-dir",L"scs",0,named));
    CHECK(!wcscmp(named,L"untouched"));
    puts("temp-name-ABI-create-name-only-short-reopen-and-missing-directory=PASS");
    result=TRUE;
done:
    if(reader!=INVALID_HANDLE_VALUE)CloseHandle(reader);
    if(writer!=INVALID_HANDLE_VALUE)CloseHandle(writer);
    if(first[0])compat_fs_DeleteFileW(first);
    if(second[0])compat_fs_DeleteFileW(second);
    if(narrow[0])compat_fs_DeleteFileA(narrow);
    compat_guest_fs_bind(NULL);
    return result;
}

static BOOL temp_contract(compat_guest_drives *drives)
{
    PWSTR first=NULL,second=NULL,short_name=NULL,failed=NULL;
    HANDLE producer=INVALID_HANDLE_VALUE,other=INVALID_HANDLE_VALUE;
    HANDLE reader=INVALID_HANDLE_VALUE,rejected=INVALID_HANDLE_VALUE;
    DWORD count,flags;char contents[5]={0};BOOL result=FALSE;
    CHECK(compat_guest_temp_create(drives,L"C:\\sub",&first,&producer)==0);
    CHECK(compat_guest_temp_create(drives,L"C:\\sub",&second,&other)==0);
    CHECK(wcscmp(first,second) && wcsncmp(first,L"C:\\sub\\",7)==0);
    CHECK(GetHandleInformation(producer,&flags) && (flags&HANDLE_FLAG_INHERIT));
    CHECK(WriteFile(producer,"CONF",4,&count,NULL) && count==4);
    CHECK(compat_guest_drives_short_path(drives,first,&short_name)==0);
    reader=compat_guest_file_create(drives,short_name,GENERIC_READ,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    CHECK(reader!=INVALID_HANDLE_VALUE);
    CHECK(ReadFile(reader,contents,4,&count,NULL) && count==4 && !memcmp(contents,"CONF",4));
    CloseHandle(reader);reader=INVALID_HANDLE_VALUE;
    CloseHandle(producer);producer=INVALID_HANDLE_VALUE;
    CloseHandle(other);other=INVALID_HANDLE_VALUE;
    CHECK(compat_guest_file_delete(drives,first));
    CHECK(compat_guest_file_delete(drives,second));
    CHECK(compat_guest_temp_create(drives,L"C:\\Windows",&failed,&rejected)!=0);
    CHECK(!failed && rejected==INVALID_HANDLE_VALUE);
    puts("scratch-host-producer-guest-name-reader-short-path-delete=PASS");
    puts("scratch-missing-directory-no-host-fallback=PASS");
    result=TRUE;
done:
    if(reader!=INVALID_HANDLE_VALUE)CloseHandle(reader);
    if(producer!=INVALID_HANDLE_VALUE)CloseHandle(producer);
    if(other!=INVALID_HANDLE_VALUE)CloseHandle(other);
    if(rejected!=INVALID_HANDLE_VALUE)CloseHandle(rejected);
    compat_guest_drives_free(first);compat_guest_drives_free(second);
    compat_guest_drives_free(short_name);compat_guest_drives_free(failed);
    return result;
}

static BOOL shared_map_contexts(compat_guest_drives *owner)
{
    compat_guest_drives *first=NULL,*second=NULL;
    PWSTR guest=NULL,host=NULL;BOOL result=FALSE;
    CHECK(compat_guest_drives_clone_context(owner,&first)==0);
    CHECK(compat_guest_drives_clone_context(first,&second)==0);
    CHECK(compat_guest_drives_set_directory(first,L"C:\\sub")==0);
    CHECK(compat_guest_drives_set_directory(second,L"D:\\")==0);
    CHECK(compat_guest_drives_resolve(first,L"probe.txt",&guest,&host)==0);
    CHECK(!wcscmp(guest,L"C:\\sub\\probe.txt"));
    compat_guest_drives_free(guest);guest=NULL;compat_guest_drives_free(host);host=NULL;
    CHECK(compat_guest_drives_resolve(second,L"probe.txt",&guest,&host)==0);
    CHECK(!wcscmp(guest,L"D:\\probe.txt"));
    compat_guest_drives_free(guest);guest=NULL;compat_guest_drives_free(host);host=NULL;
    compat_guest_drives_close(first);first=NULL;
    CHECK(compat_guest_drives_resolve(second,L"C:probe.txt",&guest,&host)==0);
    CHECK(!wcscmp(guest,L"C:\\probe.txt"));
    compat_guest_drives_free(guest);guest=NULL;compat_guest_drives_free(host);host=NULL;
    CHECK(compat_guest_drives_set_drive_directory(second,L"C:\\sub")==0);
    CHECK(compat_guest_drives_get_directory(second,&guest)==0 && !wcscmp(guest,L"D:\\"));
    compat_guest_drives_free(guest);guest=NULL;
    CHECK(compat_guest_drives_get_drive_directory(second,2,&guest)==0 && !wcscmp(guest,L"C:\\sub"));
    compat_guest_drives_free(guest);guest=NULL;
    CHECK(compat_guest_drives_set_drive_directory(second,L"C:\\missing")!=0);
    CHECK(compat_guest_drives_select_drive(second,26)==ERROR_INVALID_PARAMETER);
    CHECK(compat_guest_drives_select_drive(second,2)==0);
    CHECK(compat_guest_drives_resolve(second,L"probe.txt",&guest,&host)==0);
    CHECK(!wcscmp(guest,L"C:\\sub\\probe.txt"));
    puts("per-drive-update-preserves-default-and-failure-preserves-directory=PASS");
    puts("shared-map-independent-cwd-and-parent-context-retirement=PASS");
    result=TRUE;
done:
    compat_guest_drives_free(guest);compat_guest_drives_free(host);
    compat_guest_drives_close(first);compat_guest_drives_close(second);
    return result;
}

static BOOL path_api_contract(compat_guest_drives *owner)
{
    compat_guest_drives *context=NULL;
    WCHAR value[128]=L"unchanged",small[2]={L'X',0};PWSTR part=(PWSTR)1;
    DWORD need;BOOL result=FALSE;
    CHECK(compat_guest_drives_clone_context(owner,&context)==0);
    CHECK(compat_guest_drives_set_directory(context,L"C:\\sub")==0);
    need=compat_guest_full_path(context,L"file.txt",0,NULL,&part);
    CHECK(need==16 && !part);
    CHECK(compat_guest_full_path(context,L"file.txt",2,small,&part)==need);
    CHECK(small[0]==L'X' && !part);
    CHECK(compat_guest_full_path(context,L"file.txt",128,value,&part)==15);
    CHECK(!wcscmp(value,L"C:\\sub\\file.txt") && part==value+7);
    CHECK(compat_guest_full_path(context,value,128,value,&part)==15);
    CHECK(!wcscmp(value,L"C:\\sub\\file.txt"));
    CHECK(compat_guest_current_directory(context,0,NULL)==7);
    CHECK(compat_guest_current_directory(context,128,value)==6 && !wcscmp(value,L"C:\\sub"));
    CHECK(compat_guest_full_path(context,L"C:\\",128,value,&part)==3 && !part);
    CHECK(compat_guest_full_path(context,L"file.txt",128,NULL,&part)==0 && GetLastError()==ERROR_INVALID_PARAMETER);
    CHECK(compat_guest_short_path(context,L"C:\\sub",value,128)==6 && !wcscmp(value,L"C:\\sub"));
    puts("path-api-sizing-aliasing-filepart-and-guest-only-output=PASS");
    result=TRUE;
done:
    compat_guest_drives_close(context);return result;
}

static unsigned provider_calls;
static WCHAR provider_path[32768];
static DWORD provider_first_access,provider_second_access;
static BOOL provider_same_path;
static HANDLE WINAPI open_contract_provider(LPCWSTR name,DWORD access,DWORD share,
    LPSECURITY_ATTRIBUTES security,DWORD disposition,DWORD flags,HANDLE template_file)
{
    (void)share;(void)security;(void)disposition;(void)flags;(void)template_file;
    ++provider_calls;
    if(provider_calls==1){
        wcscpy_s(provider_path,32768,name);provider_first_access=access;
        /* Reentrant guest CWD change between OEM's access attempts. */
        {compat_guest_drives *context=NULL;
        if(!compat_guest_fs_select_context(&context))compat_guest_drives_set_directory(context,L"D:\\");}
    }else{
        provider_same_path=!wcscmp(provider_path,name);provider_second_access=access;
    }
    SetLastError(ERROR_ACCESS_DENIED);return INVALID_HANDLE_VALUE;
}

static BOOL open_provider_contract(compat_guest_drives *owner)
{
    compat_guest_drives *context=NULL;BOOL result=FALSE;HANDLE file;
    CHECK(compat_guest_drives_clone_context(owner,&context)==0);
    compat_guest_fs_bind(context);compat_guest_fs_open_provider(open_contract_provider);
    CHECK(compat_fs_SetCurrentDirectoryW(L"C:\\sub"));
    provider_calls=0;provider_same_path=FALSE;
    file=compat_guest_file_create_oem("RETRY.TXT",GENERIC_READ,0,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file==INVALID_HANDLE_VALUE && GetLastError()==ERROR_ACCESS_DENIED);
    CHECK(provider_calls==2 && provider_same_path);
    CHECK(provider_first_access==(GENERIC_READ|FILE_WRITE_ATTRIBUTES) && provider_second_access==GENERIC_READ);
    CHECK(wcsstr(provider_path,L"\\sub\\RETRY.TXT")!=NULL);
    provider_calls=0;
    file=compat_fs_CreateFileW(L"CONOUT$",GENERIC_WRITE,0,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file==INVALID_HANDLE_VALUE && provider_calls==1 && !wcscmp(provider_path,L"CONOUT$"));
    provider_calls=0;
    file=compat_fs_CreateFileW(L"\\\\.\\C:",GENERIC_READ,0,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file==INVALID_HANDLE_VALUE && provider_calls==0);
    provider_calls=0;provider_same_path=FALSE;
    file=compat_guest_file_create_oem("C:\\trusted-package\\ntdos.sys",GENERIC_READ,0,
        NULL,OPEN_EXISTING,0,NULL);
    CHECK(file==INVALID_HANDLE_VALUE && GetLastError()==ERROR_ACCESS_DENIED);
    CHECK(provider_calls==2 && provider_same_path);
    CHECK(wcscmp(provider_path,L"C:\\trusted-package\\ntdos.sys")!=0);
    CHECK(wcsstr(provider_path,L"\\trusted-package\\ntdos.sys")!=NULL);
    puts("package-named-file-uses-the-same-guest-map=PASS");
    puts("open-provider-endpoint-dispatch-stable-retry-and-raw-volume-denial=PASS");
    result=TRUE;
done:
    compat_guest_fs_open_provider(NULL);compat_guest_fs_bind(NULL);
    compat_guest_drives_close(context);return result;
}

static BOOL ansi_fs_contract(compat_guest_drives *owner)
{
    compat_guest_drives *context=NULL;HANDLE file=INVALID_HANDLE_VALUE;
    BOOL ansi=AreFileApisANSI(),result=FALSE;unsigned mode;
    CHAR narrow[64];WCHAR wide[64],guest_path[96];DWORD count;
    CHECK(compat_guest_drives_clone_context(owner,&context)==0);
    compat_guest_fs_bind(context);
    CHECK(compat_fs_CreateDirectoryA("C:\\ANSITEST",NULL));
    CHECK(compat_fs_SetCurrentDirectoryA("C:\\ANSITEST"));
    for(mode=0;mode<2;++mode){
        if(mode)SetFileApisToOEM();else SetFileApisToANSI();
        /* Construct the Unicode witness from the selected code page, rather
         * than assuming this machine has a particular ANSI/OEM encoding. */
        strcpy_s(narrow,64,"name-\x82.txt");
        CHECK(MultiByteToWideChar(mode?CP_OEMCP:CP_ACP,0,narrow,-1,wide,64));
        swprintf_s(guest_path,96,L"C:\\ANSITEST\\%ls",wide);
        file=compat_fs_CreateFileA(narrow,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
        CHECK(file!=INVALID_HANDLE_VALUE && WriteFile(file,"ANSI",4,&count,NULL) && count==4);
        CloseHandle(file);file=INVALID_HANDLE_VALUE;
        CHECK(compat_fs_GetFileAttributesW(guest_path)!=INVALID_FILE_ATTRIBUTES);
        CHECK(compat_fs_MoveFileExA(narrow,"renamed.txt",0));
        CHECK(compat_fs_GetFileAttributesA("renamed.txt")!=INVALID_FILE_ATTRIBUTES);
        CHECK(compat_fs_SetFileAttributesA("renamed.txt",FILE_ATTRIBUTE_NORMAL));
        CHECK(compat_fs_DeleteFileA("renamed.txt"));
    }
    CHECK(compat_fs_SetCurrentDirectoryA("C:\\"));
    CHECK(compat_fs_RemoveDirectoryA("C:\\ANSITEST"));
    puts("ansi-oem-file-api-mode-common-wide-file-identity=PASS");
    result=TRUE;
done:
    if(ansi)SetFileApisToANSI();else SetFileApisToOEM();
    if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
    compat_guest_fs_bind(NULL);compat_guest_drives_close(context);return result;
}

static BOOL bound_fs_contract(compat_guest_drives *owner)
{
    compat_guest_drives *context=NULL;HANDLE file=INVALID_HANDLE_VALUE;
    HANDLE find=INVALID_HANDLE_VALUE;WIN32_FIND_DATAW data;
    WCHAR before[32768],after[32768],path[128];DWORD written;
    BOOL result=FALSE;
    CHECK(GetCurrentDirectoryW(32768,before));
    CHECK(compat_guest_drives_clone_context(owner,&context)==0);
    compat_guest_fs_bind(context);
    CHECK(compat_fs_CreateDirectoryW(L"C:\\ABITEST",NULL));
    CHECK(compat_fs_SetCurrentDirectoryW(L"C:\\ABITEST"));
    file=compat_guest_file_create_oem("ABI.TXT",GENERIC_WRITE,
        FILE_SHARE_READ,NULL,CREATE_NEW,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE && WriteFile(file,"ABI",3,&written,NULL) && written==3);
    CloseHandle(file);file=INVALID_HANDLE_VALUE;
    {
        char bytes[3];DWORD count;
        file=compat_fs_CreateFileW(L"ABI.TXT",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
        CHECK(file!=INVALID_HANDLE_VALUE && ReadFile(file,bytes,3,&count,NULL));
        CHECK(count==3 && !memcmp(bytes,"ABI",3));
        CloseHandle(file);file=INVALID_HANDLE_VALUE;
    }
    {
        typedef ULONG (NTAPI *full_path_fn)(PCWSTR,ULONG,PWSTR,PWSTR *);
        full_path_fn native=(full_path_fn)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"RtlGetFullPathName_U");
        WCHAR actual[128],expected[128],*actual_part,*expected_part;
        ULONG capacity,got,want;
        CHECK(native!=NULL);
        for(capacity=0;capacity<64;++capacity){
            memset(actual,0x5a,sizeof(actual));memset(expected,0x5a,sizeof(expected));
            actual_part=expected_part=NULL;
            want=native(L"C:\\ABITEST\\ABI.TXT",capacity,expected,&expected_part);
            got=compat_fs_RtlGetFullPathName_U(L"ABI.TXT",capacity,actual,&actual_part);
            CHECK(got==want);
            if(got && got<capacity){
                CHECK(!wcscmp(actual,expected));
                CHECK(actual_part && expected_part && actual_part-actual==expected_part-expected);
            }
            CHECK(actual[(capacity+1)/2]==(WCHAR)0x5a5a);
        }
        puts("RTL-full-path-byte-capacity-guest-cwd-and-file-part=PASS");
    }
    CHECK(compat_fs_GetFileAttributesW(L"ABI.TXT")!=INVALID_FILE_ATTRIBUTES);
    CHECK(compat_fs_MoveFileW(L"ABI.TXT",L"MOVED.TXT"));
    CHECK(compat_fs_GetFileAttributesW(L"ABI.TXT")==INVALID_FILE_ATTRIBUTES);
    CHECK(compat_fs_MoveFileExW(L"MOVED.TXT",L"RENAMED.TXT",0));
    find=compat_fs_FindFirstFileW(L"*.TXT",&data);
    CHECK(find!=INVALID_HANDLE_VALUE && !wcscmp(data.cFileName,L"RENAMED.TXT"));
    FindClose(find);find=INVALID_HANDLE_VALUE;
    CHECK(compat_fs_GetFullPathNameW(L"RENAMED.TXT",128,path,NULL)>0);
    CHECK(!wcscmp(path,L"C:\\ABITEST\\RENAMED.TXT"));
    CHECK(compat_fs_SetFileAttributesW(path,FILE_ATTRIBUTE_READONLY));
    CHECK(!compat_fs_DeleteFileW(path) && GetLastError()==ERROR_ACCESS_DENIED);
    CHECK(compat_fs_SetFileAttributesW(path,FILE_ATTRIBUTE_NORMAL));
    CHECK(compat_fs_DeleteFileW(path));
    CHECK(compat_fs_SetCurrentDirectoryW(L"C:\\"));
    CHECK(compat_fs_RemoveDirectoryW(L"C:\\ABITEST"));
    CHECK(GetCurrentDirectoryW(32768,after) && !wcscmp(before,after));
    compat_guest_fs_bind(NULL);
    CHECK(compat_fs_GetCurrentDirectoryW(32768,after) && !wcscmp(before,after));
    CHECK(compat_fs_GetLogicalDrives()==GetLogicalDrives());
    CHECK(compat_fs_RtlGetFullPathName_U(L"native-relative.txt",sizeof(after),after,NULL)==
        GetFullPathNameW(L"native-relative.txt",32768,before,NULL)*sizeof(WCHAR));
    CHECK(!wcscmp(after,before));
    puts("bound-fs-oem-write-wide-query-rename-find-delete-host-cwd=PASS");
    result=TRUE;
done:
    if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
    if(find!=INVALID_HANDLE_VALUE)FindClose(find);
    compat_guest_fs_bind(NULL);compat_guest_drives_close(context);return result;
}

typedef struct selection_case {compat_guest_drives *context;DWORD error;} selection_case;
static unsigned selection_native_opens;
static DWORD select_case(void *argument,compat_guest_drives **output)
{
    selection_case *test=argument;*output=test->context;return test->error;
}
static HANDLE WINAPI selection_open(LPCWSTR name,DWORD access,DWORD share,
    LPSECURITY_ATTRIBUTES security,DWORD disposition,DWORD flags,HANDLE template_file)
{
    (void)name;(void)access;(void)share;(void)security;(void)disposition;(void)flags;(void)template_file;
    ++selection_native_opens;SetLastError(ERROR_GEN_FAILURE);return INVALID_HANDLE_VALUE;
}
static BOOL selection_contract(compat_guest_drives *owner)
{
    selection_case test={owner,ERROR_NOT_READY};
    const DWORD failures[]={ERROR_NOT_READY,ERROR_NOT_ENOUGH_MEMORY,ERROR_ACCESS_DENIED};
    WCHAR wide[256];CHAR narrow[256];WIN32_FIND_DATAW data;unsigned i;
    BOOL result=FALSE;
    compat_guest_fs_bind(owner);
    compat_guest_fs_select_provider(select_case,&test);
    compat_guest_fs_open_provider(selection_open);selection_native_opens=0;
    for(i=0;i<sizeof(failures)/sizeof(failures[0]);++i){
        test.error=failures[i];
#define REJECT(call,sentinel) CHECK((call)==(sentinel) && GetLastError()==test.error)
        CHECK(compat_guest_fs_active());
        REJECT(compat_fs_CreateFileW(L"C:\\Windows\\win.ini",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL),INVALID_HANDLE_VALUE);
        REJECT(compat_guest_file_create_oem("C:\\Windows\\win.ini",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL),INVALID_HANDLE_VALUE);
        REJECT(compat_fs_GetFileAttributesW(NULL),INVALID_FILE_ATTRIBUTES);
        REJECT(compat_fs_DeleteFileW(NULL),FALSE);
        REJECT(compat_fs_SetFileAttributesW(NULL,0),FALSE);
        REJECT(compat_fs_CreateDirectoryW(NULL,NULL),FALSE);
        REJECT(compat_fs_RemoveDirectoryW(NULL),FALSE);
        REJECT(compat_fs_FindFirstFileW(NULL,&data),INVALID_HANDLE_VALUE);
        REJECT(compat_fs_MoveFileW(NULL,NULL),FALSE);
        REJECT(compat_fs_MoveFileExW(NULL,NULL,0),FALSE);
        REJECT(compat_fs_GetFullPathNameW(L"C:\\",256,wide,NULL),0);
        REJECT(compat_fs_GetShortPathNameW(L"C:\\",wide,256),0);
        REJECT(compat_fs_GetCurrentDirectoryW(256,wide),0);
        REJECT(compat_fs_SetCurrentDirectoryW(NULL),FALSE);
        REJECT(compat_fs_GetDriveTypeW(L"C:\\"),DRIVE_UNKNOWN);
        REJECT(compat_fs_GetLogicalDrives(),0);
        REJECT(compat_fs_GetDiskFreeSpaceW(NULL,NULL,NULL,NULL,NULL),FALSE);
        REJECT(compat_fs_GetVolumeInformationW(NULL,NULL,0,NULL,NULL,NULL,NULL,0),FALSE);
        REJECT(compat_fs_GetTempFileNameW(L"C:\\",L"tmp",1,wide),0);
        REJECT(compat_fs_GetTempFileNameA("C:\\","tmp",1,narrow),0);
        REJECT(compat_fs_GetFullPathNameA("C:\\",256,narrow,NULL),0);
        REJECT(compat_fs_GetShortPathNameA("C:\\",narrow,256),0);
        REJECT(compat_fs_GetCurrentDirectoryA(256,narrow),0);
        REJECT(compat_fs_RtlGetFullPathName_U(L"C:\\",sizeof(wide),wide,NULL),0);
        REJECT(compat_fs_QueryDosDeviceW(L"C:",wide,256),0);
        {
            UNICODE_STRING converted={2,2,(PWSTR)1};PWSTR part=(PWSTR)1;
            REJECT(compat_guest_dos_to_nt_path(L"C:\\",&converted,&part,NULL),FALSE);
            CHECK(!converted.Buffer && !converted.Length && !part);
        }
        REJECT(compat_fs_DefineDosDeviceW(0,NULL,NULL),FALSE);
#undef REJECT
    }
    CHECK(selection_native_opens==0);
    test.error=0;test.context=NULL;
    CHECK(compat_fs_GetFileAttributesW(NULL)==INVALID_FILE_ATTRIBUTES && GetLastError()==ERROR_INVALID_STATE);
    CHECK(selection_native_opens==0);
    test.context=owner;
    CHECK(compat_fs_GetFullPathNameW(L"C:\\",256,wide,NULL)==3 && !wcscmp(wide,L"C:\\"));
    test.error=ERROR_ACCESS_DENIED;
    CHECK(compat_guest_fs_open(L"trusted-resource",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL,FALSE)==INVALID_HANDLE_VALUE);
    CHECK(selection_native_opens==0);
    puts("selector-not-ready-OOM-wrong-thread-errors-no-native-fallback-null-rejected=PASS");
    result=TRUE;
done:
    compat_guest_fs_select_provider(NULL,NULL);compat_guest_fs_open_provider(NULL);compat_guest_fs_bind(NULL);
    return result;
}

static BOOL subst_contract(compat_guest_drives *owner)
{
    compat_guest_drives *context=NULL,*copy=NULL;
    DWORD mask=GetLogicalDrives()|compat_guest_drives_mask(owner),written;
    int first,second;WCHAR key[3]={0,L':',0},other[3]={0,L':',0};
    WCHAR root[4]={0,L':',L'\\',0},path[64],query[256];
    HANDLE file=INVALID_HANDLE_VALUE;BOOL result=FALSE;
    CHECK(compat_guest_drives_clone_context(owner,&context)==0);
    for(first=25;first>=4 && (mask&(1u<<first));--first){}
    CHECK(first>=4);mask|=1u<<first;
    for(second=24;second>=4 && (mask&(1u<<second));--second){}
    CHECK(second>=4);
    key[0]=root[0]=(WCHAR)(L'A'+first);other[0]=(WCHAR)(L'A'+second);
    compat_guest_fs_bind(context);
    CHECK(compat_fs_DefineDosDeviceW(0,key,L"C:\\sub"));
    CHECK(!compat_fs_DefineDosDeviceW(0,key,L"C:\\sub") && GetLastError()==ERROR_ALREADY_EXISTS);
    CHECK(!compat_fs_DefineDosDeviceW(DDD_REMOVE_DEFINITION,L"C:",NULL) && GetLastError()==ERROR_ACCESS_DENIED);
    CHECK(!compat_fs_DefineDosDeviceW(DDD_RAW_TARGET_PATH,other,L"C:\\sub") && GetLastError()==ERROR_NOT_SUPPORTED);
    CHECK(compat_fs_QueryDosDeviceW(key,query,256)>0 && !wcscmp(query,L"\\??\\C:\\sub"));
    CHECK(compat_fs_DefineDosDeviceW(0,other,root));
    CHECK(compat_guest_drives_clone_context(context,&copy)==0);
    swprintf_s(path,64,L"%lc:\\ALIAS.TXT",other[0]);
    file=compat_fs_CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_NEW,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE && WriteFile(file,"SUBST",5,&written,NULL) && written==5);
    CloseHandle(file);file=INVALID_HANDLE_VALUE;
    CHECK(compat_fs_GetFileAttributesW(L"C:\\sub\\ALIAS.TXT")!=INVALID_FILE_ATTRIBUTES);
    CHECK(!QueryDosDeviceW(key,query,256) && GetLastError()==ERROR_FILE_NOT_FOUND);
    CHECK(!compat_fs_DefineDosDeviceW(DDD_REMOVE_DEFINITION|DDD_EXACT_MATCH_ON_REMOVE,key,L"C:\\wrong"));
    CHECK(compat_fs_DefineDosDeviceW(DDD_REMOVE_DEFINITION,key,L"C:\\sub"));
    CHECK(compat_fs_GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES);
    CHECK(compat_fs_DefineDosDeviceW(DDD_REMOVE_DEFINITION,other,NULL));
    compat_guest_fs_bind(copy);
    file=compat_fs_CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE);
    {char bytes[5];CHECK(ReadFile(file,bytes,5,&written,NULL) && written==5 && !memcmp(bytes,"SUBST",5));}
    CloseHandle(file);file=INVALID_HANDLE_VALUE;
    CHECK(compat_fs_DeleteFileW(path));
    CHECK(compat_fs_DefineDosDeviceW(DDD_REMOVE_DEFINITION,other,NULL));
    CHECK(compat_fs_DefineDosDeviceW(DDD_REMOVE_DEFINITION,key,NULL));
    CHECK(!(compat_guest_drives_mask(copy)&((1u<<first)|(1u<<second))));
    puts("private-SUBST-chain-file-identity-clone-removal-config-protection-host-isolation=PASS");
    result=TRUE;
done:
    if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
    compat_guest_fs_bind(NULL);compat_guest_drives_close(copy);compat_guest_drives_close(context);
    return result;
}

static BOOL device_list_contains(PCWSTR key)
{
    DWORD capacity=32768,count,error;PWSTR names,cursor;BOOL found=FALSE;
    while(capacity<=1048576){
        names=HeapAlloc(GetProcessHeap(),0,capacity*sizeof(WCHAR));
        if(!names)return FALSE;
        count=compat_fs_QueryDosDeviceW(NULL,names,capacity);error=GetLastError();
        if(count)for(cursor=names;*cursor;cursor+=wcslen(cursor)+1)
            if(!_wcsicmp(cursor,key))found=TRUE;
        HeapFree(GetProcessHeap(),0,names);
        if(count)return found;
        if(error!=ERROR_INSUFFICIENT_BUFFER){SetLastError(error);return FALSE;}
        capacity*=2;
    }
    SetLastError(ERROR_INSUFFICIENT_BUFFER);return FALSE;
}

int wmain(int argc,WCHAR **argv)
{
    WCHAR ini[2048],root[2048],other_root[2048],other_ini[2048];
    WCHAR before[32768],after[32768],sub[2048],runtime_entry[2300];
    WCHAR runtime_guest[]=L"O:\\sub\\relative.txt";
    compat_guest_drives *drives=NULL,*second=NULL,*invalid=NULL;
    PWSTR guest=NULL,host=NULL,cwd=NULL,short_name=NULL;
    HANDLE file=INVALID_HANDLE_VALUE;
    DWORD got,error,host_mask;
    int spare;
    char contents[8]={0};
    WIN32_FIND_DATAW found;
    BY_HANDLE_FILE_INFORMATION original_info,short_info;
    int result=1;
    if(argc!=2)return 64;
    swprintf_s(ini,2048,L"%ls\\ntvdm64.ini",argv[1]);
    swprintf_s(root,2048,L"%ls\\root",argv[1]);
    swprintf_s(other_root,2048,L"%ls\\other",argv[1]);
    swprintf_s(other_ini,2048,L"%ls\\other.ini",argv[1]);
    CHECK(CreateDirectoryW(root,NULL));CHECK(CreateDirectoryW(other_root,NULL));
    swprintf_s(sub,2048,L"%ls\\sub",root);CHECK(CreateDirectoryW(sub,NULL));
    CHECK(GetCurrentDirectoryW(32768,before));
    CHECK(GetModuleFileNameW(NULL,after,32768) && after[1]==L':');
    runtime_guest[0]=after[0];
    CHECK(runtime_guest[0]!=L'C' && runtime_guest[0]!=L'D');
    swprintf_s(runtime_entry,2300,L"%lc=%ls\r\n",runtime_guest[0],root);
    CHECK(config(ini,root,runtime_entry)==0);
    CHECK(compat_guest_drives_open(ini,&drives)==0);
    {
        WCHAR binary_file[2048];DWORD type=0xffffffff;
        swprintf_s(binary_file,2048,L"%ls\\N64CLASS.EXE",root);
        CHECK(GetFileAttributesW(L"C:\\N64CLASS.EXE")==INVALID_FILE_ATTRIBUTES);
        CHECK(CopyFileW(after,binary_file,TRUE));
        CHECK(!GetBinaryTypeW(L"C:\\N64CLASS.EXE",&type));
        compat_guest_fs_bind(drives);
        CHECK(compat_fs_GetBinaryTypeA("C:\\N64CLASS.EXE",&type) && type==SCS_32BIT_BINARY);
        CHECK(DeleteFileW(binary_file));
        type=0xffffffff;
        CHECK(!compat_fs_GetBinaryTypeW(L"C:\\N64CLASS.EXE",&type) && type==0xffffffff);
        compat_guest_fs_bind(NULL);
        CHECK(compat_fs_GetBinaryTypeW(after,&type) && type==SCS_32BIT_BINARY);
        puts("mapped-binary-classification-native-negative-missing-no-map=PASS");
    }
    CHECK(selection_contract(drives));
    CHECK(subst_contract(drives));
    CHECK(open_provider_contract(drives));
    CHECK(narrow_path_contract(drives));
    CHECK(temp_name_contract(drives));
    CHECK(ansi_fs_contract(drives));
    CHECK(bound_fs_contract(drives));
    CHECK(path_api_contract(drives));
    CHECK(shared_map_contexts(drives));
    CHECK(temp_contract(drives));
    CHECK(compat_guest_drives_mask(drives)==((1u<<2)|(1u<<3)|(1u<<(runtime_guest[0]-L'A'))));
    CHECK(compat_guest_drives_resolve(drives,L"C:\\",&guest,&host)==0);
    {
        DWORD sectors,bytes,free_clusters,total_clusters;
        BOOL ok=GetDiskFreeSpaceW(host,&sectors,&bytes,&free_clusters,&total_clusters);
        DWORD query_error=GetLastError();
        printf("volume-native-space ok=%u error=%lu type=%u\n",ok,query_error,GetDriveTypeW(host));
        if(ok)printf("volume-native-size sectors=%lu bytes=%lu total=%lu\n",sectors,bytes,total_clusters);
    }
    compat_guest_drives_free(guest);guest=NULL;compat_guest_drives_free(host);host=NULL;
    CHECK(compat_guest_drives_set_directory(drives,L"C:\\sub")==0);
    CHECK(compat_guest_drives_resolve(drives,L"relative.txt",&guest,&host)==0);
    CHECK(!wcscmp(guest,L"C:\\sub\\relative.txt"));
    CHECK(write_file(host,"FIRST",5));
    compat_guest_drives_free(guest);guest=NULL;compat_guest_drives_free(host);host=NULL;
    CHECK(compat_guest_drives_resolve(drives,runtime_guest,&guest,&host)==0);
    file=CreateFileW(host,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE);CloseHandle(file);file=INVALID_HANDLE_VALUE;
    compat_guest_drives_free(guest);guest=NULL;compat_guest_drives_free(host);host=NULL;
    CHECK(GetFileAttributesW(after)!=INVALID_FILE_ATTRIBUTES);
    puts("runtime-owning-drive-map-and-host-image=PASS");
    CHECK(compat_guest_drives_set_directory(drives,L"D:\\")==0);
    CHECK(compat_guest_drives_resolve(drives,L"C:relative.txt",&guest,&host)==0);
    CHECK(!wcscmp(guest,L"C:\\sub\\relative.txt"));
    file=CreateFileW(host,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE && ReadFile(file,contents,5,&got,NULL) && got==5);
    CHECK(!memcmp(contents,"FIRST",5));CloseHandle(file);file=INVALID_HANDLE_VALUE;
    compat_guest_drives_free(guest);guest=NULL;compat_guest_drives_free(host);host=NULL;
    CHECK(compat_guest_drives_resolve(drives,L"\\sub\\..\\root.txt",&guest,&host)==0);
    CHECK(!wcscmp(guest,L"D:\\root.txt"));CHECK(write_file(host,"ROOT",4));
    compat_guest_drives_free(guest);guest=NULL;compat_guest_drives_free(host);host=NULL;
    CHECK(compat_guest_drives_resolve(drives,L"C:\\..\\WINDOWS\\win.ini",&guest,&host)==0);
    CHECK(GetFileAttributesW(host)==INVALID_FILE_ATTRIBUTES);
    error=GetLastError();CHECK(error==ERROR_FILE_NOT_FOUND || error==ERROR_PATH_NOT_FOUND);
    compat_guest_drives_free(guest);guest=NULL;compat_guest_drives_free(host);host=NULL;
    CHECK(compat_guest_drives_set_directory(drives,L"C:\\missing")!=0);
    CHECK(compat_guest_drives_get_directory(drives,&cwd)==0 && !wcscmp(cwd,L"D:\\"));
    compat_guest_drives_free(cwd);cwd=NULL;
    CHECK(compat_guest_drives_resolve(drives,L"\\\\?\\C:\\Windows",&guest,&host)==ERROR_NOT_SUPPORTED);
    CHECK(!guest && !host);
    CHECK(GetCurrentDirectoryW(32768,after) && !wcscmp(before,after));
    puts("relative-per-drive-rooted-dot-paths-and-host-cwd=PASS");

    CHECK(compat_guest_directory_create(drives,L"C:\\API",NULL));
    file=compat_guest_file_create(drives,L"C:\\API\\file.txt",GENERIC_WRITE,0,
        NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE && WriteFile(file,"API",3,&got,NULL) && got==3);
    CloseHandle(file);file=INVALID_HANDLE_VALUE;
    CHECK(!compat_guest_file_move(drives,L"C:\\API\\file.txt",L"\\\\?\\C:\\renamed.txt",0));
    CHECK(GetLastError()==ERROR_NOT_SUPPORTED);
    CHECK(compat_guest_file_attributes_get(drives,L"C:\\API\\file.txt")!=INVALID_FILE_ATTRIBUTES);
    CHECK(compat_guest_file_move(drives,L"C:\\API\\file.txt",L"C:\\API\\renamed.txt",0));
    CHECK(compat_guest_file_attributes_get(drives,L"C:\\API\\file.txt")==INVALID_FILE_ATTRIBUTES);
    CHECK(compat_guest_file_move(drives,L"C:\\API\\renamed.txt",L"C:\\API\\file.txt",0));
    CHECK(!compat_guest_file_move(drives,L"C:\\API\\file.txt",L"C:\\API\\queued.txt",MOVEFILE_DELAY_UNTIL_REBOOT));
    CHECK(GetLastError()==ERROR_NOT_SUPPORTED);
    CHECK(compat_guest_file_attributes_set(drives,L"C:\\API\\file.txt",FILE_ATTRIBUTE_READONLY));
    CHECK(compat_guest_file_attributes_get(drives,L"C:\\API\\file.txt")&FILE_ATTRIBUTE_READONLY);
    CHECK(!compat_guest_file_delete(drives,L"C:\\API\\file.txt") && GetLastError()==ERROR_ACCESS_DENIED);
    file=compat_guest_file_find_first(drives,L"C:\\API\\*.txt",&found);
    CHECK(file!=INVALID_HANDLE_VALUE && !wcscmp(found.cFileName,L"file.txt"));
    FindClose(file);file=INVALID_HANDLE_VALUE;
    CHECK(compat_guest_file_attributes_set(drives,L"C:\\API\\file.txt",FILE_ATTRIBUTE_NORMAL));
    CHECK(compat_guest_file_delete(drives,L"C:\\API\\file.txt"));
    CHECK(compat_guest_directory_remove(drives,L"C:\\API"));
    file=compat_guest_file_create(drives,L"C:\\Windows\\win.ini",GENERIC_READ,
        FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file==INVALID_HANDLE_VALUE);
    error=GetLastError();CHECK(error==ERROR_FILE_NOT_FOUND || error==ERROR_PATH_NOT_FOUND);
    puts("guest-file-adapters-handles-enumeration-errors-and-no-fallback=PASS");
    CHECK(compat_guest_directory_create(drives,L"C:\\Long Directory For Mapping",NULL));
    file=compat_guest_file_create(drives,L"C:\\Long Directory For Mapping\\Long File Name.txt",
        GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_NEW,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE && WriteFile(file,"SHORT",5,&got,NULL) && got==5);
    CHECK(GetFileInformationByHandle(file,&original_info));CloseHandle(file);file=INVALID_HANDLE_VALUE;
    CHECK(compat_guest_drives_resolve(drives,L"C:\\Long Directory For Mapping\\Long File Name.txt",&guest,&host)==0);
    got=GetShortPathNameW(host,after,32768);
    printf("short-native-query length=%lu error=%lu\n",got,GetLastError());
    if(got)wprintf(L"short-native-result=%ls\n",after);
    compat_guest_drives_free(guest);guest=NULL;compat_guest_drives_free(host);host=NULL;
    error=compat_guest_drives_short_path(drives,L"C:\\Long Directory For Mapping\\Long File Name.txt",&short_name);
    printf("short-adapter-error=%lu\n",error);CHECK(error==0);
    CHECK(short_name[0]==L'C' && short_name[1]==L':' && short_name[2]==L'\\');
    CHECK(!wcsstr(short_name,L"GLOBALROOT") && !wcsstr(short_name,argv[1]));
    wprintf(L"guest-short-path=%ls\n",short_name);
    file=compat_guest_file_create(drives,short_name,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE && GetFileInformationByHandle(file,&short_info));
    CHECK(original_info.dwVolumeSerialNumber==short_info.dwVolumeSerialNumber &&
        original_info.nFileIndexHigh==short_info.nFileIndexHigh && original_info.nFileIndexLow==short_info.nFileIndexLow);
    CloseHandle(file);file=INVALID_HANDLE_VALUE;
    compat_guest_drives_free(short_name);short_name=NULL;
    CHECK(compat_guest_drives_short_path(drives,L"C:\\",&short_name)==0 && !wcscmp(short_name,L"C:\\"));
    compat_guest_drives_free(short_name);short_name=NULL;
    CHECK(compat_guest_drives_short_path(drives,L"C:\\Missing Short File.txt",&short_name)!=0 && !short_name);
    CHECK(compat_guest_file_delete(drives,L"C:\\Long Directory For Mapping\\Long File Name.txt"));
    CHECK(compat_guest_directory_remove(drives,L"C:\\Long Directory For Mapping"));
    puts("short-path-guest-prefix-root-and-file-identity=PASS");
    compat_guest_fs_bind(drives);
    {
        const char *devices[]={"NUL","C:\\NUL","C:\\NUL.txt"};
        unsigned device;
        for(device=0;device<sizeof(devices)/sizeof(devices[0]);++device){
            typedef ULONG (NTAPI *device_name_fn)(PWSTR);
            WCHAR wide[64];
            ULONG classification;
            device_name_fn classify=(device_name_fn)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"RtlIsDosDeviceName_U");
            CHECK(classify!=NULL);
            CHECK(MultiByteToWideChar(CP_OEMCP,0,devices[device],-1,wide,64));
            classification=classify(wide);
            printf("device-classify name=%s value=%08lx\n",devices[device],classification);
            file=CreateFileA(devices[device],GENERIC_WRITE,
                FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
            printf("device-baseline name=%s handle=%p error=%lu type=%lu\n",
                devices[device],file,GetLastError(),file==INVALID_HANDLE_VALUE?0:GetFileType(file));
            if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
            file=compat_guest_file_create_oem(devices[device],GENERIC_WRITE,
                FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
            printf("device-mapped name=%s handle=%p error=%lu type=%lu\n",
                devices[device],file,GetLastError(),file==INVALID_HANDLE_VALUE?0:GetFileType(file));
            if(!classification){
                CHECK(device==2 && file==INVALID_HANDLE_VALUE);
                /* On hosts classifying NUL.txt as a file, it must stay inside
                 * the mapped root rather than bypassing it as a device. */
                file=compat_guest_file_create_oem(devices[device],GENERIC_WRITE,
                    0,NULL,CREATE_NEW,0,NULL);
                CHECK(file!=INVALID_HANDLE_VALUE && GetFileType(file)==FILE_TYPE_DISK);
                CHECK(WriteFile(file,"FILE",4,&got,NULL) && got==4);
                CloseHandle(file);file=INVALID_HANDLE_VALUE;
                swprintf_s(sub,2048,L"%ls\\NUL.txt",root);
                CHECK(GetFileAttributesW(sub)!=INVALID_FILE_ATTRIBUTES);
                CHECK(compat_guest_file_delete(drives,wide));
                puts("device-like-file-remains-mapped=PASS");
                continue;
            }
            CHECK(file!=INVALID_HANDLE_VALUE && GetFileType(file)==FILE_TYPE_CHAR);
            CHECK(WriteFile(file,"NUL",3,&got,NULL) && got==3);
            CloseHandle(file);file=INVALID_HANDLE_VALUE;
        }
    }
    file=compat_guest_file_create_oem("\\\\.\\C:",GENERIC_READ,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file==INVALID_HANDLE_VALUE && GetLastError()==ERROR_NOT_SUPPORTED);
    file=compat_guest_file_create_oem("C:\\sub\\relative.txt",GENERIC_READ,
        FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE && ReadFile(file,contents,5,&got,NULL) && got==5);
    CHECK(!memcmp(contents,"FIRST",5));CloseHandle(file);file=INVALID_HANDLE_VALUE;
    file=compat_guest_file_create_oem("C:\\Windows\\win.ini",GENERIC_READ,
        FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file==INVALID_HANDLE_VALUE);
    error=GetLastError();CHECK(error==ERROR_FILE_NOT_FOUND || error==ERROR_PATH_NOT_FOUND);
    compat_guest_fs_bind(NULL);
    file=compat_guest_file_create_oem("C:\\Windows\\win.ini",GENERIC_READ,
        FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE);CloseHandle(file);file=INVALID_HANDLE_VALUE;
    puts("OEM-bound-mapping-and-unbound-host-ABI=PASS");

    host_mask=GetLogicalDrives();CHECK(host_mask!=0);
    for(spare=25;spare>=4 && (host_mask&(1u<<spare));--spare){}
    CHECK(spare>=4);
    swprintf_s(runtime_entry,2300,L"%lc=%ls\r\n",(WCHAR)(L'A'+spare),other_root);
    CHECK(config(other_ini,other_root,runtime_entry)==0);
    CHECK(compat_guest_drives_open(other_ini,&second)==0);
    CHECK(compat_guest_drives_logical_mask(second)==(host_mask|compat_guest_drives_mask(second)));
    CHECK(!(compat_guest_drives_logical_mask(drives)&(1u<<spare)));
    CHECK(GetLogicalDrives()==host_mask);
    {
        WCHAR key[3]={(WCHAR)(L'A'+spare),L':',0},target[32768];
        WCHAR native_target[32768];
        DWORD length,required;
        file=CreateFileW(other_root,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
            NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL);
        CHECK(file!=INVALID_HANDLE_VALUE);
        length=GetFinalPathNameByHandleW(file,native_target,32768,VOLUME_NAME_NT);
        CHECK(length>0 && length<32768);
        CloseHandle(file);file=INVALID_HANDLE_VALUE;
        compat_guest_fs_bind(second);
        required=compat_fs_QueryDosDeviceW(key,target,32768);
        CHECK(required==length+2 && !wcscmp(target,native_target) && !target[length+1]);
        CHECK(!compat_fs_QueryDosDeviceW(key,target,required-1) && GetLastError()==ERROR_INSUFFICIENT_BUFFER);
        CHECK(compat_fs_QueryDosDeviceW(L"c:",target,32768)==required && !wcscmp(target,native_target));
        CHECK(device_list_contains(key));
        CHECK(!QueryDosDeviceW(key,target,32768) && GetLastError()==ERROR_FILE_NOT_FOUND);
        compat_guest_fs_bind(NULL);
        CHECK(!compat_fs_QueryDosDeviceW(key,target,32768) && GetLastError()==ERROR_FILE_NOT_FOUND);
        puts("mapped-device-target-multistring-capacity-enumeration-and-host-isolation=PASS");
    }
    {
        DWORD sectors,bytes,available,total,expected_sectors,expected_bytes,expected_available,expected_total;
        DWORD serial,expected_serial;
        WCHAR physical_root[4]={other_root[0],L':',L'\\',0};
        CHECK(GetDiskFreeSpaceW(physical_root,&expected_sectors,&expected_bytes,&expected_available,&expected_total));
        CHECK(compat_guest_drive_space(second,L"C:\\",&sectors,&bytes,&available,&total));
        CHECK(sectors==expected_sectors && bytes==expected_bytes && total==expected_total);
        CHECK(compat_guest_drive_type(second,L"C:\\")==GetDriveTypeW(physical_root));
        CHECK(GetVolumeInformationW(physical_root,NULL,0,&expected_serial,NULL,NULL,NULL,0));
        SetLastError(ERROR_PATH_NOT_FOUND);
        CHECK(compat_guest_volume_information(second,L"C:\\",NULL,0,&serial,NULL,NULL,NULL,0));
        CHECK(GetLastError()==ERROR_PATH_NOT_FOUND);
        CHECK(serial==expected_serial);
        printf("mapped-volume type=%u sectors=%lu bytes=%lu total=%lu serial-match=PASS added-drive=%c\n",
            compat_guest_drive_type(second,L"C:\\"),sectors,bytes,total,'A'+spare);
    }
    CHECK(compat_guest_drives_resolve(second,L"C:\\sub\\relative.txt",&guest,&host)==0);
    CHECK(GetFileAttributesW(host)==INVALID_FILE_ATTRIBUTES);
    compat_guest_drives_free(guest);guest=NULL;compat_guest_drives_free(host);host=NULL;
    CHECK(compat_guest_drives_set_directory(second,L"C:\\")==0);
    CHECK(compat_guest_drives_get_directory(drives,&cwd)==0 && !wcscmp(cwd,L"D:\\"));
    compat_guest_drives_free(cwd);cwd=NULL;
    CHECK(RemoveDirectoryW(other_root));
    {
        DWORD sectors,bytes,available,total,serial;
        CHECK(compat_guest_drive_type(second,L"C:\\")==DRIVE_NO_ROOT_DIR);
        CHECK(!compat_guest_drive_space(second,L"C:\\",&sectors,&bytes,&available,&total));
        SetLastError(0x1234);
        CHECK(!compat_guest_volume_information(second,L"C:\\",NULL,0,&serial,NULL,NULL,NULL,0));
        CHECK(GetLastError()!=0x1234 && GetLastError()!=ERROR_SUCCESS);
        CHECK(GetLogicalDrives()==host_mask);
        puts("removed-target-volume-queries-fail-without-host-drive-fallback=PASS");
    }
    CHECK(compat_guest_drives_resolve(second,L"C:\\Windows\\win.ini",&guest,&host)==0);
    CHECK(GetFileAttributesW(host)==INVALID_FILE_ATTRIBUTES);
    error=GetLastError();CHECK(error==ERROR_FILE_NOT_FOUND || error==ERROR_PATH_NOT_FOUND);
    compat_guest_drives_free(guest);guest=NULL;compat_guest_drives_free(host);host=NULL;
    CHECK(CreateDirectoryW(other_root,NULL));
    puts("independent-instance-path-and-cwd=PASS");

    CHECK(config(other_ini,other_root,L"c=O:\\not-used\r\n")==0);
    CHECK(compat_guest_drives_open(other_ini,&invalid)==ERROR_DUP_NAME && !invalid);
    CHECK(config(other_ini,L"relative",L"")==0);
    CHECK(compat_guest_drives_open(other_ini,&invalid)==ERROR_BAD_PATHNAME && !invalid);
    CHECK(config(other_ini,ini,L"")==0);
    CHECK(compat_guest_drives_open(other_ini,&invalid)==ERROR_DIRECTORY && !invalid);
    swprintf_s(sub,2048,L"%ls\\missing",root);
    CHECK(config(other_ini,sub,L"")==0);
    CHECK(compat_guest_drives_open(other_ini,&invalid)!=0 && !invalid);
    CHECK(config(other_ini,root,L"invalid=value\r\n")==0);
    CHECK(compat_guest_drives_open(other_ini,&invalid)==ERROR_INVALID_DATA && !invalid);
    CHECK(DeleteFileW(other_ini));
    CHECK(compat_guest_drives_open(other_ini,&invalid)==0);
    CHECK(!invalid && compat_guest_drives_mask(invalid)==0);
    swprintf_s(sub,2048,L"%ls\\empty-mapping.ini",root);
    CHECK(write_file(sub,"[Drives]\r\n",sizeof("[Drives]\r\n")-1));
    CHECK(compat_guest_drives_open(sub,&invalid)==0 && !invalid);
    swprintf_s(sub,2048,L"%ls\\unrelated-section.ini",root);
    CHECK(write_file(sub,"[Unrelated]\r\nkey=value\r\n",
        sizeof("[Unrelated]\r\nkey=value\r\n")-1));
    CHECK(compat_guest_drives_open(sub,&invalid)==0 && !invalid);
    puts("invalid-config-no-partial-instance-absent-and-empty-mapping=PASS");
    compat_guest_drives_close(invalid);invalid=NULL;
    got=GetEnvironmentVariableW(L"ProgramW6432",after,32768);
    if(got && got<32768 && after[1]==L':' &&
        GetShortPathNameW(after,before,32768) && _wcsicmp(after,before)){
        WCHAR volume_root[4]={after[0],L':',L'\\',0};
        CHECK(config(other_ini,volume_root,L"")==0);
        CHECK(compat_guest_drives_open(other_ini,&invalid)==0);
        /* Existing host directory: query identity/aliases only, no mutation. */
        file=CreateFileW(after,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
            NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL);
        CHECK(file!=INVALID_HANDLE_VALUE && GetFileInformationByHandle(file,&original_info));
        CloseHandle(file);file=INVALID_HANDLE_VALUE;
        after[0]=L'C';before[0]=L'C';
        CHECK(compat_guest_drives_short_path(invalid,after,&short_name)==0);
        CHECK(!_wcsicmp(short_name,before));
        file=compat_guest_file_create(invalid,short_name,FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL);
        CHECK(file!=INVALID_HANDLE_VALUE && GetFileInformationByHandle(file,&short_info));
        CHECK(original_info.dwVolumeSerialNumber==short_info.dwVolumeSerialNumber &&
            original_info.nFileIndexHigh==short_info.nFileIndexHigh && original_info.nFileIndexLow==short_info.nFileIndexLow);
        CloseHandle(file);file=INVALID_HANDLE_VALUE;
        wprintf(L"existing-short-alias=%ls identity=PASS\n",short_name);
        compat_guest_drives_free(short_name);short_name=NULL;
        CHECK(compat_guest_drives_short_path(invalid,L"C:\\",&short_name)==0 && !wcscmp(short_name,L"C:\\"));
        compat_guest_drives_free(short_name);short_name=NULL;
    }else puts("existing-short-alias=UNAVAILABLE (long-name fallback tested)");
    result=0;
done:
    compat_guest_fs_bind(NULL);
    if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
    compat_guest_drives_free(guest);compat_guest_drives_free(host);compat_guest_drives_free(cwd);
    compat_guest_drives_free(short_name);
    compat_guest_drives_close(drives);compat_guest_drives_close(second);compat_guest_drives_close(invalid);
    printf("guest-paths-result=%d\n",result);return result;
}
