#include "../xp-abi/nt.h"
#include "compat/include/guest_fs.h"
#include "compat/guest-fs/guest_device_map_interface.h"
#include "lib-win32/process-image/application_search_interface.h"
#include <pathcch.h>
#include <strsafe.h>

typedef WCHAR compat_guest_fs_pathbuf[MAX_PATH];
typedef struct {compat_guest_fs_pathbuf mount,subst,here;} compat_guest_fs_drive_slot;
struct compat_guest_fs_drives {compat_guest_fs_drive_slot slots[26];unsigned current;DWORD mask;};
typedef struct {compat_guest_fs_pathbuf dos,physical,root;} compat_guest_fs_path;
static SRWLOCK compat_guest_fs_paths=SRWLOCK_INIT;
static compat_guest_fs_drives *compat_guest_fs_bound;
static compat_guest_fs_select_fn compat_guest_fs_choose;
static void *compat_guest_fs_cookie;
static compat_guest_fs_environment_fn compat_guest_fs_environment;
static compat_guest_fs_create_fn compat_guest_fs_open_hook;
static BOOL compat_guest_fs_reject(DWORD error){SetLastError(error);return FALSE;}
static unsigned compat_guest_fs_index_of(WCHAR c){return (unsigned)((c|32)-'a');}
static DWORD compat_guest_fs_check_dir(PCWSTR name)
{
    DWORD bits=GetFileAttributesW(name);
    if(bits==INVALID_FILE_ATTRIBUTES)return GetLastError();
    return (bits&FILE_ATTRIBUTE_DIRECTORY)?ERROR_SUCCESS:ERROR_DIRECTORY;
}
static DWORD compat_guest_fs_load_drives(compat_guest_fs_drives *d,PCWSTR rows)
{
    for(unsigned k=0;k<26;k++)StringCchPrintfW(d->slots[k].here,MAX_PATH,L"%c:\\",'A'+k);
    for(PCWSTR row=rows;*row;row+=wcslen(row)+1){
        unsigned k=compat_guest_fs_index_of(row[0]);
        if(k>=26 || row[1]!='=')return ERROR_INVALID_DATA;
        if(d->mask&(1u<<k))return ERROR_DUP_NAME;
        compat_guest_fs_drive_slot *slot=d->slots+k;
        if(compat_guest_fs_index_of(row[2])>=26 || row[3]!=':' || row[4]!='\\' ||
           FAILED(PathCchCanonicalize(slot->mount,MAX_PATH,row+2)))return ERROR_BAD_PATHNAME;
        DWORD rc=compat_guest_fs_check_dir(slot->mount);
        if(rc)return rc;
        if(!d->mask)d->current=k;
        d->mask|=1u<<k;
    }
    compat_guest_fs_pathbuf cwd;
    DWORD count=GetCurrentDirectoryW(MAX_PATH,cwd);
    if(count && count<MAX_PATH && cwd[1]==':' && compat_guest_fs_index_of(*cwd)<26){
        unsigned k=compat_guest_fs_index_of(*cwd);
        if(!(d->mask&(1u<<k)))wcscpy_s(d->slots[d->current=k].here,MAX_PATH,cwd);
    }
    return 0;
}
DWORD compat_guest_fs_drives_open(PCWSTR ini,compat_guest_fs_drives **result)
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
    compat_guest_fs_drives *map=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof *map);
    if(!map)return ERROR_NOT_ENOUGH_MEMORY;
    rc=compat_guest_fs_load_drives(map,entries);
    if(rc)compat_guest_fs_drives_close(map);
    else *result=map;
    return rc;
}
DWORD compat_guest_fs_drives_clone_context(const compat_guest_fs_drives *source,compat_guest_fs_drives **dest)
{
    if(!source || !dest)return ERROR_INVALID_PARAMETER;
    *dest=HeapAlloc(GetProcessHeap(),0,sizeof **dest);
    if(!*dest)return ERROR_NOT_ENOUGH_MEMORY;
    AcquireSRWLockShared(&compat_guest_fs_paths);
    memcpy(*dest,source,sizeof **dest);
    ReleaseSRWLockShared(&compat_guest_fs_paths);
    return ERROR_SUCCESS;
}
void compat_guest_fs_drives_close(compat_guest_fs_drives *map){if(map)HeapFree(GetProcessHeap(),0,map);}
DWORD compat_guest_fs_drives_mask(const compat_guest_fs_drives *map){return map?map->mask:0u;}
void compat_guest_fs_bind(compat_guest_fs_drives *map){compat_guest_fs_bound=map;}
void compat_guest_fs_select_provider(compat_guest_fs_select_fn fn,void *arg){compat_guest_fs_cookie=arg;compat_guest_fs_choose=fn;}
void compat_guest_fs_drive_provider(compat_guest_fs_environment_fn fn){compat_guest_fs_environment=fn;}
void compat_guest_fs_open_provider(compat_guest_fs_create_fn fn){compat_guest_fs_open_hook=fn;}
BOOL compat_guest_fs_active(void){return compat_guest_fs_choose || compat_guest_fs_bound;}
static BOOL compat_guest_fs_selected(compat_guest_fs_drives **map)
{
    *map=compat_guest_fs_bound;
    if(!compat_guest_fs_choose)return TRUE;
    DWORD rc=compat_guest_fs_choose(compat_guest_fs_cookie,map);
    if(rc)return compat_guest_fs_reject(rc);
    return *map!=NULL || compat_guest_fs_reject(ERROR_INVALID_STATE);
}
BOOL compat_guest_fs_raw_disk_allowed(unsigned k)
{
    compat_guest_fs_drives *map;
    if(k>=26)return compat_guest_fs_reject(ERROR_INVALID_DRIVE);
    return compat_guest_fs_selected(&map) && (!(compat_guest_fs_drives_mask(map)&(1u<<k)) || compat_guest_fs_reject(ERROR_NOT_SUPPORTED));
}
static char **compat_guest_fs_env_slot(PCSTR key)
{
    if(!compat_guest_fs_environment || !key || *key!='=' || compat_guest_fs_index_of(key[1])>=26 || key[2]!=':' ||
       (key[3] && strcmp(key+3,"\\")))return NULL;
    compat_guest_fs_drive_environment *vars=compat_guest_fs_environment();
    return vars?vars->value+compat_guest_fs_index_of(key[1]):NULL;
}
DWORD WINAPI compat_guest_fs_temp_env(PCSTR key,PSTR buf,DWORD cap)
{
    if(compat_guest_fs_active() && !_stricmp(key,"SystemRoot")){
        compat_guest_fs_drives *map;
        char sys[4];
        if(!compat_guest_fs_selected(&map))return 0;
        if(GetEnvironmentVariableA("SystemDrive",sys,4)==2 && sys[1]==':' && compat_guest_fs_index_of(*sys)<26 &&
           (map->mask&(1u<<compat_guest_fs_index_of(*sys)))){
            if(cap<4)return 4;
            sys[2]='\\';sys[3]=0;memcpy(buf,sys,4);return 3;
        }
    }
    return GetEnvironmentVariableA(key,buf,cap);
}
DWORD WINAPI compat_guest_fs_env_get(PCSTR key,PSTR buf,DWORD cap)
{
    char **slot=compat_guest_fs_env_slot(key);
    if(!slot || !*slot)return GetEnvironmentVariableA(key,buf,cap);
    if(!**slot)return compat_guest_fs_reject(ERROR_ENVVAR_NOT_FOUND);
    DWORD bytes=(DWORD)strlen(*slot)+1;
    if(bytes>cap)return bytes;
    memcpy(buf,*slot,bytes);return bytes-1;
}
BOOL WINAPI compat_guest_fs_env_set(PCSTR key,PCSTR value)
{
    char **slot=compat_guest_fs_env_slot(key);
    if(!slot)return SetEnvironmentVariableA(key,value);
    size_t bytes=value?strlen(value)+1:1;
    char *replacement=HeapAlloc(GetProcessHeap(),0,bytes);
    if(!replacement)return compat_guest_fs_reject(ERROR_NOT_ENOUGH_MEMORY);
    memcpy(replacement,value?value:"",bytes);
    if(*slot)HeapFree(GetProcessHeap(),0,*slot);
    *slot=replacement;return TRUE;
}

