#include <nt.h>
#include "compat/include/guest_fs.h"
#include "compat/include/guest_device_map.h"
#include <pathcch.h>
#include <strsafe.h>

struct compat_guest_drives {
    DWORD mask,drive;
    WCHAR root[26][MAX_PATH],alias[26][MAX_PATH],cwd[26][MAX_PATH];
};
static SRWLOCK cwd_lock=SRWLOCK_INIT;
static compat_guest_drives *base;
static guest_select_fn select_vm;
static void *selector;
static guest_environment_fn drive_environment;
static guest_create_fn open_file;

static unsigned letter(WCHAR ch){return (ch|32)-L'a';}
static DWORD directory(PCWSTR path)
{
    DWORD attr=GetFileAttributesW(path);
    if(attr==INVALID_FILE_ATTRIBUTES)return GetLastError();
    return attr&FILE_ATTRIBUTE_DIRECTORY?0:ERROR_DIRECTORY;
}

DWORD compat_guest_drives_open(PCWSTR path,compat_guest_drives **out)
{
    if(!path||!out)return ERROR_INVALID_PARAMETER;
    *out=NULL;
    if(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES){
        DWORD err=GetLastError();
        return err==ERROR_FILE_NOT_FOUND?0:err;
    }
    HANDLE h=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if(h==INVALID_HANDLE_VALUE)return GetLastError();
    /* Profiles support ANSI and UTF-16LE. Other BOMs must not hide [Drives]. */
    BYTE bom[4];
    DWORD bytes;
    if(!ReadFile(h,bom,sizeof(bom),&bytes,NULL)){
        DWORD err=GetLastError(); CloseHandle(h); return err;
    }
    if((bytes>=3&&!memcmp(bom,"\xef\xbb\xbf",3)) ||
       (bytes>=2&&!memcmp(bom,"\xfe\xff",2)) ||
       (bytes>=4&&(!memcmp(bom,"\xff\xfe\0\0",4)||!memcmp(bom,"\0\0\xfe\xff",4)))){
        CloseHandle(h); return ERROR_NO_UNICODE_TRANSLATION;
    }
    WCHAR section[8192];
    DWORD n=GetPrivateProfileSectionW(L"Drives",section,ARRAYSIZE(section),path);
    CloseHandle(h);
    if(n==ARRAYSIZE(section)-2)return ERROR_BUFFER_OVERFLOW;
    if(!n)return 0;
    compat_guest_drives *d=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*d));
    if(!d)return ERROR_NOT_ENOUGH_MEMORY;
    DWORD error=0;
    for(WCHAR *p=section;*p;p+=wcslen(p)+1){
        unsigned i=letter(*p);
        if(i>=26||p[1]!='='){error=ERROR_INVALID_DATA;break;}
        if(d->mask&(1u<<i)){error=ERROR_DUP_NAME;break;}
        if(letter(p[2])>=26||p[3]!=':'||p[4]!='\\'){error=ERROR_BAD_PATHNAME;break;}
        if(FAILED(PathCchCanonicalize(d->root[i],MAX_PATH,p+2))){error=ERROR_BAD_PATHNAME;break;}
        error=directory(d->root[i]);
        if(error)break;
        if(!d->mask)d->drive=i;
        d->mask|=1u<<i;
    }
    if(error){compat_guest_drives_close(d);return error;}
    for(unsigned i=0;i<26;i++){
        d->cwd[i][0]=(WCHAR)('A'+i);d->cwd[i][1]=':';d->cwd[i][2]='\\';
    }
    WCHAR current[MAX_PATH];
    DWORD len=GetCurrentDirectoryW(MAX_PATH,current);
    if(len && len<MAX_PATH && current[1]==':' && letter(*current)<26){
        unsigned i=letter(*current);
        if(!*d->root[i]){d->drive=i;wcscpy_s(d->cwd[i],MAX_PATH,current);}
    }
    *out=d;
    return 0;
}
DWORD compat_guest_drives_mask(const compat_guest_drives *d){return d?d->mask:0;}
void compat_guest_drives_close(compat_guest_drives *d){if(d)HeapFree(GetProcessHeap(),0,d);}
DWORD compat_guest_drives_clone_context(const compat_guest_drives *src,compat_guest_drives **out)
{
    if(!src||!out)return ERROR_INVALID_PARAMETER;
    *out=HeapAlloc(GetProcessHeap(),0,sizeof(*src));
    if(!*out)return ERROR_NOT_ENOUGH_MEMORY;
    AcquireSRWLockShared(&cwd_lock);
    **out=*src;
    ReleaseSRWLockShared(&cwd_lock);
    return 0;
}

