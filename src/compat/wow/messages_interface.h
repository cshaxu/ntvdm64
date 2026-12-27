#include "owner_interface.h"
#include "wow_user_native_call_interface.h"
#include "native_return_interface.h"
void WINAPI compat_wow_idle_before_wait(void);
static BOOL WINAPI compat_wow_get_msg(LPMSG msg,HWND w,UINT lo,UINT hi)
{
    compat_wow_idle_before_wait();
    COMPAT_WOW_NATIVE_RETURN(GetMessageA(msg,w,lo,hi),return 0,__FUNCTION__)
}
static LRESULT WINAPI compat_wow_send_msg(HWND w,UINT msg,WPARAM wp,LPARAM lp)
{COMPAT_WOW_NATIVE_RETURN(SendMessageA(w,msg,wp,lp),return 0,__FUNCTION__)}
static BOOL WINAPI compat_wow_wait_msg(void)
{
    compat_wow_idle_before_wait();
    COMPAT_WOW_NATIVE_RETURN(WaitMessage(),return 0,__FUNCTION__)
}
static LRESULT WINAPI compat_wow_default_msg(HWND w,UINT msg,WPARAM wp,LPARAM lp)
{COMPAT_WOW_NATIVE_RETURN(DefWindowProcA(w,msg,wp,lp),return 0,__FUNCTION__)}
#undef DefWindowProc
#define DefWindowProc compat_wow_default_msg
#undef GetMessage
#undef SendMessage
#define GetMessage compat_wow_get_msg
#define SendMessage compat_wow_send_msg
#define WaitMessage compat_wow_wait_msg
