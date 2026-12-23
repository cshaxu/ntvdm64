#include "session_arguments.h"
#include <errno.h>
#include <stdlib.h>
#include <wchar.h>

BOOL frontend_session_window(PCWSTR text,uint64_t *out) {
    if(!text || !out || !*text || !wcschr(L"0123456789abcdefABCDEF",*text))return FALSE;
    WCHAR *end;
    errno=0;
    uint64_t value=wcstoull(text,&end,16);
    if(errno || *end)return FALSE;
    *out=value;
    return TRUE;
}

BOOL frontend_session_resource(PCWSTR text,UINT_PTR *out) {
    uint64_t value;
    if(!out || !frontend_session_window(text,&value) || !value || value>UINTPTR_MAX)return FALSE;
    *out=(UINT_PTR)value;
    return TRUE;
}