void compat_guest_fs_bind(compat_guest_drives *d){base=d;}
void compat_guest_fs_select_provider(guest_select_fn f,void *ctx){select_vm=f;selector=ctx;}
void compat_guest_fs_drive_provider(guest_environment_fn f){drive_environment=f;}
void compat_guest_fs_open_provider(guest_create_fn f){open_file=f;}

static BOOL selected(compat_guest_drives **d)
{
    *d=base;
    if(!select_vm)return TRUE;
    DWORD err=select_vm(selector,d);
    if(!err&&*d)return TRUE;
    SetLastError(err?err:ERROR_INVALID_STATE);
    return FALSE;
}
BOOL compat_guest_fs_active(void){return base!=NULL||select_vm!=NULL;}
BOOL compat_guest_fs_raw_disk_allowed(unsigned i)
{
    compat_guest_drives *d;
    if(i>=26){SetLastError(ERROR_INVALID_DRIVE);return FALSE;}
    if(!selected(&d))return FALSE;
    if(compat_guest_drives_mask(d)&(1u<<i)){SetLastError(ERROR_NOT_SUPPORTED);return FALSE;}
    return TRUE;
}
static char **drive_slot(PCSTR name)
{
    if(!name||name[0]!='='||!name[1]||name[2]!=':'||(name[3]&&(name[3]!='\\'||name[4]))||!drive_environment)return NULL;
    unsigned i=(name[1]|32)-'a';
    compat_drive_environment *e=i<26?drive_environment():NULL;
    return e?&e->value[i]:NULL;
}

/* COMMAND appends \temp to SystemRoot. A private system drive need not
 * contain the host Windows tree. Use its root for this lookup only. */
DWORD WINAPI guest_temp_env(PCSTR name,PSTR dst,DWORD capacity)
{
    if(compat_guest_fs_active() && !_stricmp(name,"SystemRoot")){
        compat_guest_drives *d;
        char drive[4];
        if(!selected(&d))return 0;
        if(GetEnvironmentVariableA("SystemDrive",drive,sizeof(drive))==2 &&
           drive[1]==':' && letter(*drive)<26 && (compat_guest_drives_mask(d)&(1u<<letter(*drive)))){
            if(capacity<4)return 4;
            drive[2]='\\';drive[3]=0;
            memcpy(dst,drive,4);
            return 3;
        }
    }
    return GetEnvironmentVariableA(name,dst,capacity);
}

DWORD WINAPI guest_env_get(PCSTR name,PSTR dst,DWORD capacity)
{
    char **entry=drive_slot(name);
    if(!entry||!*entry)return GetEnvironmentVariableA(name,dst,capacity);
    DWORD len=(DWORD)strlen(*entry);
    if(!len){SetLastError(ERROR_ENVVAR_NOT_FOUND);return 0;}
    if(len>=capacity)return len+1;
    memcpy(dst,*entry,len+1);
    return len;
}

BOOL WINAPI guest_env_set(PCSTR name,PCSTR src)
{
    char **entry=drive_slot(name);
    if(!entry)return SetEnvironmentVariableA(name,src);
    if(!src)src="";
    size_t n=strlen(src)+1;
    char *str=HeapAlloc(GetProcessHeap(),0,n);
    if(!str){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return FALSE;}
    memcpy(str,src,n);
    if(*entry)HeapFree(GetProcessHeap(),0,*entry);
    *entry=str;
    return TRUE;
}

typedef struct {
    WCHAR dos[MAX_PATH],physical[MAX_PATH];
    PCWSTR root;
} guest_path;

