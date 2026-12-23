#include "session_arguments.h"
#include <errno.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>
BOOL frontend_session_hex(PCWSTR arg,uint64_t *number){
    if(!number || !arg || !iswxdigit(*arg))return FALSE;
    WCHAR *tail;
    errno=0;
    uint64_t parsed=_wcstoui64(arg,&tail,16);
    if(*tail || errno)return FALSE;
    *number=parsed;
    return TRUE;
}
BOOL frontend_session_resource(PCWSTR arg,UINT_PTR *resource){
    uint64_t raw;
    if(!resource || !frontend_session_hex(arg,&raw) || !raw || raw>UINTPTR_MAX)return FALSE;
    *resource=(UINT_PTR)raw;
    return TRUE;
}
