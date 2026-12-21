#include "console_graphics.h"
#include "console_text.h"
#include "conapi.h"
#undef CreateConsoleScreenBuffer
#undef SetConsoleActiveScreenBuffer
#undef CloseHandle
typedef ntvdm_console_graphics G;
struct ntvdm_console_graphics {
    worker_base_publication *publisher;
    HANDLE surface,mutex;
    console_video_description d;
    BYTE *pixels,mask[256],saved[1024];
    HRGN pending;
    unsigned x,y,nesting;
    BOOL dirty,painted,abandoned;
    unsigned colors,needed;
    BYTE indices[256];
    LONG cursor;
};
static BOOL lock_surface(G *g)
{
    DWORD status=WaitForSingleObject(g->mutex,INFINITE);
    if(status==WAIT_ABANDONED)g->abandoned=TRUE;
    else if(status!=WAIT_OBJECT_0)return FALSE;
    if(!g->abandoned)return TRUE;
    ReleaseMutex(g->mutex);
    SetLastError(ERROR_ABANDONED_WAIT_0);
    return FALSE;
}
static DWORD capture(void *ctx,void **out,SIZE_T *n)
{
    G *g=ctx;
    *out=NULL;*n=0;
    if(!lock_surface(g))return GetLastError();
    /* A complete indexed frame can precede palette installation. */
    if(g->needed){ReleaseMutex(g->mutex);return 0;}
    *n=sizeof(g->d)+g->d.bytes;
    BYTE *p=HeapAlloc(GetProcessHeap(),0,*n);
    if(p){
        memcpy(p,&g->d,sizeof(g->d));
        memcpy(p+sizeof(g->d),g->pixels,g->d.bytes);
    }
    ReleaseMutex(g->mutex);
    *out=p;return p?0:ERROR_OUTOFMEMORY;
}
G *ntvdm_console_graphics_create(void){return calloc(1,sizeof(G));}
DWORD ntvdm_console_graphics_attach_publisher(G *g,worker_base_publication *p)
{
    g->publisher=p;
    return worker_base_publication_set_capture(p,capture,g);
}
static void clear(G *g)
{
    if(g->pending)DeleteObject(g->pending);
    if(g->mutex)CloseHandle(g->mutex);
    if(g->surface)CloseHandle(g->surface);
    free(g->pixels);
    *g=(G){.publisher=g->publisher};
}
void ntvdm_console_graphics_destroy(G *g){if(g){clear(g);free(g);}}
BOOL graphics_show_cursor(G *g,HANDLE h,BOOL show,LONG *value)
{
    if(!g || !h || h!=g->surface)return FALSE;
    *value=InterlockedAdd(&g->cursor,show?1:-1);return TRUE;
}
static int changed(G *g)
{
    if(g->pending)return 1;
    if(g->nesting){g->dirty=TRUE;return 1;}
    DWORD e=worker_base_publication_signal(g->publisher);
    if(e)SetLastError(e);
    return e?-1:1;
}
static void pointer(G *g,BOOL draw)
{
    for(unsigned y=0;y<32 && y+g->y<g->d.height;++y)
        for(unsigned x=0;x<32 && x+g->x<g->d.width;++x){
            BYTE *p=g->pixels+(y+g->y)*g->d.stride+x+g->x;
            unsigned i=y*32+x,bit=128>>(x%8);
            if(draw){
                g->saved[i]=*p;
                *p=(BYTE)(((g->mask[i/8]&bit)?*p:0)^((g->mask[128+i/8]&bit)?255:0));
            }else *p=g->saved[i];
        }
    g->painted=draw;
}
void ntvdm_console_graphics_v7_pointer(const unsigned char *mask,unsigned short x,unsigned short y,BOOL visible)
{
    G *g=ntvdm_console_graphics_context();
    if(!g || !g->surface || g->pending || g->d.depth!=8)return;
    if(!lock_surface(g))return;
    if(g->painted)pointer(g,FALSE);
    if(visible && mask && x<g->d.width && y<g->d.height){g->x=x;g->y=y;memcpy(g->mask,mask,256);pointer(g,TRUE);}
    ReleaseMutex(g->mutex);
    changed(g);
}
void ntvdm_console_graphics_begin_update(void)
{
    G *g=ntvdm_console_graphics_context();
    if(g && g->surface && !g->nesting++){
        if(!lock_surface(g)){--g->nesting;return;}
        if(g->painted)pointer(g,FALSE);
    }
}
void ntvdm_console_graphics_end_update(void)
{
    G *g=ntvdm_console_graphics_context();
    if(g && g->nesting && !--g->nesting){
        ReleaseMutex(g->mutex);
        if(g->dirty){g->dirty=FALSE;changed(g);}
    }
}
int ntvdm_console_graphics_invalidate(HANDLE h,const SMALL_RECT *r)
{
    G *g=ntvdm_console_graphics_context();
    if(!g || !h || h!=g->surface)return 0;
    if(!r || r->Left<0 || r->Top<0 || r->Right<r->Left || r->Bottom<r->Top ||
       (unsigned)r->Right>=g->d.width || (unsigned)r->Bottom>=g->d.height){
        SetLastError(ERROR_INVALID_PARAMETER);return -1;
    }
    if(g->pending){
        HRGN done=CreateRectRgn(r->Left,r->Top,r->Right+1,r->Bottom+1);
        int left=CombineRgn(g->pending,g->pending,done,RGN_DIFF);
        DeleteObject(done);
        if(left==ERROR)return -1;
        if(left==NULLREGION){DeleteObject(g->pending);g->pending=NULL;}
    }
    return changed(g);
}
int ntvdm_console_graphics_palette(HANDLE h,HPALETTE pal,UINT usage)
{
    G *g=ntvdm_console_graphics_context();(void)usage;
    if(!g || !h || h!=g->surface)return 0;
    PALETTEENTRY colors[256];
    UINT n=GetPaletteEntries(pal,0,256,colors);
    if(!n || !lock_surface(g))return -1;
    for(unsigned i=0;i<g->colors;i++){
        unsigned index=g->indices[i];
        if(index<n)g->d.palette[i]=(colors[index].peRed<<16)|(colors[index].peGreen<<8)|colors[index].peBlue;
    }
    if(n>=g->needed)g->needed=0;
    ReleaseMutex(g->mutex);
    return changed(g);
}
BOOL SetConsolePalette(HANDLE h,HPALETTE pal,UINT usage){return ntvdm_console_graphics_palette(h,pal,usage)>0;}
HANDLE WINAPI MvdmCreateConsoleScreenBuffer(DWORD access,DWORD share,const SECURITY_ATTRIBUTES *sa,DWORD flags,void *raw)
{
    if(flags!=CONSOLE_GRAPHICS_BUFFER)return CreateConsoleScreenBuffer(access,share,sa,flags,raw);
    G *g=ntvdm_console_graphics_context();
    CONSOLE_GRAPHICS_BUFFER_INFO *info=raw;
    BITMAPINFO *b=info?info->lpBitMapInfo:NULL;
    DWORD err=ERROR_INVALID_PARAMETER;
    if(!g || g->surface || !b || info->dwBitMapInfoLength<sizeof(BITMAPINFOHEADER))goto fail;
    BITMAPINFOHEADER k=b->bmiHeader;
    if(k.biSize!=sizeof(k) || k.biPlanes!=1 || k.biWidth<=0 || k.biWidth>SHRT_MAX ||
       !k.biHeight || k.biHeight< -SHRT_MAX || k.biHeight>SHRT_MAX)goto fail;
    if((k.biBitCount!=8 && k.biBitCount!=1) || k.biCompression!=BI_RGB ||
       (info->dwUsage!=DIB_RGB_COLORS && info->dwUsage!=DIB_PAL_COLORS)){err=ERROR_NOT_SUPPORTED;goto fail;}
    unsigned colors=k.biClrUsed?k.biClrUsed:1u<<k.biBitCount;
    BOOL indexed=info->dwUsage==DIB_PAL_COLORS;
    if(colors>(1u<<k.biBitCount) || info->dwBitMapInfoLength<sizeof(k)+colors*(indexed?sizeof(WORD):sizeof(RGBQUAD)))goto fail;
    g->d=(console_video_description){.width=k.biWidth,.height=abs(k.biHeight),.depth=k.biBitCount,
        .stride=((k.biWidth*k.biBitCount+31)/32)*4};
    g->d.bytes=g->d.height*g->d.stride;
    g->colors=colors;
    g->needed=0;
    for(unsigned i=0;i<colors;i++){
        unsigned index=indexed?((WORD *)b->bmiColors)[i]:i;
        if(index>255)goto fail;
        g->indices[i]=(BYTE)index;
        if(indexed)g->needed=max(g->needed,index+1);
        else g->d.palette[i]=(b->bmiColors[i].rgbRed<<16)|(b->bmiColors[i].rgbGreen<<8)|b->bmiColors[i].rgbBlue;
    }
    g->surface=CreateEventW(NULL,TRUE,FALSE,NULL);
    g->mutex=CreateMutexW(NULL,FALSE,NULL);
    g->pending=CreateRectRgn(0,0,k.biWidth,g->d.height);
    g->pixels=calloc(1,g->d.bytes);
    if(!g->surface || !g->mutex || !g->pending || !g->pixels ||
       !DuplicateHandle(GetCurrentProcess(),g->mutex,GetCurrentProcess(),&info->hMutex,0,FALSE,DUPLICATE_SAME_ACCESS)){
        err=ERROR_NOT_ENOUGH_MEMORY;clear(g);goto fail;
    }
    info->lpBitMap=g->pixels;
    return g->surface;
fail:
    ntvdm_console_publish_video(NULL,NULL,0);SetLastError(err);return INVALID_HANDLE_VALUE;
}
BOOL WINAPI MvdmSetConsoleActiveScreenBuffer(HANDLE h)
{
    G *g=ntvdm_console_graphics_context();
    if(!g || !h || h!=g->surface)return SetConsoleActiveScreenBuffer(h);
    return ntvdm_console_video_async(TRUE) && changed(g)>0;
}
BOOL MvdmSelectConsoleTextBuffer(HANDLE h,BOOL replacing)
{
    (void)h;
    return ntvdm_console_video_async(FALSE) && (replacing || ntvdm_console_publish_video(NULL,NULL,0));
}
BOOL WINAPI MvdmCloseConsoleHandle(HANDLE h)
{
    G *g=ntvdm_console_graphics_context();
    if(!g || !h || h!=g->surface)return CloseHandle(h);
    if(!ntvdm_console_video_async(FALSE))return FALSE;
    clear(g);return TRUE;
}
