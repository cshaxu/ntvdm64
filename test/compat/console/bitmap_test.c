#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include "graphics_sink.h"
#define COMPAT_CONSOLE_TEST_REQUIRE(x) do { if (!(x)) { printf("FAIL line=%d error=%lu\n",__LINE__,GetLastError()); return 1; } } while (0)

typedef struct compat_console_test_lock_case { HANDLE mutex, ready, release; BOOL abandon; } compat_console_test_lock_case;
static DWORD WINAPI compat_console_test_hold_mutex(void *argument)
{
    compat_console_test_lock_case *test = argument;
    if (WaitForSingleObject(test->mutex, 5000) != WAIT_OBJECT_0) return 1;
    SetEvent(test->ready);
    if (test->abandon) return 0;
    WaitForSingleObject(test->release, 5000);
    return ReleaseMutex(test->mutex) ? 0 : 1;
}

int main(void)
{
    struct { BITMAPINFOHEADER h; WORD indices[256]; } info;
    struct { WORD version, count; PALETTEENTRY entries[256]; } logical;
    HANDLE buffer;
    void *data;
    SIZE_T bytes;
    SMALL_RECT full={0,0,8,1};
    compat_console_video_description *description;
    BYTE *pixels, *copied;
    HANDLE mutex, thread;
    HPALETTE palette;
    compat_console_test_lock_case held;
    DWORD code;
    unsigned int depth, i;
    compat_console_test_current=compat_console_graphics_create();
    COMPAT_CONSOLE_TEST_REQUIRE(compat_console_test_current && !compat_console_graphics_attach_publisher(compat_console_test_current,NULL));
    for (depth = 1; depth <= 8; depth += 7) {
        ZeroMemory(&info, sizeof(info));
        info.h.biSize = sizeof(info.h); info.h.biWidth = 9;
        info.h.biHeight = -2; info.h.biPlanes = 1;
        info.h.biBitCount = (WORD)depth; info.h.biCompression = BI_RGB;
        /* Deliberately bogus SizeImage cannot overrun the actual padded rows. */
        info.h.biSizeImage = 1;
        for (i = 0; i < 256; ++i) info.indices[i] = (WORD)(255-i);
        compat_console_test_notifications=0;
        buffer=compat_console_test_make_surface((BITMAPINFO *)&info,sizeof(info),DIB_PAL_COLORS,&pixels,&mutex);
        COMPAT_CONSOLE_TEST_REQUIRE(buffer!=INVALID_HANDLE_VALUE && pixels && mutex);
        COMPAT_CONSOLE_TEST_REQUIRE(compat_console_graphics_invalidate(buffer,&full)==1 && compat_console_test_notifications==1);
        /* A worker wake is not a published frame. Check what it captured. */
        data=(void *)1;bytes=1;
        COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_test_capture_frame(compat_console_test_source,&data,&bytes) && !data && !bytes);
        ZeroMemory(&logical, sizeof(logical));
        logical.version = 0x300; logical.count = 256;
        for (i = 0; i < 256; ++i) {logical.entries[i].peRed=(BYTE)i; logical.entries[i].peBlue=(BYTE)(255-i);}
        palette = CreatePalette((LOGPALETTE *)&logical); COMPAT_CONSOLE_TEST_REQUIRE(palette);
        COMPAT_CONSOLE_TEST_REQUIRE(compat_console_graphics_palette(buffer,palette,SYSPAL_STATIC)==1 && compat_console_test_notifications==2);
        ntvdm_console_graphics_begin_update();
        pixels[0]=0x3c;
        COMPAT_CONSOLE_TEST_REQUIRE(compat_console_graphics_invalidate(buffer,&full)==1 && compat_console_test_notifications==2);
        ntvdm_console_graphics_end_update();
        COMPAT_CONSOLE_TEST_REQUIRE(compat_console_test_notifications==3 && !compat_console_test_capture_frame(compat_console_test_source,&data,&bytes));
        COMPAT_CONSOLE_TEST_REQUIRE(((BYTE *)data)[sizeof(*description)]==0x3c);
        HeapFree(GetProcessHeap(),0,data);
        COMPAT_CONSOLE_TEST_REQUIRE(WaitForSingleObject(mutex,0) == WAIT_OBJECT_0);
        memset(pixels,0xa5,depth == 1 ? 8 : 24);
        COMPAT_CONSOLE_TEST_REQUIRE(ReleaseMutex(mutex));
        COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_test_capture_frame(compat_console_test_source,&data,&bytes));
        description=data; copied=(BYTE *)(description+1);
        COMPAT_CONSOLE_TEST_REQUIRE(description->width==9 && description->height==2 && description->depth==depth);
        COMPAT_CONSOLE_TEST_REQUIRE(description->stride==(depth==1?4u:12u));
        COMPAT_CONSOLE_TEST_REQUIRE(description->bytes==description->stride*2 && bytes==sizeof(*description)+description->bytes);
        COMPAT_CONSOLE_TEST_REQUIRE(description->palette[0]==0xff0000 && description->palette[1]==0xfe0001);
        for(i=0;i<description->bytes;i++)COMPAT_CONSOLE_TEST_REQUIRE(copied[i]==0xa5);
        HeapFree(GetProcessHeap(),0,data);
        COMPAT_CONSOLE_TEST_REQUIRE(compat_console_graphics_palette(buffer,(HPALETTE)(ULONG_PTR)1,SYSPAL_STATIC)==-1);
        COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_test_capture_frame(compat_console_test_source,&data,&bytes));
        COMPAT_CONSOLE_TEST_REQUIRE(((compat_console_video_description *)data)->palette[0]==0xff0000);
        HeapFree(GetProcessHeap(),0,data);
        DeleteObject(palette);
        held.mutex=mutex; held.ready=CreateEventW(NULL,TRUE,FALSE,NULL);
        held.release=CreateEventW(NULL,TRUE,FALSE,NULL); held.abandon=FALSE;
        COMPAT_CONSOLE_TEST_REQUIRE(held.ready && held.release);
        thread=CreateThread(NULL,0,compat_console_test_hold_mutex,&held,0,NULL); COMPAT_CONSOLE_TEST_REQUIRE(thread);
        COMPAT_CONSOLE_TEST_REQUIRE(WaitForSingleObject(held.ready,5000) == WAIT_OBJECT_0);
        COMPAT_CONSOLE_TEST_REQUIRE(WaitForSingleObject(mutex,0)==WAIT_TIMEOUT);
        SetEvent(held.release); COMPAT_CONSOLE_TEST_REQUIRE(WaitForSingleObject(thread,5000) == WAIT_OBJECT_0);
        COMPAT_CONSOLE_TEST_REQUIRE(GetExitCodeThread(thread,&code) && code == 0);
        CloseHandle(thread); ResetEvent(held.ready); held.abandon=TRUE;
        thread=CreateThread(NULL,0,compat_console_test_hold_mutex,&held,0,NULL); COMPAT_CONSOLE_TEST_REQUIRE(thread);
        COMPAT_CONSOLE_TEST_REQUIRE(WaitForSingleObject(thread,5000) == WAIT_OBJECT_0);
        for(i=0;i<2;++i) {
            COMPAT_CONSOLE_TEST_REQUIRE(compat_console_test_capture_frame(compat_console_test_source,&data,&bytes)==ERROR_ABANDONED_WAIT_0);
        }
        CloseHandle(thread); CloseHandle(held.ready); CloseHandle(held.release);
        COMPAT_CONSOLE_TEST_REQUIRE(MvdmCloseConsoleHandle(buffer));
        COMPAT_CONSOLE_TEST_REQUIRE(WaitForSingleObject(mutex,0) == WAIT_OBJECT_0);
        COMPAT_CONSOLE_TEST_REQUIRE(ReleaseMutex(mutex)); CloseHandle(mutex);
    }
    info.h.biWidth=LONG_MAX;
    COMPAT_CONSOLE_TEST_REQUIRE(compat_console_test_make_surface((BITMAPINFO *)&info,sizeof(info),DIB_PAL_COLORS,&pixels,&mutex)==INVALID_HANDLE_VALUE);
    COMPAT_CONSOLE_TEST_REQUIRE(!pixels && !mutex && GetLastError()==ERROR_INVALID_PARAMETER);
    info.h.biWidth=9; info.h.biHeight=LONG_MIN;
    COMPAT_CONSOLE_TEST_REQUIRE(compat_console_test_make_surface((BITMAPINFO *)&info,sizeof(info),DIB_PAL_COLORS,&pixels,&mutex)==INVALID_HANDLE_VALUE);
    info.h.biHeight=-2;
    COMPAT_CONSOLE_TEST_REQUIRE(compat_console_test_make_surface((BITMAPINFO *)&info,sizeof(info.h),DIB_PAL_COLORS,&pixels,&mutex)==INVALID_HANDLE_VALUE);
    info.h.biBitCount=16;
    COMPAT_CONSOLE_TEST_REQUIRE(compat_console_test_make_surface((BITMAPINFO *)&info,sizeof(info),DIB_PAL_COLORS,&pixels,&mutex)==INVALID_HANDLE_VALUE);
    COMPAT_CONSOLE_TEST_REQUIRE(GetLastError()==ERROR_NOT_SUPPORTED);
    {
        struct { BITMAPINFOHEADER h; RGBQUAD colors[2]; } rgb;
        ZeroMemory(&rgb,sizeof(rgb)); rgb.h=info.h;
        rgb.h.biBitCount=1; rgb.h.biHeight=2; rgb.h.biClrUsed=2;
        rgb.colors[1].rgbGreen=123; rgb.colors[1].rgbReserved=255;
        buffer=compat_console_test_make_surface((BITMAPINFO *)&rgb,sizeof(rgb),DIB_RGB_COLORS,&pixels,&mutex);
        COMPAT_CONSOLE_TEST_REQUIRE(buffer!=INVALID_HANDLE_VALUE);
        pixels[0]=0x80; pixels[4]=0x40;
        COMPAT_CONSOLE_TEST_REQUIRE(compat_console_graphics_invalidate(buffer,&full)==1);
        COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_test_capture_frame(compat_console_test_source,&data,&bytes));
        description=data; copied=(BYTE *)(description+1);
        COMPAT_CONSOLE_TEST_REQUIRE(copied[0]==0x80 && copied[4]==0x40); /* server-normalized top-down, no flip */
        COMPAT_CONSOLE_TEST_REQUIRE(description->palette[1]==0x7b00);
        HeapFree(GetProcessHeap(),0,data);
        COMPAT_CONSOLE_TEST_REQUIRE(MvdmCloseConsoleHandle(buffer)); CloseHandle(mutex);
    }
    compat_console_graphics_destroy(compat_console_test_current);
    puts("PASS local packed bitmap/palette, bounds, busy/abandoned and independent mutex lifetime; no IPC or rendering acceptance");
    return 0;
}