static BOOL resolve(compat_guest_drives *d,PCWSTR name,guest_path *p)
{
    if(!name||!*name){SetLastError(ERROR_INVALID_NAME);return FALSE;}
    p->root=NULL;
    if(!d){
        DWORD n=GetFullPathNameW(name,MAX_PATH,p->dos,NULL);
        if(!n)return FALSE;
        if(n>=MAX_PATH){SetLastError(ERROR_FILENAME_EXCED_RANGE);return FALSE;}
        wcscpy_s(p->physical,MAX_PATH,p->dos);
        return TRUE;
    }
    unsigned i=d->drive;
    if(name[1]==':'){i=letter(*name);name+=2;}
    if(wcsspn(name,L"\\/")>1){SetLastError(ERROR_NOT_SUPPORTED);return FALSE;}
    if(i>=26||wcschr(name,':')){SetLastError(ERROR_BAD_PATHNAME);return FALSE;}
    if(FAILED(PathCchCombine(p->dos,MAX_PATH,d->cwd[i],*name?name:L"."))||
        letter(*p->dos)!=i||p->dos[1]!=':'||p->dos[2]!='\\'){
        SetLastError(ERROR_BAD_PATHNAME);return FALSE;
    }
    if(!*d->root[i]){wcscpy_s(p->physical,MAX_PATH,p->dos);return TRUE;}
    for(unsigned j=i,hops=0;*d->alias[j];){
        j=letter(*d->alias[j]);
        if(++hops>26||(!(d->mask&(1u<<j))&&!(GetLogicalDrives()&(1u<<j)))){
            SetLastError(ERROR_PATH_NOT_FOUND);return FALSE;
        }
    }
    p->root=d->root[i];
    if(FAILED(PathCchCombine(p->physical,MAX_PATH,p->root,p->dos+3))){
        SetLastError(ERROR_FILENAME_EXCED_RANGE);return FALSE;
    }
    size_t prefix=wcslen(p->root);
    if(_wcsnicmp(p->physical,p->root,prefix)||(p->root[prefix-1]!='\\' && p->physical[prefix] && p->physical[prefix]!='\\')){
        SetLastError(ERROR_ACCESS_DENIED);return FALSE;
    }
    for(PWSTR q=p->physical+prefix;*q;){
        if(*q=='\\')q++;
        q+=wcscspn(q,L"\\");
        WCHAR end=*q;*q=0;
        DWORD attr=GetFileAttributesW(p->physical);
        *q=end;
        if(attr!=INVALID_FILE_ATTRIBUTES && (attr&FILE_ATTRIBUTE_REPARSE_POINT)){
            SetLastError(ERROR_ACCESS_DENIED);return FALSE;
        }
    }
    return TRUE;
}
static BOOL resolve_pair(compat_guest_drives *d,PCWSTR a,guest_path *first,PCWSTR b,guest_path *second)
{
    AcquireSRWLockShared(&cwd_lock);
    BOOL ok=resolve(d,a,first)&&(!second||resolve(d,b,second));
    ReleaseSRWLockShared(&cwd_lock);
    return ok;
}
static BOOL path_for(PCWSTR name,guest_path *p)
{
    compat_guest_drives *d;
    return selected(&d)&&resolve_pair(d,name,p,NULL,NULL);
}

static DWORD copy_name(PCWSTR name,DWORD cap,PWSTR dest,PWSTR *part)
{
    DWORD n=(DWORD)wcslen(name);
    if(part)*part=NULL;
    if(cap<=n)return n+1;
    if(!dest){SetLastError(ERROR_INVALID_PARAMETER);return 0;}
    memmove(dest,name,(n+1)*sizeof(WCHAR));
    if(part){PWSTR file=wcsrchr(dest,'\\');*part=file&&file[1]?file+1:NULL;}
    return n;
}
DWORD compat_fs_GetFullPathNameW(PCWSTR name,DWORD cap,PWSTR out,PWSTR *file)
{
    guest_path p;
    return path_for(name,&p)?copy_name(p.dos,cap,out,file):0;
}
DWORD compat_fs_GetCurrentDirectoryW(DWORD cap,PWSTR out)
{
    compat_guest_drives *d;
    if(!selected(&d))return 0;
    if(!d)return GetCurrentDirectoryW(cap,out);
    AcquireSRWLockShared(&cwd_lock);
    DWORD n=copy_name(d->cwd[d->drive],cap,out,NULL);
    ReleaseSRWLockShared(&cwd_lock);
    return n;
}
static BOOL set_directory(compat_guest_drives *d,PCWSTR name)
{
    guest_path p;
    if(!d)return SetCurrentDirectoryW(name);
    if(!resolve_pair(d,name,&p,NULL,NULL))return FALSE;
    DWORD err=directory(p.physical);
    if(err){SetLastError(err);return FALSE;}
    AcquireSRWLockExclusive(&cwd_lock);
    d->drive=letter(*p.dos);
    wcscpy_s(d->cwd[d->drive],MAX_PATH,p.dos);
    ReleaseSRWLockExclusive(&cwd_lock);
    return TRUE;
}

BOOL compat_fs_SetCurrentDirectoryW(PCWSTR name)
{
    compat_guest_drives *d;
    return selected(&d)&&set_directory(d,name);
}

