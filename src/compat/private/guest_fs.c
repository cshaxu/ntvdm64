#include <nt.h>
#include "compat/include/guest_fs.h"
#include "compat/include/guest_device_map.h"
#include "lib-win32/process-image/application_search_interface.h"
#include <pathcch.h>
#include <strsafe.h>

typedef WCHAR pathbuf[MAX_PATH];
typedef struct {pathbuf mount,subst,here;} drive_slot;
struct compat_guest_drives {drive_slot slots[26];unsigned current;DWORD mask;};
typedef struct {pathbuf dos,physical,root;} guest_path;
static SRWLOCK paths=SRWLOCK_INIT;
static compat_guest_drives *bound;
static guest_select_fn choose;
static void *cookie;
static guest_environment_fn environment;
static guest_create_fn open_hook;
static BOOL reject(DWORD error){SetLastError(error);return FALSE;}
static unsigned index_of(WCHAR c){return (unsigned)((c|32)-'a');}
static DWORD check_dir(PCWSTR name)
{
    DWORD bits=GetFileAttributesW(name);
    if(bits==INVALID_FILE_ATTRIBUTES)return GetLastError();
    return (bits&FILE_ATTRIBUTE_DIRECTORY)?ERROR_SUCCESS:ERROR_DIRECTORY;
}
static DWORD load_drives(compat_guest_drives *d,PCWSTR rows)
{
    for(unsigned k=0;k<26;k++)StringCchPrintfW(d->slots[k].here,MAX_PATH,L"%c:\\",'A'+k);
    for(PCWSTR row=rows;*row;row+=wcslen(row)+1){
        unsigned k=index_of(row[0]);
        if(k>=26 || row[1]!='=')return ERROR_INVALID_DATA;
        if(d->mask&(1u<<k))return ERROR_DUP_NAME;
        drive_slot *slot=d->slots+k;
        if(index_of(row[2])>=26 || row[3]!=':' || row[4]!='\\' ||
           FAILED(PathCchCanonicalize(slot->mount,MAX_PATH,row+2)))return ERROR_BAD_PATHNAME;
        DWORD rc=check_dir(slot->mount);
        if(rc)return rc;
        if(!d->mask)d->current=k;
        d->mask|=1u<<k;
    }
    pathbuf cwd;
    DWORD count=GetCurrentDirectoryW(MAX_PATH,cwd);
    if(count && count<MAX_PATH && cwd[1]==':' && index_of(*cwd)<26){
        unsigned k=index_of(*cwd);
        if(!(d->mask&(1u<<k)))wcscpy_s(d->slots[d->current=k].here,MAX_PATH,cwd);
    }
    return 0;
}
DWORD compat_guest_drives_open(PCWSTR ini,compat_guest_drives **result)
{
    if(!result || !ini)return ERROR_INVALID_PARAMETER;
    *result=NULL;
    HANDLE f=CreateFileW(ini,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if(f==INVALID_HANDLE_VALUE){
        DWORD rc=GetLastError();return rc==ERROR_FILE_NOT_FOUND?0:rc;
    }
    DWORD signature=0,n=0,rc=0;
    WCHAR entries[8192];
    if(!ReadFile(f,&signature,4,&n,NULL))rc=GetLastError();
    else if((signature&0xffffff)==0xbfbbef || (signature&0xffff)==0xfffe ||
            (n==4 && (signature==0xfeff || signature==0xfffe0000)))rc=ERROR_NO_UNICODE_TRANSLATION;
    else n=GetPrivateProfileSectionW(L"Drives",entries,ARRAYSIZE(entries),ini);
    CloseHandle(f);
    if(rc || !n)return rc;
    if(n==ARRAYSIZE(entries)-2)return ERROR_BUFFER_OVERFLOW;
    compat_guest_drives *map=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof *map);
    if(!map)return ERROR_NOT_ENOUGH_MEMORY;
    rc=load_drives(map,entries);
    if(rc)compat_guest_drives_close(map);
    else *result=map;
    return rc;
}
DWORD compat_guest_drives_clone_context(const compat_guest_drives *source,compat_guest_drives **dest)
{
    if(!source || !dest)return ERROR_INVALID_PARAMETER;
    *dest=HeapAlloc(GetProcessHeap(),0,sizeof **dest);
    if(!*dest)return ERROR_NOT_ENOUGH_MEMORY;
    AcquireSRWLockShared(&paths);
    memcpy(*dest,source,sizeof **dest);
    ReleaseSRWLockShared(&paths);
    return ERROR_SUCCESS;
}
void compat_guest_drives_close(compat_guest_drives *map){if(map)HeapFree(GetProcessHeap(),0,map);}
DWORD compat_guest_drives_mask(const compat_guest_drives *map){return map?map->mask:0u;}
void compat_guest_fs_bind(compat_guest_drives *map){bound=map;}
void compat_guest_fs_select_provider(guest_select_fn fn,void *arg){cookie=arg;choose=fn;}
void compat_guest_fs_drive_provider(guest_environment_fn fn){environment=fn;}
void compat_guest_fs_open_provider(guest_create_fn fn){open_hook=fn;}
BOOL compat_guest_fs_active(void){return choose || bound;}
static BOOL selected(compat_guest_drives **map)
{
    *map=bound;
    if(!choose)return TRUE;
    DWORD rc=choose(cookie,map);
    if(rc)return reject(rc);
    return *map!=NULL || reject(ERROR_INVALID_STATE);
}
BOOL compat_guest_fs_raw_disk_allowed(unsigned k)
{
    compat_guest_drives *map;
    if(k>=26)return reject(ERROR_INVALID_DRIVE);
    return selected(&map) && (!(compat_guest_drives_mask(map)&(1u<<k)) || reject(ERROR_NOT_SUPPORTED));
}
static char **env_slot(PCSTR key)
{
    if(!environment || !key || *key!='=' || index_of(key[1])>=26 || key[2]!=':' ||
       (key[3] && strcmp(key+3,"\\")))return NULL;
    compat_drive_environment *vars=environment();
    return vars?vars->value+index_of(key[1]):NULL;
}
DWORD WINAPI guest_temp_env(PCSTR key,PSTR buf,DWORD cap)
{
    if(compat_guest_fs_active() && !_stricmp(key,"SystemRoot")){
        compat_guest_drives *map;
        char sys[4];
        if(!selected(&map))return 0;
        if(GetEnvironmentVariableA("SystemDrive",sys,4)==2 && sys[1]==':' && index_of(*sys)<26 &&
           (map->mask&(1u<<index_of(*sys)))){
            if(cap<4)return 4;
            sys[2]='\\';sys[3]=0;memcpy(buf,sys,4);return 3;
        }
    }
    return GetEnvironmentVariableA(key,buf,cap);
}
DWORD WINAPI guest_env_get(PCSTR key,PSTR buf,DWORD cap)
{
    char **slot=env_slot(key);
    if(!slot || !*slot)return GetEnvironmentVariableA(key,buf,cap);
    if(!**slot)return reject(ERROR_ENVVAR_NOT_FOUND);
    DWORD bytes=(DWORD)strlen(*slot)+1;
    if(bytes>cap)return bytes;
    memcpy(buf,*slot,bytes);return bytes-1;
}
BOOL WINAPI guest_env_set(PCSTR key,PCSTR value)
{
    char **slot=env_slot(key);
    if(!slot)return SetEnvironmentVariableA(key,value);
    size_t bytes=value?strlen(value)+1:1;
    char *replacement=HeapAlloc(GetProcessHeap(),0,bytes);
    if(!replacement)return reject(ERROR_NOT_ENOUGH_MEMORY);
    memcpy(replacement,value?value:"",bytes);
    if(*slot)HeapFree(GetProcessHeap(),0,*slot);
    *slot=replacement;return TRUE;
}

