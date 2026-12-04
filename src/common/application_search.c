#include "application_search.h"
#include "compat/include/application_search.h"
#include <wchar.h>
#include <string.h>

#define SEARCH_PATH_CHARS 32768u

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

DWORD common_resolve_application(PCWSTR image,PWSTR output,DWORD capacity)
{
    return compat_resolve_application_in(image,output,capacity,
        native_probe,native_path,NULL);
}