static HANDLE open_resolved(PCWSTR path,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES sa,DWORD mode,DWORD flags,HANDLE prototype,BOOL retry)
{
    guest_create_fn create=open_file?open_file:CreateFileW;
    guest_path p;
    if(compat_guest_fs_active() && path && _wcsicmp(path,L"CON") && _wcsicmp(path,L"CONIN$") && _wcsicmp(path,L"CONOUT$")){
        if(!path_for(path,&p))return INVALID_HANDLE_VALUE;
        path=p.physical;
    }
    if(retry&&access==GENERIC_READ){
        HANDLE h=create(path,access|FILE_WRITE_ATTRIBUTES,share,sa,mode,flags,prototype);
        if(h!=INVALID_HANDLE_VALUE)return h;
    }
    return create(path,access,share,sa,mode,flags,prototype);
}
HANDLE WINAPI guest_open_w(PCWSTR path,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES sa,DWORD mode,DWORD flags,HANDLE templateFile)
{return open_resolved(path,access,share,sa,mode,flags,templateFile,FALSE);}
HANDLE compat_guest_file_create_oem(PCSTR name,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES sa,DWORD mode,DWORD flags,HANDLE prototype)
{
    WCHAR path[MAX_PATH];
    if(!MultiByteToWideChar(CP_OEMCP,MB_ERR_INVALID_CHARS,name,-1,path,MAX_PATH))return INVALID_HANDLE_VALUE;
    return open_resolved(path,access,share,sa,mode,flags,prototype,TRUE);
}
BOOL compat_fs_CreateDirectoryW(PCWSTR path,LPSECURITY_ATTRIBUTES sa)
{guest_path p;return path_for(path,&p)&&CreateDirectoryW(p.physical,sa);}
BOOL compat_fs_RemoveDirectoryW(PCWSTR path)
{guest_path p;return path_for(path,&p)&&RemoveDirectoryW(p.physical);}
BOOL compat_fs_DeleteFileW(PCWSTR path)
{guest_path p;return path_for(path,&p)&&DeleteFileW(p.physical);}
BOOL compat_fs_SetFileAttributesW(PCWSTR path,DWORD attr)
{guest_path p;return path_for(path,&p)&&SetFileAttributesW(p.physical,attr);}
BOOL compat_fs_GetBinaryTypeW(PCWSTR path,PDWORD type)
{guest_path p;return path_for(path,&p)&&GetBinaryTypeW(p.physical,type);}
BOOL compat_fs_MoveFileExW(PCWSTR path,PCWSTR dest,DWORD flags)
{
    guest_path p,q;
    if(flags&MOVEFILE_DELAY_UNTIL_REBOOT){SetLastError(ERROR_NOT_SUPPORTED);return FALSE;}
    compat_guest_drives *d;
    if(!selected(&d)||!resolve_pair(d,path,&p,dest,&q))return FALSE;
    if(p.dos[0]!=q.dos[0]){SetLastError(ERROR_NOT_SAME_DEVICE);return FALSE;}
    return MoveFileExW(p.physical,q.physical,flags);
}
DWORD compat_fs_GetFileAttributesW(PCWSTR path)
{guest_path p;return path_for(path,&p)?GetFileAttributesW(p.physical):INVALID_FILE_ATTRIBUTES;}
HANDLE compat_fs_FindFirstFileW(PCWSTR path,LPWIN32_FIND_DATAW out)
{guest_path p;return path_for(path,&p)?FindFirstFileW(p.physical,out):INVALID_HANDLE_VALUE;}

static BOOL volume(PCWSTR name,PWSTR out)
{
    guest_path p;
    if(!path_for(name?name:L".",&p))return FALSE;
    if(p.root){
        DWORD error=directory(p.root);
        if(error){SetLastError(error);return FALSE;}
    }
    return GetVolumePathNameW(p.physical,out,MAX_PATH);
}
UINT compat_fs_GetDriveTypeW(PCWSTR name)
{
    compat_guest_drives *d;
    if(!selected(&d))return DRIVE_UNKNOWN;
    return d?compat_guest_drive_type(d,name?name:L"."):GetDriveTypeW(name);
}
BOOL compat_fs_GetDiskFreeSpaceW(PCWSTR name,PDWORD spc,PDWORD bps,PDWORD freec,PDWORD total)
{WCHAR r[MAX_PATH];return volume(name,r)&&GetDiskFreeSpaceW(r,spc,bps,freec,total);}
BOOL compat_fs_GetVolumeInformationW(PCWSTR name,PWSTR label,DWORD len,PDWORD serial,PDWORD component,PDWORD flags,PWSTR fs,DWORD cap)
{
    WCHAR r[MAX_PATH];
    DWORD saved=GetLastError();
    if(!volume(name,r)||!GetVolumeInformationW(r,label,len,serial,component,flags,fs,cap))return FALSE;
    SetLastError(saved);
    return TRUE;
}