static BOOL resolve(compat_guest_drives *map,PCWSTR input,guest_path *out)
{
    *out->root=0;
    if(!input || !*input)return reject(ERROR_INVALID_NAME);
    if(!map){
        DWORD size=GetFullPathNameW(input,MAX_PATH,out->dos,NULL);
        if(!size)return FALSE;
        if(size>=MAX_PATH)return reject(ERROR_FILENAME_EXCED_RANGE);
    }else{
        unsigned k=map->current;
        if(input[1]==':'){k=index_of(*input);input+=2;}
        if(wcsspn(input,L"/\\")>=2)return reject(ERROR_NOT_SUPPORTED);
        if(k>=26 || wcschr(input,':'))return reject(ERROR_BAD_PATHNAME);
        drive_slot *s=&map->slots[k];
        if(FAILED(PathCchCombine(out->dos,MAX_PATH,s->here,*input?input:L".")) ||
           index_of(*out->dos)!=k || wcsncmp(out->dos+1,L":\\",2))return reject(ERROR_BAD_PATHNAME);
        wcscpy_s(out->root,MAX_PATH,s->mount);
        DWORD seen=0;
        while(*s->subst){
            if(seen&(1u<<k))return reject(ERROR_PATH_NOT_FOUND);
            seen|=1u<<k;k=index_of(*s->subst);
            if(!((map->mask|GetLogicalDrives())&(1u<<k)))return reject(ERROR_PATH_NOT_FOUND);
            s=&map->slots[k];
        }
    }
    if(!*out->root)return !wcscpy_s(out->physical,MAX_PATH,out->dos);
    PWSTR host=out->physical;
    if(FAILED(PathCchCombine(host,MAX_PATH,out->root,out->dos+3)))return reject(ERROR_FILENAME_EXCED_RANGE);
    size_t n=wcslen(out->root);
    if(_wcsnicmp(host,out->root,n) || (host[n] && host[n]!='\\' && host[n-1]!='\\'))return reject(ERROR_ACCESS_DENIED);
    /* No component below a private root may redirect traversal. */
    while(host[n]){
        n+=wcsspn(host+n,L"\\");
        n+=wcscspn(host+n,L"\\");
        WCHAR delimiter=host[n];host[n]=0;
        DWORD bits=GetFileAttributesW(host);
        host[n]=delimiter;
        if(bits!=INVALID_FILE_ATTRIBUTES && (bits&FILE_ATTRIBUTE_REPARSE_POINT))return reject(ERROR_ACCESS_DENIED);
    }
    return TRUE;
}
static BOOL resolve_pair(compat_guest_drives *map,PCWSTR from,guest_path *src,PCWSTR to,guest_path *dst)
{
    AcquireSRWLockShared(&paths);
    BOOL valid=resolve(map,from,src);
    if(valid && dst)valid=resolve(map,to,dst);
    ReleaseSRWLockShared(&paths);
    return valid;
}
static BOOL lookup_path(PCWSTR text,guest_path *result)
{
    compat_guest_drives *map;
    return selected(&map) && resolve_pair(map,text,result,NULL,NULL);
}
BOOL guest_path_pair(PCWSTR text,PWSTR logical,PWSTR physical)
{
    guest_path pair;
    if(!lookup_path(text,&pair))return FALSE;
    if(logical)wcscpy_s(logical,MAX_PATH,pair.dos);
    return !wcscpy_s(physical,MAX_PATH,pair.physical);
}
BOOL guest_directory_pair(BYTE k,PWSTR logical,PWSTR physical)
{
    char key[]={'=',(char)('A'+k),':',0};
    char **entry=env_slot(key);
    pathbuf dir={(WCHAR)('A'+k),':',0};
    if(entry && *entry && **entry && !MultiByteToWideChar(CP_ACP,0,*entry,-1,dir,MAX_PATH))return FALSE;
    return guest_path_pair(dir,logical,physical);
}
static DWORD emit(PCWSTR s,PWSTR dest,DWORD cap,PWSTR *part)
{
    DWORD count=(DWORD)wcslen(s)+1;
    if(part)*part=NULL;
    if(cap<count)return count;
    if(!dest)return reject(ERROR_INVALID_PARAMETER);
    memmove(dest,s,count*sizeof *s);
    PWSTR slash=wcsrchr(dest,L'\\');
    if(part && slash && slash[1])*part=slash+1;
    return count-1;
}
DWORD compat_fs_GetFullPathNameW(PCWSTR text,DWORD cap,PWSTR out,PWSTR *part)
{
    guest_path pair;
    return lookup_path(text,&pair)?emit(pair.dos,out,cap,part):0;
}
DWORD compat_fs_GetCurrentDirectoryW(DWORD cap,PWSTR out)
{
    compat_guest_drives *d;
    if(!selected(&d))return 0;
    if(!d)return GetCurrentDirectoryW(cap,out);
    AcquireSRWLockShared(&paths);
    DWORD size=emit(d->slots[d->current].here,out,cap,NULL);
    ReleaseSRWLockShared(&paths);
    return size;
}
static BOOL set_directory(compat_guest_drives *map,PCWSTR text)
{
    if(!map)return SetCurrentDirectoryW(text);
    guest_path path;
    AcquireSRWLockExclusive(&paths);
    BOOL ok=resolve(map,text,&path);
    if(ok){
        DWORD rc=check_dir(path.physical);
        if(rc)ok=reject(rc);
        else wcscpy_s(map->slots[map->current=index_of(*path.dos)].here,MAX_PATH,path.dos);
    }
    ReleaseSRWLockExclusive(&paths);
    return ok;
}
BOOL compat_fs_SetCurrentDirectoryW(PCWSTR dir)
{
    compat_guest_drives *owner;
    return selected(&owner) && set_directory(owner,dir);
}
BOOLEAN NTAPI guest_DosPathNameToNtPathName_U(PCWSTR name,PUNICODE_STRING nt,PWSTR *part,PVOID relative)
{
    guest_path path;
    if(compat_guest_fs_active()){
        if(nt)ZeroMemory(nt,sizeof *nt);
        if(part)*part=NULL;
        if(!lookup_path(name,&path))return FALSE;
        name=path.physical;
    }
    return RtlDosPathNameToNtPathName_U(name,nt,part,relative);
}
ULONG NTAPI guest_GetFullPathName_U(PCWSTR s,ULONG bytes,PWSTR result,PWSTR *leaf)
{
    if(compat_guest_fs_active())return 2u*compat_fs_GetFullPathNameW(s,bytes/2,result,leaf);
    return RtlGetFullPathName_U(s,bytes,result,leaf);
}
static UINT codepage(void){return AreFileApisANSI()?CP_ACP:CP_OEMCP;}
static BOOL widen(PCSTR src,PWSTR dst){return MultiByteToWideChar(codepage(),0,src,-1,dst,MAX_PATH)>0;}
static HANDLE open_path(PCWSTR name,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES sa,DWORD mode,DWORD flags,HANDLE tmpl,BOOL oem)
{
    guest_path path;
    if(name && compat_guest_fs_active() && _wcsicmp(name,L"CONIN$") && _wcsicmp(name,L"CONOUT$") && _wcsicmp(name,L"CON")){
        if(!lookup_path(name,&path))return INVALID_HANDLE_VALUE;
        name=path.physical;
    }
    guest_create_fn fn=open_hook?open_hook:CreateFileW;
    if(oem && access==GENERIC_READ){
        HANDLE file=fn(name,GENERIC_READ|FILE_WRITE_ATTRIBUTES,share,sa,mode,flags,tmpl);
        if(file!=INVALID_HANDLE_VALUE)return file;
    }
    return fn(name,access,share,sa,mode,flags,tmpl);
}
HANDLE WINAPI guest_open_w(PCWSTR s,DWORD a,DWORD share,LPSECURITY_ATTRIBUTES sa,DWORD mode,DWORD flags,HANDLE tmpl)
{return open_path(s,a,share,sa,mode,flags,tmpl,FALSE);}
HANDLE compat_guest_file_create_oem(PCSTR s,DWORD a,DWORD share,LPSECURITY_ATTRIBUTES sa,DWORD mode,DWORD flags,HANDLE tmpl)
{
    pathbuf name;
    if(!MultiByteToWideChar(CP_OEMCP,MB_ERR_INVALID_CHARS,s,-1,name,MAX_PATH))return INVALID_HANDLE_VALUE;
    return open_path(name,a,share,sa,mode,flags,tmpl,TRUE);
}
HANDLE compat_fs_CreateFileA(PCSTR s,DWORD a,DWORD share,LPSECURITY_ATTRIBUTES sa,DWORD mode,DWORD flags,HANDLE tmpl)
{
    pathbuf w;
    return widen(s,w)?guest_open_w(w,a,share,sa,mode,flags,tmpl):INVALID_HANDLE_VALUE;
}
BOOL compat_fs_MoveFileExW(PCWSTR from,PCWSTR to,DWORD options)
{
    compat_guest_drives *d;
    guest_path src,dst;
    if(options&MOVEFILE_DELAY_UNTIL_REBOOT)return reject(ERROR_NOT_SUPPORTED);
    if(!selected(&d) || !resolve_pair(d,from,&src,to,&dst))return FALSE;
    if(index_of(*src.dos)!=index_of(*dst.dos))return reject(ERROR_NOT_SAME_DEVICE);
    return MoveFileExW(src.physical,dst.physical,options);
}
BOOL compat_fs_DeleteFileW(PCWSTR s){guest_path p;return lookup_path(s,&p) && DeleteFileW(p.physical);}
BOOL compat_fs_RemoveDirectoryW(PCWSTR s){guest_path p;return lookup_path(s,&p) && RemoveDirectoryW(p.physical);}
BOOL compat_fs_SetFileAttributesW(PCWSTR s,DWORD a){guest_path p;return lookup_path(s,&p) && SetFileAttributesW(p.physical,a);}
BOOL compat_fs_GetBinaryTypeW(PCWSTR s,PDWORD t){guest_path p;return lookup_path(s,&p) && GetBinaryTypeW(p.physical,t);}
BOOL compat_fs_CreateDirectoryW(PCWSTR s,LPSECURITY_ATTRIBUTES sa)
{guest_path p;return lookup_path(s,&p) && CreateDirectoryW(p.physical,sa);}
DWORD compat_fs_GetFileAttributesW(PCWSTR s)
{guest_path p;return lookup_path(s,&p)?GetFileAttributesW(p.physical):INVALID_FILE_ATTRIBUTES;}
DWORD compat_fs_GetCompressedFileSizeW(PCWSTR s,PDWORD hi)
{guest_path p;return lookup_path(s,&p)?GetCompressedFileSizeW(p.physical,hi):INVALID_FILE_SIZE;}
HANDLE compat_fs_FindFirstFileW(PCWSTR s,LPWIN32_FIND_DATAW data)
{guest_path p;return lookup_path(s,&p)?FindFirstFileW(p.physical,data):INVALID_HANDLE_VALUE;}
BOOL compat_fs_DeleteFileA(PCSTR s){pathbuf w;return widen(s,w) && compat_fs_DeleteFileW(w);}
BOOL compat_fs_SetCurrentDirectoryA(PCSTR s){pathbuf w;return widen(s,w) && compat_fs_SetCurrentDirectoryW(w);}
BOOL compat_fs_GetBinaryTypeA(PCSTR s,PDWORD t){pathbuf w;return widen(s,w) && compat_fs_GetBinaryTypeW(w,t);}
BOOL compat_fs_CreateDirectoryA(PCSTR s,LPSECURITY_ATTRIBUTES sa){pathbuf w;return widen(s,w) && compat_fs_CreateDirectoryW(w,sa);}
DWORD compat_fs_GetFileAttributesA(PCSTR s){pathbuf w;return widen(s,w)?compat_fs_GetFileAttributesW(w):INVALID_FILE_ATTRIBUTES;}

