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
    CHECK(subst_contract(drives));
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
    file=compat_guest_file_open(drives,NULL,L"C:\\API\\file.txt",GENERIC_WRITE,0,
        NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL,FALSE);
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
    file=compat_guest_file_open(drives,NULL,L"C:\\Windows\\win.ini",GENERIC_READ,
        FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL,FALSE);
    CHECK(file==INVALID_HANDLE_VALUE);
    error=GetLastError();CHECK(error==ERROR_FILE_NOT_FOUND || error==ERROR_PATH_NOT_FOUND);
    puts("guest-file-adapters-handles-enumeration-errors-and-no-fallback=PASS");
    CHECK(compat_guest_directory_create(drives,L"C:\\Long Directory For Mapping",NULL));
    file=compat_guest_file_open(drives,NULL,L"C:\\Long Directory For Mapping\\Long File Name.txt",
        GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_NEW,0,NULL,FALSE);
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
    file=compat_guest_file_open(drives,NULL,short_name,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL,FALSE);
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
        file=compat_guest_file_open(invalid,NULL,short_name,FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL,FALSE);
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
