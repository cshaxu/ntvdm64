/* Native contract checks with a test-owned filesystem and explicit VDD stubs.
 * This is not evidence of guest PSP ownership or real worker routing. */
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
static BOOL fail_alias;
static LPCWSTR test_label;
static BOOL WINAPI test_volume(HANDLE,LPWSTR,DWORD,LPDWORD,LPDWORD,LPDWORD,LPWSTR,DWORD);
static BOOL WINAPI test_short_name(HANDLE file, LPCWSTR name);
static HANDLE WINAPI observe_open(LPCWSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
#define CreateFileW observe_open
#define SetFileShortNameW test_short_name
#define GetVolumeInformationByHandleW test_volume
#include "../../../../../src/addon/win9x-drv/w9xlfn/dll/w9xlfn.c"
#undef GetVolumeInformationByHandleW
#undef SetFileShortNameW
#undef CreateFileW
static BOOL WINAPI test_short_name(HANDLE file, LPCWSTR name)
{
    if (fail_alias) {
        fail_alias = FALSE;
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    return SetFileShortNameW(file, name);
}
static BOOL WINAPI test_volume(HANDLE file,LPWSTR label,DWORD count,LPDWORD serial,
                               LPDWORD maximum,LPDWORD flags,LPWSTR fs,DWORD fs_count)
{
    if(test_label && label) {if(wcslen(test_label)>=count) {SetLastError(ERROR_MORE_DATA);return FALSE;}
        wcscpy_s(label,count,test_label);return TRUE;}
    return GetVolumeInformationByHandleW(file,label,count,serial,maximum,flags,fs,fs_count);
}
#define STATUS_SUCCESS 0
#define NT_STATUS_FROM_WIN32(e) (0x80070000u | (e))
#define GET_LAST_STATUS() NT_STATUS_FROM_WIN32(GetLastError())
static WCHAR root[MAX_PATH];
static HANDLE associated;
static DWORD owner, open_calls, access_seen, share_seen, flags_seen;
static WORD mode_seen;
static BOOL exhausted;
#define CHECK(x) do { if (!(x)) {fprintf(stderr,"line %d: %s (error %lu)\n",__LINE__,#x,GetLastError());exit(1);} } while(0)
static HANDLE WINAPI observe_open(LPCWSTR name,DWORD access,DWORD share,
    LPSECURITY_ATTRIBUTES sa,DWORD disposition,DWORD flags,HANDLE templ)
{
    if(flags&FILE_FLAG_DELETE_ON_CLOSE)
        CHECK((flags&FILE_FLAG_OPEN_REPARSE_POINT) && !(flags&FILE_FLAG_BACKUP_SEMANTICS));
    ++open_calls;
    access_seen=access;share_seen=share;flags_seen=flags;
    return CreateFileW(name,access,share,sa,disposition,flags,templ);
}
static HANDLE WINAPI test_open(LPCWSTR name,DWORD access,DWORD share,
    LPSECURITY_ATTRIBUTES sa,DWORD disposition,DWORD flags,HANDLE templ)
{
    WCHAR path[MAX_PATH];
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
static BOOL deny_root;
HANDLE WINAPI CreateFileOem(LPCSTR name,DWORD access,DWORD share,
    LPSECURITY_ATTRIBUTES sa,DWORD disposition,DWORD flags,HANDLE templ)
{
    if(!strcmp(name,"CONIN$") || !strcmp(name,"CONOUT$")) {
        SetLastError(ERROR_DEVICE_NOT_CONNECTED);
        return INVALID_HANDLE_VALUE;
    }
    CHECK(!strcmp(name,"C:\\") && !access && share==7 && !sa && !templ);
    CHECK(disposition==OPEN_EXISTING && flags==FILE_FLAG_BACKUP_SEMANTICS);
    if(deny_root) {SetLastError(ERROR_ACCESS_DENIED);return INVALID_HANDLE_VALUE;}
    return CreateFileW(root,access,share,sa,disposition,flags,templ);
}
SHORT __cdecl VDDAllocateDosHandle(ULONG pdb,PVOID *sft,PVOID *jft)
{return test_allocate(pdb,sft,jft);}
VOID __cdecl VDDAssociateNtHandle(PVOID sft,HANDLE file,WORD mode)
{test_associate(sft,file,mode);}

static HANDLE search_associated=INVALID_HANDLE_VALUE;
static BOOL search_exhausted, invalid_search_time, search_owned;
ULONG __cdecl demWOWLFNAllocateSearchHandle(HANDLE search)
{
    if(search_exhausted)return (ULONG)-1;
    CHECK(!search_owned);
    search_owned=TRUE;search_associated=search;return 0x4001;
}
/* Actual DEM entry shape and original filter providers, plus the production
 * VDD binding. Only table storage/PSP selection are test-owned here. */
#pragma warning(push)
#pragma warning(disable:4201) /* Original anonymous entry union. */
#include "dem-search-entry.inc"
#pragma warning(pop)
static LFN_SEARCH_HANDLE_ENTRY search_entry;
static BOOL wrong_search_owner;
static PLFN_SEARCH_HANDLE_ENTRY dempLFNGetHandleEntry(USHORT handle)
{
    if (wrong_search_owner || handle!=0x4001 || !search_owned)
        return NULL;
    search_entry.hFindHandle=search_associated;
    return &search_entry;
}
static VOID dempLFNFreeHandleEntry(PLFN_SEARCH_HANDLE_ENTRY entry)
{CHECK(entry==&search_entry && search_owned);search_owned=FALSE;search_associated=INVALID_HANDLE_VALUE;}
#define ntvdm_lfn_search_result original_search_result
#include "lfn-search-binding.inc"
#undef ntvdm_lfn_search_result
DWORD __cdecl ntvdm_lfn_search_result(USHORT handle,USHORT attributes,BOOL first,PWIN32_FIND_DATAW data)
{
    DWORD status=original_search_result(handle,attributes,first,data);
    if(!status && invalid_search_time) {
        data->ftLastWriteTime.dwLowDateTime=0xffffffff;
        data->ftLastWriteTime.dwHighDateTime=0x7fffffff;
    }
    return status;
}
#include "demLFNFindClose.inc"
ULONG __cdecl demWOWLFNEntry(PVOID input)
{
    DEMUSERFRAME *frame=input;
    DWORD status;
    CHECK(frame->User_AX==0x71a1);
    status=demLFNFindClose(frame->User_BX);
    frame->User_ProtMode_F=(USHORT)((LONG)status<0);
    return frame->User_ProtMode_F ? ERROR_INVALID_HANDLE : status;
}

/* Worker path-service stand-in: native APIs test marshaling and mapped names.
 * Original DEM path/SUBST behavior is exercised by the real guest gate. */
static WORD path_mode;
DWORD __cdecl ntvdm_lfn_path(LPCWSTR input,LPWSTR output,USHORT capacity,USHORT mode)
{
    WCHAR physical[32768],result[32768],prefix[32768];
    DWORD n,m;
    if(mode==0x8000) {
        if(wcsncmp(input,L"C:\\",3))return NT_STATUS_FROM_WIN32(ERROR_BAD_PATHNAME);
        n=GetFullPathNameW(input,capacity,output,NULL);
        return n && n<capacity?0:NT_STATUS_FROM_WIN32(GetLastError());
    }
    path_mode=mode;
    if(input[0]==L'\\' && input[1]==L'\\') {
        CHECK(!(mode&0xff));
        n=GetFullPathNameW(input,capacity,output,NULL);
        return n && n<capacity?0:NT_STATUS_FROM_WIN32(GetLastError());
    }
    CHECK(!wcsncmp(input,L"C:\\",3));
    CHECK(swprintf_s(physical,32768,L"%s\\%s",root,input+3)>0);
    n=GetFullPathNameW(physical,32768,result,NULL);
    if(!n || n>=32768)return NT_STATUS_FROM_WIN32(ERROR_FILENAME_EXCED_RANGE);
    wcscpy_s(physical,32768,result);
    switch(mode&0xff) {
    case 0:n=GetFullPathNameW(physical,32768,result,NULL);m=GetFullPathNameW(root,32768,prefix,NULL);break;
    case 1:n=GetShortPathNameW(physical,result,32768);if(!n)return NT_STATUS_FROM_WIN32(GetLastError());m=GetShortPathNameW(root,prefix,32768);break;
    case 2:n=GetLongPathNameW(physical,result,32768);if(!n)return NT_STATUS_FROM_WIN32(GetLastError());m=GetLongPathNameW(root,prefix,32768);break;
    default:return NT_STATUS_FROM_WIN32(ERROR_INVALID_PARAMETER);
    }
    if(!n || !m)return NT_STATUS_FROM_WIN32(GetLastError());
    CHECK(n>=m && !_wcsnicmp(result,prefix,m));
    if(n-m+3>capacity)return NT_STATUS_FROM_WIN32(ERROR_FILENAME_EXCED_RANGE);
    output[0]=L'C';output[1]=L':';wcscpy_s(output+2,capacity-2,result+m);
    return 0;
}

/* Test-owned DOS directory storage; run the production Unicode boundary against
 * native short/long path providers. No host process cwd changes. */
static CHAR dos_directory[MAX_PATH]="C:\\";
static UCHAR dos_drive=2;
static BOOL gfInitCDSPtr;
static VOID demInitCDSPtr(VOID) {gfInitCDSPtr=TRUE;}
static struct {UCHAR *lpCurDrv;} DosWowData={&dos_drive};
static NTSTATUS demGetCurrentDirectoryLong(UCHAR drive,LPSTR output,DWORD kind)
{CHECK(kind==1);if(drive!=2)return (NTSTATUS)NT_STATUS_FROM_WIN32(ERROR_INVALID_DRIVE);
 strcpy_s(output,MAX_PATH,dos_directory);return 0;}
static NTSTATUS dempGetShortPathName(PUNICODE_STRING input,PUNICODE_STRING output,BOOL expand)
{DWORD status;CHECK(!expand);status=ntvdm_lfn_path(input->Buffer,output->Buffer,output->MaximumLength/2,1);
 if(!status)output->Length=(USHORT)(wcslen(output->Buffer)*2);return (NTSTATUS)status;}
static NTSTATUS dempGetLongPathName(PUNICODE_STRING input,PUNICODE_STRING output,BOOL expand)
{DWORD status;CHECK(!expand);status=ntvdm_lfn_path(input->Buffer,output->Buffer,output->MaximumLength/2,2);
 if(!status)output->Length=(USHORT)(wcslen(output->Buffer)*2);return (NTSTATUS)status;}
static NTSTATUS dempLFNSetCurrentDirectory(PUNICODE_STRING input,PUINT drive)
{CHECK(!drive);CHECK(WideCharToMultiByte(CP_OEMCP,0,input->Buffer,-1,dos_directory,MAX_PATH,NULL,NULL));return 0;}
#define OEM_STRING ANSI_STRING
#define RtlInitOemString RtlInitAnsiString
__declspec(dllimport) NTSTATUS NTAPI RtlOemStringToUnicodeString(PUNICODE_STRING,const ANSI_STRING *,BOOLEAN);
/* Isolated SUBST provider state: never invoke host DefineDosDevice in tests. */
static WCHAR subst_target[MAX_PATH];
static DWORD dempLFNCreateSubst(UINT drive,PUNICODE_STRING path)
{CHECK(drive==26);if(subst_target[0])return NT_STATUS_FROM_WIN32(ERROR_ACCESS_DENIED);
 wcscpy_s(subst_target,MAX_PATH,path->Buffer);return 0;}
static DWORD dempLFNRemoveSubst(UINT drive)
{CHECK(drive==26);if(!subst_target[0])return NT_STATUS_FROM_WIN32(ERROR_INVALID_DRIVE);
 subst_target[0]=0;return 0;}
static DWORD dempLFNQuerySubst(UINT drive,PUNICODE_STRING path)
{CHECK(drive==26);if(!subst_target[0])return NT_STATUS_FROM_WIN32(ERROR_INVALID_DRIVE);
 wcscpy_s(path->Buffer,path->MaximumLength/2,subst_target);return 0;}
#include "rtl-name-context.inc"
__declspec(dllimport) VOID NTAPI RtlGenerate8dot3Name(PUNICODE_STRING,BOOLEAN,GENERATE_NAME_CONTEXT *,PUNICODE_STRING);
static WCHAR name_scratch[MAX_PATH];
static UNICODE_STRING scratch_string={0,sizeof(name_scratch),name_scratch};
#define GET_STATIC_UNICODE_STRING_PTR() (&scratch_string)
#define UNICODESTRLENGTH(s) ((s)->Length/sizeof(WCHAR))
#define BCS_SRC_WANSI 0
#define BCS_SRC_OEM 1
#define BCS_SRC_UNICODE 2
#define BCS_DST_WANSI 0
#define BCS_DST_OEM 0x10
#define BCS_DST_UNICODE 0x20
#include "dempStringInitZeroUnicode.inc"
#include "dempStringDeleteCharsUnicode.inc"
#include "dempStringFindLastChar.inc"
#define demLFNGenerateShortFileName expected_short_name
#include "demLFNGenerateShortFileName.inc"
#undef demLFNGenerateShortFileName
#include "lfn-directory-binding.inc"
#undef RtlInitOemString
#undef OEM_STRING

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
    r.mode=1;r.attributes=0x12;CHECK(namespace_request(&r)==ERROR_ACCESS_DENIED);
    r.attributes=0x0a;CHECK(!namespace_request(&r));
    r.mode=0;CHECK(!namespace_request(&r) && (r.taken&0x12)==0x12 && r.handle==r.taken);
    r=names(3,long_name,NULL);CHECK(namespace_request(&r)==ERROR_DIR_NOT_EMPTY);
    r=names(6,L"C:\\",NULL);CHECK(!namespace_request(&r));
    CHECK(r.maximum_component==255 && r.maximum_path==260 && r.filesystem[0]);
    CHECK(r.volume_flags&0x4000); /* Protected-mode LFN namespace is available. */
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
        memcpy(native_times,wire.result.find_metadata+1,sizeof(native_times));
        wire=names(10,L"C:\\",NULL);wire.mode=0x4001;dispatch();CHECK(!observed_cf);
        wire=names(8,long_name,NULL);wire.attributes=0x16;wire.action=1;
        dispatch();CHECK(!observed_cf && wire.handle==0x4001);
        for(i=0;i<3;i++) {
            CHECK(!dempLFNConvertFileTime(&expected,(FILETIME *)(native_times+2*i),1));
            CHECK(!memcmp(wire.result.find_metadata+1+2*i,&expected,sizeof(expected)));
        }
    }
    wrong_search_owner=TRUE;
    wire=names(9,L"C:\\",NULL);wire.mode=0x4001;
    dispatch();CHECK(observed_cf && wire.error==ERROR_INVALID_HANDLE);
    wrong_search_owner=FALSE;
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
    wire=names(7,long_name,L"");wire.mode=0x8002;wire.action=3;
    dispatch();CHECK(!observed_cf && path_mode==0x8002);
    wire=names(7,L"\\\\server\\share\\dir\\..\\file",NULL);wire.mode=0;
    dispatch();CHECK(!observed_cf && !wcscmp((LPCWSTR)wire.second_path,L"\\\\server\\share\\file"));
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
    CHECK(bind_worker());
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
    r=request();r.reserved=1;CHECK(open_request(&r)==ERROR_INVALID_PARAMETER);
    request_validation();
}

static void time_contract(void)
{
    SYSTEMTIME input={1995,12,0,8,9,50,1,230};
    FILETIME local, utc, packed, zero={0};
    WORD date, clock;
    DOS_TIME_INFO info={0};
    CHECK(!dempUseUTCTimeByHandle(INVALID_HANDLE_VALUE));
    CHECK(demLFNFileTimeControl(1,&utc,&info)==NT_STATUS_FROM_WIN32(ERROR_INVALID_DATA));
    CHECK(SystemTimeToFileTime(&input,&local));
    CHECK(!demLFNFileTimeControl(0x10,&local,&info));
    CHECK(info.uDosDate==0x1f88 && info.uDosTime==0x4e41 && info.uMilliseconds==122);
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
    wire=names(12,name,NULL);wire.action=1;wire.pdb=0;dispatch();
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

static void wildcard_delete_contract(void (WINAPI *dispatch)(void))
{
    const WCHAR *folder=L"Delete \x4e2d\x6587";
    static const WCHAR *leaves[]={L"normal.tmp",L"hidden.tmp",L"system.tmp",L"keep.txt"};
    static const DWORD attrs[]={0,FILE_ATTRIBUTE_HIDDEN,FILE_ATTRIBUTE_SYSTEM,0};
    WCHAR directory[MAX_PATH],physical[MAX_PATH],guest[MAX_PATH];
    HANDLE file;
    DWORD before,after,i,remaining;
    CHECK(swprintf_s(directory,MAX_PATH,L"%s\\%s",root,folder)>0);
    CHECK(CreateDirectoryW(directory,NULL));
    for(i=0;i<4;++i) {
        CHECK(swprintf_s(physical,MAX_PATH,L"%s\\%s",directory,leaves[i])>0);
        file=CreateFileW(physical,GENERIC_WRITE,0,NULL,CREATE_NEW,attrs[i],NULL);
        CHECK(file!=INVALID_HANDLE_VALUE && CloseHandle(file));
    }
    CHECK(swprintf_s(guest,MAX_PATH,L"C:\\%s\\*.tmp",folder)>0);
    wire=names(12,guest,NULL);wire.action=1;dispatch();CHECK(!observed_cf);
    for(i=0;i<4;++i) {
        CHECK(swprintf_s(physical,MAX_PATH,L"%s\\%s",directory,leaves[i])>0);
        CHECK((GetFileAttributesW(physical)!=INVALID_FILE_ATTRIBUTES)==(i!=0));
    }
    wire=names(12,guest,NULL);wire.action=1;dispatch();
    CHECK(observed_cf && wire.error==ERROR_FILE_NOT_FOUND); /* Only filtered entries remain. */
    search_exhausted=TRUE;
    wire=names(12,guest,NULL);wire.action=1;wire.attributes=0x0216;dispatch();CHECK(!observed_cf);
    search_exhausted=FALSE;
    CHECK(swprintf_s(physical,MAX_PATH,L"%s\\hidden.tmp",directory)>0);
    CHECK(GetFileAttributesW(physical)==INVALID_FILE_ATTRIBUTES);
    CHECK(swprintf_s(physical,MAX_PATH,L"%s\\system.tmp",directory)>0);
    CHECK(GetFileAttributesW(physical)&FILE_ATTRIBUTE_SYSTEM);
    wire=names(12,guest,NULL);wire.action=0xffff;wire.attributes=0x0416;dispatch();CHECK(!observed_cf);
    wire=names(12,guest,NULL);wire.action=1;wire.attributes=0x16;dispatch();
    CHECK(observed_cf && wire.error==ERROR_FILE_NOT_FOUND);

    /* An error after one deletion stops immediately; DOS reports partial success. */
    for(i=0;i<3;++i) {
        CHECK(swprintf_s(physical,MAX_PATH,L"%s\\Partial%lu.tmp",directory,i)>0);
        file=CreateFileW(physical,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
        CHECK(file!=INVALID_HANDLE_VALUE && CloseHandle(file));
    }
    CHECK(swprintf_s(guest,MAX_PATH,L"C:\\%s\\Partial*.tmp",folder)>0);
    /* Lock the second match by making it read-only. Both the in-process
     * and the loaded DLL must stop there, then fail on that first survivor. */
    {
        WIN32_FIND_DATAW match;
        WCHAR blocked[MAX_PATH];
        HANDLE cursor;
        CHECK(swprintf_s(physical,MAX_PATH,L"%s\\Partial*.tmp",directory)>0);
        cursor=FindFirstFileW(physical,&match);
        CHECK(cursor!=INVALID_HANDLE_VALUE && FindNextFileW(cursor,&match) && FindClose(cursor));
        CHECK(swprintf_s(blocked,MAX_PATH,L"%s\\%s",directory,match.cFileName)>0);
        CHECK(SetFileAttributesW(blocked,FILE_ATTRIBUTE_READONLY));
        for(i=0;i<2;++i) {
            unsigned j;
            wire=names(12,guest,NULL);wire.action=1;dispatch();
            CHECK(i ? observed_cf && wire.error==ERROR_ACCESS_DENIED : !observed_cf);
            CHECK(search_associated==INVALID_HANDLE_VALUE);
            remaining=0;
            for(j=0;j<3;++j) {
                CHECK(swprintf_s(physical,MAX_PATH,L"%s\\Partial%lu.tmp",directory,j)>0);
                remaining+=GetFileAttributesW(physical)!=INVALID_FILE_ATTRIBUTES;
            }
            CHECK(remaining==2);
        }
        CHECK(SetFileAttributesW(blocked,FILE_ATTRIBUTE_NORMAL));
    }
    wire=names(12,guest,NULL);wire.action=1;dispatch();CHECK(!observed_cf);
    for(i=0;i<3;++i) {
        CHECK(swprintf_s(physical,MAX_PATH,L"%s\\Partial%lu.tmp",directory,i)>0);
        CHECK(GetFileAttributesW(physical)==INVALID_FILE_ATTRIBUTES);
    }

    /* Unicode '?' matching is supplied by native enumeration, not a new matcher. */
    for(i=0;i<2;++i) {
        CHECK(swprintf_s(physical,MAX_PATH,L"%s\\\x5220\x9664%c.tmp",directory,(int)(0x7532+i))>0);
        file=CreateFileW(physical,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
        CHECK(file!=INVALID_HANDLE_VALUE && CloseHandle(file));
    }
    CHECK(swprintf_s(guest,MAX_PATH,L"C:/%s/\x5220\x9664?.tmp",folder)>0);
    wire=names(12,guest,NULL);wire.action=1;dispatch();CHECK(!observed_cf);
    for(i=0;i<2;++i) {
        CHECK(swprintf_s(physical,MAX_PATH,L"%s\\\x5220\x9664%c.tmp",directory,(int)(0x7532+i))>0);
        CHECK(GetFileAttributesW(physical)==INVALID_FILE_ATTRIBUTES);
    }

    CHECK(swprintf_s(physical,MAX_PATH,L"%s\\keep.txt",directory)>0);
    CHECK(swprintf_s(guest,MAX_PATH,L"C:\\%s\\keep.*",folder)>0);
    CHECK(SetFileAttributesW(physical,FILE_ATTRIBUTE_READONLY));
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    for(i=0;i<32;++i) {
        wire=names(12,guest,NULL);wire.action=1;dispatch();
        CHECK(observed_cf && wire.error==ERROR_ACCESS_DENIED);
        CHECK(search_associated==INVALID_HANDLE_VALUE);
    }
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && before==after);
    CHECK(SetFileAttributesW(physical,FILE_ATTRIBUTE_NORMAL));
    file=CreateFileW(physical,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE);
    wire=names(12,guest,NULL);wire.action=1;dispatch();
    CHECK(observed_cf && wire.error==ERROR_SHARING_VIOLATION);
    /* A single-call wildcard delete does not require a DOS search slot. */
    search_exhausted=TRUE;
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    wire=names(12,guest,NULL);wire.action=1;dispatch();
    CHECK(observed_cf && wire.error==ERROR_SHARING_VIOLATION);
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && before==after);
    CHECK(CloseHandle(file));
    search_exhausted=FALSE;
    CHECK(search_associated==INVALID_HANDLE_VALUE && GetFileAttributesW(physical)!=INVALID_FILE_ATTRIBUTES);
    CHECK(swprintf_s(guest,MAX_PATH,L"C:\\%s",folder)>0);
    wire=names(12,guest,NULL);wire.action=1;wire.attributes=0x1016;dispatch();
    CHECK(observed_cf && wire.error==ERROR_ACCESS_DENIED);
    CHECK(GetFileAttributesW(physical)!=INVALID_FILE_ATTRIBUTES); /* No recursion. */
    CHECK(DeleteFileW(physical));
    CHECK(RemoveDirectoryW(directory));
}

static void attribute_contract(void (WINAPI *dispatch)(void))
{
    const WCHAR *name=L"C:\\Time \x4e2d\x6587.tmp";
    WCHAR path[MAX_PATH];
    HANDLE file;
    DWORD n,mode,size;
    FILETIME actual[3],expected;
    DOS_TIME_INFO input={0x1f88,0x4e41,23}, output;
    CHECK(swprintf_s(path,MAX_PATH,L"%s\\%s",root,name+3)>0);
    file=test_open(name,GENERIC_WRITE|FILE_WRITE_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                   NULL,CREATE_NEW,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE);
    CHECK(WriteFile(file,"time-data",9,&n,NULL) && n==9);
    CHECK(CloseHandle(file));
    wire=names(4,name,NULL);wire.mode=2;dispatch();
    size=GetCompressedFileSizeW(path,NULL);
    CHECK(!observed_cf && wire.result.find_metadata[0]==size && wire.handle==(WORD)size);
    for(mode=3;mode<=7;mode+=2) {
        unsigned index=mode==7?0:mode==5?1:2;
        input.uMilliseconds=mode==7?23:0;
        wire=names(4,name,NULL);wire.mode=(WORD)mode;wire.attributes=input.uDosTime;
        memcpy(wire.result.find_metadata,&input,sizeof(input));dispatch();CHECK(!observed_cf);
        CHECK(!demLFNFileTimeControl(1,&expected,&input));
        file=test_open(name,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                       NULL,OPEN_EXISTING,0,NULL);
        CHECK(file!=INVALID_HANDLE_VALUE && GetFileTime(file,&actual[0],&actual[1],&actual[2]));
        CHECK(CloseHandle(file) && !memcmp(&actual[index],&expected,sizeof(expected)));
        CHECK(!demLFNFileTimeControl(0,&expected,&output));
        wire=names(4,name,NULL);wire.mode=(WORD)(mode+1);dispatch();CHECK(!observed_cf);
        CHECK(!memcmp(wire.result.find_metadata,&output,sizeof(output)));
    }
    wire=names(4,name,NULL);wire.mode=3;dispatch();
    CHECK(observed_cf && wire.error==ERROR_INVALID_DATA);
    wire=names(4,name,NULL);wire.mode=9;dispatch();
    CHECK(observed_cf && wire.error==ERROR_INVALID_PARAMETER);
    wire=names(12,name,NULL);dispatch();CHECK(!observed_cf);
}

static void short_name_contract(void (WINAPI *dispatch)(void))
{
    const WCHAR *inputs[]={L"Long file name.txt",L"\x4e2d\x6587 report.doc",L"abc"};
    unsigned i,format;
    for(i=0;i<sizeof(inputs)/sizeof(inputs[0]);++i)for(format=0;format<2;++format) {
        WCHAR expected[32]={0};
        UNICODE_STRING saved=scratch_string;
        CHECK(!expected_short_name((LPSTR)expected,(LPSTR)inputs[i],(USHORT)format,0x22));
        scratch_string=saved;
        wire=names(15,inputs[i],NULL);wire.mode=(WORD)format;dispatch();
        CHECK(!observed_cf && !wcscmp((LPCWSTR)wire.second_path,expected));
        CHECK(!memcmp(&scratch_string,&saved,sizeof(saved)));
        CHECK(!wcschr((LPCWSTR)wire.second_path,L'~'));
    }
    wire=names(15,L"C:\\file.txt",NULL);dispatch();CHECK(observed_cf && wire.error==ERROR_INVALID_NAME);
    wire=names(15,L"file.txt",NULL);wire.mode=2;dispatch();CHECK(observed_cf && wire.error==ERROR_INVALID_PARAMETER);
}

static void subst_contract(void (WINAPI *dispatch)(void))
{
    LPCWSTR target=L"C:\\Target \x4e2d\x6587";
    wire=names(16,target,NULL);wire.action=26;dispatch();CHECK(!observed_cf);
    wire=names(16,L"",NULL);wire.action=26;wire.mode=2;dispatch();
    CHECK(!observed_cf && !wcscmp((LPCWSTR)wire.second_path,target));
    wire=names(16,target,NULL);wire.action=26;dispatch();CHECK(observed_cf && wire.error==ERROR_ACCESS_DENIED);
    wire=names(16,L"",NULL);wire.action=26;wire.mode=1;dispatch();CHECK(!observed_cf);
    wire=names(16,L"",NULL);wire.action=26;wire.mode=2;dispatch();CHECK(observed_cf && wire.error==ERROR_INVALID_DRIVE);
    wire=names(16,target,NULL);wire.action=27;dispatch();CHECK(observed_cf && wire.error==ERROR_INVALID_DRIVE);
    wire=names(16,target,NULL);wire.action=26;wire.mode=3;dispatch();CHECK(observed_cf && wire.error==ERROR_INVALID_FUNCTION);
    CHECK(!subst_target[0]);
}

static void missing_alias_contract(void (WINAPI *dispatch)(void))
{
    const WCHAR *dir=L"C:\\Long folder from host", *leaf=L"C:\\Long folder from host\\Long driver file.inf";
    WCHAR pattern[MAX_PATH],short_dir[MAX_PATH],name[MAX_PATH],alias[14];
    WIN32_FIND_DATAW data;
    BY_HANDLE_FILE_INFORMATION before={0},after;
    HANDLE file,search;
    DWORD share=FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE;
    wire=names(2,L"C:\\LONGFO~1",NULL);dispatch();CHECK(!observed_cf);
    wire=names(2,dir,NULL);dispatch();CHECK(!observed_cf);
    for(unsigned i=0;i<2;++i) {
        file=test_open(i?leaf:dir,DELETE|FILE_READ_ATTRIBUTES|FILE_WRITE_ATTRIBUTES,share,NULL,
            i?CREATE_NEW:OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL);
        CHECK(file!=INVALID_HANDLE_VALUE && !original_names(file,name,alias));
        if(*alias)CHECK(SetFileShortNameW(file,L""));
        CHECK(!original_names(file,name,alias) && !*alias);
        if(i)CHECK(GetFileInformationByHandle(file,&before));
        CHECK(CloseHandle(file));
    }
    if(dispatch==LfnDispatch) {
        fail_alias=TRUE;
        wire=names(7,dir,L"");wire.mode=1;wire.action=3;dispatch();
        CHECK(observed_cf && wire.error==ERROR_ACCESS_DENIED && !fail_alias);
    }
    wire=names(7,leaf,L"");wire.mode=0x8001;wire.action=3;dispatch();
    CHECK(!observed_cf && !wcscmp((LPCWSTR)wire.second_path,L"C:\\LONGFO~2\\LONGDR~1.INF"));
    file=test_open((LPCWSTR)wire.second_path,FILE_READ_ATTRIBUTES,share,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE && GetFileInformationByHandle(file,&after) && CloseHandle(file));
    CHECK(before.dwVolumeSerialNumber==after.dwVolumeSerialNumber &&
          before.nFileIndexHigh==after.nFileIndexHigh && before.nFileIndexLow==after.nFileIndexLow);
    wire=names(7,dir,L"");wire.mode=1;wire.action=3;dispatch();
    CHECK(!observed_cf && !wcscmp((LPCWSTR)wire.second_path,L"C:\\LONGFO~2"));
    wcscpy_s(short_dir,MAX_PATH,(LPCWSTR)wire.second_path);
    CHECK(swprintf_s(pattern,MAX_PATH,L"%s\\%s\\*.INF",root,short_dir+3)>0);
    search=FindFirstFileW(pattern,&data);
    CHECK(search!=INVALID_HANDLE_VALUE && !wcscmp(data.cFileName,L"Long driver file.inf") && FindClose(search));
    wire=names(7,short_dir,L"");wire.mode=2;wire.action=3;dispatch();
    CHECK(!observed_cf && !wcscmp((LPCWSTR)wire.second_path,dir));
    file=test_open(dir,DELETE|FILE_READ_ATTRIBUTES,share,NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE && SetFileShortNameW(file,L"CUSTOM~7") && CloseHandle(file));
    wire=names(7,dir,L"");wire.mode=1;wire.action=3;dispatch();
    CHECK(!observed_cf && !wcscmp((LPCWSTR)wire.second_path,L"C:\\CUSTOM~7"));
    wire=names(18,L"C:\\Long folder from host\\*.INF",L"");wire.mode=0x4e;wire.action=3;dispatch();
    CHECK(!observed_cf && !wcscmp((LPCWSTR)wire.second_path,L"C:\\CUSTOM~7\\*.INF"));
    wire=names(18,L"C:Long driver file.inf",L"CUSTOM~7");wire.mode=0x4e;wire.action=3;dispatch();
    CHECK(!observed_cf);
    file=test_open((LPCWSTR)wire.second_path,FILE_READ_ATTRIBUTES,share,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE && GetFileInformationByHandle(file,&after) && CloseHandle(file));
    CHECK(before.nFileIndexHigh==after.nFileIndexHigh && before.nFileIndexLow==after.nFileIndexLow);
    wire=names(18,L"new long file.ext",L"CUSTOM~7");wire.action=3;dispatch();
    CHECK(!observed_cf && !wcscmp((LPCWSTR)wire.second_path,L"C:\\CUSTOM~7\\new long file.ext"));
    wire=names(18,L"C:\\Long folder from host\\new.tmp",L"");wire.mode=0x60;wire.action=3;dispatch();
    CHECK(!observed_cf && !wcscmp((LPCWSTR)wire.second_path,L"C:\\CUSTOM~7\\new.tmp"));
    wire=names(18,dir,L"");wire.mode=0x5a;wire.action=3;dispatch();
    CHECK(!observed_cf && !wcscmp((LPCWSTR)wire.second_path,L"C:\\CUSTOM~7"));
    wire=names(18,L"C:\\Long*\\file.ext",L"");wire.mode=0x4e;wire.action=3;dispatch();
    CHECK(observed_cf && wire.error==ERROR_PATH_NOT_FOUND);
    wire=names(18,L"C:\\Long folder from host\\*.tmp",L"");wire.mode=0x5a;wire.action=3;dispatch();
    CHECK(observed_cf && wire.error==ERROR_INVALID_NAME);
    CHECK(!delete_file(leaf));
    wire=names(3,dir,NULL);dispatch();CHECK(!observed_cf);
    wire=names(3,L"C:\\LONGFO~1",NULL);dispatch();CHECK(!observed_cf);
}

static void directory_contract(void (WINAPI *dispatch)(void))
{
    LPCWSTR directory=L"C:\\Current \x4e2d\x6587";
    wire=names(2,directory,NULL);dispatch();CHECK(!observed_cf);
    wire=names(13,directory,NULL);dispatch();CHECK(!observed_cf && dos_drive==2);
    CHECK(!strchr(dos_directory,' ')); /* Original owner receives the short spelling. */
    wire=names(14,L"",NULL);dispatch();
    CHECK(!observed_cf && !wcscmp((LPCWSTR)wire.second_path,directory+3));
    wire=names(14,L"",NULL);wire.mode=3;dispatch();CHECK(!observed_cf);
    wire=names(14,L"",NULL);wire.mode=27;dispatch();CHECK(observed_cf && wire.error==ERROR_INVALID_DRIVE);
    wire=names(14,L"",NULL);wire.mode=4;dispatch();CHECK(observed_cf && wire.error==ERROR_INVALID_DRIVE);
    wire=names(13,L"C:\\does-not-exist",NULL);dispatch();CHECK(observed_cf);
    wire=names(14,L"",NULL);dispatch();CHECK(!observed_cf && !wcscmp((LPCWSTR)wire.second_path,directory+3));
    wire=names(13,L"C:\\",NULL);dispatch();CHECK(!observed_cf);
    wire=names(14,L"",NULL);dispatch();CHECK(!observed_cf && !wire.second_chars && !wire.second_path[0]);
    wire=names(3,directory,NULL);dispatch();CHECK(!observed_cf);
}

static void volume_search_contract(void (WINAPI *dispatch)(void))
{
    WCHAR label[MAX_PATH],pattern[MAX_PATH];
    HANDLE directory=CreateFileW(root,FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS,NULL);
    DWORD before,after,i;
    CHECK(directory!=INVALID_HANDLE_VALUE);
    CHECK(GetVolumeInformationByHandleW(directory,label,MAX_PATH,NULL,NULL,NULL,NULL,0));
    CHECK(CloseHandle(directory));
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    for(i=0;i<64;++i) {
        wire=names(8,i&1?L"C:\\*.*":L"C:\\*",NULL);
        wire.attributes=(i&2)?0x0008:0x0808;
        wire.action=(WORD)(i&1);
        dispatch();
        if(!label[0]) {CHECK(observed_cf && wire.error==ERROR_FILE_NOT_FOUND && !search_owned);continue;}
        CHECK(!observed_cf && wire.handle==0x4001 && wire.result.find_metadata[0]==8);
        CHECK(!wcscmp((LPCWSTR)wire.path,label) && !wire.second_chars);
        CHECK(search_owned && search_associated==INVALID_HANDLE_VALUE);
        wrong_search_owner=TRUE;
        wire=names(10,L"C:\\",NULL);wire.mode=0x4001;dispatch();
        CHECK(observed_cf && wire.error==ERROR_INVALID_HANDLE && search_owned);
        wire=names(9,L"C:\\",NULL);wire.mode=0x4001;dispatch();
        CHECK(observed_cf && wire.error==ERROR_INVALID_HANDLE);
        wrong_search_owner=FALSE;dispatch();
        CHECK(observed_cf && wire.error==ERROR_NO_MORE_FILES);
        wire=names(10,L"C:\\",NULL);wire.mode=0x4001;dispatch();CHECK(!observed_cf && !search_owned);
        dispatch();CHECK(observed_cf && wire.error==ERROR_INVALID_HANDLE);
    }
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && before==after);
    if(label[0]) {
        CHECK(swprintf_s(pattern,MAX_PATH,L"C:\\%s",label)>0);
        wire=names(8,pattern,NULL);wire.attributes=0x0808;dispatch();CHECK(!observed_cf);
        wire=names(10,L"C:\\",NULL);wire.mode=0x4001;dispatch();CHECK(!observed_cf);
        search_exhausted=TRUE;
        wire=names(8,L"C:\\*",NULL);wire.attributes=0x0808;dispatch();
        CHECK(observed_cf && wire.error==ERROR_NOT_ENOUGH_MEMORY && !search_owned);
        search_exhausted=FALSE;
    }
    wire=names(8,L"C:\\NO_MATCH_1A5711_LABEL",NULL);wire.attributes=0x0808;dispatch();
    CHECK(observed_cf && wire.error==ERROR_FILE_NOT_FOUND && !search_owned);
    wire=names(8,L"C:\\missing-volume-parent\\*",NULL);wire.attributes=0x0808;dispatch();
    CHECK(observed_cf && (wire.error==ERROR_FILE_NOT_FOUND || wire.error==ERROR_PATH_NOT_FOUND));
}

static void filtered_search_contract(void (WINAPI *dispatch)(void))
{
    static const WCHAR *leaves[]={L"Filter normal",L"Filter hidden",L"Filter system",L"Filter directory"};
    static const WORD attributes[]={0,2,4,0x10};
    static const struct { WORD attributes; unsigned mask; } cases[]={
        {0,1},{2,3},{4,5},{0x16,15},{0x1016,8},{0x0216,2},{0x0616,0}
    };
    WCHAR path[MAX_PATH], guest[MAX_PATH];
    unsigned i,j;
    for(i=0;i<4;++i) {
        HANDLE file;
        CHECK(swprintf_s(path,MAX_PATH,L"%s\\%s",root,leaves[i])>0);
        if(i==3) CHECK(CreateDirectoryW(path,NULL));
        else {
            file=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_NEW,attributes[i],NULL);
            CHECK(file!=INVALID_HANDLE_VALUE && CloseHandle(file));
        }
    }
    for(i=0;i<sizeof(cases)/sizeof(cases[0]);++i) {
        unsigned seen=0,count=0;
        wire=names(8,L"C:\\Filter *",NULL);wire.attributes=cases[i].attributes;
        dispatch();
        if(!cases[i].mask) {
            CHECK(observed_cf && wire.error==ERROR_FILE_NOT_FOUND);
            CHECK(search_associated==INVALID_HANDLE_VALUE);continue;
        }
        CHECK(!observed_cf && wire.handle==0x4001);
        do {
            unsigned bit=0;
            for(j=0;j<4;++j)if(!wcscmp((LPCWSTR)wire.path,leaves[j]))bit=1u<<j;
            CHECK(bit && (cases[i].mask&bit) && !(seen&bit));
            seen|=bit;CHECK(++count<=4);
            wire=names(9,L"C:\\",NULL);wire.mode=0x4001;dispatch();
        } while(!observed_cf);
        CHECK(wire.error==ERROR_NO_MORE_FILES && seen==cases[i].mask);
        wire=names(10,L"C:\\",NULL);wire.mode=0x4001;dispatch();CHECK(!observed_cf);
    }
    for(i=0;i<4;++i) {
        CHECK(swprintf_s(path,MAX_PATH,L"%s\\%s",root,leaves[i])>0);
        CHECK(swprintf_s(guest,MAX_PATH,L"C:\\%s",leaves[i])>0);
        wire=names(i==3?3:12,guest,NULL);dispatch();CHECK(!observed_cf);
        CHECK(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES);
    }
}

