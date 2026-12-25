#include "compat/include/console_graphics.h"
#include "compat/include/console_text.h"
#include "compat/xp-abi/conapi.h"

/* Keep production capture and mutation. Only the asynchronous sink is replaced. */
static compat_console_graphics *compat_console_test_current;
static compat_console_worker_base_publication_capture_fn compat_console_test_capture_frame;
static void *compat_console_test_source;
static unsigned compat_console_test_notifications;
compat_console_graphics *compat_console_graphics_context(void){return compat_console_test_current;}
DWORD compat_console_worker_base_publication_set_capture(compat_console_worker_base_publication *p,compat_console_worker_base_publication_capture_fn fn,void *ctx)
{
    (void)p;compat_console_test_capture_frame=fn;compat_console_test_source=ctx;return 0;
}
DWORD compat_console_worker_base_publication_signal(compat_console_worker_base_publication *p)
{
    (void)p;++compat_console_test_notifications;return 0;
}
BOOL ntvdm_console_video_async(BOOL active){(void)active;return TRUE;}
BOOL compat_console_publish_video(const compat_console_video_description *d,const void *p,size_t n)
{ return !d && !p && !n; }

static HANDLE compat_console_test_make_surface(BITMAPINFO *bitmap,DWORD length,DWORD usage,BYTE **pixels,HANDLE *mutex)
{
    CONSOLE_GRAPHICS_BUFFER_INFO info={length,bitmap,usage};
    HANDLE h=MvdmCreateConsoleScreenBuffer(0,0,NULL,CONSOLE_GRAPHICS_BUFFER,&info);
    *pixels=info.lpBitMap;*mutex=info.hMutex;
    return h;
}
