#include "include/guest_application.h"
#include "lib-win32/process-image/application_search.h"
#include <wchar.h>
#include <string.h>

typedef struct application_scope {
    compat_guest_drives *drives;
    PCWSTR paths;
} application_scope;

static DWORD image_probe(void *opaque,PCWSTR name,PWSTR output,DWORD capacity)
{
    application_scope *scope=opaque;
    PWSTR guest=NULL,host=NULL;
    DWORD error,attributes;
    size_t length;
    error=compat_guest_drives_resolve(scope->drives,name,&guest,&host);
    if(error)return error;
    attributes=GetFileAttributesW(host);
    if(attributes==INVALID_FILE_ATTRIBUTES)error=GetLastError();
    else if(attributes&FILE_ATTRIBUTE_DIRECTORY)error=ERROR_FILE_NOT_FOUND;
    else {
        length=wcslen(host);
        if(length>=capacity)error=ERROR_INSUFFICIENT_BUFFER;
        else memcpy(output,host,(length+1)*sizeof(WCHAR));
    }
    compat_guest_drives_free(guest);
    compat_guest_drives_free(host);
    return error;
}

static DWORD captured_path(void *opaque,PWSTR output,DWORD capacity)
{
    application_scope *scope=opaque;
    size_t length=scope->paths ? wcslen(scope->paths) : 0;
    if(!length)return 0;
    if(length>=MAXDWORD-1)return 0;
    if(capacity<=length)return (DWORD)length+1;
    memcpy(output,scope->paths,(length+1)*sizeof(WCHAR));
    return (DWORD)length;
}

DWORD compat_guest_application_resolve(compat_guest_drives *drives,PCWSTR image,
    PCWSTR paths,PWSTR output,DWORD capacity)
{
    application_scope scope={drives,paths};
    if(!drives){if(output && capacity)*output=0;return ERROR_INVALID_PARAMETER;}
    return win32_resolve_application_in(image,output,capacity,
        image_probe,captured_path,&scope);
}

DWORD compat_guest_application_command(compat_guest_drives *drives,PCWSTR command,
    PCWSTR paths,PWSTR *result)
{
    WCHAR image[32768],resolved[32768];
    PCWSTR cursor,tail;
    size_t image_chars=0,host_chars,tail_chars;
    BOOL quoted=FALSE;
    DWORD error;
    PWSTR output;
    if(!result)return ERROR_INVALID_PARAMETER;
    *result=NULL;
    if(!command || !*command)return ERROR_INVALID_PARAMETER;
    cursor=command+wcsspn(command,L" \t");
    /* argv[0] follows executable-name quoting, not argument backslash rules.
     * Quote characters cannot be part of a Windows file name. */
    while(*cursor && (quoted || (*cursor!=L' ' && *cursor!=L'\t'))){
        if(*cursor==L'"')quoted=!quoted;
        else {
            if(image_chars+1>=ARRAYSIZE(image))return ERROR_FILENAME_EXCED_RANGE;
            image[image_chars++]=*cursor;
        }
        ++cursor;
    }
    if(quoted || !image_chars)return ERROR_INVALID_NAME;
    image[image_chars]=0;
    tail=cursor;
    error=compat_guest_application_resolve(drives,image,paths,resolved,ARRAYSIZE(resolved));
    if(error)return error;
    host_chars=wcslen(resolved);tail_chars=wcslen(tail);
    if(host_chars+tail_chars+3>32768)return ERROR_FILENAME_EXCED_RANGE;
    output=HeapAlloc(GetProcessHeap(),0,(host_chars+tail_chars+3)*sizeof(WCHAR));
    if(!output)return ERROR_NOT_ENOUGH_MEMORY;
    output[0]=L'"';memcpy(output+1,resolved,host_chars*sizeof(WCHAR));
    output[host_chars+1]=L'"';
    memcpy(output+host_chars+2,tail,(tail_chars+1)*sizeof(WCHAR));
    *result=output;
    return 0;
}
