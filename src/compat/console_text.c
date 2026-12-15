/* Recovered from 286d54a3 presentation/text_producer.c: retain original
 * RegisterConsoleVDM cells and EGA metadata, replace worker UI/library frame
 * assembly with the admitted copied worker/frontend wire record. */
#include "include/console_text.h"
#include "include/console_services.h"
#include "include/console_graphics.h"
#include "include/host_context.h"
#include "compat/include/console_io.h"
#include "compat/include/mvdm_softpc_text_video.h"
#include <string.h>

static BOOL read_text_palette(PALETTEENTRY colours[16])
{
    if(ntvdm_console_text_palette(colours))return TRUE;
    if(GetLastError()!=ERROR_NO_DATA)return FALSE;
    /* A graphics-only guest may return to text and complete before its first
     * text palette tick. Resolve through the original VGA owner, not NULL GDI. */
    mvdm_softpc_text_video_refresh_palette();
    return ntvdm_console_text_palette(colours);
}

BOOL NtvdmConsoleTextRequested(BOOL *requested)
{
    LONG values[4]={0};
    int result;
    if (!requested) { SetLastError(ERROR_INVALID_PARAMETER);return FALSE; }
    *requested=FALSE;
    result=ntvdm_console_window_query(CONSOLE_WINDOW_TEXT_FRAME_REQUIRED,values);
    if (result<0) return TRUE; /* No character frontend, e.g. WOW. */
    /* Route selection runs before the broker has necessarily bound this
     * worker to the frontend.  This is a readiness query, not a paint: defer
     * the selection to the next software tick while the authorized binding
     * settles.  Actual text/configuration publication below still reports a
     * rejected frontend operation to its caller. */
    if (!result && GetLastError()==ERROR_NOT_READY) return TRUE;
    if (!result) return FALSE;
    *requested=values[0]!=0;
    return TRUE;
}

BOOL NtvdmConsoleUpdateText(HPALETTE palette)
{
    compat_host_context *owner=compat_host_context_current();
    mvdm_softpc_text_video video;
    console_video_description description={0};
    console_text_style *style;
    PALETTEENTRY colours[16];
    uint32_t columns,rows,bytes,stride,index,row;
    BYTE *text,*payload;
    DWORD error;
    BOOL result=FALSE;
    if (!owner || !owner->console_endpoint) return TRUE;
    if (!compat_host_text_describe(owner,&columns,&rows,&bytes)) {
        SetLastError(ERROR_NOT_READY);return FALSE;
    }
    if (!mvdm_softpc_text_video_copy(&video)) return TRUE;
    if (!columns || !rows || columns>160 || rows>96 || !video.columns || !video.rows ||
        video.columns>columns || video.rows>rows || bytes%(columns*rows) ||
        bytes/(columns*rows)<2 || bytes>SIZE_MAX-sizeof(*style)) { SetLastError(ERROR_INVALID_DATA);return FALSE; }
    if (!read_text_palette(colours)) {
        if (GetLastError()!=ERROR_NO_DATA) return FALSE;
        /* Only before the original VGA owner has published resolved colours. */
        if (GetPaletteEntries(palette,0,16,colours)!=16) {
            SetLastError(ERROR_INVALID_HANDLE);return FALSE;
        }
    }
    description.kind=CONSOLE_VIDEO_TEXT_FRAME;
    description.width=video.columns;description.height=video.rows;
    description.stride=video.columns*2;
    description.bytes=sizeof(*style)+description.stride*video.rows;
    payload=HeapAlloc(GetProcessHeap(),0,sizeof(*style)+bytes);
    if (!payload) { SetLastError(ERROR_NOT_ENOUGH_MEMORY);return FALSE; }
    text=payload+sizeof(*style);
    if (!compat_host_text_snapshot(owner,text,bytes,NULL,NULL,NULL)) {
        SetLastError(ERROR_INVALID_DATA);goto done;
    }
    style=(console_text_style *)payload;
    ZeroMemory(style,sizeof(*style));
    style->font_height=video.font_height;style->attribute_font_select=video.attribute_font_select!=0;
    style->cursor_column=video.cursor_column;style->cursor_row=video.cursor_row;
    style->cursor_start=video.cursor_start;style->cursor_height=video.cursor_height;
    style->cursor_start1=video.cursor_start1;style->cursor_height1=video.cursor_height1;
    style->cursor_visible=video.cursor_visible!=0;
    memcpy(style->fonts,video.fonts,sizeof(style->fonts));
    for (index=0;index<16;++index)
        description.palette[index]=((uint32_t)colours[index].peRed<<16) |
            ((uint32_t)colours[index].peGreen<<8) | colours[index].peBlue;
    stride=bytes/(columns*rows);
    /* Pack forward in the snapshot. The visible width never exceeds the
     * backing width and each source cell contains at least two bytes. */
    for (row=0;row<video.rows;++row) {
        BYTE *source=text+row*columns*stride;
        BYTE *dest=text+row*description.stride;
        for (index=0;index<video.columns;++index) {
            dest[2*index]=source[stride*index];
            dest[2*index+1]=source[stride*index+1];
        }
    }
    result=ntvdm_console_publish_video(&description,payload,description.bytes);
done:
    error=GetLastError();
    HeapFree(GetProcessHeap(),0,payload);
    SetLastError(error);return result;
}

BOOL NtvdmConsoleUpdateTextConfiguration(HPALETTE palette)
{
    mvdm_softpc_text_video video;
    console_video_description description={0};
    console_text_style style={0};
    PALETTEENTRY colours[16];
    compat_host_context *owner=compat_host_context_current();
    unsigned index;
    if(!owner || !owner->console_endpoint)return TRUE;
    /* Snapshot on the original video owner. Do not initialize a Console,
     * resize a screen, or disable STREAM_IO just to obtain its font. */
    if(!mvdm_softpc_text_video_copy(&video))return TRUE;
    if(!read_text_palette(colours)) {
        if(GetLastError()!=ERROR_NO_DATA)return FALSE;
        if(!palette)return TRUE; /* Original palette not initialized yet. */
        if(GetPaletteEntries(palette,0,16,colours)!=16)return FALSE;
    }
    style.font_height=video.font_height;
    style.attribute_font_select=video.attribute_font_select!=0;
    memcpy(style.fonts,video.fonts,sizeof(style.fonts));
    description.kind=CONSOLE_VIDEO_TEXT_CONFIGURATION;
    description.bytes=sizeof(style);
    for(index=0;index<16;++index)
        description.palette[index]=((uint32_t)colours[index].peRed<<16) |
            ((uint32_t)colours[index].peGreen<<8)|colours[index].peBlue;
    return ntvdm_console_publish_video(&description,&style,sizeof(style));
}