static BOOL compat_guest_fs_resolve(compat_guest_fs_drives *map,PCWSTR input,compat_guest_fs_path *out)
{
    *out->root=0;
    if(!input || !*input)return compat_guest_fs_reject(ERROR_INVALID_NAME);
    if(!map){
        DWORD size=GetFullPathNameW(input,MAX_PATH,out->dos,NULL);
        if(!size)return FALSE;
        if(size>=MAX_PATH)return compat_guest_fs_reject(ERROR_FILENAME_EXCED_RANGE);
    }else{
        unsigned k=map->current;
        if(input[1]==':'){k=compat_guest_fs_index_of(*input);input+=2;}
        if(wcsspn(input,L"/\\")>=2)return compat_guest_fs_reject(ERROR_NOT_SUPPORTED);
        if(k>=26 || wcschr(input,':'))return compat_guest_fs_reject(ERROR_BAD_PATHNAME);
        compat_guest_fs_drive_slot *s=&map->slots[k];
        if(FAILED(PathCchCombine(out->dos,MAX_PATH,s->here,*input?input:L".")) ||
           compat_guest_fs_index_of(*out->dos)!=k || wcsncmp(out->dos+1,L":\\",2))return compat_guest_fs_reject(ERROR_BAD_PATHNAME);
        wcscpy_s(out->root,MAX_PATH,s->mount);
        DWORD seen=0;
        while(*s->subst){
            if(seen&(1u<<k))return compat_guest_fs_reject(ERROR_PATH_NOT_FOUND);
            seen|=1u<<k;k=compat_guest_fs_index_of(*s->subst);
            if(!((map->mask|GetLogicalDrives())&(1u<<k)))return compat_guest_fs_reject(ERROR_PATH_NOT_FOUND);
            s=&map->slots[k];
        }
    }
    if(!*out->root)return !wcscpy_s(out->physical,MAX_PATH,out->dos);
    PWSTR host=out->physical;
    if(FAILED(PathCchCombine(host,MAX_PATH,out->root,out->dos+3)))return compat_guest_fs_reject(ERROR_FILENAME_EXCED_RANGE);
    size_t n=wcslen(out->root);
    if(_wcsnicmp(host,out->root,n) || (host[n] && host[n]!='\\' && host[n-1]!='\\'))return compat_guest_fs_reject(ERROR_ACCESS_DENIED);
    /* No component below a private root may redirect traversal. */
    while(host[n]){
        n+=wcsspn(host+n,L"\\");
        n+=wcscspn(host+n,L"\\");
        WCHAR delimiter=host[n];host[n]=0;
        DWORD bits=GetFileAttributesW(host);
        host[n]=delimiter;
        if(bits!=INVALID_FILE_ATTRIBUTES && (bits&FILE_ATTRIBUTE_REPARSE_POINT))return compat_guest_fs_reject(ERROR_ACCESS_DENIED);
    }
    return TRUE;
}
static BOOL compat_guest_fs_resolve_pair(compat_guest_fs_drives *map,PCWSTR from,compat_guest_fs_path *src,PCWSTR to,compat_guest_fs_path *dst)
{
    AcquireSRWLockShared(&compat_guest_fs_paths);
    BOOL valid=compat_guest_fs_resolve(map,from,src);
    if(valid && dst)valid=compat_guest_fs_resolve(map,to,dst);
    ReleaseSRWLockShared(&compat_guest_fs_paths);
    return valid;
}
static BOOL compat_guest_fs_lookup_path(PCWSTR text,compat_guest_fs_path *result)
{
    compat_guest_fs_drives *map;
    return compat_guest_fs_selected(&map) && compat_guest_fs_resolve_pair(map,text,result,NULL,NULL);
}
BOOL compat_guest_fs_path_pair(PCWSTR text,PWSTR logical,PWSTR physical)
{
    compat_guest_fs_path pair;
    if(!compat_guest_fs_lookup_path(text,&pair))return FALSE;
    if(logical)wcscpy_s(logical,MAX_PATH,pair.dos);
    return !wcscpy_s(physical,MAX_PATH,pair.physical);
}
BOOL compat_guest_fs_directory_pair(BYTE k,PWSTR logical,PWSTR physical)
{
    char key[]={'=',(char)('A'+k),':',0};
    char **entry=compat_guest_fs_env_slot(key);
    compat_guest_fs_pathbuf dir={(WCHAR)('A'+k),':',0};
    if(entry && *entry && **entry && !MultiByteToWideChar(CP_ACP,0,*entry,-1,dir,MAX_PATH))return FALSE;
    return compat_guest_fs_path_pair(dir,logical,physical);
}
static DWORD compat_guest_fs_emit(PCWSTR s,PWSTR dest,DWORD cap,PWSTR *part)
{
    DWORD count=(DWORD)wcslen(s)+1;
    if(part)*part=NULL;
    if(cap<count)return count;
    if(!dest)return compat_guest_fs_reject(ERROR_INVALID_PARAMETER);
    memmove(dest,s,count*sizeof *s);
    PWSTR slash=wcsrchr(dest,L'\\');
    if(part && slash && slash[1])*part=slash+1;
    return count-1;
}
DWORD compat_guest_fs_get_full_path_name_w(PCWSTR text,DWORD cap,PWSTR out,PWSTR *part)
{
    compat_guest_fs_path pair;
    return compat_guest_fs_lookup_path(text,&pair)?compat_guest_fs_emit(pair.dos,out,cap,part):0;
}
DWORD compat_guest_fs_get_current_directory_w(DWORD cap,PWSTR out)
{
    compat_guest_fs_drives *d;
    if(!compat_guest_fs_selected(&d))return 0;
    if(!d)return GetCurrentDirectoryW(cap,out);
    AcquireSRWLockShared(&compat_guest_fs_paths);
    DWORD size=compat_guest_fs_emit(d->slots[d->current].here,out,cap,NULL);
    ReleaseSRWLockShared(&compat_guest_fs_paths);
    return size;
}
static BOOL compat_guest_fs_set_directory(compat_guest_fs_drives *map,PCWSTR text)
{
    if(!map)return SetCurrentDirectoryW(text);
    compat_guest_fs_path path;
    AcquireSRWLockExclusive(&compat_guest_fs_paths);
    BOOL ok=compat_guest_fs_resolve(map,text,&path);
    if(ok){
        DWORD rc=compat_guest_fs_check_dir(path.physical);
        if(rc)ok=compat_guest_fs_reject(rc);
        else wcscpy_s(map->slots[map->current=compat_guest_fs_index_of(*path.dos)].here,MAX_PATH,path.dos);
    }
    ReleaseSRWLockExclusive(&compat_guest_fs_paths);
    return ok;
}
BOOL compat_guest_fs_set_current_directory_w(PCWSTR dir)
{
    compat_guest_fs_drives *owner;
    return compat_guest_fs_selected(&owner) && compat_guest_fs_set_directory(owner,dir);
}
BOOLEAN NTAPI compat_guest_fs_dos_path_name_to_nt_path_name_u(PCWSTR name,PUNICODE_STRING nt,PWSTR *part,PVOID relative)
{
    compat_guest_fs_path path;
    if(compat_guest_fs_active()){
        if(nt)ZeroMemory(nt,sizeof *nt);
        if(part)*part=NULL;
        if(!compat_guest_fs_lookup_path(name,&path))return FALSE;
        name=path.physical;
    }
    return RtlDosPathNameToNtPathName_U(name,nt,part,relative);
}
ULONG NTAPI compat_guest_fs_get_full_path_name_u(PCWSTR s,ULONG bytes,PWSTR result,PWSTR *leaf)
{
    if(compat_guest_fs_active())return 2u*compat_guest_fs_get_full_path_name_w(s,bytes/2,result,leaf);
    return RtlGetFullPathName_U(s,bytes,result,leaf);
}
static UINT compat_guest_fs_codepage(void){return AreFileApisANSI()?CP_ACP:CP_OEMCP;}
static BOOL compat_guest_fs_widen(PCSTR src,PWSTR dst){return MultiByteToWideChar(compat_guest_fs_codepage(),0,src,-1,dst,MAX_PATH)>0;}
static HANDLE compat_guest_fs_open_path(PCWSTR name,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES sa,DWORD mode,DWORD flags,HANDLE tmpl,BOOL oem)
{
    compat_guest_fs_path path;
    if(name && compat_guest_fs_active() && _wcsicmp(name,L"CONIN$") && _wcsicmp(name,L"CONOUT$") && _wcsicmp(name,L"CON")){
        if(!compat_guest_fs_lookup_path(name,&path))return INVALID_HANDLE_VALUE;
        name=path.physical;
    }
    compat_guest_fs_create_fn fn=compat_guest_fs_open_hook?compat_guest_fs_open_hook:CreateFileW;
    if(oem && access==GENERIC_READ){
        HANDLE file=fn(name,GENERIC_READ|FILE_WRITE_ATTRIBUTES,share,sa,mode,flags,tmpl);
        if(file!=INVALID_HANDLE_VALUE)return file;
    }
    return fn(name,access,share,sa,mode,flags,tmpl);
}
HANDLE WINAPI compat_guest_fs_open_w(PCWSTR s,DWORD a,DWORD share,LPSECURITY_ATTRIBUTES sa,DWORD mode,DWORD flags,HANDLE tmpl)
{return compat_guest_fs_open_path(s,a,share,sa,mode,flags,tmpl,FALSE);}
HANDLE compat_guest_file_create_oem(PCSTR s,DWORD a,DWORD share,LPSECURITY_ATTRIBUTES sa,DWORD mode,DWORD flags,HANDLE tmpl)
{
    compat_guest_fs_pathbuf name;
    if(!MultiByteToWideChar(CP_OEMCP,MB_ERR_INVALID_CHARS,s,-1,name,MAX_PATH))return INVALID_HANDLE_VALUE;
    return compat_guest_fs_open_path(name,a,share,sa,mode,flags,tmpl,TRUE);
}
HANDLE compat_guest_fs_create_file_a(PCSTR s,DWORD a,DWORD share,LPSECURITY_ATTRIBUTES sa,DWORD mode,DWORD flags,HANDLE tmpl)
{
    compat_guest_fs_pathbuf w;
    return compat_guest_fs_widen(s,w)?compat_guest_fs_open_w(w,a,share,sa,mode,flags,tmpl):INVALID_HANDLE_VALUE;
}
BOOL compat_guest_fs_move_file_ex_w(PCWSTR from,PCWSTR to,DWORD options)
{
    compat_guest_fs_drives *d;
    compat_guest_fs_path src,dst;
    if(options&MOVEFILE_DELAY_UNTIL_REBOOT)return compat_guest_fs_reject(ERROR_NOT_SUPPORTED);
    if(!compat_guest_fs_selected(&d) || !compat_guest_fs_resolve_pair(d,from,&src,to,&dst))return FALSE;
    if(compat_guest_fs_index_of(*src.dos)!=compat_guest_fs_index_of(*dst.dos))return compat_guest_fs_reject(ERROR_NOT_SAME_DEVICE);
    return MoveFileExW(src.physical,dst.physical,options);
}
BOOL compat_guest_fs_delete_file_w(PCWSTR s){compat_guest_fs_path p;return compat_guest_fs_lookup_path(s,&p) && DeleteFileW(p.physical);}
BOOL compat_guest_fs_remove_directory_w(PCWSTR s){compat_guest_fs_path p;return compat_guest_fs_lookup_path(s,&p) && RemoveDirectoryW(p.physical);}
BOOL compat_guest_fs_set_file_attributes_w(PCWSTR s,DWORD a){compat_guest_fs_path p;return compat_guest_fs_lookup_path(s,&p) && SetFileAttributesW(p.physical,a);}
BOOL compat_guest_fs_get_binary_type_w(PCWSTR s,PDWORD t){compat_guest_fs_path p;return compat_guest_fs_lookup_path(s,&p) && GetBinaryTypeW(p.physical,t);}
BOOL compat_guest_fs_create_directory_w(PCWSTR s,LPSECURITY_ATTRIBUTES sa)
{compat_guest_fs_path p;return compat_guest_fs_lookup_path(s,&p) && CreateDirectoryW(p.physical,sa);}
DWORD compat_guest_fs_get_file_attributes_w(PCWSTR s)
{compat_guest_fs_path p;return compat_guest_fs_lookup_path(s,&p)?GetFileAttributesW(p.physical):INVALID_FILE_ATTRIBUTES;}
DWORD compat_guest_fs_get_compressed_file_size_w(PCWSTR s,PDWORD hi)
{compat_guest_fs_path p;return compat_guest_fs_lookup_path(s,&p)?GetCompressedFileSizeW(p.physical,hi):INVALID_FILE_SIZE;}
HANDLE compat_guest_fs_find_first_file_w(PCWSTR s,LPWIN32_FIND_DATAW data)
{compat_guest_fs_path p;return compat_guest_fs_lookup_path(s,&p)?FindFirstFileW(p.physical,data):INVALID_HANDLE_VALUE;}
BOOL compat_fs_DeleteFileA(PCSTR s){compat_guest_fs_pathbuf w;return compat_guest_fs_widen(s,w) && compat_guest_fs_delete_file_w(w);}
BOOL compat_guest_fs_set_current_directory_a(PCSTR s){compat_guest_fs_pathbuf w;return compat_guest_fs_widen(s,w) && compat_guest_fs_set_current_directory_w(w);}
BOOL compat_fs_GetBinaryTypeA(PCSTR s,PDWORD t){compat_guest_fs_pathbuf w;return compat_guest_fs_widen(s,w) && compat_guest_fs_get_binary_type_w(w,t);}
BOOL compat_guest_fs_create_directory_a(PCSTR s,LPSECURITY_ATTRIBUTES sa){compat_guest_fs_pathbuf w;return compat_guest_fs_widen(s,w) && compat_guest_fs_create_directory_w(w,sa);}
DWORD compat_guest_fs_get_file_attributes_a(PCSTR s){compat_guest_fs_pathbuf w;return compat_guest_fs_widen(s,w)?compat_guest_fs_get_file_attributes_w(w):INVALID_FILE_ATTRIBUTES;}

