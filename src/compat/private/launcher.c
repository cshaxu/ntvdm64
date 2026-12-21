#include <nt.h>
#include <basemsg.h>
#include "compat/include/base_client.h"
#include <wchar.h>

/* A nested launch may temporarily advertise an authenticated logical console.
 * Only the launching thread observes that override. Never modify the host PEB. */
launcher_context *launcher_current(void)
{
    static __declspec(thread) launcher_scope parameters;
    static __declspec(thread) launcher_context view;
    if(!view.ProcessParameters) {
        parameters.ConsoleHandle=GetConsoleCP() ? (HANDLE)1 : NULL;
        view.ProcessParameters=&parameters;
    }
    return &view;
}

BOOL BaseDestroyVDMEnvironment(ANSI_STRING *a,UNICODE_STRING *w)
{
    if(!a || !w) { SetLastError(ERROR_INVALID_PARAMETER);return FALSE; }
    if(a->Buffer)RtlFreeAnsiString(a);
    if(w->Buffer && !VirtualFree(w->Buffer,0,MEM_RELEASE))return FALSE;
    *a=(ANSI_STRING){0};*w=(UNICODE_STRING){0};
    return TRUE;
}

/* Preserve ordering, duplicates, drive slots and empty PATH components. */
static void project_entry(PWSTR row)
{
    BOOL list=!_wcsnicmp(row,L"PATH=",5);
    if(!list && _wcsnicmp(row,L"SYSTEMROOT=",11) && _wcsnicmp(row,L"WINDIR=",7))return;
    PWSTR from=wcschr(row,L'=')+1,to=from;
    for(;;) {
        PWSTR end=list ? wcschr(from,L';') : NULL;
        if(end)*end=0;
        size_t n=wcslen(from);
        WCHAR path[MAX_PATH];
        DWORD k=n ? GetShortPathNameW(from,path,ARRAYSIZE(path)):0;
        if(k && k<ARRAYSIZE(path) && k<=n) {memcpy(to,path,k*sizeof(WCHAR));to+=k;}
        else {memmove(to,from,n*sizeof(WCHAR));to+=n;}
        if(!end)break;
        *to++=L';';from=end+1;
    }
    *to=0;
}

BOOL BaseCreateVDMEnvironment(PWSTR input,ANSI_STRING *a,UNICODE_STRING *w)
{
    if(!a || !w) {SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    *a=(ANSI_STRING){0};*w=(UNICODE_STRING){0};
    PWSTR snapshot=input?NULL:GetEnvironmentStringsW();
    PCWSTR src=input?input:snapshot;
    if(!src)return FALSE;
    DWORD error=0;
    size_t units=1;
    for(PCWSTR p=src;*p;p+=wcslen(p)+1)units+=wcslen(p)+1;
    if(units>USHRT_MAX/sizeof(WCHAR))error=ERROR_BAD_ENVIRONMENT;
    else {
        w->MaximumLength=(USHORT)(units*sizeof(WCHAR));
        w->Buffer=VirtualAlloc(NULL,w->MaximumLength,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
        if(!w->Buffer)error=GetLastError();
        else {
            PWSTR dst=w->Buffer;
            for(;*src;) {
                size_t n=wcslen(src)+1;
                memcpy(dst,src,n*sizeof(WCHAR));src+=n;
                project_entry(dst);dst+=wcslen(dst)+1;
            }
            *dst++=0;
            w->Length=(USHORT)((dst-w->Buffer)*sizeof(WCHAR));
            NTSTATUS status=RtlUnicodeStringToAnsiString(a,w,TRUE);
            if(!NT_SUCCESS(status))error=RtlNtStatusToDosError(status);
        }
    }
    if(snapshot)FreeEnvironmentStringsW(snapshot);
    if(error){BaseDestroyVDMEnvironment(a,w);SetLastError(error);return FALSE;}
    return TRUE;
}
