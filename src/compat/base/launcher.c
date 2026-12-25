#include "../xp-abi/nt.h"
#include "../xp-abi/basemsg.h"
#include "compat/base/base_client_interface.h"
#include <wchar.h>

BOOL BaseDestroyVDMEnvironment(ANSI_STRING *ansi,UNICODE_STRING *wide)
{
    if(!wide || !ansi){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    if(ansi->Buffer)RtlFreeAnsiString(ansi);
    ZeroMemory(ansi,sizeof *ansi);
    if(wide->Buffer && !VirtualFree(wide->Buffer,0,MEM_RELEASE))return FALSE;
    ZeroMemory(wide,sizeof *wide);
    return TRUE;
}
static PWSTR compat_base_append_entry(PWSTR dst,PCWSTR src)
{
    BOOL list=!_wcsnicmp(src,L"PATH=",5);
    if(!list && _wcsnicmp(src,L"WINDIR=",7) && _wcsnicmp(src,L"SYSTEMROOT=",11)){
        size_t count=wcslen(src)+1;
        memcpy(dst,src,count*sizeof *src);return dst+count;
    }
    do{*dst++=*src;}while(*src++!=L'=');
    for(;;){
        size_t len=list?wcscspn(src,L";"):wcslen(src);
        WCHAR dos[MAX_PATH];
        memcpy(dst,src,len*sizeof *dst);
        dst[len]=0;
        DWORD count=len?GetShortPathNameW(dst,dos,MAX_PATH):0;
        if(count && count<MAX_PATH && count<=len){memcpy(dst,dos,count*sizeof *dst);dst+=count;}
        else dst+=len;
        src+=len;
        *dst++=*src;
        if(!*src++)return dst;
    }
}
BOOL BaseCreateVDMEnvironment(PWSTR input,ANSI_STRING *ansi,UNICODE_STRING *wide)
{
    if(!wide || !ansi){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    ZeroMemory(ansi,sizeof *ansi);ZeroMemory(wide,sizeof *wide);
    PWSTR env=input?input:GetEnvironmentStringsW();
    if(!env)return FALSE;
    PCWSTR end=env;
    while(*end)end+=wcslen(end)+1;
    size_t bytes=(end+1-env)*sizeof *env;
    DWORD error=ERROR_BAD_ENVIRONMENT;
    if(bytes<=MAXWORD){
        wide->MaximumLength=(USHORT)bytes;
        PWSTR cursor=wide->Buffer=VirtualAlloc(NULL,bytes,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
        if(!cursor)error=GetLastError();
        else{
            for(PCWSTR p=env;p<end;p+=wcslen(p)+1)cursor=compat_base_append_entry(cursor,p);
            wide->Length=(USHORT)((cursor+1-wide->Buffer)*sizeof *cursor);
            NTSTATUS rc=RtlUnicodeStringToAnsiString(ansi,wide,TRUE);
            error=NT_SUCCESS(rc)?0:RtlNtStatusToDosError(rc);
        }
    }
    if(!input)FreeEnvironmentStringsW(env);
    if(error){BaseDestroyVDMEnvironment(ansi,wide);SetLastError(error);}
    return !error;
}
