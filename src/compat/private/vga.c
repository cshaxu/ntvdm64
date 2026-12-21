#define MVDM_CONSOLE_API_IMPLEMENTATION
#include "conapi.h"
#include "console_endpoint.h"
#include "console_win32.h"
#include "console_text.h"
#include "mvdm_softpc_text_video.h"
typedef compat_console_endpoint E;
static const mvdm_text_video_provider *provider;
static E *current(void)
{
    compat_host_context *h=compat_host_context_current();
    return h?h->console_endpoint:NULL;
}
static BOOL result(DWORD e){SetLastError(e);return !e;}
int mvdm_softpc_text_video_bind(const mvdm_text_video_provider *p)
{
    if(!p || !p->copy || !p->palette || !p->local)return result(ERROR_INVALID_PARAMETER);
    if(provider && provider!=p)return result(ERROR_ALREADY_INITIALIZED);
    provider=p;return 1;
}
int mvdm_softpc_text_video_copy(mvdm_softpc_text_video *v){return provider ? provider->copy(v) : 0;}
int mvdm_softpc_text_video_local(void){return provider && provider->local();}
void mvdm_softpc_text_video_refresh_palette(void){if(provider)provider->palette();}
ntvdm_console_graphics *ntvdm_console_graphics_context(void)
{
    E *e=current();return e?e->graphics:NULL;
}
BOOL ntvdm_console_video_async(BOOL active)
{
    E *e=current();return !e || result(worker_base_publication_active(e->publisher,active));
}
DWORD compat_console_send_video_copy(void *ctx,const void *raw,SIZE_T bytes)
{
    E *e=ctx;
    const console_video_description *d=raw;
    if(!d || bytes<sizeof(*d) || bytes-sizeof(*d)!=d->bytes)return ERROR_INVALID_DATA;
    EnterCriticalSection(&e->lock);
    DWORD err=ntcon_worker_video(&e->channel,d,d+1);
    LeaveCriticalSection(&e->lock);
    return err;
}
BOOL ntvdm_console_publish_video(const console_video_description *d,const void *pixels,size_t n)
{
    E *e=current();
    if(!e)return result(ERROR_NOT_READY);
    if(!d && !pixels && !n){
        EnterCriticalSection(&e->lock);
        console_io_request q={.operation=CONSOLE_IO_VIDEO_TEXT,.state={.mode=++e->channel.video_serial}};
        DWORD err=endpoint_call(e,&q,NULL,NULL,0);
        LeaveCriticalSection(&e->lock);
        return result(err);
    }
    if(!d || !pixels || n!=d->bytes || n>SIZE_MAX-sizeof(*d))return result(ERROR_INVALID_DATA);
    console_video_description *packet=malloc(sizeof(*d)+n);
    if(!packet)return result(ERROR_OUTOFMEMORY);
    *packet=*d;memcpy(packet+1,pixels,n);
    BOOL deferred=FALSE;
    DWORD err=worker_base_publication_offer(e->publisher,packet,sizeof(*d)+n,&deferred);
    if(!err && !deferred)err=worker_base_publication_commit(e->publisher,packet,sizeof(*d)+n);
    free(packet);return result(err);
}
void NtvdmConsoleTextColours(const PALETTEENTRY *p)
{
    E *e=current();if(!e)return;
    EnterCriticalSection(&e->palette_lock);
    if(p)memcpy(e->palette,p,sizeof(e->palette));
    e->has_palette=p!=NULL;
    LeaveCriticalSection(&e->palette_lock);
}
BOOL ntvdm_console_text_palette(PALETTEENTRY *p)
{
    E *e=current();if(!e)return result(ERROR_NOT_READY);
    EnterCriticalSection(&e->palette_lock);
    BOOL valid=e->has_palette;
    if(valid)memcpy(p,e->palette,sizeof(e->palette));
    LeaveCriticalSection(&e->palette_lock);
    return valid || result(ERROR_NO_DATA);
}
BOOL WINAPI RegisterConsoleVDM(DWORD mode,HANDLE a,HANDLE b,HANDLE c,DWORD len,LPDWORD size,
    void **state,LPWSTR section,DWORD capacity,COORD dim,void **storage)
{
    (void)a;(void)b;(void)c;(void)len;(void)section;(void)capacity;
    compat_host_context *h=compat_host_context_current();
    if(!compat_host_context_active(h))return result(ERROR_INVALID_HANDLE);
    /* SoftPC retains textBuffer while the VDM is detached. */
    if(mode==CONSOLE_UNREGISTER_VDM)return TRUE;
    if((mode!=CONSOLE_REGISTER_VDM && mode!=CONSOLE_REGISTER_WOW) ||
       !size || !state || !storage || dim.X<=0 || dim.Y<=0)return result(ERROR_INVALID_PARAMETER);
    *size=0;*state=NULL;
    return compat_host_text_acquire_writable(h,dim.X,dim.Y,4,(BYTE **)storage) || result(ERROR_OUTOFMEMORY);
}
BOOL WINAPI InvalidateConsoleDIBits(HANDLE handle,PSMALL_RECT rect)
{
    if(!rect)return result(ERROR_INVALID_PARAMETER);
    int rc=ntvdm_console_graphics_invalidate(handle,rect);
    if(rc)return rc>0;
    compat_host_context *h=compat_host_context_current();
    if(!h)return result(ERROR_INVALID_HANDLE);
    if(handle!=GetStdHandle(STD_OUTPUT_HANDLE)||!h->presentation_text_storage)return result(ERROR_CALL_NOT_IMPLEMENTED);
    if(mvdm_softpc_text_video_local())return TRUE;
    SMALL_RECT r=*rect;
    unsigned w=r.Right-r.Left+1,rows=r.Bottom-r.Top+1;
    if(r.Left<0 || r.Top<0 || r.Right<r.Left || r.Bottom<r.Top ||
       (unsigned)r.Right>=h->columns || (unsigned)r.Bottom>=h->rows)return result(ERROR_INVALID_PARAMETER);
    CHAR_INFO *cells=calloc(w*rows,sizeof(*cells));
    if(!cells)return result(ERROR_OUTOFMEMORY);
    for(unsigned i=0;i<w*rows;i++){
        BYTE *p=h->presentation_text_storage+4*((r.Top+i/w)*h->columns+r.Left+i%w);
        cells[i].Char.AsciiChar=(char)p[0];cells[i].Attributes=p[1];
    }
    BOOL ok=MvdmWriteConsoleOutputA(handle,cells,(COORD){(SHORT)w,(SHORT)rows},(COORD){0},&r);
    free(cells);return ok;
}
