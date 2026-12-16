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

static DWORD search_directory(PCWSTR directory,size_t dir,PCWSTR image,size_t length,
    BOOL extension,PWSTR output,DWORD capacity,win32_application_probe probe,void *context)
{
    static const WCHAR suffixes[][5]={L".com",L".exe",L".bat",L".pif"};
    WCHAR candidate[SEARCH_PATH_CHARS];
    unsigned int index,count=extension ? 1u : ARRAYSIZE(suffixes);
    DWORD error;
    if(dir+length+(extension ? 0 : ARRAYSIZE(suffixes[0])-1)+2u>ARRAYSIZE(candidate))
        return ERROR_FILENAME_EXCED_RANGE;
    if(dir){memcpy(candidate,directory,dir*sizeof(WCHAR));candidate[dir++]=L'\\';}
    memcpy(candidate+dir,image,(length+1)*sizeof(WCHAR));
    for(index=0;index<count;++index) {
        if(!extension)memcpy(candidate+dir+length,suffixes[index],sizeof(suffixes[index]));
        error=probe(context,candidate,output,capacity);
        if(!error)return ERROR_SUCCESS;
        output[0]=0;
        if(error!=ERROR_FILE_NOT_FOUND && error!=ERROR_PATH_NOT_FOUND)return error;
    }
    return ERROR_FILE_NOT_FOUND;
}

static DWORD search_path(PCWSTR entry,PCWSTR image,size_t image_chars,BOOL extension,
    PWSTR output,DWORD capacity,win32_application_probe probe,void *context)
{
    DWORD error;
    PCWSTR next;
    size_t chars;
    /* Borrowed lists can be read-only. Split without writing terminators. */
    do {
        next=wcschr(entry,L';');
        chars=next ? (size_t)(next-entry) : wcslen(entry);
        if(chars>=2u && entry[0]==L'"' && entry[chars-1u]==L'"') {
            chars-=2u;++entry;
        }
        error=search_directory(entry,chars,image,image_chars,extension,output,capacity,probe,context);
        if(error!=ERROR_FILE_NOT_FOUND || !next)return error;
        entry=next+1;
    }while(TRUE);
}

static DWORD resolve(PCWSTR image,PWSTR output,DWORD capacity,
    win32_application_probe probe,void *context,win32_application_path get_path,PCWSTR entry)
{
    DWORD error,length,read;
    PWSTR path=NULL;
    size_t image_chars;
    BOOL extension;
    if(!output || !capacity)return ERROR_INVALID_PARAMETER;
    output[0]=0;
    if(!image || !*image || !probe || (!get_path && !entry))return ERROR_INVALID_PARAMETER;
    extension=has_extension(image);
    image_chars=wcslen(image);
    error=search_directory(NULL,0,image,image_chars,extension,output,capacity,probe,context);
    if(error!=ERROR_FILE_NOT_FOUND)return error;
    if(wcschr(image,L'\\') || wcschr(image,L'/') || wcschr(image,L':'))
        return extension ? error : probe(context,image,output,capacity);
    if(get_path) {
        length=get_path(context,NULL,0);
        if(!length)goto done;
        path=HeapAlloc(GetProcessHeap(),0,(size_t)length*sizeof(WCHAR));
        if(!path)return ERROR_NOT_ENOUGH_MEMORY;
        read=get_path(context,path,length);
        if(!read || read>=length) {
            error=read ? ERROR_INSUFFICIENT_BUFFER : ERROR_FILE_NOT_FOUND;
            goto done;
        }
        entry=path;
    } else if(!*entry)goto done;
    error=search_path(entry,image,image_chars,extension,output,capacity,probe,context);
done:
    if(path)HeapFree(GetProcessHeap(),0,path);
    if(error==ERROR_FILE_NOT_FOUND && !extension)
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

DWORD win32_resolve_application_in(PCWSTR image,PWSTR output,DWORD capacity,
    win32_application_probe probe,win32_application_path get_path,void *context)
{
    return resolve(image,output,capacity,probe,context,get_path,NULL);
}

DWORD win32_resolve_application_on_path(PCWSTR image,PCWSTR paths,PWSTR output,DWORD capacity,
    win32_application_probe probe,void *context)
{
    return resolve(image,output,capacity,probe,context,NULL,paths ? paths : L"");
}

DWORD win32_resolve_application_with_path(PCWSTR image, PCWSTR paths,
    PWSTR output, DWORD capacity)
{
    return win32_resolve_application_on_path(image,paths,output,capacity,native_probe,NULL);
}
