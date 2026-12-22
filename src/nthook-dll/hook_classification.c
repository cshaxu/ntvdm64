#include "lib-win32/process-image/application_search.h"
/* Use the same system classifier as the launcher on the resolved path. */
#include "nthook-dll/hook.h"
#include "lib-win32/process-image/native_image.h"
DWORD nthook_legacy_type(DWORD candidate,DWORD flags,DWORD *type)
{
    if(candidate!=SCS_DOS_BINARY && candidate!=SCS_WOW_BINARY && candidate!=SCS_PIF_BINARY &&
       !(candidate==SCS_OS216_BINARY && (flags & NATIVE_HOOK_FORCE_DOS)))
        return ERROR_NOT_SUPPORTED;
    *type=candidate;return ERROR_SUCCESS;
}
DWORD nthook_legacy_type_flags(PCWSTR application,DWORD flags,DWORD *type)
{
    DWORD candidate;
    if(!application || !type)return ERROR_INVALID_PARAMETER;
    if(!GetBinaryTypeW(application,&candidate))return GetLastError();
    return nthook_legacy_type(candidate,flags,type);
}
DWORD nthook_native_subsystem(HANDLE child,DWORD *subsystem)
{
    DWORD machine;
    return win32_native_process_image(child,&machine,subsystem);
}
static BOOL regular_file(PCWSTR path,DWORD length)
{
    if(!length || length>=NTHOOK_COMMAND_CAPACITY)return FALSE;
    DWORD attrs=GetFileAttributesW(path);
    return attrs!=INVALID_FILE_ATTRIBUTES && !(attrs&FILE_ATTRIBUTE_DIRECTORY);
}

/* Output space: a full path followed by one copy of the input plus ".exe".
 * Return a view of the original tail, including its quoting and spacing. */
PCWSTR nthook_image_tail(PCWSTR app,PCWSTR line,PWSTR path)
{
    PCWSTR first=line ? line+wcsspn(line,L" \t") : L"";
    BOOL quoted=*first==L'"';
    PCWSTR start=quoted ? first+1 : first;
    PCWSTR token=quoted ? wcschr(start,L'"') : start+wcscspn(start,L" \t");
    PCWSTR image=app ? app : start;
    PCWSTR end=app ? app+wcslen(app) : token;
    PWSTR name=path+NTHOOK_COMMAND_CAPACITY;
    /* A file selected by the caller has an independent argv[0]. */
    while(end && end>image) {
        size_t len=end-image;
        memcpy(name,image,len*sizeof(WCHAR));
        name[len]=0;
        if(!win32_image_has_extension(name))memcpy(name+len,L".exe",sizeof(L".exe"));
        DWORD n=GetFullPathNameW(name,NTHOOK_COMMAND_CAPACITY,path,NULL);
        if(!regular_file(path,n) && (wcspbrk(name,L"\\/:") ||
           !regular_file(path,SearchPathW(NULL,name,NULL,NTHOOK_COMMAND_CAPACITY,path,NULL)))) {
            if(app || quoted || !*end)return NULL;
            ++end;
            end+=wcscspn(end,L" \t");
            continue;
        }
        if(!app)token=end;
        else if(!quoted && !_wcsnicmp(first,path,wcslen(path)))token=first+wcslen(path);
        if(!token)return L"";
        PCWSTR tail=token+quoted;
        return tail+wcsspn(tail,L" \t");
    }
    return NULL;
}
