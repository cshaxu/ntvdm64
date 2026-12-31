#include "compat/include/console_graphics.h"
#include "publication_idle.h"
#include "compat/console/console_video_interface.h"
#include "conapi.h"
#include <stdio.h>
#include <string.h>

#undef CreateConsoleScreenBuffer
#undef SetConsoleActiveScreenBuffer
#undef CloseHandle

#define COMPAT_CONSOLE_TEST_CHECK(x) do { if(!(x)) { fprintf(stderr,"FAIL line %d error %lu\n",__LINE__,GetLastError());return 1; } } while(0)

static compat_console_graphics *compat_console_test_current;
static HANDLE compat_console_test_delivered;
static volatile LONG compat_console_test_sends;
static DWORD compat_console_test_retirements;
static compat_console_worker_base_publication *compat_console_test_publisher;
static BYTE compat_console_test_final_pixel;

compat_console_graphics *compat_console_graphics_context(void) { return compat_console_test_current; }
BOOL compat_console_publish_video(const compat_console_video_description *description,
    const void *pixels,size_t capacity)
{
    if(!description && !pixels && !capacity)++compat_console_test_retirements;
    return TRUE;
}
BOOL ntvdm_console_video_async(BOOL active)
{
    DWORD error=compat_console_worker_base_publication_active(compat_console_test_publisher,active);
    SetLastError(error);return !error;
}

static DWORD compat_console_test_send_frame(void *context,const void *payload,SIZE_T bytes)
{
    const compat_console_video_description *description=payload;
    const BYTE *pixels=(const BYTE *)payload+sizeof(*description);
    (void)context;
    if(bytes<sizeof(*description) || description->bytes!=16 ||
        bytes!=sizeof(*description)+description->bytes)return ERROR_INVALID_DATA;
    compat_console_test_final_pixel=pixels[15];InterlockedIncrement(&compat_console_test_sends);SetEvent(compat_console_test_delivered);
    return ERROR_SUCCESS;
}

