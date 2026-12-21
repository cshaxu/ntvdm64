#include "owner.h"
#include "wow_user_native_call.h"
#define NATIVE(call) \
    wow_user_native_call c;DWORD err=GetLastError(); \
    if(!wow_user_native_call_begin(&c,NULL))return 0; \
    __try{SetLastError(err);result=(call);} \
    __finally{err=GetLastError(); \
        if(!wow_user_native_call_end(&c))wow_user_native_call_failed(__FUNCTION__,GetLastError()); \
        SetLastError(err);} \
    return result
static BOOL WINAPI get_msg(LPMSG m,HWND h,UINT a,UINT b)
{BOOL result;NATIVE(GetMessageA(m,h,a,b));}
static LRESULT WINAPI send_msg(HWND h,UINT m,WPARAM p,LPARAM l)
{LRESULT result;NATIVE(SendMessageA(h,m,p,l));}
static BOOL WINAPI wait_msg(void)
{BOOL result;NATIVE(WaitMessage());}
#undef GetMessage
#undef SendMessage
#define GetMessage get_msg
#define SendMessage send_msg
#define WaitMessage wait_msg
