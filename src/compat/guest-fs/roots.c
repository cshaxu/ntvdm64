#include "compat/include/system_root.h"
#include "compat/include/guest_environment.h"
#include <pathcch.h>
#include <string.h>
#include <wchar.h>

static DWORD compat_guest_fs_locate(PCWSTR child,void *dest,DWORD cap,BOOL ansi,DWORD *size)
{
    WCHAR path[32768];
    if(!size && (!dest || !cap))return ERROR_INVALID_PARAMETER;
    if(!dest)cap=0;
    if(cap)memset(dest,0,ansi?1:sizeof(WCHAR));
    DWORD n=GetModuleFileNameW(NULL,path,ARRAYSIZE(path));
    if(!n)return GetLastError();
    if(n>=ARRAYSIZE(path))return ERROR_FILENAME_EXCED_RANGE;
    for(int depth=2;depth;depth--)if(FAILED(PathCchRemoveFileSpec(path,ARRAYSIZE(path))))return ERROR_BAD_PATHNAME;
    if(child){
        for(PCWSTR start=child;;){
            size_t len=wcscspn(start,L"\\:/");
            if(!len || (len<=2 && !wcsncmp(start,L"..",len)))return ERROR_INVALID_PARAMETER;
            if(!start[len])break;
            if(start[len]!=L'\\')return ERROR_INVALID_PARAMETER;
            start+=len+1;
        }
        if(FAILED(PathCchAppendEx(path,ARRAYSIZE(path),child,PATHCCH_ALLOW_LONG_PATHS)))return ERROR_FILENAME_EXCED_RANGE;
    }
    n=ansi?WideCharToMultiByte(CP_ACP,0,path,-1,NULL,0,NULL,NULL):(DWORD)wcslen(path)+1;
    if(!n)return GetLastError();
    if(size)*size=n;
    if(cap<n)return ERROR_INSUFFICIENT_BUFFER;
    if(!ansi)memcpy(dest,path,n*sizeof(WCHAR));
    else if(!WideCharToMultiByte(CP_ACP,0,path,-1,dest,n,NULL,NULL))return GetLastError();
    return ERROR_SUCCESS;
}
DWORD compat_guest_fs_product_path_w(PCWSTR r,PWSTR p,DWORD n){return compat_guest_fs_locate(r?r:L"",p,n,FALSE,NULL);}
DWORD compat_guest_fs_product_path_a(PCWSTR r,PSTR p,DWORD n){return compat_guest_fs_locate(r?r:L"",p,n,TRUE,NULL);}
DWORD compat_guest_fs_system_root_w(PWSTR p,DWORD n){return compat_guest_fs_locate(NULL,p,n,FALSE,NULL);}
DWORD compat_guest_fs_system_root_a(PSTR p,DWORD n){return compat_guest_fs_locate(NULL,p,n,TRUE,NULL);}
static UINT compat_guest_fs_directory_size(PCWSTR dir,void *buf,UINT cap,BOOL ansi)
{
    DWORD size=0,err=compat_guest_fs_locate(dir,buf,cap,ansi,&size);
    if(!err)return size-1;
    SetLastError(err);return size;
}
UINT __cdecl NtvdmGetWindowsDirectoryW(PWSTR p,UINT n){return compat_guest_fs_directory_size(NULL,p,n,FALSE);}
UINT __cdecl NtvdmGetWindowsDirectoryA(PSTR p,UINT n){return compat_guest_fs_directory_size(NULL,p,n,TRUE);}
uint32_t __cdecl NtvdmGetSystemDirectoryW(PWSTR p,uint32_t n){return compat_guest_fs_directory_size(L"system32",p,n,FALSE);}
uint32_t __cdecl NtvdmGetSystemDirectoryA(PSTR p,uint32_t n){return compat_guest_fs_directory_size(L"system32",p,n,TRUE);}

DWORD compat_guest_fs_common_guest_environment_root(PCSTR env,DWORD bytes,PCSTR root,PSTR *block,DWORD *length)
{
    if(!block || !length)return ERROR_INVALID_PARAMETER;
    *block=NULL;*length=0;
    if(!bytes || !env || env[bytes-1])return ERROR_INVALID_PARAMETER;
    char module[MAX_PATH],dos[MAX_PATH];
    if(!root){
        DWORD rc=compat_guest_fs_system_root_a(module,MAX_PATH);
        if(rc)return rc;
        DWORD count=GetShortPathNameA(module,dos,MAX_PATH);
        if(!count)return GetLastError();
        if(count>=MAX_PATH)return ERROR_FILENAME_EXCED_RANGE;
        root=dos;
    }
    size_t n=strlen(root);
    if(!n)return ERROR_INVALID_PARAMETER;
    if(n==3 && !strcmp(root+1,":\\"))n=2;
    static const char key[]="SYSTEMROOT=";
    size_t total=sizeof key+1+n;
    if(total>=MAXWORD)return ERROR_BUFFER_OVERFLOW;
    PCSTR end=env+bytes-1,entry=env;
    for(;*entry;entry+=strlen(entry)+1){
        if(_strnicmp(entry,key,sizeof key-1))total+=strlen(entry)+1;
        if(entry+strlen(entry)==end)return ERROR_INVALID_PARAMETER;
        if(total>=MAXWORD)return ERROR_BUFFER_OVERFLOW;
    }
    if(entry!=end && (entry!=env || bytes!=2))return ERROR_INVALID_PARAMETER;
    PSTR dst=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,total);
    if(!dst)return ERROR_NOT_ENOUGH_MEMORY;
    *block=dst;*length=(DWORD)total;
    while(*env){
        size_t span=strlen(env)+1;
        if(_strnicmp(env,key,sizeof key-1)){memcpy(dst,env,span);dst+=span;}
        env+=span;
    }
    memcpy(dst,key,sizeof key-1);
    memcpy(dst+sizeof key-1,root,n);
    return ERROR_SUCCESS;
}
