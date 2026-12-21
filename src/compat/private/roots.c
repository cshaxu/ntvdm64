#include "compat/include/system_root.h"
#include "compat/include/guest_environment.h"
#include <pathcch.h>
#include <string.h>
#include <wchar.h>

DWORD common_guest_environment_root(PCSTR src,DWORD bytes,PCSTR root,PSTR *out,DWORD *size)
{
    static const char tag[]="SYSTEMROOT=";
    size_t n,used=0,i=0;
    if (!out || !size) return ERROR_INVALID_PARAMETER;
    *out=NULL; *size=0;
    if (!src || !bytes || src[bytes-1]) return ERROR_INVALID_PARAMETER;
    char absolute[MAX_PATH],short_root[MAX_PATH];
    if(!root){
        DWORD err=compat_system_root_a(absolute,sizeof(absolute));
        if(err)return err;
        DWORD len=GetShortPathNameA(absolute,short_root,sizeof(short_root));
        if(!len)return GetLastError();
        if(len>=sizeof(short_root))return ERROR_FILENAME_EXCED_RANGE;
        root=short_root;
    }
    if(!*root)return ERROR_INVALID_PARAMETER;
    n=strlen(root);
    if(n==3 && root[1]==':' && root[2]=='\\') --n;
    if(n>MAXDWORD-sizeof(tag)-2 || bytes>MAXDWORD-n-sizeof(tag)-2) return ERROR_BUFFER_OVERFLOW;
    char *p=HeapAlloc(GetProcessHeap(),0,(size_t)bytes+n+sizeof(tag)+2);
    if(!p)return ERROR_NOT_ENOUGH_MEMORY;
    while(i<bytes && src[i]) {
        size_t entry=strlen(src+i)+1;
        if(_strnicmp(src+i,tag,sizeof(tag)-1)) {memcpy(p+used,src+i,entry);used+=entry;}
        i+=entry;
    }
    if(i+1!=bytes && !(i==0 && bytes==2 && !src[1])) {
        HeapFree(GetProcessHeap(),0,p);return ERROR_INVALID_PARAMETER;
    }
    memcpy(p+used,tag,sizeof(tag)-1);used+=sizeof(tag)-1;
    memcpy(p+used,root,n);used+=n;p[used++]=0;p[used++]=0;
    /* ANSI_STRING.MaximumLength must also fit the spare terminator. */
    if(used>=MAXWORD){HeapFree(GetProcessHeap(),0,p);return ERROR_BUFFER_OVERFLOW;}
    *out=p;*size=(DWORD)used;return 0;
}

static DWORD location(PCWSTR relative,LPWSTR w,LPSTR a,DWORD cap,DWORD *needed)
{
    WCHAR path[32768];
    DWORD n=GetModuleFileNameW(NULL,path,ARRAYSIZE(path));
    if(cap && w)*w=0;
    if(cap && a)*a=0;
    if(!n)return GetLastError();
    if(n>=ARRAYSIZE(path))return ERROR_FILENAME_EXCED_RANGE;
    for(int i=0;i<2;i++)
        if(FAILED(PathCchRemoveFileSpec(path,ARRAYSIZE(path))))return ERROR_BAD_PATHNAME;
    if(relative) {
        if(wcspbrk(relative,L":/"))return ERROR_INVALID_PARAMETER;
        for(PCWSTR p=relative;;) {
            size_t len=wcscspn(p,L"\\");
            if(!len || (len==1 && *p=='.') || (len==2 && !wcsncmp(p,L"..",2)))
                return ERROR_INVALID_PARAMETER;
            if(!p[len])break;
            p+=len+1;
        }
        if(FAILED(PathCchAppendEx(path,ARRAYSIZE(path),relative,PATHCCH_ALLOW_LONG_PATHS)))
            return ERROR_FILENAME_EXCED_RANGE;
    }
    n=a ? WideCharToMultiByte(CP_ACP,0,path,-1,NULL,0,NULL,NULL) : (DWORD)wcslen(path)+1;
    if(!n)return GetLastError();
    *needed=n;
    if(n>cap)return ERROR_INSUFFICIENT_BUFFER;
    if(a) {
        if(!WideCharToMultiByte(CP_ACP,0,path,-1,a,n,NULL,NULL))return GetLastError();
    } else memcpy(w,path,n*sizeof(WCHAR));
    return 0;
}
DWORD compat_system_root_w(PWSTR p,DWORD n)
{ DWORD size;return p && n ? location(NULL,p,NULL,n,&size):ERROR_INVALID_PARAMETER; }
DWORD compat_system_root_a(PSTR p,DWORD n)
{ DWORD size;return p && n ? location(NULL,NULL,p,n,&size):ERROR_INVALID_PARAMETER; }
DWORD compat_product_path_w(PCWSTR r,PWSTR p,DWORD n)
{ DWORD size;return p && n ? location(r?r:L"",p,NULL,n,&size):ERROR_INVALID_PARAMETER; }
DWORD compat_product_path_a(PCWSTR r,PSTR p,DWORD n)
{ DWORD size;return p && n ? location(r?r:L"",NULL,p,n,&size):ERROR_INVALID_PARAMETER; }
UINT __cdecl NtvdmGetWindowsDirectoryW(PWSTR p,UINT n)
{
    DWORD size=0,err=location(NULL,p,NULL,p?n:0,&size);
    if(err)SetLastError(err);
    return err?size:size-1;
}
UINT __cdecl NtvdmGetWindowsDirectoryA(PSTR p,UINT n)
{
    CHAR empty;
    DWORD size=0,err=location(NULL,NULL,p?p:&empty,p?n:0,&size);
    if(err)SetLastError(err);
    return err?size:size-1;
}

uint32_t __cdecl NtvdmGetSystemDirectoryA(char *p,uint32_t n)
{
    char dummy;
    DWORD size=0,error=location(L"system32",NULL,p?p:&dummy,p?n:0,&size);
    if(error)SetLastError(error);
    return error?size:size-1;
}
uint32_t __cdecl NtvdmGetSystemDirectoryW(wchar_t *p,uint32_t n)
{
    DWORD size=0,error=location(L"system32",p,NULL,p?n:0,&size);
    if(error)SetLastError(error);
    return error?size:size-1;
}