DWORD compat_fs_GetShortPathNameW(PCWSTR path,PWSTR out,DWORD cap)
{
    guest_path p;
    if(!path_for(path,&p))return 0;
    if(!p.root)return GetShortPathNameW(p.physical,out,cap);
    WCHAR root[MAX_PATH],full[MAX_PATH];
    DWORD n=GetShortPathNameW(p.root,root,MAX_PATH);
    DWORD m=GetShortPathNameW(p.physical,full,MAX_PATH);
    if(!n||!m||n>=MAX_PATH||m>=MAX_PATH||_wcsnicmp(full,root,n))return 0;
    p.dos[3]=0;
    if(FAILED(PathCchAppend(p.dos,MAX_PATH,full+n)))return 0;
    return copy_name(p.dos,cap,out,NULL);
}
UINT compat_fs_GetTempFileNameW(PCWSTR dir,PCWSTR prefix,UINT unique,PWSTR out)
{
    guest_path p;
    WCHAR temp[MAX_PATH];
    if(!path_for(dir,&p))return 0;
    UINT result=GetTempFileNameW(p.physical,prefix,unique,temp);
    if(!result)return 0;
    if(FAILED(PathCchAppend(p.dos,MAX_PATH,wcsrchr(temp,'\\')+1))){
        if(!unique)DeleteFileW(temp);
        SetLastError(ERROR_FILENAME_EXCED_RANGE);return 0;
    }
    wcscpy_s(out,MAX_PATH,p.dos);
    return result;
}
static DWORD search_list(PCWSTR path,PCWSTR file,PCWSTR suffix,DWORD cap,PWSTR out,PWSTR *part)
{
    if(!path){SetLastError(ERROR_INVALID_PARAMETER);return 0;}
    WCHAR name[MAX_PATH];
    if(!file||!*file||FAILED(StringCchCopyW(name,MAX_PATH,file)))return 0;
    if(suffix&&!wcschr(file,'.')&&FAILED(StringCchCatW(name,MAX_PATH,suffix)))return 0;
    if(name[1]==':' || *name=='\\' || *name=='/')path=L".";
    while(*path){
        WCHAR full[MAX_PATH];
        size_t n=wcscspn(path,L";");
        if(n>=2 && path[0]=='"' && path[n-1]=='"'){
            if(FAILED(StringCchCopyNW(full,MAX_PATH,path+1,n-2)))return 0;
        }else if(FAILED(StringCchCopyNW(full,MAX_PATH,path,n)))return 0;
        WCHAR combined[MAX_PATH];
        if(full[0]&&full[1]==':'&&!full[2]){
            if(FAILED(StringCchPrintfW(combined,MAX_PATH,L"%ls%ls",full,name)))return 0;
        }else if(FAILED(PathCchCombine(combined,MAX_PATH,full,name)))return 0;
        guest_path p;
        if(!path_for(combined,&p))return 0;
        DWORD attr=GetFileAttributesW(p.physical);
        if(attr!=INVALID_FILE_ATTRIBUTES)
            return copy_name(p.dos,cap,out,part);
        path+=n;if(*path)++path;
    }
    SetLastError(ERROR_FILE_NOT_FOUND);return 0;
}
DWORD compat_fs_SearchPathW(PCWSTR path,PCWSTR file,PCWSTR suffix,DWORD cap,PWSTR out,PWSTR *part)
{
    if(!compat_guest_fs_active())return SearchPathW(path,file,suffix,cap,out,part);
    if(path)return search_list(path,file,suffix,cap,out,part);
    DWORD found=search_list(L".",file,suffix,cap,out,part);
    if(found||GetLastError()!=ERROR_FILE_NOT_FOUND)return found;
    DWORD n=GetEnvironmentVariableW(L"PATH",NULL,0);
    if(!n)return 0;
    WCHAR *list=HeapAlloc(GetProcessHeap(),0,n*sizeof(WCHAR));
    if(!list){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return 0;}
    DWORD count=GetEnvironmentVariableW(L"PATH",list,n);
    if(count&&count<n)found=search_list(list,file,suffix,cap,out,part);
    HeapFree(GetProcessHeap(),0,list);
    return found;
}

