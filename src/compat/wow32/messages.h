#include "owner.h"
#include "wow_user_native_call.h"
#include "native_return.h"
#define WOW_MESSAGE(expr) WOW_NATIVE_RETURN(expr,return 0,__FUNCTION__)
static BOOL WINAPI get_msg(LPMSG m,HWND h,UINT a,UINT b)
{WOW_MESSAGE(GetMessageA(m,h,a,b));}
static LRESULT WINAPI send_msg(HWND h,UINT m,WPARAM p,LPARAM l)
{WOW_MESSAGE(SendMessageA(h,m,p,l));}
static BOOL WINAPI wait_msg(void)
{WOW_MESSAGE(WaitMessage());}
#undef WOW_MESSAGE
#undef GetMessage
#undef SendMessage
#define GetMessage get_msg
#define SendMessage send_msg
#define WaitMessage wait_msg