static void space_contract(void (WINAPI *dispatch)(void))
{
    VOLUME_SIZE size = {104857343,54625822,70000000,8,512};
    LFN_SPACE s;
    ULARGE_INTEGER bytes;
    C_ASSERT(sizeof(LFN_SPACE)==44 && offsetof(LFN_REQUEST,result)==1112);
    CHECK(!format_space(&s,&size) && s.total_clusters==104857343 &&
        s.free_clusters==54625822 && s.free_units==54625822 &&
        s.total_sectors==838858744 && s.free_sectors==437006576);
    size.total=1LL<<33;
    size.available=1LL<<32;
    CHECK(!format_space(&s,&size) && s.total_clusters==0x80000000u &&
        s.free_clusters==0x40000000u && s.sectors_per_cluster==32 &&
        s.total_sectors==MAXDWORD && s.free_units==MAXDWORD);
    size.available=0;
    CHECK(!format_space(&s,&size) && !s.free_clusters && !s.free_sectors);
    size.sectors=0;
    CHECK(format_space(&s,&size)==ERROR_INVALID_DATA);
    CHECK(GetDiskFreeSpaceExW(root,NULL,&bytes,NULL));
    wire=names(17,L"C:\\",NULL);
    dispatch();
    CHECK(!observed_cf && !observed_ax && !wire.error);
    s=wire.result.space;
    CHECK(s.size==44 && !s.version && !s.reserved[0] && !s.reserved[1]);
    CHECK(s.free_clusters<=s.total_clusters && s.total_clusters &&
        (ULONGLONG)s.total_clusters*s.sectors_per_cluster*s.bytes_per_sector==bytes.QuadPart);
    wire=names(17,L"C:\\missing-space-directory",NULL);
    dispatch();
    CHECK(observed_cf && observed_ax && wire.error==observed_ax && !wire.result.space.size);
    wire=request();
    wire.operation=17;
    dispatch();
    CHECK(observed_cf && observed_ax==ERROR_DIRECTORY);
}

