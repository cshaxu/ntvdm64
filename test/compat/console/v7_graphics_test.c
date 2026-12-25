#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "conapi.h"
#include "compat/include/console_graphics.h"
#undef CreateConsoleScreenBuffer
#undef CloseHandle

#define COMPAT_CONSOLE_TEST_CHECK(x) do { if (!(x)) { printf("FAIL line %d error %lu\n",__LINE__,GetLastError()); return 1; } } while (0)

static compat_console_graphics *compat_console_test_graphics;
static unsigned compat_console_test_signals;
static compat_console_worker_base_publication_capture_fn compat_console_test_capture_fn;
static void *compat_console_test_capture_context;
compat_console_graphics *compat_console_graphics_context(void) { return compat_console_test_graphics; }
BOOL compat_console_publish_video(const compat_console_video_description *d,const void *p,size_t n)
{ (void)d;(void)p;(void)n;return TRUE; }
BOOL ntvdm_console_video_async(BOOL active) { (void)active;return TRUE; }
DWORD compat_console_worker_base_publication_set_capture(compat_console_worker_base_publication *p,compat_console_worker_base_publication_capture_fn f,void *c)
{ (void)p;compat_console_test_capture_fn=f;compat_console_test_capture_context=c;return 0; }
DWORD compat_console_worker_base_publication_signal(compat_console_worker_base_publication *p)
{ (void)p;++compat_console_test_signals;return 0; }
HANDLE WINAPI MvdmCreateConsoleScreenBuffer(DWORD,DWORD,const SECURITY_ATTRIBUTES *,DWORD,void *);
BOOL WINAPI MvdmCloseConsoleHandle(HANDLE);

int main(void)
{
    struct { BITMAPINFOHEADER header; WORD indices[256]; } bitmap={0};
    CONSOLE_GRAPHICS_BUFFER_INFO info={0};
    SMALL_RECT full={0,0,7,5}, partial={0,0,0,0};
    BYTE mask[256], *pixels;
    HANDLE output;
    unsigned i, count;
    compat_console_test_graphics=compat_console_graphics_create();COMPAT_CONSOLE_TEST_CHECK(compat_console_test_graphics);
    COMPAT_CONSOLE_TEST_CHECK(!compat_console_graphics_attach_publisher(compat_console_test_graphics,(compat_console_worker_base_publication *)1));
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_capture_fn && compat_console_test_capture_context==compat_console_test_graphics);
    bitmap.header.biSize=sizeof(bitmap.header);bitmap.header.biWidth=8;
    bitmap.header.biHeight=-6;bitmap.header.biPlanes=1;bitmap.header.biBitCount=8;
    bitmap.header.biCompression=BI_RGB;bitmap.header.biSizeImage=48;
    for(i=0;i<256;++i)bitmap.indices[i]=(WORD)i;
    info.dwBitMapInfoLength=sizeof(bitmap);info.lpBitMapInfo=(BITMAPINFO *)&bitmap;
    info.dwUsage=DIB_PAL_COLORS;
    output=MvdmCreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_GRAPHICS_BUFFER,&info);
    COMPAT_CONSOLE_TEST_CHECK(output!=INVALID_HANDLE_VALUE && info.lpBitMap && info.hMutex);
    pixels=info.lpBitMap;memset(pixels,0x35,48);
    memset(mask,0xff,128);memset(mask+128,0,128);mask[0]=0x7f;
    compat_console_graphics_v7_pointer(mask,2,1,TRUE);
    COMPAT_CONSOLE_TEST_CHECK(pixels[10]==0x35); /* no pointer until the first complete body */
    COMPAT_CONSOLE_TEST_CHECK(compat_console_graphics_invalidate(output,&full)==1);
    compat_console_graphics_v7_pointer(mask,2,1,TRUE);COMPAT_CONSOLE_TEST_CHECK(pixels[10]==0);
    void *frame=(void *)1;SIZE_T bytes=1;
    COMPAT_CONSOLE_TEST_CHECK(!compat_console_test_capture_fn(compat_console_test_capture_context,&frame,&bytes) && !frame && !bytes);
    count=compat_console_test_signals;ntvdm_console_graphics_begin_update();COMPAT_CONSOLE_TEST_CHECK(pixels[10]==0x35);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_graphics_invalidate(output,&partial)==1 && compat_console_test_signals==count);
    compat_console_graphics_v7_pointer(mask,2,1,TRUE);COMPAT_CONSOLE_TEST_CHECK(pixels[10]==0 && compat_console_test_signals==count);
    ntvdm_console_graphics_end_update();COMPAT_CONSOLE_TEST_CHECK(compat_console_test_signals==count+1);
    ntvdm_console_graphics_begin_update();ntvdm_console_graphics_begin_update();
    count=compat_console_test_signals;COMPAT_CONSOLE_TEST_CHECK(compat_console_graphics_invalidate(output,&partial)==1);
    ntvdm_console_graphics_end_update();COMPAT_CONSOLE_TEST_CHECK(compat_console_test_signals==count);
    ntvdm_console_graphics_end_update();COMPAT_CONSOLE_TEST_CHECK(compat_console_test_signals==count+1);
    COMPAT_CONSOLE_TEST_CHECK(MvdmCloseConsoleHandle(output));CloseHandle(info.hMutex);
    compat_console_graphics_destroy(compat_console_test_graphics);
    puts("PASS Video7 surface readiness, restoration and batched publication");
    return 0;
}
