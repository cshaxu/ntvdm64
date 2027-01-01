#include "../xp-abi/nt.h"
#include "compat/include/guest_fs.h"
#include "lib-win32/process-image/application_search_interface.h"
#include <pathcch.h>
#include <strsafe.h>

typedef WCHAR compat_guest_fs_pathbuf[MAX_PATH];
static compat_guest_fs_environment_fn compat_guest_fs_environment;
static compat_guest_fs_create_fn compat_guest_fs_open_hook;
static BOOL compat_guest_fs_reject(DWORD error){SetLastError(error);return FALSE;}
static unsigned compat_guest_fs_index_of(WCHAR c){return (unsigned)((c|32)-'a');}
void compat_guest_fs_drive_provider(compat_guest_fs_environment_fn fn){compat_guest_fs_environment=fn;}
void compat_guest_fs_open_provider(compat_guest_fs_create_fn fn){compat_guest_fs_open_hook=fn;}

BOOL compat_guest_fs_raw_disk_allowed(unsigned drive)
{
    return drive<26 || compat_guest_fs_reject(ERROR_INVALID_DRIVE);
}

/* Queries use Windows. Guest SUBST must never mutate the host device namespace. */
BOOL compat_guest_fs_define_dos_device_w(DWORD flags,PCWSTR device,PCWSTR target)
{
    (void)flags;
    (void)target;
    if(!device || !*device || wcscmp(device+1,L":"))return compat_guest_fs_reject(ERROR_INVALID_NAME);
    return compat_guest_fs_reject(ERROR_NOT_SUPPORTED);
}

static char **compat_guest_fs_env_slot(PCSTR key)
{
    if(!compat_guest_fs_environment || !key || *key!='=' || compat_guest_fs_index_of(key[1])>=26 || key[2]!=':' ||
       (key[3] && strcmp(key+3,"\\")))return NULL;
    compat_guest_fs_drive_environment *vars=compat_guest_fs_environment();
    return vars?vars->value+compat_guest_fs_index_of(key[1]):NULL;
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

static BOOL compat_guest_fs_full_path(PCWSTR name,PWSTR out)
{
    if(!*name)return compat_guest_fs_reject(ERROR_INVALID_NAME);
    DWORD length=GetFullPathNameW(name,MAX_PATH,out,NULL);
    return length && (length<MAX_PATH || compat_guest_fs_reject(ERROR_FILENAME_EXCED_RANGE));
}

BOOL compat_guest_fs_directory(BYTE drive,PWSTR out)
{
    char key[]={'=',(char)('A'+drive),':',0};
    char **entry=compat_guest_fs_env_slot(key);
    compat_guest_fs_pathbuf dir={(WCHAR)('A'+drive),':',0};
    if(entry && *entry && **entry && !MultiByteToWideChar(CP_ACP,0,*entry,-1,dir,MAX_PATH))return FALSE;
    return compat_guest_fs_full_path(dir,out);
}

HANDLE WINAPI compat_guest_fs_open_w(PCWSTR s,DWORD a,DWORD share,LPSECURITY_ATTRIBUTES sa,DWORD mode,DWORD flags,HANDLE tmpl)
{
    compat_guest_fs_create_fn open=compat_guest_fs_open_hook?compat_guest_fs_open_hook:CreateFileW;
    return open(s,a,share,sa,mode,flags,tmpl);
}

HANDLE compat_guest_fs_create_file_a(PCSTR s,DWORD a,DWORD share,LPSECURITY_ATTRIBUTES sa,DWORD mode,DWORD flags,HANDLE tmpl)
{
    compat_guest_fs_pathbuf w;
    return MultiByteToWideChar(AreFileApisANSI()?CP_ACP:CP_OEMCP,0,s,-1,w,MAX_PATH)?compat_guest_fs_open_w(w,a,share,sa,mode,flags,tmpl):INVALID_HANDLE_VALUE;
}

static BOOL compat_guest_fs_volume_root(PCWSTR dir,PWSTR root)
{
    compat_guest_fs_pathbuf path;
    return compat_guest_fs_full_path(dir?dir:L".",path) && GetVolumePathNameW(path,root,MAX_PATH);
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

static BOOL compat_guest_fs_search_list(PCWSTR dirs,PCWSTR file,PCWSTR const *suffixes,PWSTR image)
{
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
            compat_guest_fs_pathbuf full;
            if(!compat_guest_fs_full_path(name,full))return FALSE;
            DWORD attr=GetFileAttributesW(full);
            if(attr==INVALID_FILE_ATTRIBUTES){
                DWORD error=GetLastError();
                if(error!=ERROR_FILE_NOT_FOUND && error!=ERROR_PATH_NOT_FOUND)return FALSE;
            }else if(!(attr&FILE_ATTRIBUTE_DIRECTORY))return !wcscpy_s(image,MAX_PATH,full);
        }
    }
    return compat_guest_fs_reject(ERROR_FILE_NOT_FOUND);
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
    BOOL found=compat_guest_fs_search_list(L".",exe,suffixes,image);
    if(!found && GetLastError()==ERROR_FILE_NOT_FOUND && !wcspbrk(exe,L"\\/:")){
        while(*env && _strnicmp(env,"PATH=",5))env+=strlen(env)+1;
        if(*env){
            /* The VM command can be ANSI, but its environment is still DOS OEM. */
            WCHAR dirs[32768];
            if(!MultiByteToWideChar(CP_OEMCP,0,env+5,-1,dirs,ARRAYSIZE(dirs)))return NULL;
            found=compat_guest_fs_search_list(dirs,exe,suffixes,image);
        }
    }
    if(!found && GetLastError()==ERROR_FILE_NOT_FOUND && suffixes!=literal)
        found=compat_guest_fs_search_list(L".",exe,literal,image);
    return found?end:NULL;
}
BOOL compat_guest_fs_host_ansi(PCWSTR wide,PSTR narrow,int cap)
{
    BOOL replaced=FALSE,utf=GetACP()==CP_UTF8;
    DWORD mode=utf?WC_ERR_INVALID_CHARS:WC_NO_BEST_FIT_CHARS;
    int n=WideCharToMultiByte(CP_ACP,mode,wide,-1,narrow,cap,NULL,utf?NULL:&replaced);
    if(!replaced)return n!=0;
    *narrow=0;return compat_guest_fs_reject(ERROR_NO_UNICODE_TRANSLATION);
}
