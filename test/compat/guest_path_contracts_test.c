#define WIN32_LEAN_AND_MEAN
#include <nt.h>
#include <winternl.h>
#include <stdio.h>
#include <wchar.h>
#include <stdlib.h>
#include "compat/include/guest_fs.h"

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

static BOOL narrow_path_contract(compat_guest_drives *owner)
{
    compat_guest_drives *context=NULL;
    CHAR output[MAX_PATH],small[2]={'x','y'},*part=NULL;
    WCHAR host_before[MAX_PATH],host_after[MAX_PATH];
    DWORD length,serial;BOOL result=FALSE;
    CHECK(GetCurrentDirectoryW(MAX_PATH,host_before));
    CHECK(compat_guest_drives_clone_context(owner,&context)==0);
    compat_guest_fs_bind(context);
    if(GetEnvironmentVariableA("SystemDrive",output,sizeof(output))==2 && !_stricmp(output,"C:")){
        CHECK(guest_temp_env("SystemRoot",NULL,0)==4);
        CHECK(guest_temp_env("SystemRoot",output,sizeof(output))==3 && !_stricmp(output,"C:\\"));
    }
    CHECK(compat_fs_SetCurrentDirectoryOem("C:\\sub"));
    CHECK(compat_fs_GetCurrentDirectoryOem(MAX_PATH,output)==6 && !strcmp(output,"C:\\sub"));
    length=compat_fs_GetFullPathNameOem("..\\probe.txt",0,NULL,&part);
    CHECK(length==13 && part==NULL);
    CHECK(compat_fs_GetFullPathNameOem("..\\probe.txt",2,small,&part)==length);
    CHECK(small[0]=='x' && small[1]=='y' && part==NULL);
    strcpy_s(output,MAX_PATH,"..\\probe.txt");
    CHECK(compat_fs_GetFullPathNameOem(output,MAX_PATH,output,&part)==12);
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
    CHAR narrow[MAX_PATH]={0},contents[4];DWORD count,flags;
    SECURITY_ATTRIBUTES security={sizeof(security),NULL,TRUE};
    HANDLE writer=INVALID_HANDLE_VALUE,reader=INVALID_HANDLE_VALUE;
    BOOL result=FALSE;
    compat_guest_fs_bind(drives);
    CHECK(compat_fs_GetTempFileNameW(L"C:\\sub",L"scs",0,first));
    CHECK(compat_fs_GetTempFileNameW(L"C:\\sub",L"scs",0,second));
    CHECK(wcscmp(first,second) && !wcsncmp(first,L"C:\\sub\\scs",10));
    CHECK(compat_fs_GetTempFileNameW(L"C:\\sub",L"scs",0x1234,named)==0x1234);
    CHECK(!wcscmp(named,L"C:\\sub\\scs1234.tmp"));
    CHECK(compat_fs_GetFileAttributesW(named)==INVALID_FILE_ATTRIBUTES);
    writer=guest_open_w(first,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
        &security,OPEN_EXISTING,FILE_ATTRIBUTE_TEMPORARY,NULL);
    CHECK(writer!=INVALID_HANDLE_VALUE);
    CHECK(GetHandleInformation(writer,&flags) && (flags&HANDLE_FLAG_INHERIT));
    CHECK(WriteFile(writer,"CONF",4,&count,NULL) && count==4);
    CHECK(compat_fs_GetShortPathNameW(first,short_name,MAX_PATH));
    reader=guest_open_w(short_name,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,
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
    CHECK(!compat_fs_GetTempFileNameW(L"C:\\Windows",L"scs",0,named));
    CHECK(!wcscmp(named,L"untouched"));
    puts("scratch-host-producer-guest-name-reader-short-path-delete=PASS");
    puts("scratch-missing-directory-no-host-fallback=PASS");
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

static BOOL shared_map_contexts(compat_guest_drives *owner)
{
    compat_guest_drives *first=NULL,*second=NULL;
    WCHAR guest[MAX_PATH],host[MAX_PATH];BOOL result=FALSE;
    CHECK(compat_guest_drives_clone_context(owner,&first)==0);
    CHECK(compat_guest_drives_clone_context(first,&second)==0);
    compat_guest_fs_bind(first);
    CHECK(compat_fs_SetCurrentDirectoryW(L"C:\\sub"));
    compat_guest_fs_bind(second);
    CHECK(compat_fs_SetCurrentDirectoryW(L"D:\\"));
    compat_guest_fs_bind(first);
    CHECK(guest_path_pair(L"probe.txt",guest,host));
    CHECK(!wcscmp(guest,L"C:\\sub\\probe.txt"));
    compat_guest_fs_bind(second);
    CHECK(guest_path_pair(L"probe.txt",guest,host));
    CHECK(!wcscmp(guest,L"D:\\probe.txt"));
    compat_guest_drives_close(first);first=NULL;
    CHECK(guest_path_pair(L"C:probe.txt",guest,host));
    CHECK(!wcscmp(guest,L"C:\\probe.txt"));
    CHECK(compat_fs_SetCurrentDirectoryW(L"C:\\sub"));
    CHECK(compat_fs_SetCurrentDirectoryW(L"D:\\"));
    CHECK(guest_path_pair(L"C:\\missing",guest,host));
    CHECK(!SetCurrentDirectoryW(host));
    DWORD expected=GetLastError();
    SetLastError(ERROR_SUCCESS);
    CHECK(!compat_fs_SetCurrentDirectoryW(L"C:\\missing") && GetLastError()==expected);
    CHECK(compat_fs_GetCurrentDirectoryW(MAX_PATH,guest) && !wcscmp(guest,L"D:\\"));
    CHECK(guest_path_pair(L"C:probe.txt",guest,host));
    CHECK(!wcscmp(guest,L"C:\\sub\\probe.txt"));
    puts("failed-set-preserves-default-and-drive-relative-path=PASS");
    puts("shared-map-independent-cwd-and-parent-context-retirement=PASS");
    result=TRUE;
done:
    compat_guest_fs_bind(NULL);
    compat_guest_drives_close(first);compat_guest_drives_close(second);
    return result;
}

static BOOL path_api_contract(compat_guest_drives *owner)
{
    compat_guest_drives *context=NULL;
    WCHAR value[128]=L"unchanged",small[2]={L'X',0};PWSTR part=(PWSTR)1;
    DWORD need;BOOL result=FALSE;
    CHECK(compat_guest_drives_clone_context(owner,&context)==0);
    compat_guest_fs_bind(context);
    CHECK(compat_fs_SetCurrentDirectoryW(L"C:\\sub"));
    need=compat_fs_GetFullPathNameW(L"file.txt",0,NULL,&part);
    CHECK(need==16 && !part);
    CHECK(compat_fs_GetFullPathNameW(L"file.txt",2,small,&part)==need);
    CHECK(small[0]==L'X' && !part);
    CHECK(compat_fs_GetFullPathNameW(L"file.txt",128,value,&part)==15);
    CHECK(!wcscmp(value,L"C:\\sub\\file.txt") && part==value+7);
    CHECK(compat_fs_GetFullPathNameW(value,128,value,&part)==15);
    CHECK(!wcscmp(value,L"C:\\sub\\file.txt"));
    CHECK(compat_fs_GetCurrentDirectoryW(0,NULL)==7);
    CHECK(compat_fs_GetCurrentDirectoryW(128,value)==6 && !wcscmp(value,L"C:\\sub"));
    CHECK(compat_fs_GetFullPathNameW(L"C:\\",128,value,&part)==3 && !part);
    CHECK(compat_fs_GetFullPathNameW(L"file.txt",128,NULL,&part)==0 && GetLastError()==ERROR_INVALID_PARAMETER);
    CHECK(compat_fs_GetShortPathNameW(L"C:\\sub",value,128)==6 && !wcscmp(value,L"C:\\sub"));
    puts("path-api-sizing-aliasing-filepart-and-guest-only-output=PASS");
    result=TRUE;
done:
    compat_guest_fs_bind(NULL);compat_guest_drives_close(context);return result;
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
        if(!compat_fs_SetCurrentDirectoryW(L"D:\\"))return INVALID_HANDLE_VALUE;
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
    file=guest_open_w(L"CONOUT$",GENERIC_WRITE,0,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file==INVALID_HANDLE_VALUE && provider_calls==1 && !wcscmp(provider_path,L"CONOUT$"));
    provider_calls=0;
    file=guest_open_w(L"\\\\.\\C:",GENERIC_READ,0,NULL,OPEN_EXISTING,0,NULL);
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
    CHECK(compat_fs_SetCurrentDirectoryW(L"C:\\ANSITEST"));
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
        CHECK(compat_fs_MoveFileExW(wide,L"renamed.txt",0));
        CHECK(compat_fs_GetFileAttributesA("renamed.txt")!=INVALID_FILE_ATTRIBUTES);
        CHECK(compat_fs_SetFileAttributesW(L"renamed.txt",FILE_ATTRIBUTE_NORMAL));
        CHECK(compat_fs_DeleteFileA("renamed.txt"));
    }
    CHECK(compat_fs_SetCurrentDirectoryW(L"C:\\"));
    CHECK(compat_fs_RemoveDirectoryW(L"C:\\ANSITEST"));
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
        file=guest_open_w(L"ABI.TXT",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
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
            got=guest_GetFullPathName_U(L"ABI.TXT",capacity,actual,&actual_part);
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
    CHECK(compat_fs_MoveFileExW(L"ABI.TXT",L"MOVED.TXT",0));
    CHECK(compat_fs_GetFileAttributesW(L"ABI.TXT")==INVALID_FILE_ATTRIBUTES);
    CHECK(compat_fs_MoveFileExW(L"MOVED.TXT",L"RENAMED.TXT",0));
    find=compat_fs_FindFirstFileW(L"*.TXT",&data);
    CHECK(find!=INVALID_HANDLE_VALUE && !wcscmp(data.cFileName,L"RENAMED.TXT"));
    FindClose(find);find=INVALID_HANDLE_VALUE;
    CHECK(guest_GetFullPathName_U(L"RENAMED.TXT",sizeof(path),path,NULL)>0);
    CHECK(!wcscmp(path,L"C:\\ABITEST\\RENAMED.TXT"));
    CHECK(compat_fs_SetFileAttributesW(path,FILE_ATTRIBUTE_READONLY));
    CHECK(!compat_fs_DeleteFileW(path) && GetLastError()==ERROR_ACCESS_DENIED);
    CHECK(compat_fs_SetFileAttributesW(path,FILE_ATTRIBUTE_NORMAL));
    CHECK(compat_fs_DeleteFileW(path));
    CHECK(compat_fs_SetCurrentDirectoryW(L"C:\\"));
    CHECK(compat_fs_RemoveDirectoryW(L"C:\\ABITEST"));
    CHECK(GetCurrentDirectoryW(32768,after) && !wcscmp(before,after));
    compat_guest_fs_bind(NULL);
    CHECK(guest_GetFullPathName_U(L".",sizeof(after),after,NULL)==
        GetFullPathNameW(L".",32768,before,NULL)*sizeof(WCHAR));
    CHECK(!wcscmp(before,after));
    CHECK(guest_GetFullPathName_U(L"native-relative.txt",sizeof(after),after,NULL)==
        GetFullPathNameW(L"native-relative.txt",32768,before,NULL)*sizeof(WCHAR));
    CHECK(!wcscmp(after,before));
    puts("bound-fs-oem-write-wide-query-rename-find-delete-host-cwd=PASS");
    result=TRUE;
done:
    if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
    if(find!=INVALID_HANDLE_VALUE)FindClose(find);
    compat_guest_fs_bind(NULL);compat_guest_drives_close(context);return result;
}

typedef struct selection_case {compat_guest_drives *context;DWORD error;unsigned calls;} selection_case;
static unsigned selection_native_opens;
static DWORD select_case(void *argument,compat_guest_drives **output)
{
    selection_case *test=argument;++test->calls;*output=test->context;return test->error;
}
static HANDLE WINAPI selection_open(LPCWSTR name,DWORD access,DWORD share,
    LPSECURITY_ATTRIBUTES security,DWORD disposition,DWORD flags,HANDLE template_file)
{
    (void)name;(void)access;(void)share;(void)security;(void)disposition;(void)flags;(void)template_file;
    ++selection_native_opens;SetLastError(ERROR_GEN_FAILURE);return INVALID_HANDLE_VALUE;
}
static BOOL selection_contract(compat_guest_drives *owner)
{
    selection_case test={owner,ERROR_NOT_READY,0};
    const DWORD failures[]={ERROR_NOT_READY,ERROR_NOT_ENOUGH_MEMORY,ERROR_ACCESS_DENIED};
    WCHAR wide[256];CHAR narrow[256];WIN32_FIND_DATAW data;unsigned i;
    BOOL result=FALSE;
    compat_guest_fs_bind(owner);
    compat_guest_fs_select_provider(select_case,&test);
    compat_guest_fs_open_provider(selection_open);selection_native_opens=0;
    for(i=0;i<sizeof(failures)/sizeof(failures[0]);++i){
        test.error=failures[i];
#define REJECT(call,sentinel) do { test.calls=0; \
    CHECK((call)==(sentinel) && GetLastError()==test.error); \
    CHECK(test.calls==1); } while(0)
        CHECK(compat_guest_fs_active());
        REJECT(guest_open_w(L"C:\\Windows\\win.ini",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL),INVALID_HANDLE_VALUE);
        REJECT(compat_guest_file_create_oem("C:\\Windows\\win.ini",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL),INVALID_HANDLE_VALUE);
        REJECT(compat_fs_GetFileAttributesW(NULL),INVALID_FILE_ATTRIBUTES);
        REJECT(compat_fs_DeleteFileW(NULL),FALSE);
        REJECT(compat_fs_SetFileAttributesW(NULL,0),FALSE);
        REJECT(compat_fs_CreateDirectoryW(NULL,NULL),FALSE);
        REJECT(compat_fs_RemoveDirectoryW(NULL),FALSE);
        REJECT(compat_fs_FindFirstFileW(NULL,&data),INVALID_HANDLE_VALUE);
        REJECT(compat_fs_MoveFileExW(NULL,NULL,0),FALSE);
        REJECT(compat_fs_MoveFileExW(NULL,NULL,0),FALSE);
        REJECT(compat_fs_GetShortPathNameW(L"C:\\",wide,256),0);
        REJECT(compat_fs_SetCurrentDirectoryW(NULL),FALSE);
        REJECT(compat_fs_GetDriveTypeW(L"C:\\"),DRIVE_UNKNOWN);
        REJECT(compat_fs_GetDiskFreeSpaceW(NULL,NULL,NULL,NULL,NULL),FALSE);
        REJECT(compat_fs_GetVolumeInformationW(NULL,NULL,0,NULL,NULL,NULL,NULL,0),FALSE);
        REJECT(compat_fs_GetTempFileNameW(L"C:\\",L"tmp",1,wide),0);
        REJECT(compat_fs_GetTempFileNameA("C:\\","tmp",1,narrow),0);
        {
            LPSTR part=(LPSTR)1;
            REJECT(compat_fs_GetFullPathNameOem("C:\\",256,narrow,&part),0);
            CHECK(!part);
        }
        REJECT(compat_fs_GetShortPathNameA("C:\\",narrow,256),0);
        REJECT(compat_fs_GetCurrentDirectoryOem(256,narrow),0);
        REJECT(guest_GetFullPathName_U(L"C:\\",sizeof(wide),wide,NULL),0);
        REJECT(compat_fs_QueryDosDeviceW(L"C:",wide,256),0);
        {
            UNICODE_STRING converted={2,2,(PWSTR)1};PWSTR part=(PWSTR)1;
            REJECT(guest_DosPathNameToNtPathName_U(L"C:\\",&converted,&part,NULL),FALSE);
            CHECK(!converted.Buffer && !converted.Length && !part);
        }
        REJECT(compat_fs_DefineDosDeviceW(0,NULL,NULL),FALSE);
        REJECT(compat_guest_fs_raw_disk_allowed(2),FALSE);
#undef REJECT
    }
    CHECK(selection_native_opens==0);
    test.error=0;test.context=NULL;
    CHECK(compat_fs_GetFileAttributesW(NULL)==INVALID_FILE_ATTRIBUTES && GetLastError()==ERROR_INVALID_STATE);
    CHECK(selection_native_opens==0);
    test.context=owner;
    CHECK(guest_GetFullPathName_U(L"C:\\",sizeof(wide),wide,NULL)==3*sizeof(WCHAR) && !wcscmp(wide,L"C:\\"));
    test.calls=0;
    CHECK(compat_fs_GetFullPathNameOem("C:\\sub",256,narrow,NULL)==6);
    CHECK(!strcmp(narrow,"C:\\sub") && test.calls==1);
    CHECK(compat_fs_GetShortPathNameA("C:\\sub",narrow,256)==6 && test.calls==2);
    CHECK(compat_fs_GetCurrentDirectoryOem(256,narrow) && test.calls==3);
    CHECK(compat_fs_GetTempFileNameA("C:\\sub","tmp",0x1234,narrow)==0x1234 && test.calls==4);
    CHECK(!compat_guest_fs_raw_disk_allowed(2) && GetLastError()==ERROR_NOT_SUPPORTED);
    CHECK(!compat_guest_fs_raw_disk_allowed(26) && GetLastError()==ERROR_INVALID_DRIVE);
    test.error=ERROR_ACCESS_DENIED;
    CHECK(guest_open_w(L"trusted-resource",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL)==INVALID_HANDLE_VALUE);
    CHECK(selection_native_opens==0);
    puts("selector-not-ready-OOM-wrong-thread-errors-no-native-fallback-null-rejected=PASS");
    result=TRUE;
done:
    compat_guest_fs_select_provider(NULL,NULL);compat_guest_fs_open_provider(NULL);compat_guest_fs_bind(NULL);
    return result;
}

static BOOL alias_disk_policy(compat_guest_drives *owner)
{
    compat_guest_drives *context=NULL;
    DWORD error=ERROR_ALREADY_EXISTS;
    unsigned drive=4;
    BOOL result=FALSE;
    WCHAR guest[MAX_PATH],host[MAX_PATH],root[MAX_PATH],direct[MAX_PATH];
    WCHAR path[]=L"?:\\sub\\..\\probe.txt";
    CHECK(!compat_guest_drives_clone_context(owner,&context));
    for(;drive<26 && error==ERROR_ALREADY_EXISTS;++drive)
        error=compat_guest_drives_subst(context,drive,L"C:\\",0);
    CHECK(error==ERROR_SUCCESS);
    --drive;
    path[0]=(WCHAR)(L'A'+drive);
    compat_guest_fs_bind(context);
    CHECK(guest_path_pair(path,guest,host));
    CHECK(guest_path_pair(L"C:\\probe.txt",root,direct));
    CHECK(guest!=host && guest[0]==path[0] && !wcscmp(guest+1,L":\\probe.txt"));
    CHECK(!wcscmp(host,direct));
    guest[0]=0;
    CHECK(!wcscmp(host,direct));
    compat_guest_fs_bind(context);
    CHECK(!compat_guest_fs_raw_disk_allowed(drive) && GetLastError()==ERROR_NOT_SUPPORTED);
    CHECK(!compat_guest_drives_subst(context,drive,NULL,DDD_REMOVE_DEFINITION));
    CHECK(compat_guest_fs_raw_disk_allowed(drive));
    result=TRUE;
done:
    compat_guest_fs_bind(NULL);
    compat_guest_drives_close(context);
    return result;
}

static compat_drive_environment *current;
static compat_drive_environment *select_drive(void) { return current; }

static BOOL drive_environment_contract(compat_guest_drives *map,PCWSTR root)
{
    compat_drive_environment pair[2] = {0};
    WCHAR logical[MAX_PATH],physical[MAX_PATH],expected[MAX_PATH];
    char path[32], saved[32768], after[32768];
    DWORD prior = GetEnvironmentVariableA("=O:", saved, sizeof(saved));
    BOOL ok = FALSE;
    unsigned vm, drive;
    compat_guest_fs_bind(map);
    compat_guest_fs_drive_provider(select_drive);
    current = &pair[0];
    CHECK(guest_env_set("=O:", "O:\\VA"));
    CHECK(guest_env_set("=P:", "P:\\ONE"));
    current = &pair[1];
    CHECK(guest_env_set("=o:", "O:\\VB"));
    CHECK(guest_directory_pair(14,logical,physical) && !wcscmp(logical,L"O:\\VB"));
    CHECK(swprintf_s(expected,MAX_PATH,L"%ls\\VB",root)>0 && !wcscmp(physical,expected));
    CHECK(guest_env_get("=O:", NULL, 0) == 6);
    CHECK(guest_env_get("=O:", path, 5) == 6);
    CHECK(guest_env_get("=O:", path, 6) == 5 && !strcmp(path,"O:\\VB"));
    CHECK(guest_env_set("=O:", NULL));
    CHECK(!guest_env_get("=O:", path, sizeof(path)) && GetLastError() == ERROR_ENVVAR_NOT_FOUND);
    current = &pair[0];
    CHECK(guest_env_get("=O:", path, sizeof(path)) == 5 && !strcmp(path,"O:\\VA"));
    CHECK(guest_directory_pair(14,logical,physical) && !wcscmp(logical,L"O:\\VA"));
    CHECK(swprintf_s(expected,MAX_PATH,L"%ls\\VA",root)>0 && !wcscmp(physical,expected));
    CHECK(guest_env_get("=P:", path, sizeof(path)) == 6 && !strcmp(path,"P:\\ONE"));
    CHECK(GetEnvironmentVariableA("=O:", after, sizeof(after)) == prior && (!prior || !strcmp(saved,after)));
    ok = TRUE;
done:
    compat_guest_fs_drive_provider(NULL);
    compat_guest_fs_bind(NULL);
    current = NULL;
    for(vm=0;vm<2;vm++)for(drive=0;drive<26;drive++)
        if(pair[vm].value[drive])HeapFree(GetProcessHeap(),0,pair[vm].value[drive]);
    return ok;
}

int wmain(int argc, WCHAR **argv)
{
    WCHAR ini[2048], sub[2048], config[8192];
    compat_guest_drives *drives = NULL;
    int length, status = 1;
    if (argc != 3) return 64;
    CHECK(swprintf_s(ini, ARRAYSIZE(ini), L"%ls\\ntvdm64.ini", argv[1]) > 0);
    CHECK(swprintf_s(sub, ARRAYSIZE(sub), L"%ls\\sub", argv[1]) > 0);
    CHECK(CreateDirectoryW(sub, NULL));
    CHECK(swprintf_s(sub, ARRAYSIZE(sub), L"%ls\\\u6d4b\u8bd5", argv[1]) > 0);
    CHECK(CreateDirectoryW(sub,NULL));
    length = swprintf_s(config, ARRAYSIZE(config), L"\xfeff[Drives]\r\nC=%ls\r\nD=%ls\r\nO=%ls\r\n", argv[1], argv[1], sub);
    CHECK(length > 0 && write_file(ini, config, (DWORD)length * sizeof(WCHAR)));
    CHECK(!compat_guest_drives_open(ini, &drives) && drives);
    if (!wcscmp(argv[2], L"paths")) {
        CHECK(shared_map_contexts(drives));
        CHECK(path_api_contract(drives));
        CHECK(narrow_path_contract(drives));
    } else if (!wcscmp(argv[2], L"temp")) {
        CHECK(temp_name_contract(drives));
    } else if (!wcscmp(argv[2], L"files")) {
        CHECK(ansi_fs_contract(drives));
        CHECK(bound_fs_contract(drives));
    } else if (!wcscmp(argv[2], L"provider")) {
        CHECK(drive_environment_contract(drives,sub));
        CHECK(selection_contract(drives));
        CHECK(open_provider_contract(drives));
        CHECK(alias_disk_policy(drives));
    } else {
        fprintf(stderr, "Unknown guest path profile\n");
        goto done;
    }
    status = 0;
done:
    compat_guest_drives_close(drives);
    return status;
}
