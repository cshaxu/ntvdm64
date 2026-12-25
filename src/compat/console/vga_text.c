#include "../include/console_text.h"
#include "console_io_interface.h"
#include "../include/mvdm_softpc_text_video.h"
#include "console_endpoint_interface.h"

static BOOL compat_console_reject(DWORD status){SetLastError(status);return FALSE;}
BOOL NtvdmConsoleTextRequested(BOOL *requested){
    if(!requested)return compat_console_reject(ERROR_INVALID_PARAMETER);
    compat_console_endpoint *ep=compat_console_current();
    *requested=ep && ep->window;
    return !ep || !ep->channel.failure || compat_console_reject(ep->channel.failure);
}
static BOOL compat_console_load_colors(HPALETTE fallback,BOOL style_only,compat_console_video_description *d){
    PALETTEENTRY colors[16];
    for(unsigned attempt=0;!compat_console_text_palette(colors);attempt++){
        if(GetLastError()!=ERROR_NO_DATA)return FALSE;
        if(!attempt){compat_console_softpc_text_video_refresh_palette();continue;}
        if(!fallback && style_only)return TRUE;
        if(!fallback || GetPaletteEntries(fallback,0,16,colors)!=16)return compat_console_reject(ERROR_INVALID_HANDLE);
        break;
    }
    for(unsigned i=0;i<16;i++)d->palette[i]=RGB(colors[i].peBlue,colors[i].peGreen,colors[i].peRed);
    return TRUE;
}
static BOOL compat_console_project(HPALETTE colors,BOOL style_only){
    mvdm_softpc_text_video text;
    compat_host_context *ctx=compat_host_context_current();
    if(!ctx || !ctx->console_endpoint || !compat_console_softpc_text_video_copy(&text))return TRUE;
    compat_console_video_description d={.kind=COMPAT_CONSOLE_VIDEO_TEXT_CONFIGURATION,.bytes=sizeof text.style};
    if(!compat_console_load_colors(colors,style_only,&d))return FALSE;
    text.style.cursor_visible=text.style.cursor_visible && !style_only;
    if(style_only)return compat_console_publish_video(&d,&text.style,d.bytes);
    uint32_t width,height,n;
    if(!text.columns || !text.rows || !compat_worker_host_text_describe(ctx,&width,&height,&n) ||
       width<text.columns || height<text.rows || n>SIZE_MAX-sizeof d-sizeof text.style)return compat_console_reject(ERROR_INVALID_DATA);
    unsigned step=n/height/width;
    if((step!=2 && step!=4) || (uint64_t)width*height*step!=n)return compat_console_reject(ERROR_INVALID_DATA);
    compat_console_video_description *packet=HeapAlloc(GetProcessHeap(),0,sizeof d+sizeof text.style+n);
    if(!packet)return compat_console_reject(ERROR_OUTOFMEMORY);
    BYTE *cells=(BYTE *)(packet+1)+sizeof text.style;
    if(!compat_worker_host_text_snapshot(ctx,cells,n,&width,&height,&n)){
        HeapFree(GetProcessHeap(),0,packet);return compat_console_reject(ERROR_INVALID_DATA);
    }
    d.kind=COMPAT_CONSOLE_VIDEO_TEXT_FRAME;d.width=text.columns;d.height=text.rows;
    d.stride=2*d.width;d.bytes+=d.height*d.stride;
    for(unsigned y=0;y<d.height;y++){
        BYTE *line=cells+y*width*step,*dest=cells+y*d.stride;
        if(step==2)memmove(dest,line,d.stride);
        else for(unsigned x=0;x<d.width;x++)memmove(dest+2*x,line+4*x,2);
    }
    *packet=d;
    memcpy(packet+1,&text.style,sizeof text.style);
    compat_console_endpoint *ep=ctx->console_endpoint;
    DWORD status=compat_console_worker_base_publication_submit(ep->publisher,packet,sizeof d+d.bytes,TRUE);
    SetLastError(status);return !status;
}
BOOL NtvdmConsoleUpdateTextConfiguration(HPALETTE fallback){return compat_console_project(fallback,TRUE);}
BOOL NtvdmConsoleUpdateText(HPALETTE fallback){return compat_console_project(fallback,FALSE);}