DWORD compat_fs_GetShortPathNameW(PCWSTR s,PWSTR out,DWORD cap)
{
    guest_path path;
    if(!lookup_path(s,&path))return 0;
    if(!*path.root)return GetShortPathNameW(path.physical,out,cap);
    pathbuf prefix,name;
    DWORD a=GetShortPathNameW(path.root,prefix,MAX_PATH),b=GetShortPathNameW(path.physical,name,MAX_PATH);
    if(!a || a>b || b>=MAX_PATH || _wcsnicmp(prefix,name,a))return 0;
    path.dos[3]=0;
    if(FAILED(PathCchAppend(path.dos,MAX_PATH,name+a)))return 0;
    return emit(path.dos,out,cap,NULL);
}
DWORD compat_fs_GetShortPathNameA(PCSTR s,PSTR out,DWORD cap)
{
    pathbuf src,dst;
    DWORD chars=widen(s,src)?compat_fs_GetShortPathNameW(src,dst,MAX_PATH):0;
    if(!chars || chars>=MAX_PATH)return 0;
    DWORD size=WideCharToMultiByte(codepage(),0,dst,-1,NULL,0,NULL,NULL);
    if(size>cap || !size)return size;
    return WideCharToMultiByte(codepage(),0,dst,-1,out,size,NULL,NULL)?size-1:0;
}
UINT compat_fs_GetTempFileNameW(PCWSTR dir,PCWSTR prefix,UINT id,PWSTR out)
{
    guest_path p;
    pathbuf file;
    if(!lookup_path(dir,&p))return 0;
    UINT code=GetTempFileNameW(p.physical,prefix,id,file);
    if(!code)return 0;
    PCWSTR slash=wcsrchr(file,L'\\');
    if(!slash || FAILED(PathCchAppend(p.dos,MAX_PATH,slash+1))){
        if(!id)DeleteFileW(file);
        return reject(ERROR_FILENAME_EXCED_RANGE);
    }
    wcscpy_s(out,MAX_PATH,p.dos);return code;
}
UINT compat_fs_GetTempFileNameA(PCSTR dir,PCSTR prefix,UINT id,PSTR out)
{
    pathbuf base,stem,file;
    if(!widen(dir,base) || !widen(prefix,stem))return 0;
    UINT code=compat_fs_GetTempFileNameW(base,stem,id,file);
    if(code && !WideCharToMultiByte(codepage(),0,file,-1,out,MAX_PATH,NULL,NULL))return 0;
    return code;
}
static BOOL volume_root(PCWSTR dir,PWSTR root)
{
    guest_path path;
    if(!lookup_path(dir?dir:L".",&path))return FALSE;
    DWORD rc=*path.root?check_dir(path.root):0;
    return rc?reject(rc):GetVolumePathNameW(path.physical,root,MAX_PATH);
}
BOOL compat_fs_GetDiskFreeSpaceW(PCWSTR dir,PDWORD sectors,PDWORD bytes,PDWORD unused,PDWORD count)
{
    pathbuf root;
    return volume_root(dir,root) && GetDiskFreeSpaceW(root,sectors,bytes,unused,count);
}
BOOL compat_fs_GetVolumeInformationW(PCWSTR dir,PWSTR vol,DWORD cap,PDWORD id,PDWORD maxLen,PDWORD flags,PWSTR fs,DWORD len)
{
    pathbuf root;
    DWORD saved=GetLastError();
    BOOL ok=volume_root(dir,root) && GetVolumeInformationW(root,vol,cap,id,maxLen,flags,fs,len);
    if(ok)SetLastError(saved);
    return ok;
}
UINT compat_guest_drive_type(compat_guest_drives *d,PCWSTR s)
{
    guest_path path;
    pathbuf root;
    if(!resolve_pair(d,s,&path,NULL,NULL) || check_dir(path.physical))return DRIVE_NO_ROOT_DIR;
    return GetVolumePathNameW(path.physical,root,MAX_PATH)?GetDriveTypeW(root):DRIVE_UNKNOWN;
}
UINT compat_fs_GetDriveTypeW(PCWSTR s)
{
    compat_guest_drives *d;
    if(!selected(&d))return DRIVE_UNKNOWN;
    if(!d)return GetDriveTypeW(s);
    return compat_guest_drive_type(d,s?s:L".");
}
UINT compat_fs_GetDriveTypeA(PCSTR s)
{
    pathbuf w;
    if(!compat_guest_fs_active())return GetDriveTypeA(s);
    if(s && !widen(s,w))return DRIVE_UNKNOWN;
    return compat_fs_GetDriveTypeW(s?w:NULL);
}
LONG NTAPI compat_guest_query_process_information(HANDLE h,ULONG cls,PVOID buf,ULONG len,PULONG used)
{
    if(h!=GetCurrentProcess() || cls!=ProcessDeviceMap)return NtQueryInformationProcess(h,(PROCESSINFOCLASS)cls,buf,len,used);
    PROCESS_DEVICEMAP_INFORMATION info;
    if(used)*used=sizeof info.Query;
    if(len!=sizeof info.Query)return STATUS_INFO_LENGTH_MISMATCH;
    if(!buf)return STATUS_INVALID_PARAMETER;
    compat_guest_drives *d;
    if(!selected(&d))return STATUS_ACCESS_DENIED;
    NTSTATUS status=NtQueryInformationProcess(h,ProcessDeviceMap,&info.Query,len,used);
    if(!NT_SUCCESS(status))return status;
    DWORD mask=compat_guest_drives_mask(d);
    info.Query.DriveMap|=mask;
    for(unsigned k=0;k<26;k++)if(mask&(1u<<k)){
        WCHAR dir[]={(WCHAR)('A'+k),':','\\',0};
        UINT type=compat_guest_drive_type(d,dir);
        info.Query.DriveType[k]=(UCHAR)(type==DRIVE_NO_ROOT_DIR?DRIVE_UNKNOWN:type);
    }
    memcpy(buf,&info.Query,len);return STATUS_SUCCESS;
}
static DWORD change_drive(compat_guest_drives *map,unsigned k,PCWSTR name,DWORD flags)
{
    drive_slot *s=map->slots+k;
    if(flags&DDD_REMOVE_DEFINITION){
        if(!*s->subst)return ERROR_ACCESS_DENIED;
        if((flags&DDD_EXACT_MATCH_ON_REMOVE) && (!name || _wcsicmp(name,s->subst)))return ERROR_FILE_NOT_FOUND;
        map->mask&=~(1u<<k);
        s->here[3]=*s->mount=*s->subst=0;
        return ERROR_SUCCESS;
    }
    if((map->mask|GetLogicalDrives())&(1u<<k))return ERROR_ALREADY_EXISTS;
    guest_path pair;
    if(!resolve(map,name,&pair))return GetLastError();
    DWORD rc=check_dir(pair.physical);
    if(!rc){
        wcscpy_s(s->mount,MAX_PATH,pair.physical);
        wcscpy_s(s->subst,MAX_PATH,pair.dos);
        map->mask|=1u<<k;
    }
    return rc;
}
DWORD compat_guest_drives_subst(compat_guest_drives *map,unsigned k,PCWSTR name,DWORD flags)
{
    if(!map || k>=26 || (flags&~(DDD_EXACT_MATCH_ON_REMOVE|DDD_REMOVE_DEFINITION)))return ERROR_NOT_SUPPORTED;
    AcquireSRWLockExclusive(&paths);
    DWORD rc=change_drive(map,k,name,flags);
    ReleaseSRWLockExclusive(&paths);
    return rc;
}
BOOL compat_fs_DefineDosDeviceW(DWORD flags,PCWSTR dev,PCWSTR name)
{
    compat_guest_drives *map;
    if(!selected(&map))return FALSE;
    if(!dev || !*dev || wcscmp(dev+1,L":"))return reject(ERROR_INVALID_NAME);
    DWORD rc=compat_guest_drives_subst(map,index_of(*dev),name,flags);
    return !rc || reject(rc);
}
DWORD compat_fs_QueryDosDeviceW(PCWSTR dev,PWSTR out,DWORD cap)
{
    compat_guest_drives *map;
    if(!selected(&map))return 0;
    DWORD mask=compat_guest_drives_mask(map);
    if(!dev){
        DWORD len=QueryDosDeviceW(NULL,out,cap);
        mask&=~GetLogicalDrives();
        if(!len || !mask)return len;
        while(len && !out[len-1])--len;
        len+=2; /* Retain the last device terminator and the list terminator. */
        for(unsigned i=0;i<26;i++)if(mask&(1u<<i)){
            if(len+3>cap)return reject(ERROR_INSUFFICIENT_BUFFER);
            out[len-1]=(WCHAR)('A'+i);out[len]=':';out[len+1]=out[len+2]=0;len+=3;
        }
        return len;
    }
    unsigned k=index_of(*dev);
    if(k>=26 || !(mask&(1u<<k)) || wcscmp(dev+1,L":"))return QueryDosDeviceW(dev,out,cap);
    drive_slot *s=map->slots+k;
    DWORD len;
    if(*s->subst){
        if(cap<2 || FAILED(StringCchPrintfW(out,cap-1,L"\\??\\%ls",s->subst)))return reject(ERROR_INSUFFICIENT_BUFFER);
        len=(DWORD)wcslen(out);
    }else{
        HANDLE h=CreateFileW(s->mount,0,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL);
        if(h==INVALID_HANDLE_VALUE)return 0;
        len=GetFinalPathNameByHandleW(h,out,cap,VOLUME_NAME_NT);
        DWORD error=GetLastError();
        CloseHandle(h);
        if(!len)return reject(error);
        if(len+2>cap)return reject(ERROR_INSUFFICIENT_BUFFER);
    }
    out[len+1]=0;return len+2;
}