static UINT file_cp(void){return AreFileApisANSI()?CP_ACP:CP_OEMCP;}
static BOOL ansi(PCSTR s,PWSTR w)
{return MultiByteToWideChar(file_cp(),0,s,-1,w,MAX_PATH)!=0;}
BOOL compat_fs_GetBinaryTypeA(PCSTR path,PDWORD kind)
{WCHAR w[MAX_PATH];return ansi(path,w)&&compat_fs_GetBinaryTypeW(w,kind);}
BOOL compat_fs_DeleteFileA(PCSTR path)
{WCHAR w[MAX_PATH];return ansi(path,w)&&compat_fs_DeleteFileW(w);}
DWORD compat_fs_GetFileAttributesA(PCSTR path)
{WCHAR w[MAX_PATH];return ansi(path,w)?compat_fs_GetFileAttributesW(w):INVALID_FILE_ATTRIBUTES;}
BOOL compat_fs_CreateDirectoryA(PCSTR path,LPSECURITY_ATTRIBUTES sa)
{WCHAR w[MAX_PATH];return ansi(path,w)&&compat_fs_CreateDirectoryW(w,sa);}
HANDLE compat_fs_CreateFileA(PCSTR path,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES sa,DWORD mode,DWORD flags,HANDLE file)
{WCHAR w[MAX_PATH];return ansi(path,w)?guest_open_w(w,access,share,sa,mode,flags,file):INVALID_HANDLE_VALUE;}
DWORD compat_fs_GetShortPathNameA(PCSTR path,PSTR out,DWORD cap)
{
    WCHAR w[MAX_PATH],result[MAX_PATH];
    if(!ansi(path,w))return 0;
    DWORD len=compat_fs_GetShortPathNameW(w,result,MAX_PATH);
    if(!len||len>=MAX_PATH)return 0;
    int n=WideCharToMultiByte(file_cp(),0,result,-1,NULL,0,NULL,NULL);
    if(!n||(DWORD)n>cap)return n;
    return WideCharToMultiByte(file_cp(),0,result,-1,out,n,NULL,NULL)?n-1:0;
}
UINT compat_fs_GetTempFileNameA(PCSTR dir,PCSTR prefix,UINT unique,PSTR out)
{
    WCHAR name[MAX_PATH],w[MAX_PATH],pre[MAX_PATH];
    if(!ansi(dir,w)||!ansi(prefix,pre))return 0;
    UINT code=compat_fs_GetTempFileNameW(w,pre,unique,name);
    return code&&WideCharToMultiByte(file_cp(),0,name,-1,out,MAX_PATH,NULL,NULL)?code:0;
}
BOOL compat_fs_SetCurrentDirectoryA(PCSTR path)
{WCHAR w[MAX_PATH];return ansi(path,w)&&compat_fs_SetCurrentDirectoryW(w);}

UINT compat_guest_drive_type(compat_guest_drives *d,PCWSTR name)
{
    guest_path p;
    WCHAR volumePath[MAX_PATH];
    if(!resolve(d,name,&p)||directory(p.physical))return DRIVE_NO_ROOT_DIR;
    if(!GetVolumePathNameW(p.physical,volumePath,MAX_PATH))return DRIVE_UNKNOWN;
    return GetDriveTypeW(volumePath);
}

LONG NTAPI compat_guest_query_process_information(HANDLE process,ULONG type,PVOID result,ULONG bytes,PULONG returned)
{
    if(type!=ProcessDeviceMap||process!=GetCurrentProcess())
        return NtQueryInformationProcess(process,(PROCESSINFOCLASS)type,result,bytes,returned);
    PROCESS_DEVICEMAP_INFORMATION m;
    if(returned)*returned=sizeof(m.Query);
    if(bytes!=sizeof(m.Query))return STATUS_INFO_LENGTH_MISMATCH;
    if(!result)return STATUS_INVALID_PARAMETER;
    compat_guest_drives *d;
    if(!selected(&d))return STATUS_ACCESS_DENIED;
    NTSTATUS rc=NtQueryInformationProcess(process,ProcessDeviceMap,&m.Query,sizeof(m.Query),returned);
    if(!NT_SUCCESS(rc))return rc;
    if(d){
        m.Query.DriveMap|=d->mask;
        WCHAR name[]=L"A:\\";
        for(unsigned i=0;i<26;++i)if(d->mask&(1u<<i)){
            *name=(WCHAR)('A'+i);
            UINT kind=compat_guest_drive_type(d,name);
            m.Query.DriveType[i]=kind==DRIVE_NO_ROOT_DIR?DRIVE_UNKNOWN:(UCHAR)kind;
        }
    }
    memcpy(result,&m.Query,sizeof(m.Query));
    return 0;
}

