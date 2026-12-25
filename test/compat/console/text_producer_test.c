/* Production frame packer with explicit synthetic original-state boundaries.
 * The reader and actual IPC have separate tests; this is not guest proof. */
#include "compat/include/console_text.h"
#include "compat/include/host_context.h"
#include "compat/console/console_endpoint_interface.h"
#include "compat/include/mvdm_softpc_text_video.h"
#include "compat/console/console_io_interface.h"
#include <stdio.h>
#include <string.h>
#define COMPAT_CONSOLE_TEST_CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL %d error=%lu\n",__LINE__,GetLastError()); return 1; } } while(0)
static compat_host_context compat_console_test_owner;
static compat_console_endpoint compat_console_test_endpoint;
static BOOL compat_console_test_bound=TRUE,compat_console_test_readable=TRUE,compat_console_test_snapshot_ok=TRUE;
static DWORD compat_console_test_palette_error=ERROR_SUCCESS,compat_console_test_send_error;
static uint32_t compat_console_test_columns=80,compat_console_test_rows=50,compat_console_test_storage_bytes=80*50*4;
static BYTE compat_console_test_storage[80*50*4],compat_console_test_sent[sizeof(compat_console_text_style)+80*50*2];
static BYTE *compat_console_test_snapshot;
static mvdm_softpc_text_video compat_console_test_video;
static compat_console_video_description compat_console_test_description;
static PALETTEENTRY compat_console_test_colours[16];
static unsigned compat_console_test_publications;
static BOOL compat_console_test_restore_palette;
static unsigned compat_console_test_palette_refreshes;
void compat_console_softpc_text_video_refresh_palette(void)
{ ++compat_console_test_palette_refreshes;if(compat_console_test_restore_palette)compat_console_test_palette_error=ERROR_SUCCESS; }
compat_host_context *compat_host_context_current(void) { return compat_console_test_bound ? &compat_console_test_owner : NULL; }
int compat_worker_host_text_describe(const compat_host_context *s,uint32_t *w,uint32_t *h,uint32_t *n)
{ (void)s;*w=compat_console_test_columns;*h=compat_console_test_rows;*n=compat_console_test_storage_bytes;return 1; }
int compat_worker_host_text_snapshot(const compat_host_context *s,uint8_t *p,uint32_t capacity,uint32_t *w,uint32_t *h,uint32_t *n)
{ (void)s;(void)w;(void)h;(void)n;if(!compat_console_test_snapshot_ok || capacity<compat_console_test_storage_bytes)return 0;compat_console_test_snapshot=p;memcpy(p,compat_console_test_storage,compat_console_test_storage_bytes);return 1; }
int compat_console_softpc_text_video_copy(mvdm_softpc_text_video *p)
{ if(!compat_console_test_readable)return 0;*p=compat_console_test_video;return 1; }
BOOL compat_console_text_palette(PALETTEENTRY p[16])
{ if(compat_console_test_palette_error){SetLastError(compat_console_test_palette_error);return FALSE;}memcpy(p,compat_console_test_colours,sizeof(compat_console_test_colours));return TRUE; }
BOOL compat_console_publish_video(const compat_console_video_description *d,const void *p,size_t capacity)
{
    if(compat_console_test_send_error){SetLastError(compat_console_test_send_error);return FALSE;}
    if(!d || d->bytes>sizeof(compat_console_test_sent) || capacity!=d->bytes){SetLastError(ERROR_INVALID_DATA);return FALSE;}
    compat_console_test_description=*d;memcpy(compat_console_test_sent,p,d->bytes);++compat_console_test_publications;return TRUE;
}
DWORD compat_console_worker_base_publication_submit(compat_console_worker_base_publication *publisher,void *packet,SIZE_T n,BOOL owned)
{
    compat_console_video_description *d=packet;
    if(!owned || publisher!=compat_console_test_endpoint.publisher || n<sizeof(*d) || compat_console_test_snapshot!=(BYTE *)(d+1)+sizeof(compat_console_text_style))
        return ERROR_INVALID_DATA;
    DWORD status=compat_console_publish_video(d,d+1,n-sizeof(*d)) ? 0 : GetLastError();
    HeapFree(GetProcessHeap(),0,packet);
    compat_console_test_snapshot=NULL;
    return status;
}
int main(void)
{
    BOOL requested;
    unsigned i;
    compat_console_text_style *style=(compat_console_text_style *)compat_console_test_sent;
    compat_console_test_owner.console_endpoint=&compat_console_test_endpoint;
    compat_console_test_video.columns=80;compat_console_test_video.rows=43;compat_console_test_video.style.font_height=14;compat_console_test_video.style.attribute_font_select=1;
    compat_console_test_video.style.cursor_column=79;compat_console_test_video.style.cursor_row=42;compat_console_test_video.style.cursor_visible=2;
    compat_console_test_video.style.cursor_start=12;compat_console_test_video.style.cursor_height=2;compat_console_test_video.style.cursor_start1=0;compat_console_test_video.style.cursor_height1=1;
    compat_console_test_video.style.fonts[1][65][13]=0xa5;compat_console_test_colours[9].peRed=0x12;compat_console_test_colours[9].peGreen=0x34;compat_console_test_colours[9].peBlue=0x56;
    for(i=0;i<80*50;++i){compat_console_test_storage[4*i]=(BYTE)i;compat_console_test_storage[4*i+1]=9;compat_console_test_storage[4*i+2]=0xee;compat_console_test_storage[4*i+3]=0xff;}
    COMPAT_CONSOLE_TEST_CHECK(NtvdmConsoleUpdateText(NULL) && compat_console_test_publications==1 && !compat_console_test_snapshot);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_description.kind==COMPAT_CONSOLE_VIDEO_TEXT_FRAME && compat_console_test_description.width==80 && compat_console_test_description.height==43 &&
        compat_console_test_description.stride==160 && compat_console_test_description.bytes==sizeof(*style)+80*43*2 && compat_console_test_description.palette[9]==0x123456);
    COMPAT_CONSOLE_TEST_CHECK(style->font_height==14 && style->attribute_font_select==1 && style->fonts[1][65][13]==0xa5);
    COMPAT_CONSOLE_TEST_CHECK(style->cursor_column==79 && style->cursor_row==42 && style->cursor_start==12 &&
        style->cursor_height==2 && style->cursor_start1==0 && style->cursor_height1==1 && style->cursor_visible==1);
    for(i=0;i<80*43;++i)COMPAT_CONSOLE_TEST_CHECK(compat_console_test_sent[sizeof(*style)+2*i]==(BYTE)i && compat_console_test_sent[sizeof(*style)+2*i+1]==9);
    /* Visible row width differs from backing stride, not a linear crop. */
    compat_console_test_video.columns=40;compat_console_test_video.rows=25;compat_console_test_video.style.font_height=20;compat_console_test_video.style.fonts[0][66][19]=0x5a;
    COMPAT_CONSOLE_TEST_CHECK(NtvdmConsoleUpdateText(NULL) && compat_console_test_publications==2);
    COMPAT_CONSOLE_TEST_CHECK(style->fonts[0][66][19]==0x5a && compat_console_test_description.width==40);
    for(i=0;i<40*25;++i)COMPAT_CONSOLE_TEST_CHECK(compat_console_test_sent[sizeof(*style)+2*i]==(BYTE)((i/40)*80+i%40));
    compat_console_test_readable=FALSE;COMPAT_CONSOLE_TEST_CHECK(NtvdmConsoleUpdateText(NULL) && compat_console_test_publications==2);compat_console_test_readable=TRUE;
    compat_console_test_columns=0;COMPAT_CONSOLE_TEST_CHECK(!NtvdmConsoleUpdateText(NULL) && GetLastError()==ERROR_INVALID_DATA);compat_console_test_columns=80;
    ++compat_console_test_storage_bytes;COMPAT_CONSOLE_TEST_CHECK(!NtvdmConsoleUpdateText(NULL) && GetLastError()==ERROR_INVALID_DATA);--compat_console_test_storage_bytes;
    compat_console_test_snapshot_ok=FALSE;COMPAT_CONSOLE_TEST_CHECK(!NtvdmConsoleUpdateText(NULL) && GetLastError()==ERROR_INVALID_DATA);compat_console_test_snapshot_ok=TRUE;
    /* Route retirement drains the final publication before it closes the
     * channel. A subsequent rejected publication is an ownership failure,
     * never a successful paint. */
    compat_console_test_send_error=ERROR_NOT_READY;
    COMPAT_CONSOLE_TEST_CHECK(!NtvdmConsoleUpdateText(NULL) && GetLastError()==ERROR_NOT_READY && compat_console_test_publications==2);
    compat_console_test_send_error=0;COMPAT_CONSOLE_TEST_CHECK(NtvdmConsoleUpdateText(NULL) && compat_console_test_publications==3);
    compat_console_test_send_error=ERROR_INVALID_DATA;COMPAT_CONSOLE_TEST_CHECK(!NtvdmConsoleUpdateText(NULL) && GetLastError()==ERROR_INVALID_DATA);
    compat_console_test_send_error=ERROR_BROKEN_PIPE;COMPAT_CONSOLE_TEST_CHECK(!NtvdmConsoleUpdateText(NULL) && GetLastError()==ERROR_BROKEN_PIPE);compat_console_test_send_error=0;
    compat_console_test_palette_error=ERROR_NO_DATA;
    COMPAT_CONSOLE_TEST_CHECK(!NtvdmConsoleUpdateText(NULL) && GetLastError()==ERROR_INVALID_HANDLE);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_palette_refreshes==1);
    compat_console_test_restore_palette=TRUE;compat_console_test_palette_error=ERROR_NO_DATA;
    COMPAT_CONSOLE_TEST_CHECK(NtvdmConsoleUpdateText(NULL) && compat_console_test_palette_refreshes==2 && compat_console_test_description.palette[9]==0x123456);
    compat_console_test_restore_palette=FALSE;compat_console_test_palette_error=ERROR_NO_DATA;
    {
        struct { WORD version,count;PALETTEENTRY entries[16]; } palette={0x300,16,{0}};
        HPALETTE handle;
        palette.entries[9].peBlue=0x78;handle=CreatePalette((LOGPALETTE *)&palette);COMPAT_CONSOLE_TEST_CHECK(handle);
        COMPAT_CONSOLE_TEST_CHECK(NtvdmConsoleUpdateText(handle) && compat_console_test_description.palette[9]==0x78);
        DeleteObject(handle);
    }
    compat_console_test_palette_error=ERROR_ACCESS_DENIED;
    COMPAT_CONSOLE_TEST_CHECK(!NtvdmConsoleUpdateText(NULL) && GetLastError()==ERROR_ACCESS_DENIED);
    compat_console_test_bound=FALSE;COMPAT_CONSOLE_TEST_CHECK(NtvdmConsoleUpdateText(NULL));compat_console_test_bound=TRUE;
    compat_console_test_owner.console_endpoint=NULL;COMPAT_CONSOLE_TEST_CHECK(NtvdmConsoleUpdateText(NULL));compat_console_test_owner.console_endpoint=&compat_console_test_endpoint;
    compat_console_test_bound=FALSE;COMPAT_CONSOLE_TEST_CHECK(NtvdmConsoleTextRequested(&requested) && !requested);compat_console_test_bound=TRUE;
    compat_console_test_endpoint.window=1;COMPAT_CONSOLE_TEST_CHECK(NtvdmConsoleTextRequested(&requested) && requested);
    compat_console_test_endpoint.window=0;COMPAT_CONSOLE_TEST_CHECK(NtvdmConsoleTextRequested(&requested) && !requested);
    compat_console_test_endpoint.channel.failure=ERROR_BROKEN_PIPE;
    COMPAT_CONSOLE_TEST_CHECK(!NtvdmConsoleTextRequested(&requested) && GetLastError()==ERROR_BROKEN_PIPE);
    compat_console_test_endpoint.channel.failure=0;
    COMPAT_CONSOLE_TEST_CHECK(!NtvdmConsoleTextRequested(NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    compat_console_test_palette_error=0;
    compat_console_test_storage_bytes=80*50*2;
    COMPAT_CONSOLE_TEST_CHECK(NtvdmConsoleUpdateText(NULL));
    for(i=0;i<compat_console_test_video.rows;++i)
        COMPAT_CONSOLE_TEST_CHECK(!memcmp(compat_console_test_sent+sizeof(*style)+2*i*compat_console_test_video.columns,compat_console_test_storage+2*i*compat_console_test_columns,2*compat_console_test_video.columns));
    compat_console_test_video.columns=compat_console_test_columns;compat_console_test_video.rows=compat_console_test_rows;
    COMPAT_CONSOLE_TEST_CHECK(NtvdmConsoleUpdateText(NULL) && !memcmp(compat_console_test_sent+sizeof(*style),compat_console_test_storage,compat_console_test_storage_bytes));
    compat_console_test_snapshot_ok=FALSE;
    COMPAT_CONSOLE_TEST_CHECK(NtvdmConsoleUpdateTextConfiguration(NULL));
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_description.kind==COMPAT_CONSOLE_VIDEO_TEXT_CONFIGURATION &&
        !compat_console_test_description.width && !compat_console_test_description.height && !compat_console_test_description.stride &&
        compat_console_test_description.bytes==sizeof(*style) && style->fonts[0][66][19]==0x5a &&
        !style->cursor_visible && compat_console_test_description.palette[9]==0x123456);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_video.style.cursor_visible==2);
    compat_console_test_video.style.cursor_visible=0;COMPAT_CONSOLE_TEST_CHECK(!memcmp(style,&compat_console_test_video.style,sizeof(*style)));
    compat_console_test_send_error=ERROR_NOT_READY;COMPAT_CONSOLE_TEST_CHECK(!NtvdmConsoleUpdateTextConfiguration(NULL) && GetLastError()==ERROR_NOT_READY);
    compat_console_test_send_error=ERROR_BROKEN_PIPE;COMPAT_CONSOLE_TEST_CHECK(!NtvdmConsoleUpdateTextConfiguration(NULL));compat_console_test_send_error=0;
    compat_console_test_palette_error=ERROR_NO_DATA;COMPAT_CONSOLE_TEST_CHECK(NtvdmConsoleUpdateTextConfiguration(NULL));
    compat_console_test_palette_error=ERROR_ACCESS_DENIED;COMPAT_CONSOLE_TEST_CHECK(!NtvdmConsoleUpdateTextConfiguration(NULL));
    puts("PASS production text packer: original backing stride, visible extent, dual/tall fonts, split cursor, resolved/startup palette, refusal, transport errors and frontend demand");
    return 0;
}
