#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include "graphics_sink.h"
#define REQUIRE(x) do { if (!(x)) { printf("FAIL line=%d error=%lu\n",__LINE__,GetLastError()); return 1; } } while (0)

typedef struct lock_case { HANDLE mutex, ready, release; BOOL abandon; } lock_case;
static DWORD WINAPI hold_mutex(void *argument)
{
    lock_case *test = argument;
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
    console_video_description *description;
    BYTE *pixels, *copied;
    HANDLE mutex, thread;
    HPALETTE palette;
    lock_case held;
    DWORD code;
    unsigned int depth, i;
    current=ntvdm_console_graphics_create();
    REQUIRE(current && !ntvdm_console_graphics_attach_publisher(current,NULL));
    for (depth = 1; depth <= 8; depth += 7) {
        ZeroMemory(&info, sizeof(info));
        info.h.biSize = sizeof(info.h); info.h.biWidth = 9;
        info.h.biHeight = -2; info.h.biPlanes = 1;
        info.h.biBitCount = (WORD)depth; info.h.biCompression = BI_RGB;
        /* Deliberately bogus SizeImage cannot overrun the actual padded rows. */
        info.h.biSizeImage = 1;
        for (i = 0; i < 256; ++i) info.indices[i] = (WORD)(255-i);
        notifications=0;
        buffer=make_surface((BITMAPINFO *)&info,sizeof(info),DIB_PAL_COLORS,&pixels,&mutex);
        REQUIRE(buffer!=INVALID_HANDLE_VALUE && pixels && mutex);
        REQUIRE(ntvdm_console_graphics_invalidate(buffer,&full)==1 && notifications==1);
        /* A worker wake is not a published frame. Check what it captured. */
        data=(void *)1;bytes=1;
        REQUIRE(!capture_frame(source,&data,&bytes) && !data && !bytes);
        ZeroMemory(&logical, sizeof(logical));
        logical.version = 0x300; logical.count = 256;
        for (i = 0; i < 256; ++i) {logical.entries[i].peRed=(BYTE)i; logical.entries[i].peBlue=(BYTE)(255-i);}
        palette = CreatePalette((LOGPALETTE *)&logical); REQUIRE(palette);
        REQUIRE(ntvdm_console_graphics_palette(buffer,palette,SYSPAL_STATIC)==1 && notifications==2);
        ntvdm_console_graphics_begin_update();
        pixels[0]=0x3c;
        REQUIRE(ntvdm_console_graphics_invalidate(buffer,&full)==1 && notifications==2);
        ntvdm_console_graphics_end_update();
        REQUIRE(notifications==3 && !capture_frame(source,&data,&bytes));
        REQUIRE(((BYTE *)data)[sizeof(*description)]==0x3c);
        HeapFree(GetProcessHeap(),0,data);
        REQUIRE(WaitForSingleObject(mutex,0) == WAIT_OBJECT_0);
        memset(pixels,0xa5,depth == 1 ? 8 : 24);
        REQUIRE(ReleaseMutex(mutex));
        REQUIRE(!capture_frame(source,&data,&bytes));
        description=data; copied=(BYTE *)(description+1);
        REQUIRE(description->width==9 && description->height==2 && description->depth==depth);
        REQUIRE(description->stride==(depth==1?4u:12u));
        REQUIRE(description->bytes==description->stride*2 && bytes==sizeof(*description)+description->bytes);
        REQUIRE(description->palette[0]==0xff0000 && description->palette[1]==0xfe0001);
        for(i=0;i<description->bytes;i++)REQUIRE(copied[i]==0xa5);
        HeapFree(GetProcessHeap(),0,data);
        REQUIRE(ntvdm_console_graphics_palette(buffer,(HPALETTE)(ULONG_PTR)1,SYSPAL_STATIC)==-1);
        REQUIRE(!capture_frame(source,&data,&bytes));
        REQUIRE(((console_video_description *)data)->palette[0]==0xff0000);
        HeapFree(GetProcessHeap(),0,data);
        DeleteObject(palette);
        held.mutex=mutex; held.ready=CreateEventW(NULL,TRUE,FALSE,NULL);
        held.release=CreateEventW(NULL,TRUE,FALSE,NULL); held.abandon=FALSE;
        REQUIRE(held.ready && held.release);
        thread=CreateThread(NULL,0,hold_mutex,&held,0,NULL); REQUIRE(thread);
        REQUIRE(WaitForSingleObject(held.ready,5000) == WAIT_OBJECT_0);
        REQUIRE(WaitForSingleObject(mutex,0)==WAIT_TIMEOUT);
        SetEvent(held.release); REQUIRE(WaitForSingleObject(thread,5000) == WAIT_OBJECT_0);
        REQUIRE(GetExitCodeThread(thread,&code) && code == 0);
        CloseHandle(thread); ResetEvent(held.ready); held.abandon=TRUE;
        thread=CreateThread(NULL,0,hold_mutex,&held,0,NULL); REQUIRE(thread);
        REQUIRE(WaitForSingleObject(thread,5000) == WAIT_OBJECT_0);
        for(i=0;i<2;++i) {
            REQUIRE(capture_frame(source,&data,&bytes)==ERROR_ABANDONED_WAIT_0);
        }
        CloseHandle(thread); CloseHandle(held.ready); CloseHandle(held.release);
        REQUIRE(MvdmCloseConsoleHandle(buffer));
        REQUIRE(WaitForSingleObject(mutex,0) == WAIT_OBJECT_0);
        REQUIRE(ReleaseMutex(mutex)); CloseHandle(mutex);
    }
    info.h.biWidth=LONG_MAX;
    REQUIRE(make_surface((BITMAPINFO *)&info,sizeof(info),DIB_PAL_COLORS,&pixels,&mutex)==INVALID_HANDLE_VALUE);
    REQUIRE(!pixels && !mutex && GetLastError()==ERROR_INVALID_PARAMETER);
    info.h.biWidth=9; info.h.biHeight=LONG_MIN;
    REQUIRE(make_surface((BITMAPINFO *)&info,sizeof(info),DIB_PAL_COLORS,&pixels,&mutex)==INVALID_HANDLE_VALUE);
    info.h.biHeight=-2;
    REQUIRE(make_surface((BITMAPINFO *)&info,sizeof(info.h),DIB_PAL_COLORS,&pixels,&mutex)==INVALID_HANDLE_VALUE);
    info.h.biBitCount=16;
    REQUIRE(make_surface((BITMAPINFO *)&info,sizeof(info),DIB_PAL_COLORS,&pixels,&mutex)==INVALID_HANDLE_VALUE);
    REQUIRE(GetLastError()==ERROR_NOT_SUPPORTED);
    {
        struct { BITMAPINFOHEADER h; RGBQUAD colors[2]; } rgb;
        ZeroMemory(&rgb,sizeof(rgb)); rgb.h=info.h;
        rgb.h.biBitCount=1; rgb.h.biHeight=2; rgb.h.biClrUsed=2;
        rgb.colors[1].rgbGreen=123; rgb.colors[1].rgbReserved=255;
        buffer=make_surface((BITMAPINFO *)&rgb,sizeof(rgb),DIB_RGB_COLORS,&pixels,&mutex);
        REQUIRE(buffer!=INVALID_HANDLE_VALUE);
        pixels[0]=0x80; pixels[4]=0x40;
        REQUIRE(ntvdm_console_graphics_invalidate(buffer,&full)==1);
        REQUIRE(!capture_frame(source,&data,&bytes));
        description=data; copied=(BYTE *)(description+1);
        REQUIRE(copied[0]==0x80 && copied[4]==0x40); /* server-normalized top-down, no flip */
        REQUIRE(description->palette[1]==0x7b00);
        HeapFree(GetProcessHeap(),0,data);
        REQUIRE(MvdmCloseConsoleHandle(buffer)); CloseHandle(mutex);
    }
    ntvdm_console_graphics_destroy(current);
    puts("PASS local packed bitmap/palette, bounds, busy/abandoned and independent mutex lifetime; no IPC or rendering acceptance");
    return 0;
}
