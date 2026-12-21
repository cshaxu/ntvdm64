#include "compat/include/console_graphics.h"
#include "compat/include/console_text.h"
#include "compat/private/conapi.h"

/* Keep production capture and mutation. Only the asynchronous sink is replaced. */
static ntvdm_console_graphics *current;
static worker_base_publication_capture_fn capture_frame;
static void *source;
static unsigned notifications;
ntvdm_console_graphics *ntvdm_console_graphics_context(void){return current;}
DWORD worker_base_publication_set_capture(worker_base_publication *p,worker_base_publication_capture_fn fn,void *ctx)
{
    (void)p;capture_frame=fn;source=ctx;return 0;
}
DWORD worker_base_publication_signal(worker_base_publication *p)
{
    (void)p;++notifications;return 0;
}
BOOL ntvdm_console_video_async(BOOL active){(void)active;return TRUE;}
BOOL ntvdm_console_publish_video(const console_video_description *d,const void *p,size_t n)
{ return !d && !p && !n; }

static HANDLE make_surface(BITMAPINFO *bitmap,DWORD length,DWORD usage,BYTE **pixels,HANDLE *mutex)
{
    CONSOLE_GRAPHICS_BUFFER_INFO info={length,bitmap,usage};
    HANDLE h=MvdmCreateConsoleScreenBuffer(0,0,NULL,CONSOLE_GRAPHICS_BUFFER,&info);
    *pixels=info.lpBitMap;*mutex=info.hMutex;
    return h;
}
