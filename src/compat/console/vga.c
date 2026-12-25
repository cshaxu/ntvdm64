#define MVDM_CONSOLE_API_IMPLEMENTATION
#include "../xp-abi/conapi.h"
#include "console_win32_interface.h"
#include "../include/console_text.h"
#include "console_endpoint_interface.h"
#include "../include/mvdm_softpc_text_video.h"
typedef compat_console_endpoint compat_console_console;
typedef compat_console_video_description compat_console_frame;
static const mvdm_text_video_provider *compat_console_provider;
static BOOL compat_console_result(DWORD status){SetLastError(status);return status==0;}
int compat_console_softpc_text_video_bind(const mvdm_text_video_provider *ops){
    if(!ops || !ops->local || !ops->palette || !ops->copy)return compat_console_result(ERROR_INVALID_PARAMETER);
    if(compat_console_provider && ops!=compat_console_provider)return compat_console_result(ERROR_ALREADY_INITIALIZED);
    compat_console_provider=ops;
    return TRUE;
}
int compat_console_softpc_text_video_copy(mvdm_softpc_text_video *out){
    if(!compat_console_provider)return 0;
    return compat_console_provider->copy(out);
}
void compat_console_softpc_text_video_refresh_palette(void){if(compat_console_provider!=NULL)compat_console_provider->palette();}
compat_console_graphics *compat_console_graphics_context(void){
    compat_console_console *ep=compat_console_current();
    return ep?ep->graphics:NULL;
}
BOOL ntvdm_console_video_async(BOOL enabled){
    compat_console_console *ep=compat_console_current();
    return !ep || compat_console_result(compat_console_worker_base_publication_active(ep->publisher,enabled));
}
DWORD compat_console_send_video_copy(void *context,const void *data,SIZE_T n){
    compat_console_console *ep=context;
    const compat_console_frame *frame=data;
    if(!frame || n<sizeof(compat_console_frame) || frame->bytes!=n-sizeof(compat_console_frame))return ERROR_INVALID_DATA;
    EnterCriticalSection(&ep->lock);
    DWORD status=compat_console_ntcon_worker_video(&ep->channel,frame,frame+1,NULL);
    LeaveCriticalSection(&ep->lock);
    return status;
}
BOOL compat_console_publish_video(const compat_console_frame *format,const void *data,size_t n){
    compat_console_console *ep=compat_console_current();
    if(!ep)return compat_console_result(ERROR_NOT_READY);
    if(!format && !data && !n){
        compat_console_io_request req={.operation=COMPAT_CONSOLE_IO_VIDEO_TEXT};
        EnterCriticalSection(&ep->lock);
        req.state.mode=++ep->channel.video_serial;
        DWORD status=compat_console_endpoint_call(ep,&req,NULL,NULL,0);
        LeaveCriticalSection(&ep->lock);
        return compat_console_result(status);
    }
    if(!format || !data || format->bytes!=n || n>SIZE_MAX-sizeof(compat_console_frame))return compat_console_result(ERROR_INVALID_PARAMETER);
    size_t size=sizeof(compat_console_frame)+n;
    compat_console_frame *packet=HeapAlloc(GetProcessHeap(),0,size);
    if(!packet)return compat_console_result(ERROR_OUTOFMEMORY);
    *packet=*format;
    memcpy(packet+1,data,n);
    return compat_console_result(compat_console_worker_base_publication_submit(ep->publisher,packet,size,TRUE));
}
void NtvdmConsoleTextColours(const PALETTEENTRY *colors){
    compat_console_console *ep=compat_console_current();
    if(!ep)return;
    EnterCriticalSection(&ep->palette_lock);
    ep->has_palette=colors!=NULL;
    if(colors)memcpy(ep->palette,colors,sizeof ep->palette);
    LeaveCriticalSection(&ep->palette_lock);
}
BOOL compat_console_text_palette(PALETTEENTRY *out){
    compat_console_console *ep=compat_console_current();
    if(!ep)return compat_console_result(ERROR_NOT_READY);
    EnterCriticalSection(&ep->palette_lock);
    BOOL found=ep->has_palette;
    if(found)memcpy(out,ep->palette,sizeof ep->palette);
    LeaveCriticalSection(&ep->palette_lock);
    return found || compat_console_result(ERROR_NO_DATA);
}
BOOL WINAPI RegisterConsoleVDM(DWORD op,HANDLE a,HANDLE b,HANDLE c,DWORD len,LPDWORD bytes,PVOID *state,
                               LPWSTR section,DWORD capacity,COORD size,PVOID *buffer){
    (void)a;(void)b;(void)c;(void)len;(void)section;(void)capacity;
    compat_host_context *ctx=compat_host_context_current();
    if(!compat_host_context_active(ctx))return compat_console_result(ERROR_INVALID_HANDLE);
    if(op==CONSOLE_UNREGISTER_VDM)return TRUE;
    if(!(op==CONSOLE_REGISTER_WOW || op==CONSOLE_REGISTER_VDM) || !bytes || !state || !buffer ||
       size.X<1 || size.Y<1)return compat_console_result(ERROR_INVALID_PARAMETER);
    *state=NULL;*bytes=0;
    return compat_worker_host_text_acquire_writable(ctx,size.X,size.Y,4,(BYTE **)buffer) || compat_console_result(ERROR_OUTOFMEMORY);
}
BOOL WINAPI InvalidateConsoleDIBits(HANDLE output,PSMALL_RECT area){
    if(!area)return compat_console_result(ERROR_INVALID_PARAMETER);
    int graphics=compat_console_graphics_invalidate(output,area);
    if(graphics)return graphics>0;
    compat_host_context *ctx=compat_host_context_current();
    if(!ctx)return compat_console_result(ERROR_INVALID_HANDLE);
    if(!ctx->presentation_text_storage || output!=GetStdHandle(STD_OUTPUT_HANDLE))return compat_console_result(ERROR_CALL_NOT_IMPLEMENTED);
    if(compat_console_provider && compat_console_provider->local())return TRUE;
    SMALL_RECT r=*area;
    if(r.Left<0 || r.Top<0 || r.Left>r.Right || r.Top>r.Bottom ||
       (unsigned)r.Right>=ctx->columns || (unsigned)r.Bottom>=ctx->rows)return compat_console_result(ERROR_INVALID_PARAMETER);
    /* nt_text already updated the shared plane. Publish it once at the VGA
       update boundary. Only a native Console needs the rectangle here. */
    if(ctx->console_endpoint)return TRUE;
    unsigned width=r.Right+1-r.Left,height=r.Bottom+1-r.Top;
    CHAR_INFO *text=calloc(width*height,sizeof *text);
    if(!text)return compat_console_result(ERROR_OUTOFMEMORY);
    for(unsigned y=0;y<height;y++){
        BYTE *line=ctx->presentation_text_storage+4*((r.Top+y)*ctx->columns+r.Left);
        for(unsigned x=0;x<width;x++)text[y*width+x]=(CHAR_INFO){.Char.AsciiChar=(CHAR)line[4*x],.Attributes=line[4*x+1]};
    }
    BOOL sent=WriteConsoleOutputA(output,text,(COORD){(SHORT)width,(SHORT)height},(COORD){0},&r);
    free(text);return sent;
}
