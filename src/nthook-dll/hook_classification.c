#include "lib-win32/process-image/application_search_interface.h"
/* Use the same system classifier as the launcher on the resolved path. */
#include "nthook-dll/hook.h"
BOOL nthook_dll_legacy_type(DWORD type,DWORD flags)
{
    return type==SCS_DOS_BINARY || type==SCS_WOW_BINARY || type==SCS_PIF_BINARY ||
        (type==SCS_OS216_BINARY && (flags&COMMON_PROTOCOL_NATIVE_HOOK_FORCE_DOS));
}
BOOL nthook_dll_legacy_image(PCWSTR application,DWORD flags)
{
    DWORD type;
    return application && GetBinaryTypeW(application,&type) && nthook_dll_legacy_type(type,flags);
}
static BOOL nthook_dll_regular_file(PCWSTR path,DWORD length)
{
    if(!length || length>=NTHOOK_DLL_COMMAND_CAPACITY)return FALSE;
    DWORD attrs=GetFileAttributesW(path);
    return attrs!=INVALID_FILE_ATTRIBUTES && !(attrs&FILE_ATTRIBUTE_DIRECTORY);
}

/* Output space: a full path followed by one copy of the input plus ".exe".
 * Return a view of the original tail, including its quoting and spacing. */
PCWSTR nthook_dll_image_tail(PCWSTR app,PCWSTR line,PWSTR path)
{
    PCWSTR first=line ? line+wcsspn(line,L" \t") : L"";
    BOOL quoted=*first==L'"';
    PCWSTR start=quoted ? first+1 : first;
    PCWSTR token=quoted ? wcschr(start,L'"') : start+wcscspn(start,L" \t");
    PCWSTR image=app ? app : start;
    PCWSTR end=app ? app+wcslen(app) : token;
    PWSTR name=path+NTHOOK_DLL_COMMAND_CAPACITY;
    /* A file selected by the caller has an independent argv[0]. */
    while(end && end>image) {
        size_t len=end-image;
        memcpy(name,image,len*sizeof(WCHAR));
        name[len]=0;
        if(!lib_win32_process_image_has_extension(name))memcpy(name+len,L".exe",sizeof(L".exe"));
        DWORD n=GetFullPathNameW(name,NTHOOK_DLL_COMMAND_CAPACITY,path,NULL);
        if(!nthook_dll_regular_file(path,n) && (wcspbrk(name,L"\\/:") ||
           !nthook_dll_regular_file(path,SearchPathW(NULL,name,NULL,NTHOOK_DLL_COMMAND_CAPACITY,path,NULL)))) {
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