BOOLEAN NTAPI guest_DosPathNameToNtPathName_U(PCWSTR path,PUNICODE_STRING nt,PWSTR *part,PVOID relative)
{
    if(!compat_guest_fs_active())return RtlDosPathNameToNtPathName_U(path,nt,part,relative);
    guest_path p;
    if(nt)*nt=(UNICODE_STRING){0};
    if(part)*part=NULL;
    if(!path_for(path,&p))return FALSE;
    return RtlDosPathNameToNtPathName_U(p.physical,nt,part,relative);
}

ULONG NTAPI guest_GetFullPathName_U(PCWSTR path,ULONG bytes,PWSTR out,PWSTR *part)
{
    if(!compat_guest_fs_active())return RtlGetFullPathName_U(path,bytes,out,part);
    return compat_fs_GetFullPathNameW(path,bytes/sizeof(WCHAR),out,part)*sizeof(WCHAR);
}

DWORD compat_fs_GetCompressedFileSizeW(PCWSTR path,PDWORD high)
{guest_path p;return path_for(path,&p)?GetCompressedFileSizeW(p.physical,high):INVALID_FILE_SIZE;}

DWORD compat_guest_drives_subst(compat_guest_drives *d,unsigned i,PCWSTR path,DWORD flags)
{
    if(!d||i>=26||flags&~(DDD_REMOVE_DEFINITION|DDD_EXACT_MATCH_ON_REMOVE))return ERROR_NOT_SUPPORTED;
    if(flags&DDD_REMOVE_DEFINITION){
        if(!d->alias[i][0])return ERROR_ACCESS_DENIED;
        if((flags&DDD_EXACT_MATCH_ON_REMOVE)&&(!path||_wcsicmp(d->alias[i],path)))return ERROR_FILE_NOT_FOUND;
        d->mask&=~(1u<<i);
        d->alias[i][0]=d->root[i][0]=d->cwd[i][3]=0;
        return 0;
    }
    if((GetLogicalDrives()|d->mask)&(1u<<i))return ERROR_ALREADY_EXISTS;
    guest_path p;
    if(!resolve(d,path,&p))return GetLastError();
    DWORD err=directory(p.physical);
    if(err)return err;
    wcscpy_s(d->alias[i],MAX_PATH,p.dos);
    wcscpy_s(d->root[i],MAX_PATH,p.physical);
    d->mask|=1u<<i;
    return 0;
}

BOOL compat_fs_DefineDosDeviceW(DWORD flags,PCWSTR name,PCWSTR path)
{
    compat_guest_drives *d;
    if(!selected(&d))return FALSE;
    DWORD err=name&&*name&&name[1]==':'&&!name[2]?
        compat_guest_drives_subst(d,letter(*name),path,flags):ERROR_INVALID_NAME;
    if(err)SetLastError(err);
    return !err;
}

DWORD compat_fs_QueryDosDeviceW(PCWSTR name,PWSTR out,DWORD cap)
{
    compat_guest_drives *d;
    if(!selected(&d))return 0;
    if(d&&!name){
        DWORD mask=d->mask&~GetLogicalDrives(),n=QueryDosDeviceW(NULL,out,cap);
        if(!n||!mask)return n;
        while(n&&!out[n-1])--n;
        ++n;
        for(unsigned i=0;i<26;i++)if(mask&(1u<<i)){
            if(n+4>cap){SetLastError(ERROR_INSUFFICIENT_BUFFER);return 0;}
            out[n++]=(WCHAR)('A'+i);out[n++]=':';out[n++]=0;
        }
        out[n]=0;
        return n+1;
    }
    if(d&&name&&letter(*name)<26&&name[1]==':'&&!name[2]){
        unsigned i=letter(*name);
        if(*d->alias[i]){
            if(cap<2||FAILED(StringCchPrintfW(out,cap-1,L"\\??\\%s",d->alias[i]))){SetLastError(ERROR_INSUFFICIENT_BUFFER);return 0;}
            DWORD n=(DWORD)wcslen(out)+1;
            out[n]=0;
            return n+1;
        }
        if(*d->root[i]){
            HANDLE h=CreateFileW(d->root[i],0,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                                 NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL);
            if(h==INVALID_HANDLE_VALUE)return 0;
            DWORD n=GetFinalPathNameByHandleW(h,out,cap,VOLUME_NAME_NT);
            DWORD error=GetLastError();
            CloseHandle(h);
            if(!n||n+2>cap){SetLastError(n?ERROR_INSUFFICIENT_BUFFER:error);return 0;}
            out[n+1]=0;
            return n+2;
        }
    }
    return QueryDosDeviceW(name,out,cap);
}

