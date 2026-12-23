#include "console_text.h"
#include "console_io.h"
#include "mvdm_softpc_text_video.h"
#include "console_endpoint.h"

static BOOL reject(DWORD status){SetLastError(status);return FALSE;}
BOOL NtvdmConsoleTextRequested(BOOL *requested){
    if(!requested)return reject(ERROR_INVALID_PARAMETER);
    LONG info[4]={0};
    int status=ntvdm_console_window_query(CONSOLE_WINDOW_TEXT_FRAME_REQUIRED,info);
    *requested=status>0 && info[0]!=0;
    return status || GetLastError()==ERROR_NOT_READY;
}
static BOOL load_colors(HPALETTE fallback,BOOL style_only,console_video_description *d){
    PALETTEENTRY colors[16];
    for(unsigned attempt=0;!ntvdm_console_text_palette(colors);attempt++){
        if(GetLastError()!=ERROR_NO_DATA)return FALSE;
        if(!attempt){mvdm_softpc_text_video_refresh_palette();continue;}
        if(!fallback && style_only)return TRUE;
        if(!fallback || GetPaletteEntries(fallback,0,16,colors)!=16)return reject(ERROR_INVALID_HANDLE);
        break;
    }
    for(unsigned i=0;i<16;i++)d->palette[i]=RGB(colors[i].peBlue,colors[i].peGreen,colors[i].peRed);
    return TRUE;
}
static BOOL project(HPALETTE colors,BOOL style_only){
    mvdm_softpc_text_video text;
    compat_host_context *ctx=compat_host_context_current();
    if(!ctx || !ctx->console_endpoint || !mvdm_softpc_text_video_copy(&text))return TRUE;
    console_video_description d={.kind=CONSOLE_VIDEO_TEXT_CONFIGURATION,.bytes=sizeof text.style};
    if(!load_colors(colors,style_only,&d))return FALSE;
    text.style.cursor_visible=text.style.cursor_visible && !style_only;
    if(style_only)return ntvdm_console_publish_video(&d,&text.style,d.bytes);
    uint32_t width,height,n;
    if(!text.columns || !text.rows || !compat_host_text_describe(ctx,&width,&height,&n) ||
       width<text.columns || height<text.rows || n>SIZE_MAX-sizeof d-sizeof text.style)return reject(ERROR_INVALID_DATA);
    unsigned step=n/height/width;
    if((step!=2 && step!=4) || (uint64_t)width*height*step!=n)return reject(ERROR_INVALID_DATA);
    console_video_description *packet=HeapAlloc(GetProcessHeap(),0,sizeof d+sizeof text.style+n);
    if(!packet)return reject(ERROR_OUTOFMEMORY);
    BYTE *cells=(BYTE *)(packet+1)+sizeof text.style;
    if(!compat_host_text_snapshot(ctx,cells,n,&width,&height,&n)){
        HeapFree(GetProcessHeap(),0,packet);return reject(ERROR_INVALID_DATA);
    }
    d.kind=CONSOLE_VIDEO_TEXT_FRAME;d.width=text.columns;d.height=text.rows;
    d.stride=2*d.width;d.bytes+=d.height*d.stride;
    for(unsigned y=0;y<d.height;y++){
        BYTE *line=cells+y*width*step,*dest=cells+y*d.stride;
        if(step==2)memmove(dest,line,d.stride);
        else for(unsigned x=0;x<d.width;x++)memmove(dest+2*x,line+4*x,2);
    }
    *packet=d;
    memcpy(packet+1,&text.style,sizeof text.style);
    compat_console_endpoint *ep=ctx->console_endpoint;
    DWORD status=worker_base_publication_submit(ep->publisher,packet,sizeof d+d.bytes,TRUE);
    SetLastError(status);return !status;
}
BOOL NtvdmConsoleUpdateTextConfiguration(HPALETTE fallback){return project(fallback,TRUE);}
BOOL NtvdmConsoleUpdateText(HPALETTE fallback){return project(fallback,FALSE);}
