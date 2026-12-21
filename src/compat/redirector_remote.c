#include <windows.h>
/* No private remote RAP transport exists in this product. Rejected calls
   must leave caller storage and lengths intact, including on null input. */
DWORD __cdecl RxpTransactSmb(void *server,void *transport,void *in,DWORD inlen,
    void *data,DWORD size,void *out,DWORD capacity,void *reply,DWORD *length,BOOL anonymous)
{
    (void)server; (void)transport; (void)in; (void)inlen; (void)data; (void)size;
    (void)out; (void)capacity; (void)reply; (void)length; (void)anonymous;
    return ERROR_CALL_NOT_IMPLEMENTED;
}
DWORD __cdecl RxNetUserPasswordSet(void *server,void *user,void *previous,void *replacement)
{
    (void)server; (void)user; (void)previous; (void)replacement;
    return ERROR_CALL_NOT_IMPLEMENTED;
}
DWORD __cdecl GetLanmanSessionKey(void *server,void *buffer)
{
    (void)server; (void)buffer;
    return ERROR_CALL_NOT_IMPLEMENTED;
}
