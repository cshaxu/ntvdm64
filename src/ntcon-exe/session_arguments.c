#include "session_arguments.h"
#include <errno.h>
#include <stdlib.h>
#include <wchar.h>

BOOL frontend_session_window(const WCHAR *text,uint64_t *value)
{
    if(!text || !value)return FALSE;
    if(*text==L'0' && (text[1]==L'x' || text[1]==L'X'))text+=2;
    if(!*text || text[wcsspn(text,L"0123456789ABCDEFabcdef")])return FALSE;
    errno=0;
    uint64_t number=wcstoull(text,NULL,16);
    if(errno==ERANGE)return FALSE;
    *value=number;
    return TRUE;
}

BOOL frontend_session_resource(const WCHAR *text,UINT_PTR *value)
{
    uint64_t number;
    if(!value || !frontend_session_window(text,&number) || !number || number>UINTPTR_MAX)return FALSE;
    *value=(UINT_PTR)number;
    return TRUE;
}