DWORD compat_guest_fs_get_short_path_name_w(PCWSTR s,PWSTR out,DWORD cap)
{
    compat_guest_fs_path path;
    if(!compat_guest_fs_lookup_path(s,&path))return 0;
    if(!*path.root)return GetShortPathNameW(path.physical,out,cap);
    compat_guest_fs_pathbuf prefix,name;
    DWORD a=GetShortPathNameW(path.root,prefix,MAX_PATH),b=GetShortPathNameW(path.physical,name,MAX_PATH);
    if(!a || a>b || b>=MAX_PATH || _wcsnicmp(prefix,name,a))return 0;
    path.dos[3]=0;
    if(FAILED(PathCchAppend(path.dos,MAX_PATH,name+a)))return 0;
    return compat_guest_fs_emit(path.dos,out,cap,NULL);
}
DWORD compat_fs_GetShortPathNameA(PCSTR s,PSTR out,DWORD cap)
{
    compat_guest_fs_pathbuf src,dst;
    DWORD chars=compat_guest_fs_widen(s,src)?compat_guest_fs_get_short_path_name_w(src,dst,MAX_PATH):0;
    if(!chars || chars>=MAX_PATH)return 0;
    DWORD size=WideCharToMultiByte(compat_guest_fs_codepage(),0,dst,-1,NULL,0,NULL,NULL);
    if(size>cap || !size)return size;
    return WideCharToMultiByte(compat_guest_fs_codepage(),0,dst,-1,out,size,NULL,NULL)?size-1:0;
}
UINT compat_guest_fs_get_temp_file_name_w(PCWSTR dir,PCWSTR prefix,UINT id,PWSTR out)
{
    compat_guest_fs_path p;
    compat_guest_fs_pathbuf file;
    if(!compat_guest_fs_lookup_path(dir,&p))return 0;
    UINT code=GetTempFileNameW(p.physical,prefix,id,file);
    if(!code)return 0;
    PCWSTR slash=wcsrchr(file,L'\\');
    if(!slash || FAILED(PathCchAppend(p.dos,MAX_PATH,slash+1))){
        if(!id)DeleteFileW(file);
        return compat_guest_fs_reject(ERROR_FILENAME_EXCED_RANGE);
    }
    wcscpy_s(out,MAX_PATH,p.dos);return code;
}
UINT compat_guest_fs_get_temp_file_name_a(PCSTR dir,PCSTR prefix,UINT id,PSTR out)
{
    compat_guest_fs_pathbuf base,stem,file;
    if(!compat_guest_fs_widen(dir,base) || !compat_guest_fs_widen(prefix,stem))return 0;
    UINT code=compat_guest_fs_get_temp_file_name_w(base,stem,id,file);
    if(code && !WideCharToMultiByte(compat_guest_fs_codepage(),0,file,-1,out,MAX_PATH,NULL,NULL))return 0;
    return code;
}
static BOOL compat_guest_fs_volume_root(PCWSTR dir,PWSTR root)
{
    compat_guest_fs_path path;
    if(!compat_guest_fs_lookup_path(dir?dir:L".",&path))return FALSE;
    DWORD rc=*path.root?compat_guest_fs_check_dir(path.root):0;
    return rc?compat_guest_fs_reject(rc):GetVolumePathNameW(path.physical,root,MAX_PATH);
}
BOOL compat_guest_fs_get_disk_free_space_w(PCWSTR dir,PDWORD sectors,PDWORD bytes,PDWORD unused,PDWORD count)
{
    compat_guest_fs_pathbuf root;
    return compat_guest_fs_volume_root(dir,root) && GetDiskFreeSpaceW(root,sectors,bytes,unused,count);
}
BOOL compat_guest_fs_get_volume_information_w(PCWSTR dir,PWSTR vol,DWORD cap,PDWORD id,PDWORD maxLen,PDWORD flags,PWSTR fs,DWORD len)
{
    compat_guest_fs_pathbuf root;
    DWORD saved=GetLastError();
    BOOL ok=compat_guest_fs_volume_root(dir,root) && GetVolumeInformationW(root,vol,cap,id,maxLen,flags,fs,len);
    if(ok)SetLastError(saved);
    return ok;
}
UINT compat_guest_fs_drive_type(compat_guest_fs_drives *d,PCWSTR s)
{
    compat_guest_fs_path path;
    compat_guest_fs_pathbuf root;
    if(!compat_guest_fs_resolve_pair(d,s,&path,NULL,NULL) || compat_guest_fs_check_dir(path.physical))return DRIVE_NO_ROOT_DIR;
    return GetVolumePathNameW(path.physical,root,MAX_PATH)?GetDriveTypeW(root):DRIVE_UNKNOWN;
}
UINT compat_guest_fs_get_drive_type_w(PCWSTR s)
{
    compat_guest_fs_drives *d;
    if(!compat_guest_fs_selected(&d))return DRIVE_UNKNOWN;
    if(!d)return GetDriveTypeW(s);
    return compat_guest_fs_drive_type(d,s?s:L".");
}
UINT compat_guest_fs_get_drive_type_a(PCSTR s)
{
    compat_guest_fs_pathbuf w;
    if(!compat_guest_fs_active())return GetDriveTypeA(s);
    if(s && !compat_guest_fs_widen(s,w))return DRIVE_UNKNOWN;
    return compat_guest_fs_get_drive_type_w(s?w:NULL);
}
LONG NTAPI compat_guest_fs_query_process_information(HANDLE h,ULONG cls,PVOID buf,ULONG len,PULONG used)
{
    if(h!=GetCurrentProcess() || cls!=ProcessDeviceMap)return NtQueryInformationProcess(h,(PROCESSINFOCLASS)cls,buf,len,used);
    PROCESS_DEVICEMAP_INFORMATION info;
    if(used)*used=sizeof info.Query;
    if(len!=sizeof info.Query)return STATUS_INFO_LENGTH_MISMATCH;
    if(!buf)return STATUS_INVALID_PARAMETER;
    compat_guest_fs_drives *d;
    if(!compat_guest_fs_selected(&d))return STATUS_ACCESS_DENIED;
    NTSTATUS status=NtQueryInformationProcess(h,ProcessDeviceMap,&info.Query,len,used);
    if(!NT_SUCCESS(status))return status;
    DWORD mask=compat_guest_fs_drives_mask(d);
    info.Query.DriveMap|=mask;
    for(unsigned k=0;k<26;k++)if(mask&(1u<<k)){
        WCHAR dir[]={(WCHAR)('A'+k),':','\\',0};
        UINT type=compat_guest_fs_drive_type(d,dir);
        info.Query.DriveType[k]=(UCHAR)(type==DRIVE_NO_ROOT_DIR?DRIVE_UNKNOWN:type);
    }
    memcpy(buf,&info.Query,len);return STATUS_SUCCESS;
}
static DWORD compat_guest_fs_change_drive(compat_guest_fs_drives *map,unsigned k,PCWSTR name,DWORD flags)
{
    compat_guest_fs_drive_slot *s=map->slots+k;
    if(flags&DDD_REMOVE_DEFINITION){
        if(!*s->subst)return ERROR_ACCESS_DENIED;
        if((flags&DDD_EXACT_MATCH_ON_REMOVE) && (!name || _wcsicmp(name,s->subst)))return ERROR_FILE_NOT_FOUND;
        map->mask&=~(1u<<k);
        s->here[3]=*s->mount=*s->subst=0;
        return ERROR_SUCCESS;
    }
    if((map->mask|GetLogicalDrives())&(1u<<k))return ERROR_ALREADY_EXISTS;
    compat_guest_fs_path pair;
    if(!compat_guest_fs_resolve(map,name,&pair))return GetLastError();
    DWORD rc=compat_guest_fs_check_dir(pair.physical);
    if(!rc){
        wcscpy_s(s->mount,MAX_PATH,pair.physical);
        wcscpy_s(s->subst,MAX_PATH,pair.dos);
        map->mask|=1u<<k;
    }
    return rc;
}
DWORD compat_guest_fs_drives_subst(compat_guest_fs_drives *map,unsigned k,PCWSTR name,DWORD flags)
{
    if(!map || k>=26 || (flags&~(DDD_EXACT_MATCH_ON_REMOVE|DDD_REMOVE_DEFINITION)))return ERROR_NOT_SUPPORTED;
    AcquireSRWLockExclusive(&compat_guest_fs_paths);
    DWORD rc=compat_guest_fs_change_drive(map,k,name,flags);
    ReleaseSRWLockExclusive(&compat_guest_fs_paths);
    return rc;
}
BOOL compat_guest_fs_define_dos_device_w(DWORD flags,PCWSTR dev,PCWSTR name)
{
    compat_guest_fs_drives *map;
    if(!compat_guest_fs_selected(&map))return FALSE;
    if(!dev || !*dev || wcscmp(dev+1,L":"))return compat_guest_fs_reject(ERROR_INVALID_NAME);
    DWORD rc=compat_guest_fs_drives_subst(map,compat_guest_fs_index_of(*dev),name,flags);
    return !rc || compat_guest_fs_reject(rc);
}
DWORD compat_guest_fs_query_dos_device_w(PCWSTR dev,PWSTR out,DWORD cap)
{
    compat_guest_fs_drives *map;
    if(!compat_guest_fs_selected(&map))return 0;
    DWORD mask=compat_guest_fs_drives_mask(map);
    if(!dev){
        DWORD len=QueryDosDeviceW(NULL,out,cap);
        mask&=~GetLogicalDrives();
        if(!len || !mask)return len;
        while(len && !out[len-1])--len;
        len+=2; /* Retain the last device terminator and the list terminator. */
        for(unsigned i=0;i<26;i++)if(mask&(1u<<i)){
            if(len+3>cap)return compat_guest_fs_reject(ERROR_INSUFFICIENT_BUFFER);
            out[len-1]=(WCHAR)('A'+i);out[len]=':';out[len+1]=out[len+2]=0;len+=3;
        }
        return len;
    }
    unsigned k=compat_guest_fs_index_of(*dev);
    if(k>=26 || !(mask&(1u<<k)) || wcscmp(dev+1,L":"))return QueryDosDeviceW(dev,out,cap);
    compat_guest_fs_drive_slot *s=map->slots+k;
    DWORD len;
    if(*s->subst){
        if(cap<2 || FAILED(StringCchPrintfW(out,cap-1,L"\\??\\%ls",s->subst)))return compat_guest_fs_reject(ERROR_INSUFFICIENT_BUFFER);
        len=(DWORD)wcslen(out);
    }else{
        HANDLE h=CreateFileW(s->mount,0,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL);
        if(h==INVALID_HANDLE_VALUE)return 0;
        len=GetFinalPathNameByHandleW(h,out,cap,VOLUME_NAME_NT);
        DWORD error=GetLastError();
        CloseHandle(h);
        if(!len)return compat_guest_fs_reject(error);
        if(len+2>cap)return compat_guest_fs_reject(ERROR_INSUFFICIENT_BUFFER);
    }
    out[len+1]=0;return len+2;
}

