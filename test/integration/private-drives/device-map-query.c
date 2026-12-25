#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include "compat/guest-fs/guest_device_map_interface.h"
#include "compat/include/guest_fs.h"
typedef LONG (NTAPI *native_fn)(HANDLE,ULONG,PVOID,ULONG,PULONG);
typedef struct query {ULONG map;BYTE type[32];} query;
#define CHECK(x) do{if(!(x)){printf("FAIL line=%u error=%lu\n",__LINE__,GetLastError());goto done;}}while(0)
static DWORD reject(void *unused,compat_guest_fs_drives **out)
{(void)unused;*out=NULL;return ERROR_ACCESS_DENIED;}
int wmain(int argc,wchar_t **argv)
{
    WCHAR root[2048],gone[2048],ini[2048];compat_guest_fs_drives *d=NULL;
    query host,guest,again;ULONG returned;int result=1;unsigned i,mapped_type=0,alias_drive=26;BOOL moved=FALSE;
    native_fn native_query=(native_fn)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtQueryInformationProcess");
    if(argc!=2 && argc!=3)return 64;
    swprintf_s(root,2048,L"%ls\\root",argv[1]);swprintf_s(gone,2048,L"%ls\\gone",argv[1]);
    swprintf_s(ini,2048,L"%ls\\ntvdm64.ini",argv[1]);
    CHECK(native_query && native_query(GetCurrentProcess(),23,&host,sizeof(host),NULL)>=0);
    CHECK(!(host.map&(1u<<25)));CHECK(CreateDirectoryW(root,NULL));
    CHECK(WritePrivateProfileStringW(L"Drives",L"C",root,ini));
    CHECK(WritePrivateProfileStringW(L"Drives",L"Z",root,ini));
    CHECK(!compat_guest_fs_drives_open(ini,&d));compat_guest_fs_bind(d);
    CHECK((argc==3?native_query(GetCurrentProcess(),23,&guest,sizeof(guest),&returned):compat_guest_fs_query_process_information(GetCurrentProcess(),23,&guest,sizeof(guest),&returned))>=0);
    CHECK(returned==sizeof(guest) && (guest.map&(1u<<25)));
    CHECK(guest.type[25]==compat_guest_fs_drive_type(d,L"Z:\\") && guest.type[25]>=2);
    CHECK(guest.type[2]==guest.type[25]);
    mapped_type=guest.type[25];
    for(i=0;i<32;++i)if(i!=2 && i!=25)CHECK(guest.type[i]==host.type[i]);
    CHECK(compat_guest_fs_query_process_information(GetCurrentProcess(),23,&again,sizeof(again)-1,&returned)==(LONG)0xc0000004 && returned==36);
    CHECK(compat_guest_fs_query_process_information(GetCurrentProcess(),23,NULL,36,NULL)==(LONG)0xc000000d);
    for(i=3;i<25;++i){
        WCHAR name[3]={(WCHAR)(L'A'+i),L':',0},native_name[4];
        if(!QueryDosDeviceW(name,native_name,4) && GetLastError()==ERROR_FILE_NOT_FOUND){alias_drive=i;break;}
    }
    CHECK(alias_drive<26);
    CHECK(!compat_guest_fs_drives_subst(d,alias_drive,L"C:\\",0));
    CHECK(compat_guest_fs_query_process_information(GetCurrentProcess(),23,&guest,36,NULL)>=0 && guest.type[alias_drive]==guest.type[2] && (guest.map&(1u<<alias_drive)));
    CHECK(MoveFileW(root,gone));moved=TRUE;
    CHECK(compat_guest_fs_query_process_information(GetCurrentProcess(),23,&guest,36,NULL)>=0);
    CHECK(!guest.type[2] && !guest.type[alias_drive] && !guest.type[25]);
    CHECK(MoveFileW(gone,root));moved=FALSE;
    compat_guest_fs_select_provider(reject,NULL);FillMemory(&guest,sizeof(guest),0x55);
    CHECK(compat_guest_fs_query_process_information(GetCurrentProcess(),23,&guest,36,NULL)<0 && guest.map==0x55555555);
    compat_guest_fs_select_provider(NULL,NULL);compat_guest_fs_bind(NULL);
    CHECK(compat_guest_fs_query_process_information(GetCurrentProcess(),23,&guest,36,NULL)>=0);
    CHECK(native_query(GetCurrentProcess(),23,&again,36,NULL)>=0);
    CHECK(!memcmp(&host,&again,36) && !memcmp(&guest,&again,36));
    printf("DEVICE_MAP mapped-Z=%u native-Z=%u alias disappearance capacity selection-error no-map host-unchanged=PASS\n",mapped_type,(unsigned)host.type[25]);result=0;
done:
    if(moved)MoveFileW(gone,root);
    compat_guest_fs_select_provider(NULL,NULL);compat_guest_fs_bind(NULL);compat_guest_fs_drives_close(d);return result;
}
