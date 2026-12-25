/* Current original NIDDB object, real mapping contexts, controlled VMM inputs.
 * Reuse existing owned register/memory boundary stubs; not a VMM runtime test. */
#include <windows.h>
#include <string.h>
#include <wchar.h>
#include "compat/include/guest_fs.h"
DWORD compat_fs_GetCurrentDirectoryOem(DWORD,PSTR);
#define main niddb_reference_main
#include "../../mvdm-host/softpc.new/base/bios/niddb_object_contract_fixture.c"
#undef main

typedef struct drive_slot {compat_guest_fs_drives *context;unsigned serial;} drive_slot;
static drive_slot **slots;
static unsigned created,retired;
static int omit_swap;
static void create_drive_slot(void **source)
{
    drive_slot *from=(drive_slot *)*source,*to=*slots;
    to->context=NULL;to->serial=++created;
    if(compat_guest_fs_drives_clone_context(from->context,&to->context))++errors;
}
static void retire_drive_slot(void)
{
    compat_guest_fs_drives_close((*slots)->context);(*slots)->context=NULL;++retired;
}
static void select_drive_slot(uint32_t id)
{
    current_virtual_byte=(uint8_t)id;
    if(!omit_swap)virtual_swap_instance();
    compat_guest_fs_bind((*slots)->context);
}
#define REQUIRE(x) do {if(!(x)){printf("NIDDB_DRIVE_FAIL line=%d error=%lu\n",__LINE__,GetLastError());goto done;}}while(0)
static int write_current(const char *value)
{
    DWORD count;BOOL ok;
    HANDLE file=compat_guest_fs_open_w(L"relative.txt",GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_ALWAYS,0,NULL);
    if(file==INVALID_HANDLE_VALUE)return 0;
    ok=WriteFile(file,value,1,&count,NULL) && count==1;CloseHandle(file);return ok;
}
static int read_alias(char expected)
{
    DWORD count;char value=0;BOOL ok;
    HANDLE file=compat_guest_fs_open_w(L"Z:\\relative.txt",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if(file==INVALID_HANDLE_VALUE)return 0;
    ok=ReadFile(file,&value,1,&count,NULL) && count==1 && value==expected;
    CloseHandle(file);return ok;
}
int wmain(int argc,wchar_t **argv)
{
    WCHAR root[2048],ini[2048];char narrow[128];compat_guest_fs_drives *base=NULL;
    uint32_t a,b,reused;unsigned serial_b;int result=1,started=0;
    if(argc!=2 && !(argc==3 && !wcscmp(argv[2],L"--omit-swap")))return 64;
    omit_swap=argc==3;
    if(GetLogicalDrives()&(1u<<25))return 65;
    swprintf_s(root,2048,L"%ls\\root",argv[1]);swprintf_s(ini,2048,L"%ls\\ntvdm64.ini",argv[1]);
    REQUIRE(CreateDirectoryW(root,NULL));
    REQUIRE(WritePrivateProfileStringW(L"Drives",L"C",root,ini));
    REQUIRE(compat_guest_fs_drives_open(ini,&base)==0);
    compat_guest_fs_bind(base);
    REQUIRE(compat_guest_fs_create_directory_w(L"C:\\one",NULL));
    REQUIRE(compat_guest_fs_create_directory_w(L"C:\\two",NULL));
    REQUIRE(compat_guest_fs_set_current_directory_w(L"C:\\"));
    slots=(drive_slot **)NIDDB_Allocate_Instance_Data(sizeof(drive_slot),create_drive_slot,retire_drive_slot);
    REQUIRE(slots && *slots);(*slots)->context=base;(*slots)->serial=0;
    a=control(3,100);started=1;
    REQUIRE(!errors && created==1);select_drive_slot(a);
    REQUIRE(compat_guest_fs_set_current_directory_w(L"C:\\one") && write_current("A"));
    REQUIRE(compat_guest_fs_define_dos_device_w(0,L"Z:",L"C:\\one"));
    b=control(9,200);REQUIRE(!errors && created==2);select_drive_slot(b);serial_b=(*slots)->serial;
    REQUIRE(compat_fs_GetCurrentDirectoryOem(128,narrow)==3 && !strcmp(narrow,"C:\\"));
    REQUIRE(!(compat_guest_fs_drives_mask((*slots)->context)&(1u<<25)));
    REQUIRE(compat_guest_fs_set_current_directory_w(L"C:\\two") && write_current("B"));
    REQUIRE(compat_guest_fs_define_dos_device_w(0,L"Z:",L"C:\\two"));
    select_drive_slot(a);
    if(omit_swap)puts("NIDDB_OMIT_SWAP_CONTROL checking A after B ran");
    REQUIRE(read_alias('A'));
    select_drive_slot(b);REQUIRE(read_alias('B'));
    select_drive_slot(a);REQUIRE(compat_fs_GetCurrentDirectoryOem(128,narrow)==6 && !strcmp(narrow,"C:\\one"));
    control(11,200);REQUIRE(retired==1);select_drive_slot(a);REQUIRE(read_alias('A'));
    reused=control(9,201);REQUIRE(reused==b && created==3 && !errors);
    select_drive_slot(reused);REQUIRE((*slots)->serial!=serial_b);
    REQUIRE(compat_fs_GetCurrentDirectoryOem(128,narrow)==3 && !strcmp(narrow,"C:\\"));
    REQUIRE(!(compat_guest_fs_drives_mask((*slots)->context)&(1u<<25)));
    select_drive_slot(a);REQUIRE(read_alias('A'));
    control(5,100);started=0;
    REQUIRE(retired==3 && !errors && !NIDDB_is_active() && (*slots)->context==base);
    REQUIRE(!(GetLogicalDrives()&(1u<<25)));
    puts("NIDDB_MAPPING_CONTEXTS two-vm-cwd=PASS two-vm-SUBST=PASS reuse-reset=PASS callbacks=3 host-Z-absent=PASS");
    result=0;
done:
    compat_guest_fs_bind(NULL);
    if(started)control(5,100);
    if(slots)NIDDB_Deallocate_Instance_Data((void **)slots);
    compat_guest_fs_drives_close(base);
    return result;
}
