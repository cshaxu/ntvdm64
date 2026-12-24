#include "owner.h"
#include "wow_user_native_call.h"
#include "native_return.h"
static BOOL WINAPI get_msg(LPMSG msg,HWND w,UINT lo,UINT hi)
{WOW_NATIVE_RETURN(GetMessageA(msg,w,lo,hi),return 0,__FUNCTION__)}
static LRESULT WINAPI send_msg(HWND w,UINT msg,WPARAM wp,LPARAM lp)
{WOW_NATIVE_RETURN(SendMessageA(w,msg,wp,lp),return 0,__FUNCTION__)}
static BOOL WINAPI wait_msg(void)
{WOW_NATIVE_RETURN(WaitMessage(),return 0,__FUNCTION__)}
static LRESULT WINAPI default_msg(HWND w,UINT msg,WPARAM wp,LPARAM lp)
{WOW_NATIVE_RETURN(DefWindowProcA(w,msg,wp,lp),return 0,__FUNCTION__)}
#undef DefWindowProc
#define DefWindowProc default_msg
#undef GetMessage
#undef SendMessage
#define GetMessage get_msg
#define SendMessage send_msg
#define WaitMessage wait_msg