static void dispatch_contract(void (WINAPI *init)(void), void (WINAPI *dispatch)(void))
{
    observed_cf=99;init();CHECK(observed_cf==0);
    wire=request();wire.action=1;
    dispatch();CHECK(observed_cf==0 && observed_ax==0 && wire.handle==7 && wire.taken==1);
    close_associated();
    C_ASSERT(sizeof(LFN_REQUEST)==1156);
    C_ASSERT(offsetof(LFN_REQUEST,path)==24);
    C_ASSERT(offsetof(LFN_REQUEST,second_path)==548);
    wire=request();wire.size--;
    dispatch();CHECK(observed_cf==1 && observed_ax==ERROR_INVALID_PARAMETER && wire.error==observed_ax);
    wire=request();wire.version++;
    dispatch();CHECK(observed_cf==1 && observed_ax==87 && wire.error==87);
    wire=request();wire.operation=0xffff;wire.handle=3;wire.taken=4;
    dispatch();CHECK(observed_cf==1 && observed_ax==ERROR_INVALID_FUNCTION && wire.error==observed_ax);
    CHECK(!wire.handle && !wire.taken);
    deny_root=TRUE;
    wire=request();wire.action=1;dispatch();
    CHECK(observed_cf && wire.error==ERROR_ACCESS_DENIED && !associated);
    wire=names(8,L"C:\\*.tmp",NULL);dispatch();
    CHECK(observed_cf && wire.error==ERROR_ACCESS_DENIED && !search_owned);
    deny_root=FALSE;
    wire=names(1,L"CONOUT$",NULL);wire.action=1;dispatch();
    CHECK(observed_cf && wire.error==ERROR_DEVICE_NOT_CONNECTED);
    wire=names(8,L"C:\\absent\\..\\..\\*.tmp",NULL);dispatch();
    CHECK(!observed_cf && search_owned);
    wire=names(10,L"C:\\",NULL);wire.mode=0x4001;dispatch();
    CHECK(!observed_cf && !search_owned);
    wildcard_delete_contract(dispatch);
    attribute_contract(dispatch);
    filtered_search_contract(dispatch);
    volume_search_contract(dispatch);
    space_contract(dispatch);
    directory_contract(dispatch);
    subst_contract(dispatch);
    short_name_contract(dispatch);
    if(dispatch==LfnDispatch) {
        static const WCHAR *labels[]={L"",L"ABC",L"中文",L"ABC.DEF"};
        unsigned i;
        for(i=0;i<2*(sizeof(labels)/sizeof(labels[0]));++i) {
            test_label=labels[i/2];
            wire=names(8,L"C:\\*.*",NULL);wire.attributes=(i&1)?0x0008:0x0808;dispatch();
            if(!test_label[0])CHECK(observed_cf && wire.error==ERROR_FILE_NOT_FOUND && !search_owned);
            else {
                CHECK(!observed_cf && !wcscmp((LPCWSTR)wire.path,test_label));
                wire=names(10,L"C:\\",NULL);wire.mode=0x4001;dispatch();CHECK(!observed_cf);
            }
        }
        test_label=NULL;
    }
    delete_contract(dispatch);
    replacement_contract(dispatch);
    namespace_contract(dispatch);
    rename_alias_contract(dispatch, dispatch == LfnDispatch);
    missing_alias_contract(dispatch);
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
