/* Native contract checks with a test-owned filesystem and explicit VDD stubs.
 * This is not evidence of guest PSP ownership or real worker routing. */
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
static BOOL fail_alias;
static BOOL WINAPI test_short_name(HANDLE file, LPCWSTR name);
#define SetFileShortNameW test_short_name
#include "../../../../src/addon/win95-drv/lfncmp95-dll/lfncmp95.c"
#undef SetFileShortNameW
static BOOL WINAPI test_short_name(HANDLE file, LPCWSTR name)
{
    if (fail_alias) {
        fail_alias = FALSE;
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    return SetFileShortNameW(file, name);
}
/* Exact original source is projected by CMake; initialize its DOS epoch as
 * DemInit does. These macros reproduce demlfn.h's status representation. */
#define dtfDos 1
#define dtfWin32 0
#define STATUS_SUCCESS 0
#define NT_STATUS_FROM_WIN32(e) (0x80070000u | (e))
#define GET_LAST_STATUS() NT_STATUS_FROM_WIN32(GetLastError())
static FILETIME gFileTimeDos0;
#pragma warning(push)
#pragma warning(disable:4701) /* Original API-success guard; keep source unchanged. */
#include "dem-time-original.inc"
#pragma warning(pop)
static WCHAR root[MAX_PATH];
static HANDLE associated;
static DWORD owner, open_calls, access_seen, share_seen, flags_seen;
static WORD mode_seen;
static BOOL exhausted;
#define CHECK(x) do { if (!(x)) {fprintf(stderr,"line %d: %s (error %lu)\n",__LINE__,#x,GetLastError());exit(1);} } while(0)
static HANDLE WINAPI test_open(LPCWSTR name,DWORD access,DWORD share,
    LPSECURITY_ATTRIBUTES sa,DWORD disposition,DWORD flags,HANDLE templ)
{
    WCHAR path[MAX_PATH];
    ++open_calls;
    access_seen=access;share_seen=share;flags_seen=flags;
    CHECK(!wcsncmp(name,L"C:\\",3));
    CHECK(swprintf_s(path,MAX_PATH,L"%s\\%s",root,name+3)>0);
    return CreateFileW(path,access,share,sa,disposition,flags,templ);
}
static SHORT __cdecl test_allocate(ULONG pdb,PVOID *sft,PVOID *jft)
{
    CHECK(!jft); owner=pdb;
    if(exhausted)return -ERROR_TOO_MANY_OPEN_FILES;
    *sft=&associated;
    return 7;
}
static VOID __cdecl test_associate(PVOID sft,HANDLE file,WORD mode)
{
    CHECK(sft==&associated);CHECK(!associated);
    associated=file;mode_seen=mode;
}
/* Executable exports deliberately reproduce the actual worker calling conventions.
 * The real candidate DLL resolves these by name, exercising its loader boundary. */
static LFN_REQUEST wire;
static ULONG observed_cf;
static USHORT observed_ax;
WORD WINAPI getDS(void){return 0x2000;}
WORD WINAPI getSI(void){return 0;}
void __cdecl setCF(ULONG value){observed_cf=value;}
void WINAPI setAX(USHORT value){observed_ax=value;}
BYTE *__cdecl MGetVdmPointer(ULONG address,ULONG bytes,BYTE mode)
{CHECK(address==0x20000000 && bytes==sizeof(wire) && !mode);return (BYTE *)&wire;}
HANDLE WINAPI compat_fs_CreateFileW(LPCWSTR name,DWORD access,DWORD share,
    LPSECURITY_ATTRIBUTES sa,DWORD disposition,DWORD flags,HANDLE templ)
{return test_open(name,access,share,sa,disposition,flags,templ);}
SHORT __cdecl VDDAllocateDosHandle(ULONG pdb,PVOID *sft,PVOID *jft)
{return test_allocate(pdb,sft,jft);}
VOID __cdecl VDDAssociateNtHandle(PVOID sft,HANDLE file,WORD mode)
{test_associate(sft,file,mode);}

static HANDLE search_associated=INVALID_HANDLE_VALUE;
static BOOL search_exhausted, invalid_search_time;
HANDLE WINAPI compat_fs_FindFirstFileW(LPCWSTR name,LPWIN32_FIND_DATAW found)
{
    WCHAR path[MAX_PATH];
    CHECK(!wcsncmp(name,L"C:\\",3));
    CHECK(swprintf_s(path,MAX_PATH,L"%s\\%s",root,name+3)>0);
    {
        HANDLE result=FindFirstFileW(path,found);
        if(result!=INVALID_HANDLE_VALUE && invalid_search_time) {
            found->ftLastWriteTime.dwLowDateTime=0xffffffff;
            found->ftLastWriteTime.dwHighDateTime=0x7fffffff;
        }
        return result;
    }
}
ULONG __cdecl demWOWLFNAllocateSearchHandle(HANDLE search)
{
    if(search_exhausted)return (ULONG)-1;
    CHECK(search_associated==INVALID_HANDLE_VALUE);
    search_associated=search;return 0x4001;
}
HANDLE __cdecl demWOWLFNGetSearchHandle(USHORT handle)
{return handle==0x4001?search_associated:INVALID_HANDLE_VALUE;}
BOOL __cdecl demWOWLFNCloseSearchHandle(USHORT handle)
{
    HANDLE search=demWOWLFNGetSearchHandle(handle);
    if(search==INVALID_HANDLE_VALUE)return FALSE;
    search_associated=INVALID_HANDLE_VALUE;
    return FindClose(search);
}
static LFN_REQUEST request(void)
{
    LFN_REQUEST r={0};
    const WCHAR *name=L"C:\\" L"\x4e2d\x6587 long.tmp";
    r.size=sizeof(r);r.version=LFN_VERSION;r.operation=1;
    r.mode=0x42;r.action=0x12;r.pdb=0x12340000;
    r.chars=(WORD)wcslen(name);
    memcpy(r.path,name,(r.chars+1)*sizeof(WCHAR));
    return r;
}
static void request_validation(void)
{
    LFN_REQUEST r;
    DWORD calls=open_calls;
    r=request();r.version++;CHECK(open_request(&r)==ERROR_INVALID_PARAMETER);
    r=request();r.size--;CHECK(open_request(&r)==ERROR_INVALID_PARAMETER);
    r=request();r.pdb=0;CHECK(open_request(&r)==ERROR_INVALID_PARAMETER);
    r=request();r.chars=260;CHECK(open_request(&r)==ERROR_INVALID_PARAMETER);
    r=request();r.path[3]=0;CHECK(open_request(&r)==ERROR_INVALID_PARAMETER);
    r=request();r.action=0x13;CHECK(open_request(&r)==ERROR_INVALID_PARAMETER);
    r=request();r.mode=0x52;CHECK(open_request(&r)==ERROR_INVALID_PARAMETER);
    r=request();r.mode=0x43;CHECK(open_request(&r)==ERROR_INVALID_PARAMETER);
    CHECK(r.handle==0xffff && r.taken==0);
    CHECK(open_calls==calls);
}
static void close_associated(void){CHECK(CloseHandle(associated));associated=NULL;}
static LFN_REQUEST names(WORD operation,LPCWSTR first,LPCWSTR second)
{
    LFN_REQUEST r=request();
    r.operation=operation;r.mode=0;r.attributes=0;r.action=0;
    r.chars=(WORD)wcslen(first);
    memcpy(r.path,first,(r.chars+1)*sizeof(WCHAR));
    if(second){
        r.second_chars=(WORD)wcslen(second);
        memcpy(r.second_path,second,(r.second_chars+1)*sizeof(WCHAR));
    }
    return r;
}
/* A short-name backup must release the original name for its replacement. */
static void replacement_contract(void (WINAPI *dispatch)(void))
{
    HANDLE file;
    LFN_REQUEST r;
    file=test_open(L"C:\\DEFAULT.SFC",GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE);CHECK(CloseHandle(file));
    file=test_open(L"C:\\SFC1234.TMP",GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE);CHECK(CloseHandle(file));
    wire=names(5,L"C:\\DEFAULT.SFC",L"C:\\DEFAULT.SF0");dispatch();
    CHECK(!observed_cf && !wire.error);
    wire=names(5,L"C:\\SFC1234.TMP",L"C:\\DEFAULT.SFC");dispatch();
    CHECK(!observed_cf && !wire.error);
    r=names(4,L"C:\\DEFAULT.SF0",NULL);CHECK(!namespace_request(&r));
    r=names(4,L"C:\\DEFAULT.SFC",NULL);CHECK(!namespace_request(&r));
    { WCHAR path[MAX_PATH];
      CHECK(swprintf_s(path,MAX_PATH,L"%s\\DEFAULT.SF0",root)>0);CHECK(DeleteFileW(path));
      CHECK(swprintf_s(path,MAX_PATH,L"%s\\DEFAULT.SFC",root)>0);CHECK(DeleteFileW(path)); }
}

/* Installer-style two-step rename, collision, short target and alias rollback.
 * Names exercise ordinary namespace semantics, not filename-specific routing. */
static void rename_alias_contract(void (WINAPI *dispatch)(void), BOOL inject_failure)
{
    LFN_REQUEST request;
    WCHAR path[MAX_PATH];
    DWORD before, after;
    CHECK(GetProcessHandleCount(GetCurrentProcess(), &before));
    request = names(2,L"C:\\PROGRA~1",NULL);
    CHECK(!namespace_request(&request));
    wire = names(5,L"C:\\PROGRA~1",L"C:\\!$!$!$!$.pfr");
    dispatch(); CHECK(!observed_cf && !wire.error);
    wire = names(5,L"C:\\!$!$!$!$.pfr",L"C:\\Program Files");
    dispatch(); CHECK(!observed_cf && !wire.error);
    CHECK(swprintf_s(path,MAX_PATH,L"%s\\PROGRA~1",root)>0);
    CHECK(GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES);
    request = names(2,L"C:\\TEMP2",NULL); CHECK(!namespace_request(&request));
    wire = names(5,L"C:\\TEMP2",L"C:\\Program Files Extra");
    dispatch(); CHECK(!observed_cf && !wire.error);
    CHECK(swprintf_s(path,MAX_PATH,L"%s\\PROGRA~2",root)>0);
    CHECK(GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES);
    wire = names(5,L"C:\\Program Files Extra",L"C:\\SHORT");
    dispatch(); CHECK(!observed_cf && !wire.error);
    CHECK(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES);
    if (inject_failure) {
        fail_alias = TRUE;
        wire = names(5,L"C:\\PROGRA~1",L"C:\\Another long name");
        dispatch(); CHECK(observed_cf && wire.error==ERROR_ACCESS_DENIED && !fail_alias);
        CHECK(swprintf_s(path,MAX_PATH,L"%s\\Program Files",root)>0);
        CHECK(GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES);
        CHECK(swprintf_s(path,MAX_PATH,L"%s\\PROGRA~1",root)>0);
        CHECK(GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES);
        CHECK(swprintf_s(path,MAX_PATH,L"%s\\Another long name",root)>0);
        CHECK(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES);
    }
    request = names(3,L"C:\\Program Files",NULL); CHECK(!namespace_request(&request));
    request = names(3,L"C:\\SHORT",NULL); CHECK(!namespace_request(&request));
    CHECK(GetProcessHandleCount(GetCurrentProcess(), &after) && before==after);
}

static void namespace_contract(void (WINAPI *dispatch)(void))
{
    const WCHAR *old=L"C:\\ABCDEF~1";
    const WCHAR *long_name=L"C:\\Renamed \x4e2d\x6587 directory";
    LFN_REQUEST r=names(2,old,NULL);
    WCHAR child[MAX_PATH];
    HANDLE file;
    DWORD n,before,after;
    char bytes[8];
    CHECK(namespace_request(&r)==0);
    r=names(2,old,NULL);CHECK(namespace_request(&r)==ERROR_ALREADY_EXISTS);
    CHECK(swprintf_s(child,MAX_PATH,L"%s\\ABCDEF~1\\data.tmp",root)>0);
    file=CreateFileW(child,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE);
    CHECK(WriteFile(file,"LFN-data",8,&n,NULL) && n==8);CHECK(CloseHandle(file));
    wire=names(5,old,long_name);dispatch();
    if(observed_cf) fprintf(stderr,"rename error %u\n",wire.error);
    CHECK(!observed_cf && !wire.error);
    /* The new alias must reach the same child; the obsolete alias is released. */
    CHECK(GetFileAttributesW(child) == INVALID_FILE_ATTRIBUTES);
    CHECK(swprintf_s(child,MAX_PATH,L"%s\\RENAME~1\\data.tmp",root)>0);
    file=CreateFileW(child,GENERIC_READ,0,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE);
    CHECK(ReadFile(file,bytes,8,&n,NULL) && n==8 && !memcmp(bytes,"LFN-data",8));
    CHECK(CloseHandle(file));
    r=names(4,long_name,NULL);CHECK(!namespace_request(&r) && (r.taken&0x10));
    r.mode=1;r.attributes=0x12;CHECK(!namespace_request(&r));
    r.mode=0;CHECK(!namespace_request(&r) && (r.taken&0x12)==0x12);
    r=names(3,long_name,NULL);CHECK(namespace_request(&r)==ERROR_DIR_NOT_EMPTY);
    r=names(6,L"C:\\",NULL);CHECK(!namespace_request(&r));
    CHECK(r.maximum_component==255 && r.maximum_path==260 && r.filesystem[0]);
    CHECK(!(r.volume_flags&0x4000)); /* Not advertised before guest integration. */
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    for(n=0;n<32;++n) {
        r=names(5,long_name,L"C:\\missing\\destination");
        { DWORD error=namespace_request(&r);
          CHECK(error==ERROR_FILE_NOT_FOUND || error==ERROR_PATH_NOT_FOUND); }
    }
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && before==after);
    r=names(2,L"C:\\CON",NULL);CHECK(namespace_request(&r)==ERROR_INVALID_NAME);
    r=names(5,long_name,L"C:\\other");r.second_chars=260;
    CHECK(namespace_request(&r)==ERROR_INVALID_PARAMETER);
    wire=names(8,long_name,NULL);wire.attributes=0x16;
    dispatch();CHECK(!observed_cf && wire.handle==0x4001);
    CHECK(!wcscmp((LPCWSTR)wire.path,long_name+3));
    CHECK(!wcscmp((LPCWSTR)wire.second_path,L"RENAME~1"));
    {
        DWORD native_times[6];
        FILETIME expected;
        unsigned i;
        memcpy(native_times,wire.find_metadata+1,sizeof(native_times));
        wire=names(10,L"C:\\",NULL);wire.mode=0x4001;dispatch();CHECK(!observed_cf);
        wire=names(8,long_name,NULL);wire.attributes=0x16;wire.action=1;
        dispatch();CHECK(!observed_cf && wire.handle==0x4001);
        for(i=0;i<3;i++) {
            CHECK(!dempLFNConvertFileTime(&expected,(FILETIME *)(native_times+2*i),1));
            CHECK(!memcmp(wire.find_metadata+1+2*i,&expected,sizeof(expected)));
        }
    }
    wire=names(9,L"C:\\",NULL);wire.mode=0x4001;
    dispatch();CHECK(observed_cf && wire.error==ERROR_NO_MORE_FILES);
    wire=names(10,L"C:\\",NULL);wire.mode=0x4001;
    dispatch();CHECK(!observed_cf);
    dispatch();CHECK(observed_cf && wire.error==ERROR_INVALID_HANDLE);
    CHECK(search_associated==INVALID_HANDLE_VALUE);

    CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    invalid_search_time=TRUE;
    wire=names(8,long_name,NULL);wire.attributes=0x16;wire.action=1;
    dispatch();CHECK(observed_cf && wire.error && wire.handle==0);
    CHECK(search_associated==INVALID_HANDLE_VALUE);
    invalid_search_time=FALSE;
    search_exhausted=TRUE;
    for(n=0;n<32;++n){
        wire=names(8,long_name,NULL);wire.attributes=0x16;
        dispatch();CHECK(observed_cf && wire.error==ERROR_NOT_ENOUGH_MEMORY);
        CHECK(search_associated==INVALID_HANDLE_VALUE);
    }
    search_exhausted=FALSE;
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && before==after);

    wire=names(7,long_name,L"");wire.mode=1;wire.action=3;
    dispatch();CHECK(!observed_cf && !wcscmp((LPCWSTR)wire.second_path,L"C:\\RENAME~1"));
    wire=names(7,L"C:\\RENAME~1",L"");wire.mode=2;wire.action=3;
    dispatch();CHECK(!observed_cf && !wcscmp((LPCWSTR)wire.second_path,long_name));
    wire=names(7,L"..\\RENAME~1",L"unrelated");wire.mode=2;wire.action=3;
    dispatch();CHECK(!observed_cf && !wcscmp((LPCWSTR)wire.second_path,long_name));
    wire=names(7,L"C:RENAME~1",L"");wire.mode=1;wire.action=3;
    dispatch();CHECK(!observed_cf && !wcscmp((LPCWSTR)wire.second_path,L"C:\\RENAME~1"));
    wire=names(7,L"C:\\missing",L"");wire.mode=2;wire.action=3;
    dispatch();CHECK(observed_cf && wire.error==ERROR_FILE_NOT_FOUND);
    CHECK(DeleteFileW(child));
    wire=names(3,long_name,NULL);dispatch();CHECK(!observed_cf && !wire.error);
    CHECK(GetFileAttributesW(child)==INVALID_FILE_ATTRIBUTES);
}

