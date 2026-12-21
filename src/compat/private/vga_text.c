#include <windows.h>
#include "console_text.h"
#include "console_io.h"
#include "mvdm_softpc_text_video.h"

static BOOL fail(DWORD error){SetLastError(error);return FALSE;}
BOOL NtvdmConsoleTextRequested(BOOL *out)
{
    if(!out)return fail(ERROR_INVALID_PARAMETER);
    LONG a[4]={0};
    int rc=ntvdm_console_window_query(CONSOLE_WINDOW_TEXT_FRAME_REQUIRED,a);
    *out=rc>0 && a[0];
    return rc!=0 || GetLastError()==ERROR_NOT_READY;
}
static BOOL palette(HPALETTE handle,uint32_t *rgb,BOOL config)
{
    PALETTEENTRY p[16];
    if(!ntvdm_console_text_palette(p)){
        if(GetLastError()!=ERROR_NO_DATA)return FALSE;
        mvdm_softpc_text_video_refresh_palette();
        if(!ntvdm_console_text_palette(p)){
            if(GetLastError()!=ERROR_NO_DATA)return FALSE;
            if(!handle)return config || fail(ERROR_INVALID_HANDLE);
            if(GetPaletteEntries(handle,0,16,p)!=16)return fail(ERROR_INVALID_HANDLE);
        }
    }
    for(int i=0;i<16;i++)rgb[i]=(p[i].peRed<<16)|(p[i].peGreen<<8)|p[i].peBlue;
    return TRUE;
}
static BOOL update(HPALETTE handle,BOOL config)
{
    compat_host_context *h=compat_host_context_current();
    mvdm_softpc_text_video v;
    if(!h || !h->console_endpoint || !mvdm_softpc_text_video_copy(&v))return TRUE;
    console_video_description d={.kind=CONSOLE_VIDEO_TEXT_CONFIGURATION,.bytes=sizeof(console_text_style)};
    if(!palette(handle,d.palette,config))return FALSE;
    v.style.cursor_visible=!config && v.style.cursor_visible;
    if(config)return ntvdm_console_publish_video(&d,&v.style,d.bytes);
    uint32_t w,rows,n;
    if(!compat_host_text_describe(h,&w,&rows,&n) || !v.columns || !v.rows ||
       w<v.columns || rows<v.rows || n/rows/w<2 || n>MAXDWORD-sizeof(console_text_style))
        return fail(ERROR_INVALID_DATA);
    uint32_t step=n/rows/w;
    if((step!=2 && step!=4) || w*rows*step!=n)return fail(ERROR_INVALID_DATA);
    d.kind=CONSOLE_VIDEO_TEXT_FRAME;d.width=v.columns;d.height=v.rows;
    d.stride=v.columns*2;d.bytes+=d.stride*v.rows;
    console_text_style *s=malloc(sizeof(*s)+n);
    if(!s)return fail(ERROR_OUTOFMEMORY);
    BYTE *cells=(BYTE *)(s+1);
    if(!compat_host_text_snapshot(h,cells,n,&w,&rows,&n)){
        free(s);return fail(ERROR_INVALID_DATA);
    }
    for(unsigned y=0;y<v.rows;y++)for(unsigned x=0;x<v.columns;x++)
        memmove(cells+y*d.stride+2*x,cells+(y*w+x)*step,2);
    *s=v.style;
    BOOL ok=ntvdm_console_publish_video(&d,s,d.bytes);
    free(s);return ok;
}
BOOL NtvdmConsoleUpdateText(HPALETTE h){return update(h,FALSE);}
BOOL NtvdmConsoleUpdateTextConfiguration(HPALETTE h){return update(h,TRUE);}
