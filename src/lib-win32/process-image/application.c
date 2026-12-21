#include "application.h"
#include "application_search.h"
#include <shellapi.h>

/* For "name/option" preserve the raw argument tail, including quoting. */
static PCWSTR argument_tail(PCWSTR line)
{
    if(*line!=L'"')return line+wcscspn(line,L" \t");
    PCWSTR quote=wcschr(line+1,L'"');
    return quote ? quote+1 : line+wcslen(line);
}

DWORD win32_resolve_command(PCWSTR *line,PCWSTR const *suffixes,PWSTR output,
    DWORD capacity,PWSTR normalized,size_t chars)
{
    PCWSTR first=*line+wcsspn(*line,L" \t");
    if(!*first)return ERROR_INVALID_PARAMETER;
    int count;
    PWSTR *argv=CommandLineToArgvW(first,&count);
    if(!argv)return GetLastError();
    DWORD status=ERROR_SUCCESS;
    PWSTR name=argv[0];
    *output=0;
    if(!count || !*name)status=ERROR_INVALID_PARAMETER;
    else {
        PWSTR slash=wcschr(name,L'/');
        if(slash && slash>name && slash-name<MAX_PATH && !wcspbrk(name,L"\\:")) {
            *slash=0;
            if(!win32_find_program(name,suffixes,output,capacity)) {
                if(swprintf_s(normalized,chars,L"%ls /%ls%ls",name,slash+1,argument_tail(first))<0)
                    status=ERROR_FILENAME_EXCED_RANGE;
                else *line=normalized;
            }
            *slash=L'/';
        }
        if(!*output)win32_find_program(name,suffixes,output,capacity);
    }
    LocalFree(argv);
    return status;
}
