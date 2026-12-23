#include "compat/include/console_file.h"
#include "compat/include/console_endpoint.h"

static HANDLE open_device(BOOL input,LPSECURITY_ATTRIBUTES attrs,DWORD how)
{
    compat_console_endpoint *ctx=compat_console_current();
    if(!ctx || how!=OPEN_EXISTING){
        SetLastError(ctx?ERROR_INVALID_PARAMETER:ERROR_INVALID_HANDLE);
        return INVALID_HANDLE_VALUE;
    }
    HANDLE copy,self=GetCurrentProcess(),id=input?ctx->input_identity:ctx->output_identity;
    if(!DuplicateHandle(self,id,self,&copy,0,attrs && attrs->bInheritHandle,DUPLICATE_SAME_ACCESS))
        return INVALID_HANDLE_VALUE;
    return copy;
}
HANDLE WINAPI MvdmCreateFileW(PCWSTR path,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES attrs,DWORD how,DWORD flags,HANDLE src)
{
    if(path && !_wcsicmp(path,L"CON"))return open_device(!!(access&GENERIC_READ),attrs,how);
    if(path && !_wcsicmp(path,L"CONOUT$"))return open_device(FALSE,attrs,how);
    if(path && !_wcsicmp(path,L"CONIN$"))return open_device(TRUE,attrs,how);
    return CreateFileW(path,access,share,attrs,how,flags,src);
}
HANDLE WINAPI MvdmCreateFileA(PCSTR path,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES attrs,DWORD how,DWORD flags,HANDLE src)
{
    if(path && !_stricmp(path,"CON"))return open_device(!!(access&GENERIC_READ),attrs,how);
    if(path && !_stricmp(path,"CONOUT$"))return open_device(FALSE,attrs,how);
    if(path && !_stricmp(path,"CONIN$"))return open_device(TRUE,attrs,how);
    return CreateFileA(path,access,share,attrs,how,flags,src);
}
