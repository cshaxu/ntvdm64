#include "application_search_interface.h"

/* Resolve before checking attributes. A miss must continue the search even
 * when its absolute spelling is longer than the caller's buffer. */
static DWORD lib_win32_process_image_lookup(PCWSTR candidate,PWSTR output,DWORD capacity)
{
    DWORD n=GetFullPathNameW(candidate,capacity,output,NULL);
    if(!n)return GetLastError();
    if(n>=capacity && n>32768)return ERROR_FILENAME_EXCED_RANGE;
    DWORD attrs=GetFileAttributesW(n<capacity ? output : candidate);
    if(attrs==INVALID_FILE_ATTRIBUTES)return GetLastError();
    if(attrs&FILE_ATTRIBUTE_DIRECTORY)return ERROR_FILE_NOT_FOUND;
    if(n>=capacity)return ERROR_INSUFFICIENT_BUFFER;
    return ERROR_SUCCESS;
}

static DWORD lib_win32_process_image_search_dir(PCWSTR dir,size_t len,PCWSTR name,size_t chars,
    PCWSTR const *suffixes,PWSTR output,DWORD capacity)
{
    WCHAR file[32768];
    if(len+chars+2>ARRAYSIZE(file))return ERROR_FILENAME_EXCED_RANGE;
    if(len) {
        CopyMemory(file,dir,len*sizeof(WCHAR));
        file[len++]=L'\\';
    }
    CopyMemory(file+len,name,chars*sizeof(WCHAR));
    for(;*suffixes;++suffixes) {
        size_t count=wcslen(*suffixes)+1;
        if(len+chars+count>ARRAYSIZE(file))return ERROR_FILENAME_EXCED_RANGE;
        CopyMemory(file+len+chars,*suffixes,count*sizeof(WCHAR));
        DWORD status=lib_win32_process_image_lookup(file,output,capacity);
        if(status!=ERROR_FILE_NOT_FOUND && status!=ERROR_PATH_NOT_FOUND)return status;
    }
    return ERROR_FILE_NOT_FOUND;
}

static DWORD lib_win32_process_image_search_env(PCWSTR image,size_t chars,PCWSTR const *suffixes,PWSTR out,DWORD cap)
{
    DWORD size=GetEnvironmentVariableW(L"PATH",NULL,0);
    if(!size)return ERROR_FILE_NOT_FOUND;
    PWSTR path=HeapAlloc(GetProcessHeap(),0,size*sizeof(WCHAR));
    if(!path)return ERROR_NOT_ENOUGH_MEMORY;
    DWORD n=GetEnvironmentVariableW(L"PATH",path,size);
    DWORD error=n>=size ? ERROR_INSUFFICIENT_BUFFER : ERROR_FILE_NOT_FOUND;
    PCWSTR entry=path;
    while(n && error==ERROR_FILE_NOT_FOUND && entry) {
        size_t len=wcscspn(entry,L";");
        PCWSTR next=entry[len] ? entry+len+1 : NULL;
        if(len>=2 && *entry==L'"' && entry[len-1]==L'"'){++entry;len-=2;}
        error=lib_win32_process_image_search_dir(entry,len,image,chars,suffixes,out,cap);
        entry=next;
    }
    HeapFree(GetProcessHeap(),0,path);
    return error;
}

DWORD lib_win32_process_image_find_program(PCWSTR image,PCWSTR const *suffixes,PWSTR out_path,DWORD capacity)
{
    static PCWSTR const literal[]={L"",NULL};
    if(!out_path || !capacity)return ERROR_INVALID_PARAMETER;
    *out_path=0;
    if(!image || !*image || !suffixes)return ERROR_INVALID_PARAMETER;
    size_t chars=wcslen(image);
    if(lib_win32_process_image_has_extension(image))suffixes=literal;
    DWORD status=lib_win32_process_image_search_dir(NULL,0,image,chars,suffixes,out_path,capacity);
    if(status==ERROR_FILE_NOT_FOUND && !wcspbrk(image,L"\\/:"))
        status=lib_win32_process_image_search_env(image,chars,suffixes,out_path,capacity);
    if(status==ERROR_FILE_NOT_FOUND && suffixes!=literal)status=lib_win32_process_image_lookup(image,out_path,capacity);
    if(status)*out_path=0;
    return status;
}