static DWORD compat_guest_fs_search_list(PCWSTR dirs,PCWSTR file,PCWSTR const *suffixes,DWORD cap,PWSTR dst,PWSTR *part,BOOL host)
{
    if(!dirs)return compat_guest_fs_reject(ERROR_INVALID_PARAMETER);
    if(!file || !*file)return 0;
    if(file[1]==':' || *file=='/' || *file=='\\')dirs=L".";
    while(*dirs){
        size_t n=wcscspn(dirs,L";");
        PCWSTR start=dirs;
        dirs+=n;
        if(*dirs)dirs++;
        if(n>=2 && *start=='"' && start[n-1]=='"'){start++;n-=2;}
        compat_guest_fs_pathbuf base,name;
        if(FAILED(StringCchCopyNW(base,MAX_PATH,start,n)))return compat_guest_fs_reject(ERROR_FILENAME_EXCED_RANGE);
        /* Resolve leading .. only once the guest drive's current directory is known. */
        HRESULT hr=!n || (n==1 && *base=='.') ? StringCchCopyW(name,MAX_PATH,file) :
            n==2 && base[1]==':' ? StringCchPrintfW(name,MAX_PATH,L"%ls%ls",base,file) :
            PathCchCombine(name,MAX_PATH,base,file);
        if(FAILED(hr))return compat_guest_fs_reject(ERROR_FILENAME_EXCED_RANGE);
        size_t at=wcslen(name);
        for(PCWSTR const *ext=suffixes;*ext;ext++){
            if(FAILED(StringCchCopyW(name+at,MAX_PATH-at,*ext)))return compat_guest_fs_reject(ERROR_FILENAME_EXCED_RANGE);
            compat_guest_fs_path path;
            if(!compat_guest_fs_lookup_path(name,&path))return 0;
            DWORD attr=GetFileAttributesW(path.physical);
            if(attr==INVALID_FILE_ATTRIBUTES){
                DWORD error=GetLastError();
                if(host && error!=ERROR_FILE_NOT_FOUND && error!=ERROR_PATH_NOT_FOUND)return 0;
            }else if(!host || !(attr&FILE_ATTRIBUTE_DIRECTORY))
                return compat_guest_fs_emit(host?path.physical:path.dos,dst,cap,part);
        }
    }
    return compat_guest_fs_reject(ERROR_FILE_NOT_FOUND);
}
DWORD compat_guest_fs_search_path_w(PCWSTR dirs,PCWSTR name,PCWSTR ext,DWORD cap,PWSTR out,PWSTR *part)
{
    if(!compat_guest_fs_active())return SearchPathW(dirs,name,ext,cap,out,part);
    BOOL implicit=!dirs;
    PCWSTR suffix[]={ext && name && !lib_win32_process_image_has_extension(name)?ext:L"",NULL};
    DWORD n=compat_guest_fs_search_list(implicit?L".":dirs,name,suffix,cap,out,part,FALSE);
    if(!implicit || n || GetLastError()!=ERROR_FILE_NOT_FOUND)return n;
    DWORD size=GetEnvironmentVariableW(L"PATH",NULL,0);
    if(!size)return 0;
    PWSTR path=HeapAlloc(GetProcessHeap(),0,size*sizeof *path);
    if(!path)return compat_guest_fs_reject(ERROR_NOT_ENOUGH_MEMORY);
    DWORD count=GetEnvironmentVariableW(L"PATH",path,size);
    if(count && count<size)n=compat_guest_fs_search_list(path,name,suffix,cap,out,part,FALSE);
    HeapFree(GetProcessHeap(),0,path);
    return n;
}
PCSTR compat_guest_fs_executable(PCSTR line,PCSTR env,UINT cp,PWSTR image)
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
    compat_guest_fs_pathbuf exe;
    int length=MultiByteToWideChar(cp,0,token,bytes,exe,MAX_PATH-1);
    if(!length)return NULL;
    exe[length]=0;
    static PCWSTR const literal[]={L"",NULL};
    PCWSTR const *suffixes=lib_win32_process_image_has_extension(exe)?literal:compat_guest_fs_image_suffixes;
    DWORD n=compat_guest_fs_search_list(L".",exe,suffixes,MAX_PATH,image,NULL,TRUE);
    if(!n && GetLastError()==ERROR_FILE_NOT_FOUND && !wcspbrk(exe,L"\\/:")){
        while(*env && _strnicmp(env,"PATH=",5))env+=strlen(env)+1;
        if(*env){
            /* The VM command can be ANSI, but its environment is still DOS OEM. */
            WCHAR dirs[32768];
            if(!MultiByteToWideChar(CP_OEMCP,0,env+5,-1,dirs,ARRAYSIZE(dirs)))return NULL;
            n=compat_guest_fs_search_list(dirs,exe,suffixes,MAX_PATH,image,NULL,TRUE);
        }
    }
    if(!n && GetLastError()==ERROR_FILE_NOT_FOUND && suffixes!=literal)
        n=compat_guest_fs_search_list(L".",exe,literal,MAX_PATH,image,NULL,TRUE);
    return n && n<MAX_PATH?end:NULL;
}
BOOL compat_guest_fs_host_ansi(PCWSTR wide,PSTR narrow,int cap)
{
    BOOL replaced=FALSE,utf=GetACP()==CP_UTF8;
    DWORD mode=utf?WC_ERR_INVALID_CHARS:WC_NO_BEST_FIT_CHARS;
    int n=WideCharToMultiByte(CP_ACP,mode,wide,-1,narrow,cap,NULL,utf?NULL:&replaced);
    if(!replaced)return n!=0;
    *narrow=0;return compat_guest_fs_reject(ERROR_NO_UNICODE_TRANSLATION);
}
DWORD compat_guest_fs_map_command(PCSTR line,PCSTR env,UINT cp,PSTR result,size_t cap)
{
    *result=0;
    compat_guest_fs_pathbuf host;
    char name[2*MAX_PATH];
    PCSTR tail=compat_guest_fs_executable(line,env,cp,host);
    if(!tail || !compat_guest_fs_host_ansi(host,name,sizeof name))return GetLastError();
    if(FAILED(StringCchPrintfA(result,cap,"\"%s\"%s",name,tail))){
        SetLastError(ERROR_FILENAME_EXCED_RANGE);return ERROR_FILENAME_EXCED_RANGE;
    }
    return ERROR_SUCCESS;
}
