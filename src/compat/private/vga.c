#define MVDM_CONSOLE_API_IMPLEMENTATION
#include "conapi.h"
#include "console_win32.h"
#include "console_text.h"
#include "console_endpoint.h"
#include "mvdm_softpc_text_video.h"
typedef compat_console_endpoint Console;
typedef console_video_description Frame;
static const mvdm_text_video_provider *provider;
static BOOL result(DWORD status){SetLastError(status);return status==0;}
int mvdm_softpc_text_video_bind(const mvdm_text_video_provider *ops){
    if(!ops || !ops->local || !ops->palette || !ops->copy)return result(ERROR_INVALID_PARAMETER);
    if(provider && ops!=provider)return result(ERROR_ALREADY_INITIALIZED);
    provider=ops;
    return TRUE;
}
int mvdm_softpc_text_video_copy(mvdm_softpc_text_video *out){
    if(!provider)return 0;
    return provider->copy(out);
}
void mvdm_softpc_text_video_refresh_palette(void){if(provider!=NULL)provider->palette();}
ntvdm_console_graphics *ntvdm_console_graphics_context(void){
    Console *ep=compat_console_current();
    return ep?ep->graphics:NULL;
}
BOOL ntvdm_console_video_async(BOOL enabled){
    Console *ep=compat_console_current();
    return !ep || result(worker_base_publication_active(ep->publisher,enabled));
}
DWORD compat_console_send_video_copy(void *context,const void *data,SIZE_T n){
    Console *ep=context;
    const Frame *frame=data;
    if(!frame || n<sizeof(Frame) || frame->bytes!=n-sizeof(Frame))return ERROR_INVALID_DATA;
    EnterCriticalSection(&ep->lock);
    DWORD status=ntcon_worker_video(&ep->channel,frame,frame+1,NULL);
    LeaveCriticalSection(&ep->lock);
    return status;
}
BOOL ntvdm_console_publish_video(const Frame *format,const void *data,size_t n){
    Console *ep=compat_console_current();
    if(!ep)return result(ERROR_NOT_READY);
    if(!format && !data && !n){
        console_io_request req={.operation=CONSOLE_IO_VIDEO_TEXT};
        EnterCriticalSection(&ep->lock);
        req.state.mode=++ep->channel.video_serial;
        DWORD status=endpoint_call(ep,&req,NULL,NULL,0);
        LeaveCriticalSection(&ep->lock);
        return result(status);
    }
    if(!format || !data || format->bytes!=n || n>SIZE_MAX-sizeof(Frame))return result(ERROR_INVALID_PARAMETER);
    size_t size=sizeof(Frame)+n;
    Frame *packet=HeapAlloc(GetProcessHeap(),0,size);
    if(!packet)return result(ERROR_OUTOFMEMORY);
    *packet=*format;
    memcpy(packet+1,data,n);
    return result(worker_base_publication_submit(ep->publisher,packet,size,TRUE));
}
void NtvdmConsoleTextColours(const PALETTEENTRY *colors){
    Console *ep=compat_console_current();
    if(!ep)return;
    EnterCriticalSection(&ep->palette_lock);
    ep->has_palette=colors!=NULL;
    if(colors)memcpy(ep->palette,colors,sizeof ep->palette);
    LeaveCriticalSection(&ep->palette_lock);
}
BOOL ntvdm_console_text_palette(PALETTEENTRY *out){
    Console *ep=compat_console_current();
    if(!ep)return result(ERROR_NOT_READY);
    EnterCriticalSection(&ep->palette_lock);
    BOOL found=ep->has_palette;
    if(found)memcpy(out,ep->palette,sizeof ep->palette);
    LeaveCriticalSection(&ep->palette_lock);
    return found || result(ERROR_NO_DATA);
}
BOOL WINAPI RegisterConsoleVDM(DWORD op,HANDLE a,HANDLE b,HANDLE c,DWORD len,LPDWORD bytes,PVOID *state,
                               LPWSTR section,DWORD capacity,COORD size,PVOID *buffer){
    (void)a;(void)b;(void)c;(void)len;(void)section;(void)capacity;
    compat_host_context *ctx=compat_host_context_current();
    if(!compat_host_context_active(ctx))return result(ERROR_INVALID_HANDLE);
    if(op==CONSOLE_UNREGISTER_VDM)return TRUE;
    if(!(op==CONSOLE_REGISTER_WOW || op==CONSOLE_REGISTER_VDM) || !bytes || !state || !buffer ||
       size.X<1 || size.Y<1)return result(ERROR_INVALID_PARAMETER);
    *state=NULL;*bytes=0;
    return compat_host_text_acquire_writable(ctx,size.X,size.Y,4,(BYTE **)buffer) || result(ERROR_OUTOFMEMORY);
}
BOOL WINAPI InvalidateConsoleDIBits(HANDLE output,PSMALL_RECT area){
    if(!area)return result(ERROR_INVALID_PARAMETER);
    int graphics=ntvdm_console_graphics_invalidate(output,area);
    if(graphics)return graphics>0;
    compat_host_context *ctx=compat_host_context_current();
    if(!ctx)return result(ERROR_INVALID_HANDLE);
    if(!ctx->presentation_text_storage || output!=GetStdHandle(STD_OUTPUT_HANDLE))return result(ERROR_CALL_NOT_IMPLEMENTED);
    if(provider && provider->local())return TRUE;
    SMALL_RECT r=*area;
    if(r.Left<0 || r.Top<0 || r.Left>r.Right || r.Top>r.Bottom ||
       (unsigned)r.Right>=ctx->columns || (unsigned)r.Bottom>=ctx->rows)return result(ERROR_INVALID_PARAMETER);
    /* nt_text already updated the shared plane. Publish it once at the VGA
       update boundary. Only a native Console needs the rectangle here. */
    if(ctx->console_endpoint)return TRUE;
    unsigned width=r.Right+1-r.Left,height=r.Bottom+1-r.Top;
    CHAR_INFO *text=calloc(width*height,sizeof *text);
    if(!text)return result(ERROR_OUTOFMEMORY);
    for(unsigned y=0;y<height;y++){
        BYTE *line=ctx->presentation_text_storage+4*((r.Top+y)*ctx->columns+r.Left);
        for(unsigned x=0;x<width;x++)text[y*width+x]=(CHAR_INFO){.Char.AsciiChar=(CHAR)line[4*x],.Attributes=line[4*x+1]};
    }
    BOOL sent=WriteConsoleOutputA(output,text,(COORD){(SHORT)width,(SHORT)height},(COORD){0},&r);
    free(text);return sent;
}
