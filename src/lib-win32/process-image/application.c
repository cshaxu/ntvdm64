#include "application_interface.h"
#include "application_search_interface.h"
#include <shellapi.h>

/* For "name/option" preserve the raw argument tail, including quoting. */
static PCWSTR lib_win32_process_image_argument_tail(PCWSTR line)
{
    if(*line!=L'"')return line+wcscspn(line,L" \t");
    PCWSTR quote=wcschr(line+1,L'"');
    return quote ? quote+1 : line+wcslen(line);
}

DWORD lib_win32_process_image_resolve_command(PCWSTR *line,PCWSTR const *suffixes,PWSTR out_path,
    DWORD capacity,PWSTR out_normalized,size_t chars)
{
    PCWSTR first=*line+wcsspn(*line,L" \t");
    if(!*first)return ERROR_INVALID_PARAMETER;
    int count;
    PWSTR *argv=CommandLineToArgvW(first,&count);
    if(!argv)return GetLastError();
    DWORD status=ERROR_SUCCESS;
    PWSTR name=argv[0];
    *out_path=0;
    if(!count || !*name)status=ERROR_INVALID_PARAMETER;
    else {
        PWSTR slash=wcschr(name,L'/');
        if(slash && slash>name && slash-name<MAX_PATH && !wcspbrk(name,L"\\:")) {
            *slash=0;
            if(!lib_win32_process_image_find_program(name,suffixes,out_path,capacity)) {
                if(swprintf_s(out_normalized,chars,L"%ls /%ls%ls",name,slash+1,lib_win32_process_image_argument_tail(first))<0)
                    status=ERROR_FILENAME_EXCED_RANGE;
                else *line=out_normalized;
            }
            *slash=L'/';
        }
        if(!*out_path)lib_win32_process_image_find_program(name,suffixes,out_path,capacity);
    }
    LocalFree(argv);
    return status;
}