static void set_root(LPCWSTR folder)
{
    CHECK(wcslen(folder)<MAX_PATH);
    wcscpy_s(root,MAX_PATH,folder);
    CHECK(GetFileAttributesW(root)!=INVALID_FILE_ATTRIBUTES);
}

static LPCWSTR owned_file(void)
{
    LFN_REQUEST r = request();
    static WCHAR path[MAX_PATH];
    CHECK(swprintf_s(path,MAX_PATH,L"%s\\%s",root,(LPCWSTR)r.path+3)>0);
    return path;
}

static void open_contract(void)
{
    LFN_REQUEST r;
    DWORD count, before, after;
    char data[8];
    open_guest=test_open;allocate_dos=test_allocate;associate_dos=test_associate;
    r=request();r.action=1;CHECK(open_request(&r)==ERROR_FILE_NOT_FOUND);
    CHECK(r.handle==0xffff && !r.taken && !associated);
    r=request();CHECK(open_request(&r)==0);CHECK(r.handle==7 && r.taken==2);
    CHECK(owner==r.pdb && mode_seen==r.mode);
    CHECK(access_seen==(GENERIC_READ|GENERIC_WRITE));
    CHECK(share_seen==(FILE_SHARE_READ|FILE_SHARE_WRITE));
    CHECK(flags_seen==FILE_ATTRIBUTE_NORMAL);
    CHECK(WriteFile(associated,"LFN-data",8,&count,NULL) && count==8);
    close_associated();
    r=request();r.action=1;CHECK(open_request(&r)==0 && r.taken==1);
    CHECK(ReadFile(associated,data,8,&count,NULL) && count==8 && !memcmp(data,"LFN-data",8));
    close_associated();
    /* Win9x loader/codepage opens: extended sizes plus optional cache hints. */
    {
        const WORD modes[]={0x10a0,0x10a8,0x90a0};
        const DWORD hints[]={0,FILE_FLAG_RANDOM_ACCESS,FILE_FLAG_SEQUENTIAL_SCAN};
        unsigned i;
        for(i=0;i<sizeof(modes)/sizeof(modes[0]);++i) {
            r=request();r.action=1;r.mode=modes[i];
            CHECK(open_request(&r)==0 && r.taken==1);
            CHECK(access_seen==GENERIC_READ && share_seen==FILE_SHARE_READ);
            CHECK(flags_seen==(FILE_ATTRIBUTE_NORMAL|hints[i]));
            CHECK(mode_seen==0xa0);
            CHECK(ReadFile(associated,data,8,&count,NULL) && count==8 && !memcmp(data,"LFN-data",8));
            CHECK(GetHandleInformation(associated,&count) && !(count&HANDLE_FLAG_INHERIT));
            close_associated();
        }
    }
    r=request();r.action=0x10;CHECK(open_request(&r)==ERROR_FILE_EXISTS);
    r=request();CHECK(open_request(&r)==0 && r.taken==3);
    CHECK(GetFileSize(associated,NULL)==0);close_associated();
    r=request();r.action=1;r.mode=0x92;
    CHECK(open_request(&r)==0 && share_seen==0 && mode_seen==0x92);
    CHECK(GetHandleInformation(associated,&count) && !(count&HANDLE_FLAG_INHERIT));
    {
        LFN_REQUEST second=request();second.action=1;
        CHECK(open_request(&second)==ERROR_SHARING_VIOLATION);
    }
    close_associated();
    /* Failed JFT allocation must not leak the successfully opened native file. */
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));exhausted=TRUE;
    for(count=0;count<32;count++){r=request();r.action=1;CHECK(open_request(&r)==ERROR_TOO_MANY_OPEN_FILES);}
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && before==after);
    exhausted=FALSE;
    request_validation();
}

