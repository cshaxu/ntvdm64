#include "session_arguments.h"
#include <errno.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>
BOOL ntcon_exe_frontend_session_resource(PCWSTR arg,UINT_PTR *resource){
    if(!resource || !arg || !iswxdigit(*arg))return FALSE;
    WCHAR *tail;
    errno=0;
    uint64_t parsed=_wcstoui64(arg,&tail,16);
    if(*tail || errno || !parsed || parsed>UINTPTR_MAX)return FALSE;
    *resource=(UINT_PTR)parsed;
    return TRUE;
}