int main(void)
{
    struct { BITMAPINFOHEADER header;RGBQUAD colours[256]; } bitmap={0};
    CONSOLE_GRAPHICS_BUFFER_INFO info={0};
    SMALL_RECT dirty={0,0,7,1};
    compat_console_graphics *graphics;
    HANDLE surface,shutdown,mutex;
    DWORD index;

    bitmap.header.biSize=sizeof(bitmap.header);bitmap.header.biWidth=8;bitmap.header.biHeight=-2;
    bitmap.header.biPlanes=1;bitmap.header.biBitCount=8;bitmap.header.biSizeImage=16;
    info.lpBitMapInfo=(BITMAPINFO *)&bitmap;info.dwBitMapInfoLength=sizeof(bitmap);
    info.dwUsage=DIB_RGB_COLORS;
    shutdown=CreateEventW(NULL,TRUE,FALSE,NULL);compat_console_test_delivered=CreateEventW(NULL,TRUE,FALSE,NULL);
    COMPAT_CONSOLE_TEST_CHECK(shutdown && compat_console_test_delivered);
    graphics=compat_console_graphics_create();COMPAT_CONSOLE_TEST_CHECK(graphics);compat_console_test_current=graphics;
    /* Non-graphics handles keep the native failure contract even while a
     * graphics context is installed. The adapter must not replace it with 0. */
    SetLastError(ERROR_SUCCESS);
    COMPAT_CONSOLE_TEST_CHECK(!MvdmCloseConsoleHandle(NULL) && GetLastError()==ERROR_INVALID_HANDLE);
    {
        HANDLE ordinary=CreateEventW(NULL,TRUE,FALSE,NULL);
        COMPAT_CONSOLE_TEST_CHECK(ordinary && MvdmCloseConsoleHandle(ordinary));
    }
    compat_console_test_publisher=compat_console_worker_base_publication_create(compat_console_test_send_frame,NULL,shutdown);COMPAT_CONSOLE_TEST_CHECK(compat_console_test_publisher);
    COMPAT_CONSOLE_TEST_CHECK(!compat_console_graphics_attach_publisher(graphics,compat_console_test_publisher));
    COMPAT_CONSOLE_TEST_CHECK(!compat_console_worker_base_publication_active(compat_console_test_publisher,TRUE));
    surface=MvdmCreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_GRAPHICS_BUFFER,&info);
    COMPAT_CONSOLE_TEST_CHECK(surface!=INVALID_HANDLE_VALUE && info.hMutex && info.lpBitMap);
    mutex=info.hMutex;
    LONG visibility=42;
    COMPAT_CONSOLE_TEST_CHECK(!compat_console_graphics_show_cursor(graphics,shutdown,TRUE,&visibility) && visibility==42);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_graphics_show_cursor(graphics,surface,TRUE,&visibility) && visibility==1);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_graphics_show_cursor(graphics,surface,FALSE,&visibility) && visibility==0);
    {
        SMALL_RECT outside={0,0,8,1};
        COMPAT_CONSOLE_TEST_CHECK(compat_console_graphics_invalidate(surface,&outside)==-1 &&
            GetLastError()==ERROR_INVALID_PARAMETER);
    }
    /* Original painters invalidate the DIB inside begin/end update. The
     * copied frame must contain that completed paint even before physical
     * Console activation; a separate flush notification is unnecessary. */
    ntvdm_console_graphics_begin_update();
    COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(mutex,5000)==WAIT_OBJECT_0);
    memset(info.lpBitMap,0x39,16);COMPAT_CONSOLE_TEST_CHECK(ReleaseMutex(mutex));
    COMPAT_CONSOLE_TEST_CHECK(compat_console_graphics_invalidate(surface,&dirty)==1);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_quiet(compat_console_test_publisher,compat_console_test_delivered) && compat_console_test_sends==0);
    ntvdm_console_graphics_end_update();
    COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(compat_console_test_delivered,5000)==WAIT_OBJECT_0 && compat_console_test_sends==1 && compat_console_test_final_pixel==0x39);
    ResetEvent(compat_console_test_delivered);
    COMPAT_CONSOLE_TEST_CHECK(MvdmSetConsoleActiveScreenBuffer(surface));
    COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(compat_console_test_delivered,5000)==WAIT_OBJECT_0 && compat_console_test_sends==2);
    ResetEvent(compat_console_test_delivered);
    COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(mutex,5000)==WAIT_OBJECT_0);
    memset(info.lpBitMap,0x5a,16);COMPAT_CONSOLE_TEST_CHECK(ReleaseMutex(mutex));
    for(index=0;index<200;++index)COMPAT_CONSOLE_TEST_CHECK(compat_console_graphics_invalidate(surface,&dirty)==1);
    COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(compat_console_test_delivered,5000)==WAIT_OBJECT_0);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_sends==3 && compat_console_test_final_pixel==0x5a);
    ResetEvent(compat_console_test_delivered);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_quiet(compat_console_test_publisher,compat_console_test_delivered) && compat_console_test_sends==3);
    COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(mutex,5000)==WAIT_OBJECT_0);
    memset(info.lpBitMap,0x6b,16);COMPAT_CONSOLE_TEST_CHECK(ReleaseMutex(mutex));
    COMPAT_CONSOLE_TEST_CHECK(compat_console_graphics_invalidate(surface,&dirty)==1);
    COMPAT_CONSOLE_TEST_CHECK(MvdmSelectConsoleTextBuffer(GetStdHandle(STD_OUTPUT_HANDLE),TRUE));
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_sends==4 && compat_console_test_final_pixel==0x6b);
    COMPAT_CONSOLE_TEST_CHECK(MvdmCloseConsoleHandle(surface));
    COMPAT_CONSOLE_TEST_CHECK(!compat_console_test_retirements);
    CloseHandle(mutex);
    bitmap.header.biWidth=0;
    COMPAT_CONSOLE_TEST_CHECK(MvdmCreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_GRAPHICS_BUFFER,&info)==INVALID_HANDLE_VALUE);
    COMPAT_CONSOLE_TEST_CHECK(GetLastError()==ERROR_INVALID_PARAMETER && compat_console_test_retirements==1);
    COMPAT_CONSOLE_TEST_CHECK(MvdmSelectConsoleTextBuffer(GetStdHandle(STD_OUTPUT_HANDLE),FALSE));
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_retirements==2);
    compat_console_worker_base_publication_destroy(compat_console_test_publisher);compat_console_graphics_destroy(graphics);compat_console_test_current=NULL;
    CloseHandle(compat_console_test_delivered);CloseHandle(shutdown);
    /* Selection and palette installation precede drawing. A first paint
     * in two regions still publishes once, including an intentionally black
     * image. */
    {
        LOGPALETTE *logical;
        struct { BITMAPINFOHEADER header;WORD colours[256]; } pal_bitmap={0};
        PALETTEENTRY entries[256]={0};
        SMALL_RECT top={0,0,7,0},bottom={0,1,7,1};
        HANDLE pal_surface,pal_mutex;
        HPALETTE palette;
        shutdown=CreateEventW(NULL,TRUE,FALSE,NULL);compat_console_test_delivered=CreateEventW(NULL,TRUE,FALSE,NULL);
        COMPAT_CONSOLE_TEST_CHECK(shutdown && compat_console_test_delivered);
        graphics=compat_console_graphics_create();COMPAT_CONSOLE_TEST_CHECK(graphics);compat_console_test_current=graphics;
        compat_console_test_publisher=compat_console_worker_base_publication_create(compat_console_test_send_frame,NULL,shutdown);COMPAT_CONSOLE_TEST_CHECK(compat_console_test_publisher);
        COMPAT_CONSOLE_TEST_CHECK(!compat_console_graphics_attach_publisher(graphics,compat_console_test_publisher));
        COMPAT_CONSOLE_TEST_CHECK(!compat_console_worker_base_publication_active(compat_console_test_publisher,TRUE));
        pal_bitmap.header.biSize=sizeof(pal_bitmap.header);pal_bitmap.header.biWidth=8;
        pal_bitmap.header.biHeight=-2;pal_bitmap.header.biPlanes=1;pal_bitmap.header.biBitCount=8;
        for(index=0;index<256;++index)pal_bitmap.colours[index]=(WORD)index;
        info.lpBitMapInfo=(BITMAPINFO *)&pal_bitmap;info.dwBitMapInfoLength=sizeof(pal_bitmap);
        info.dwUsage=DIB_PAL_COLORS;
        pal_surface=MvdmCreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_GRAPHICS_BUFFER,&info);
        COMPAT_CONSOLE_TEST_CHECK(pal_surface!=INVALID_HANDLE_VALUE && info.hMutex && info.lpBitMap);
        pal_mutex=info.hMutex;
        COMPAT_CONSOLE_TEST_CHECK(MvdmSetConsoleActiveScreenBuffer(pal_surface));
        COMPAT_CONSOLE_TEST_CHECK(compat_console_test_quiet(compat_console_test_publisher,compat_console_test_delivered));
        logical=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*logical)+255*sizeof(PALETTEENTRY));
        COMPAT_CONSOLE_TEST_CHECK(logical);
        logical->palVersion=0x300;logical->palNumEntries=256;
        memcpy(logical->palPalEntry,entries,sizeof(entries));
        palette=CreatePalette(logical);HeapFree(GetProcessHeap(),0,logical);COMPAT_CONSOLE_TEST_CHECK(palette);
        COMPAT_CONSOLE_TEST_CHECK(compat_console_graphics_palette(pal_surface,palette,SYSPAL_STATIC)==1);
        COMPAT_CONSOLE_TEST_CHECK(compat_console_test_quiet(compat_console_test_publisher,compat_console_test_delivered) && compat_console_test_sends==4);
        ntvdm_console_graphics_begin_update();
        COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(pal_mutex,5000)==WAIT_OBJECT_0);
        memset(info.lpBitMap,0,16);
        COMPAT_CONSOLE_TEST_CHECK(ReleaseMutex(pal_mutex));
        COMPAT_CONSOLE_TEST_CHECK(compat_console_graphics_invalidate(pal_surface,&top)==1);
        COMPAT_CONSOLE_TEST_CHECK(compat_console_test_quiet(compat_console_test_publisher,compat_console_test_delivered) && compat_console_test_sends==4);
        COMPAT_CONSOLE_TEST_CHECK(compat_console_graphics_invalidate(pal_surface,&bottom)==1);
        ntvdm_console_graphics_end_update();
        COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(compat_console_test_delivered,5000)==WAIT_OBJECT_0 && compat_console_test_sends==5 && compat_console_test_final_pixel==0);
        COMPAT_CONSOLE_TEST_CHECK(MvdmCloseConsoleHandle(pal_surface));CloseHandle(pal_mutex);
        compat_console_worker_base_publication_destroy(compat_console_test_publisher);compat_console_graphics_destroy(graphics);compat_console_test_current=NULL;
        CloseHandle(compat_console_test_delivered);CloseHandle(shutdown);
    }
    puts("PASS graphics source: host flush publishes a valid unselected software-VGA DIB; 200 invalidations coalesce before one deferred full-frame capture/send; first painted DIB publishes after selection and palette setup");
    return 0;
}