static void time_contract(void)
{
    SYSTEMTIME epoch={1980,1,0,1,0,0,0,0};
    SYSTEMTIME input={1995,12,0,8,9,50,1,230};
    FILETIME local, utc, packed, zero={0};
    WORD date, clock;
    CHECK(SystemTimeToFileTime(&epoch,&gFileTimeDos0));
    CHECK(SystemTimeToFileTime(&input,&local));
    CHECK(LocalFileTimeToFileTime(&local,&utc));
    CHECK(dempLFNConvertFileTime(&packed,&utc,1)==0);
    CHECK(FileTimeToDosDateTime(&local,&date,&clock));
    CHECK(packed.dwLowDateTime==((DWORD)date<<16|clock) && !packed.dwHighDateTime);
    CHECK(dempLFNConvertFileTime(&packed,&zero,1)==0);
    CHECK(packed.dwLowDateTime==0x00210000 && !packed.dwHighDateTime);
    CHECK(dempLFNConvertFileTime(&packed,&utc,0)==0 && !memcmp(&packed,&utc,sizeof(utc)));
    CHECK(dempLFNConvertFileTime(&packed,&utc,2)!=0);
}

/* Single-file deletion uses the same mapped owner, never a native guest path. */
static void delete_contract(void (WINAPI *dispatch)(void))
{
    const WCHAR *name=L"C:\\Delete \x4e2d\x6587 file.tmp";
    WCHAR path[MAX_PATH], directory[MAX_PATH];
    HANDLE file;
    DWORD before,after,n;
    CHECK(swprintf_s(path,MAX_PATH,L"%s\\%s",root,name+3)>0);
    file=test_open(name,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE);
    wire=names(12,name,NULL);dispatch();
    CHECK(observed_cf && wire.error==ERROR_SHARING_VIOLATION);
    CHECK(CloseHandle(file));
    CHECK(SetFileAttributesW(path,FILE_ATTRIBUTE_READONLY));
    wire=names(12,name,NULL);dispatch();
    CHECK(observed_cf && wire.error==ERROR_ACCESS_DENIED);
    CHECK(GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES);
    CHECK(SetFileAttributesW(path,FILE_ATTRIBUTE_NORMAL));
    wire=names(12,name,NULL);wire.action=1;dispatch();
    CHECK(observed_cf && wire.error==ERROR_INVALID_PARAMETER);
    wire=names(12,L"C:\\Delete *.tmp",NULL);dispatch();
    CHECK(observed_cf && wire.error==ERROR_INVALID_PARAMETER);
    wire=names(12,L"C:\\Delete ?.tmp",NULL);dispatch();
    CHECK(observed_cf && wire.error==ERROR_INVALID_PARAMETER);
    CHECK(GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES);
    wire=names(12,name,NULL);dispatch();
    CHECK(!observed_cf && !wire.error && !observed_ax);
    CHECK(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES && GetLastError()==ERROR_FILE_NOT_FOUND);
    CHECK(swprintf_s(directory,MAX_PATH,L"%s\\Delete directory",root)>0);
    CHECK(CreateDirectoryW(directory,NULL));
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    for(n=0;n<32;++n) {
        wire=names(12,name,NULL);dispatch();
        CHECK(observed_cf && observed_ax==ERROR_FILE_NOT_FOUND && wire.error==ERROR_FILE_NOT_FOUND);
        wire=names(12,L"C:\\Delete directory",NULL);dispatch();
        CHECK(observed_cf && wire.error==ERROR_ACCESS_DENIED);
    }
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && before==after);
    CHECK(GetFileAttributesW(directory)&FILE_ATTRIBUTE_DIRECTORY);
    CHECK(RemoveDirectoryW(directory));
}