static DWORD search_list(PCWSTR dirs,PCWSTR file,PCWSTR const *suffixes,DWORD cap,PWSTR dst,PWSTR *part,BOOL host)
{
    if(!dirs)return reject(ERROR_INVALID_PARAMETER);
    if(!file || !*file)return 0;
    if(file[1]==':' || *file=='/' || *file=='\\')dirs=L".";
    while(*dirs){
        size_t n=wcscspn(dirs,L";");
        PCWSTR start=dirs;
        dirs+=n;
        if(*dirs)dirs++;
        if(n>=2 && *start=='"' && start[n-1]=='"'){start++;n-=2;}
        pathbuf base,name;
        if(FAILED(StringCchCopyNW(base,MAX_PATH,start,n)))return reject(ERROR_FILENAME_EXCED_RANGE);
        /* Resolve leading .. only once the guest drive's current directory is known. */
        HRESULT hr=!n || (n==1 && *base=='.') ? StringCchCopyW(name,MAX_PATH,file) :
            n==2 && base[1]==':' ? StringCchPrintfW(name,MAX_PATH,L"%ls%ls",base,file) :
            PathCchCombine(name,MAX_PATH,base,file);
        if(FAILED(hr))return reject(ERROR_FILENAME_EXCED_RANGE);
        size_t at=wcslen(name);
        for(PCWSTR const *ext=suffixes;*ext;ext++){
            if(FAILED(StringCchCopyW(name+at,MAX_PATH-at,*ext)))return reject(ERROR_FILENAME_EXCED_RANGE);
            guest_path path;
            if(!lookup_path(name,&path))return 0;
            DWORD attr=GetFileAttributesW(path.physical);
            if(attr==INVALID_FILE_ATTRIBUTES){
                DWORD error=GetLastError();
                if(host && error!=ERROR_FILE_NOT_FOUND && error!=ERROR_PATH_NOT_FOUND)return 0;
            }else if(!host || !(attr&FILE_ATTRIBUTE_DIRECTORY))
                return emit(host?path.physical:path.dos,dst,cap,part);
        }
    }
    return reject(ERROR_FILE_NOT_FOUND);
}
DWORD compat_fs_SearchPathW(PCWSTR dirs,PCWSTR name,PCWSTR ext,DWORD cap,PWSTR out,PWSTR *part)
{
    if(!compat_guest_fs_active())return SearchPathW(dirs,name,ext,cap,out,part);
    BOOL implicit=!dirs;
    PCWSTR suffix[]={ext && name && !lib_win32_process_image_has_extension(name)?ext:L"",NULL};
    DWORD n=search_list(implicit?L".":dirs,name,suffix,cap,out,part,FALSE);
    if(!implicit || n || GetLastError()!=ERROR_FILE_NOT_FOUND)return n;
    DWORD size=GetEnvironmentVariableW(L"PATH",NULL,0);
    if(!size)return 0;
    PWSTR path=HeapAlloc(GetProcessHeap(),0,size*sizeof *path);
    if(!path)return reject(ERROR_NOT_ENOUGH_MEMORY);
    DWORD count=GetEnvironmentVariableW(L"PATH",path,size);
    if(count && count<size)n=search_list(path,name,suffix,cap,out,part,FALSE);
    HeapFree(GetProcessHeap(),0,path);
    return n;
}
PCSTR guest_executable(PCSTR line,PCSTR env,UINT cp,PWSTR image)
{
    *image=0;
    PCSTR end=line+strspn(line," \t");
    char token[4*MAX_PATH];
    BOOL quoted=FALSE;
    int bytes=0;
    for(;*end && (quoted || (*end!=' ' && *end!='\t'));end++){
        if(*end=='"')quoted=!quoted;
        else if(bytes==(int)sizeof token){SetLastError(ERROR_FILENAME_EXCED_RANGE);return NULL;}
        else token[bytes++]=*end;
    }
    if(quoted || !bytes){SetLastError(ERROR_INVALID_NAME);return NULL;}
    pathbuf exe;
    int length=MultiByteToWideChar(cp,0,token,bytes,exe,MAX_PATH-1);
    if(!length)return NULL;
    exe[length]=0;
    static PCWSTR const literal[]={L"",NULL};
    PCWSTR const *suffixes=lib_win32_process_image_has_extension(exe)?literal:guest_image_suffixes;
    DWORD n=search_list(L".",exe,suffixes,MAX_PATH,image,NULL,TRUE);
    if(!n && GetLastError()==ERROR_FILE_NOT_FOUND && !wcspbrk(exe,L"\\/:")){
        while(*env && _strnicmp(env,"PATH=",5))env+=strlen(env)+1;
        if(*env){
            /* The VM command can be ANSI, but its environment is still DOS OEM. */
            WCHAR dirs[32768];
            if(!MultiByteToWideChar(CP_OEMCP,0,env+5,-1,dirs,ARRAYSIZE(dirs)))return NULL;
            n=search_list(dirs,exe,suffixes,MAX_PATH,image,NULL,TRUE);
        }
    }
    if(!n && GetLastError()==ERROR_FILE_NOT_FOUND && suffixes!=literal)
        n=search_list(L".",exe,literal,MAX_PATH,image,NULL,TRUE);
    return n && n<MAX_PATH?end:NULL;
}
BOOL guest_host_ansi(PCWSTR wide,PSTR narrow,int cap)
{
    BOOL replaced=FALSE,utf=GetACP()==CP_UTF8;
    DWORD mode=utf?WC_ERR_INVALID_CHARS:WC_NO_BEST_FIT_CHARS;
    int n=WideCharToMultiByte(CP_ACP,mode,wide,-1,narrow,cap,NULL,utf?NULL:&replaced);
    if(!replaced)return n!=0;
    *narrow=0;return reject(ERROR_NO_UNICODE_TRANSLATION);
}
DWORD guest_map_command(PCSTR line,PCSTR env,UINT cp,PSTR result,size_t cap)
{
    *result=0;
    pathbuf host;
    char name[2*MAX_PATH];
    PCSTR tail=guest_executable(line,env,cp,host);
    if(!tail || !guest_host_ansi(host,name,sizeof name))return GetLastError();
    if(FAILED(StringCchPrintfA(result,cap,"\"%s\"%s",name,tail))){
        SetLastError(ERROR_FILENAME_EXCED_RANGE);return ERROR_FILENAME_EXCED_RANGE;
    }
    return ERROR_SUCCESS;
}
