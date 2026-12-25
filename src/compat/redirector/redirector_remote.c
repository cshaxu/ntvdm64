#include <windows.h>
/* Remote RAP is unavailable. Leave every input and output untouched. */
DWORD __cdecl RxpTransactSmb(void *host,void *route,void *params,DWORD nparams,void *bytes,
    DWORD nbytes,void *result,DWORD cap,void *reply,DWORD *used,BOOL guest)
{
    (void)host;(void)route;(void)params;(void)nparams;(void)bytes;(void)nbytes;
    (void)result;(void)cap;(void)reply;(void)used;(void)guest;
    return ERROR_CALL_NOT_IMPLEMENTED;
}
DWORD __cdecl RxNetUserPasswordSet(void *host,void *name,void *old,void *next)
{
    (void)host;(void)name;(void)old;(void)next;
    return ERROR_CALL_NOT_IMPLEMENTED;
}
DWORD __cdecl GetLanmanSessionKey(void *host,void *out)
{
    (void)host;(void)out;
    return ERROR_CALL_NOT_IMPLEMENTED;
}