static void dispatch_contract(void (WINAPI *init)(void), void (WINAPI *dispatch)(void))
{
    observed_cf=99;init();CHECK(observed_cf==0);
    wire=request();wire.action=1;
    dispatch();CHECK(observed_cf==0 && observed_ax==0 && wire.handle==7 && wire.taken==1);
    close_associated();
    wire=request();wire.version++;
    dispatch();CHECK(observed_cf==1 && observed_ax==87 && wire.error==87);
    delete_contract(dispatch);
    replacement_contract(dispatch);
    namespace_contract(dispatch);
    rename_alias_contract(dispatch, dispatch == LfnDispatch);
}

int wmain(int argc,WCHAR **argv)
{
    CHECK(argc==3);
    if(!wcscmp(argv[1],L"--unit")) {
        set_root(argv[2]);
        time_contract();
        open_contract();
        CHECK(bind_worker());
        dispatch_contract(LfnInit,LfnDispatch);
        CHECK(DeleteFileW(owned_file()));
        puts("PASS LFNCMP95 open, namespace, search and DOS status contracts");
        return 0;
    }
    set_root(argv[1]);
    time_contract();
    open_contract();
    {
        HMODULE dll=LoadLibraryW(argv[2]);
        void (WINAPI *init)(void), (WINAPI *dispatch)(void);
        CHECK(dll!=NULL);
        init=(void (WINAPI *)(void))GetProcAddress(dll,"LfnInit");
        dispatch=(void (WINAPI *)(void))GetProcAddress(dll,"LfnDispatch");
        CHECK(init && dispatch);
        dispatch_contract(init,dispatch);
        CHECK(FreeLibrary(dll));
    }
    CHECK(DeleteFileW(owned_file()));
    puts("PASS Unicode file bytes, dispositions, sharing, no-inherit, JFT failure cleanup, malformed request rejection, real DLL registration/dispatch ABI");
    return 0;
}
