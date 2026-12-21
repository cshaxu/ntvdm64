#include "compat/include/console_file.h"
#include "compat/include/console_endpoint.h"
#include "compat/include/host_context.h"

static HANDLE open_console(BOOL input,DWORD disposition,LPSECURITY_ATTRIBUTES sa)
{
    compat_host_context *host=compat_host_context_current();
    compat_console_endpoint *e=host?host->console_endpoint:NULL;
    if(!e||disposition!=OPEN_EXISTING){
        SetLastError(e?ERROR_INVALID_PARAMETER:ERROR_INVALID_HANDLE);
        return INVALID_HANDLE_VALUE;
    }
    HANDLE source=input?e->input_identity:e->output_identity;
    HANDLE process=GetCurrentProcess(),result;
    return DuplicateHandle(process,source,process,&result,0,sa&&sa->bInheritHandle,
        DUPLICATE_SAME_ACCESS)?result:INVALID_HANDLE_VALUE;
}

HANDLE WINAPI MvdmCreateFileW(PCWSTR name,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES sa,
    DWORD disposition,DWORD flags,HANDLE prototype)
{
    if(name){
        if(!_wcsicmp(name,L"CONIN$"))return open_console(TRUE,disposition,sa);
        if(!_wcsicmp(name,L"CONOUT$"))return open_console(FALSE,disposition,sa);
        if(!_wcsicmp(name,L"CON"))return open_console((access&GENERIC_READ)!=0,disposition,sa);
    }
    return CreateFileW(name,access,share,sa,disposition,flags,prototype);
}
HANDLE WINAPI MvdmCreateFileA(PCSTR name,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES sa,
    DWORD disposition,DWORD flags,HANDLE prototype)
{
    if(name){
        if(!_stricmp(name,"CONIN$"))return open_console(TRUE,disposition,sa);
        if(!_stricmp(name,"CONOUT$"))return open_console(FALSE,disposition,sa);
        if(!_stricmp(name,"CON"))return open_console((access&GENERIC_READ)!=0,disposition,sa);
    }
    return CreateFileA(name,access,share,sa,disposition,flags,prototype);
}