BOOL guest_path_pair(PCWSTR name,PWSTR dos,PWSTR host)
{
    guest_path path;
    if(!path_for(name,&path))return FALSE;
    if(dos)wcscpy_s(dos,MAX_PATH,path.dos);
    wcscpy_s(host,MAX_PATH,path.physical);
    return TRUE;
}

BOOL guest_directory_pair(BYTE drive,PWSTR dos,PWSTR host)
{
    char key[]="=A:";
    key[1]+=drive;
    char **slot=drive_slot(key);
    WCHAR path[MAX_PATH]={key[1],':',0};
    if(slot&&*slot&&**slot&&!MultiByteToWideChar(CP_ACP,0,*slot,-1,path,MAX_PATH))return FALSE;
    return guest_path_pair(path,dos,host);
}
UINT compat_fs_GetDriveTypeA(PCSTR path)
{
    if(!compat_guest_fs_active())return GetDriveTypeA(path);
    WCHAR name[MAX_PATH];
    if(!path)return compat_fs_GetDriveTypeW(NULL);
    return ansi(path,name)?compat_fs_GetDriveTypeW(name):DRIVE_UNKNOWN;
}

PCSTR guest_executable(PCSTR cmd,PCSTR env,UINT encoding,PWSTR path)
{
    *path=0;
    cmd+=strspn(cmd," \t");
    BOOL quote=*cmd=='"';
    cmd+=quote;
    size_t length=strcspn(cmd,quote?"\"":" \t");
    WCHAR file[MAX_PATH],found[MAX_PATH],search[32768];
    if(!length||(quote&&cmd[length]!='"')){SetLastError(ERROR_INVALID_NAME);return NULL;}
    int n=MultiByteToWideChar(encoding,0,cmd,(int)length,file,MAX_PATH-1);
    if(!n)return NULL;
    file[n]=0;
    DWORD size=compat_fs_SearchPathW(L".",file,L".exe",MAX_PATH,found,NULL);
    if(!size&&!wcspbrk(file,L":\\/")){
        for(;*env;env+=strlen(env)+1){
            if(!_strnicmp(env,"PATH=",5)){
                if(!MultiByteToWideChar(CP_ACP,0,env+5,-1,search,ARRAYSIZE(search)))return NULL;
                size=compat_fs_SearchPathW(search,file,L".exe",MAX_PATH,found,NULL);
                break;
            }
        }
    }
    if(!size||size>=MAX_PATH)return NULL;
    return guest_path_pair(found,NULL,path)?cmd+length+quote:NULL;
}

BOOL guest_host_ansi(PCWSTR path,PSTR out,int capacity)
{
    BOOL lossy=FALSE;
    BOOL utf8=GetACP()==CP_UTF8;
    if(!WideCharToMultiByte(CP_ACP,utf8?WC_ERR_INVALID_CHARS:WC_NO_BEST_FIT_CHARS,
                            path,-1,out,capacity,NULL,utf8?NULL:&lossy))return FALSE;
    if(!lossy)return TRUE;
    *out=0;
    SetLastError(ERROR_NO_UNICODE_TRANSLATION);
    return FALSE;
}

DWORD guest_map_command(PCSTR cmd,PCSTR env,UINT encoding,PSTR out,size_t capacity)
{
    WCHAR path[MAX_PATH];
    char image[MAX_PATH*2];
    *out=0;
    PCSTR args=guest_executable(cmd,env,encoding,path);
    if(!args||!guest_host_ansi(path,image,sizeof(image)))
        return GetLastError();
    if(FAILED(StringCchPrintfA(out,capacity,"\"%s\"%s",image,args))){
        SetLastError(ERROR_FILENAME_EXCED_RANGE);
        return ERROR_FILENAME_EXCED_RANGE;
    }
    return 0;
}
