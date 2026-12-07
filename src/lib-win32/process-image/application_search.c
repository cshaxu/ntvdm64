#include "application_search.h"
#include <wchar.h>
#include <string.h>

#define SEARCH_PATH_CHARS 32768u

static BOOL has_extension(PCWSTR image)
{
    PCWSTR dot=wcsrchr(image,L'.'),slash=wcsrchr(image,L'\\');
    PCWSTR forward=wcsrchr(image,L'/');
    if(forward && (!slash || forward>slash))slash=forward;
    return dot && (!slash || dot>slash);
}

static DWORD search_directory(PCWSTR directory,PCWSTR image,PWSTR output,DWORD capacity,
    win32_application_probe probe,void *context)
{
    static PCWSTR const suffixes[]={L".com",L".exe",L".bat",L".pif"};
    WCHAR candidate[SEARCH_PATH_CHARS];
    size_t dir=directory ? wcslen(directory) : 0u,length=wcslen(image),suffix;
    BOOL extension=has_extension(image);
    unsigned int index,count=extension ? 1u : ARRAYSIZE(suffixes);
    DWORD error;
    for(index=0;index<count;++index) {
        PCWSTR append=extension ? L"" : suffixes[index];
        suffix=wcslen(append);
        if(dir+length+suffix+2u>ARRAYSIZE(candidate))return ERROR_FILENAME_EXCED_RANGE;
        if(dir){memcpy(candidate,directory,dir*sizeof(WCHAR));candidate[dir++]=L'\\';}
        memcpy(candidate+dir,image,length*sizeof(WCHAR));
        memcpy(candidate+dir+length,append,(suffix+1u)*sizeof(WCHAR));
        error=probe(context,candidate,output,capacity);
        if(!error)return ERROR_SUCCESS;
        output[0]=0;
        if(error!=ERROR_FILE_NOT_FOUND && error!=ERROR_PATH_NOT_FOUND)return error;
        if(dir)--dir;
    }
    return ERROR_FILE_NOT_FOUND;
}

DWORD win32_resolve_application_in(PCWSTR image,PWSTR output,DWORD capacity,
    win32_application_probe probe,win32_application_path get_path,void *context)
{
    DWORD error,length,read;
    PWSTR path,entry,next;
    size_t chars;
    if(!output || !capacity)return ERROR_INVALID_PARAMETER;
    output[0]=0;
    if(!image || !*image || !probe || !get_path)return ERROR_INVALID_PARAMETER;
    error=search_directory(NULL,image,output,capacity,probe,context);
    if(error!=ERROR_FILE_NOT_FOUND)return error;
    if(wcschr(image,L'\\') || wcschr(image,L'/') || wcschr(image,L':'))
        return has_extension(image) ? error : probe(context,image,output,capacity);
    length=get_path(context,NULL,0);
    if(!length)return has_extension(image) ? error : probe(context,image,output,capacity);
    path=HeapAlloc(GetProcessHeap(),0,(size_t)length*sizeof(WCHAR));
    if(!path)return ERROR_NOT_ENOUGH_MEMORY;
    read=get_path(context,path,length);
    if(!read || read>=length) {
        error=read ? ERROR_INSUFFICIENT_BUFFER : ERROR_FILE_NOT_FOUND;
        goto done;
    }
    entry=path;
    do {
        next=wcschr(entry,L';');
        if(next)*next=0;
        chars=wcslen(entry);
        if(chars>=2u && entry[0]==L'"' && entry[chars-1u]==L'"') {
            entry[chars-1u]=0;++entry;
        }
        error=search_directory(entry,image,output,capacity,probe,context);
        if(error!=ERROR_FILE_NOT_FOUND)break;
        entry=next ? next+1 : NULL;
    }while(entry);
done:
    HeapFree(GetProcessHeap(),0,path);
    if(error==ERROR_FILE_NOT_FOUND && !has_extension(image))
        return probe(context,image,output,capacity);
    return error;
}

static DWORD native_probe(void *context,PCWSTR candidate,PWSTR output,DWORD capacity)
{
    WCHAR absolute[SEARCH_PATH_CHARS];
    DWORD characters,attributes;
    (void)context;
    /* Preserve drive-relative X:foo without searching. */
    characters=GetFullPathNameW(candidate,ARRAYSIZE(absolute),absolute,NULL);
    if(!characters)return GetLastError();
    if(characters>=ARRAYSIZE(absolute))return ERROR_FILENAME_EXCED_RANGE;
    attributes=GetFileAttributesW(absolute);
    if(attributes==INVALID_FILE_ATTRIBUTES)return GetLastError();
    if(attributes&FILE_ATTRIBUTE_DIRECTORY)return ERROR_FILE_NOT_FOUND;
    if(characters>=capacity)return ERROR_INSUFFICIENT_BUFFER;
    memcpy(output,absolute,(characters+1u)*sizeof(WCHAR));
    return ERROR_SUCCESS;
}

static DWORD native_path(void *context,PWSTR output,DWORD capacity)
{
    (void)context;
    return GetEnvironmentVariableW(L"PATH",output,capacity);
}

DWORD win32_resolve_application(PCWSTR image,PWSTR output,DWORD capacity)
{
    return win32_resolve_application_in(image,output,capacity,
        native_probe,native_path,NULL);
}

static DWORD explicit_path(void *context, PWSTR output, DWORD capacity)
{
    PCWSTR path = context ? context : L"";
    size_t count = wcslen(path) + 1u;
    if (count == 1u) return 0;
    if (count > capacity) return (DWORD)count;
    memcpy(output, path, count * sizeof(WCHAR));
    return (DWORD)(count - 1u);
}

DWORD win32_resolve_application_with_path(PCWSTR image, PCWSTR paths,
    PWSTR output, DWORD capacity)
{
    return win32_resolve_application_in(image, output, capacity,
        native_probe, explicit_path, (void *)paths);
}
