#include "owner_interface.h"
#include "native_return_interface.h"
void WINAPI compat_wow_idle_before_wait(void);
#define COMPAT_WOW_IDLE_WAIT(call) \
    compat_wow_idle_before_wait(); COMPAT_WOW_NATIVE_RETURN(call,return 0,__FUNCTION__)
static BOOL WINAPI compat_wow_get_msg(LPMSG msg,HWND w,UINT lo,UINT hi)
{COMPAT_WOW_IDLE_WAIT(GetMessageA(msg,w,lo,hi))}
static LRESULT WINAPI compat_wow_send_msg(HWND w,UINT msg,WPARAM wp,LPARAM lp)
{COMPAT_WOW_NATIVE_RETURN(SendMessageA(w,msg,wp,lp),return 0,__FUNCTION__)}
static BOOL WINAPI compat_wow_wait_msg(void)
{COMPAT_WOW_IDLE_WAIT(WaitMessage())}
static LRESULT WINAPI compat_wow_default_msg(HWND w,UINT msg,WPARAM wp,LPARAM lp)
{COMPAT_WOW_NATIVE_RETURN(DefWindowProcA(w,msg,wp,lp),return 0,__FUNCTION__)}
static LRESULT WINAPI compat_wow_frame_msg(HWND w,HWND client,UINT msg,WPARAM wp,LPARAM lp)
{COMPAT_WOW_NATIVE_RETURN(DefFrameProcA(w,client,msg,wp,lp),return 0,__FUNCTION__)}
#undef DefFrameProc
#define DefFrameProc compat_wow_frame_msg
#undef DefWindowProc
#define DefWindowProc compat_wow_default_msg
#undef GetMessage
#undef SendMessage
#define GetMessage compat_wow_get_msg
#define SendMessage compat_wow_send_msg
#define WaitMessage compat_wow_wait_msg
