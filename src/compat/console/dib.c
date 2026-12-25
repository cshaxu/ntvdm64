#include "../include/console_graphics.h"
#include "../include/console_text.h"
#include "../xp-abi/conapi.h"
#include <stdlib.h>
#undef CloseHandle
#undef SetConsoleActiveScreenBuffer
#undef CreateConsoleScreenBuffer
typedef compat_console_graphics compat_console_bitmap;
typedef compat_console_video_description compat_console_format;
struct compat_console_graphics {
    compat_console_worker_base_publication *sink;
    compat_console_format format;
    HANDLE id,lock;
    HRGN uncovered;
    BYTE *image,lookup[256],under[1024];
    unsigned entries,missing,level,x,y;
    BOOL poisoned,dirty,overlay;
    LONG visibility;
};
compat_console_bitmap *compat_console_graphics_create(void){return calloc(1,sizeof(compat_console_bitmap));}
static compat_console_bitmap *compat_console_surface(HANDLE h){
    compat_console_bitmap *b=compat_console_graphics_context();
    return b && h && b->id==h?b:NULL;
}
static void compat_console_release(compat_console_bitmap *b){
    if(b->id)CloseHandle(b->id);
    if(b->lock)CloseHandle(b->lock);
    if(b->uncovered)DeleteObject(b->uncovered);
    free(b->image);
    *b=(compat_console_bitmap){.sink=b->sink};
}
void compat_console_graphics_destroy(compat_console_bitmap *b){if(b)compat_console_release(b);free(b);}
static BOOL compat_console_enter(compat_console_bitmap *b){
    switch(WaitForSingleObject(b->lock,INFINITE)){
    case WAIT_ABANDONED:b->poisoned=TRUE;break;
    case WAIT_OBJECT_0:if(!b->poisoned)return TRUE;break;
    default:return FALSE;
    }
    ReleaseMutex(b->lock);SetLastError(ERROR_ABANDONED_WAIT_0);
    return FALSE;
}
static DWORD compat_console_snapshot(void *context,void **out,SIZE_T *size){
    compat_console_bitmap *b=context;
    *out=NULL;*size=0;
    if(!compat_console_enter(b))return GetLastError();
    DWORD status=0;
    if(!b->missing){
        *size=sizeof(compat_console_format)+b->format.bytes;
        compat_console_format *frame=HeapAlloc(GetProcessHeap(),0,*size);
        if(!frame)status=ERROR_OUTOFMEMORY;
        else{*frame=b->format;memcpy(frame+1,b->image,frame->bytes);*out=frame;}
    }
    ReleaseMutex(b->lock);
    return status;
}
DWORD compat_console_graphics_attach_publisher(compat_console_bitmap *b,compat_console_worker_base_publication *sink){
    b->sink=sink;
    return compat_console_worker_base_publication_set_capture(sink,compat_console_snapshot,b);
}
static int compat_console_notify(compat_console_bitmap *b){
    if(b->uncovered)return 1;
    if(b->level){b->dirty=TRUE;return 1;}
    DWORD status=compat_console_worker_base_publication_signal(b->sink);
    if(!status)return 1;
    SetLastError(status);return -1;
}
BOOL compat_console_graphics_show_cursor(compat_console_bitmap *b,HANDLE h,BOOL visible,LONG *count){
    if(!h || !b || b->id!=h)return FALSE;
    *count=InterlockedAdd(&b->visibility,visible?1:-1);
    return TRUE;
}
static void compat_console_cursor(compat_console_bitmap *b,const BYTE *mask){
    unsigned width=min(32u,b->format.width-b->x),height=min(32u,b->format.height-b->y);
    for(unsigned y=0;y<height;y++){
        BYTE *row=b->image+(b->y+y)*b->format.stride+b->x;
        BYTE *save=b->under+y*32;
        if(!mask){memcpy(row,save,width);continue;}
        memcpy(save,row,width);
        for(unsigned x=0;x<width;x++){
            unsigned byte=y*4+x/8,bit=0x80>>(x&7);
            if(!(mask[byte]&bit))row[x]=0;
            if(mask[byte+128]&bit)row[x]^=255;
        }
    }
    b->overlay=mask!=NULL;
}
void compat_console_graphics_v7_pointer(const BYTE *bits,WORD x,WORD y,BOOL on){
    compat_console_bitmap *b=compat_console_graphics_context();
    if(!b || !b->id || b->uncovered || b->format.depth!=8 || !compat_console_enter(b))return;
    if(b->overlay)compat_console_cursor(b,NULL);
    if(on && bits && x<b->format.width && y<b->format.height){b->x=x;b->y=y;compat_console_cursor(b,bits);}
    ReleaseMutex(b->lock);
    compat_console_notify(b);
}
void ntvdm_console_graphics_begin_update(void){
    compat_console_bitmap *b=compat_console_graphics_context();
    if(!b || !b->id)return;
    if(!b->level){
        if(!compat_console_enter(b))return;
        if(b->overlay)compat_console_cursor(b,NULL);
    }
    ++b->level;
}
void ntvdm_console_graphics_end_update(void){
    compat_console_bitmap *b=compat_console_graphics_context();
    if(!b || !b->level || --b->level)return;
    ReleaseMutex(b->lock);
    if(b->dirty){b->dirty=FALSE;compat_console_notify(b);}
}
int compat_console_graphics_invalidate(HANDLE h,const SMALL_RECT *area){
    compat_console_bitmap *b=compat_console_surface(h);
    if(!b)return 0;
    if(!area || area->Left<0 || area->Top<0 || area->Left>area->Right || area->Top>area->Bottom ||
       (unsigned)area->Right>=b->format.width || (unsigned)area->Bottom>=b->format.height){
        SetLastError(ERROR_INVALID_PARAMETER);return -1;
    }
    if(b->uncovered){
        HRGN painted=CreateRectRgn(area->Left,area->Top,1+area->Right,1+area->Bottom);
        if(!painted)return -1;
        int kind=CombineRgn(b->uncovered,b->uncovered,painted,RGN_DIFF);
        DeleteObject(painted);
        if(kind==ERROR)return -1;
        if(kind==NULLREGION){DeleteObject(b->uncovered);b->uncovered=NULL;}
    }
    return compat_console_notify(b);
}
int compat_console_graphics_palette(HANDLE h,HPALETTE source,UINT usage){
    (void)usage;
    compat_console_bitmap *b=compat_console_surface(h);
    if(!b)return 0;
    PALETTEENTRY table[256];
    UINT count=GetPaletteEntries(source,0,ARRAYSIZE(table),table);
    if(!count || !compat_console_enter(b))return -1;
    for(unsigned i=0;i<b->entries;i++)if(b->lookup[i]<count){
        PALETTEENTRY color=table[b->lookup[i]];
        b->format.palette[i]=RGB(color.peBlue,color.peGreen,color.peRed);
    }
    if(count>=b->missing)b->missing=0;
    ReleaseMutex(b->lock);
    return compat_console_notify(b);
}
BOOL SetConsolePalette(HANDLE h,HPALETTE source,UINT usage){return compat_console_graphics_palette(h,source,usage)==1;}
static DWORD compat_console_allocate_bitmap(compat_console_bitmap *b,CONSOLE_GRAPHICS_BUFFER_INFO *info){
    if(!info || !info->lpBitMapInfo || info->dwBitMapInfoLength<sizeof(BITMAPINFOHEADER))return ERROR_INVALID_PARAMETER;
    BITMAPINFO *spec=info->lpBitMapInfo;
    BITMAPINFOHEADER *k=&spec->bmiHeader;
    if(k->biSize!=sizeof *k || k->biPlanes!=1 || k->biWidth<1 || k->biWidth>SHRT_MAX ||
       !k->biHeight || k->biHeight>SHRT_MAX || k->biHeight< -SHRT_MAX)return ERROR_INVALID_PARAMETER;
    BOOL mapped=info->dwUsage==DIB_PAL_COLORS;
    unsigned depth=k->biBitCount;
    if((depth!=1 && depth!=8) || k->biCompression!=BI_RGB || (!mapped && info->dwUsage!=DIB_RGB_COLORS))return ERROR_NOT_SUPPORTED;
    unsigned limit=1u<<depth;
    unsigned count=k->biClrUsed?k->biClrUsed:limit;
    if(count>limit || count*(mapped?sizeof(WORD):sizeof(RGBQUAD))>info->dwBitMapInfoLength-sizeof *k)return ERROR_INVALID_PARAMETER;
    b->entries=count;
    compat_console_format *d=&b->format;
    d->width=k->biWidth;d->height=abs(k->biHeight);d->depth=depth;
    d->stride=4*((d->width*depth+31)/32);d->bytes=d->stride*d->height;
    for(unsigned i=0;i<count;i++){
        unsigned index=mapped?((WORD *)spec->bmiColors)[i]:i;
        if(index>=256)return ERROR_INVALID_PARAMETER;
        b->lookup[i]=(BYTE)index;
        if(mapped)b->missing=max(index+1,b->missing);
        else{RGBQUAD c=spec->bmiColors[i];d->palette[i]=RGB(c.rgbBlue,c.rgbGreen,c.rgbRed);}
    }
    b->id=CreateEventW(NULL,TRUE,FALSE,NULL);
    b->lock=CreateMutexW(NULL,FALSE,NULL);
    b->uncovered=CreateRectRgn(0,0,d->width,d->height);
    b->image=calloc(d->bytes,1);
    HANDLE process=GetCurrentProcess();
    if(!b->id || !b->lock || !b->uncovered || !b->image ||
       !DuplicateHandle(process,b->lock,process,&info->hMutex,0,FALSE,DUPLICATE_SAME_ACCESS))return ERROR_NOT_ENOUGH_MEMORY;
    info->lpBitMap=b->image;
    return 0;
}
HANDLE WINAPI MvdmCreateConsoleScreenBuffer(DWORD access,DWORD share,const SECURITY_ATTRIBUTES *sa,DWORD flags,void *options){
    if(flags!=CONSOLE_GRAPHICS_BUFFER)return CreateConsoleScreenBuffer(access,share,sa,flags,options);
    compat_console_bitmap *b=compat_console_graphics_context();
    DWORD status=ERROR_INVALID_PARAMETER;
    if(b && !b->id){
        status=compat_console_allocate_bitmap(b,options);
        if(!status)return b->id;
        compat_console_release(b);
    }
    compat_console_publish_video(NULL,NULL,0);
    SetLastError(status);return INVALID_HANDLE_VALUE;
}
BOOL WINAPI MvdmSetConsoleActiveScreenBuffer(HANDLE h){
    compat_console_bitmap *b=compat_console_surface(h);
    return b?ntvdm_console_video_async(TRUE) && compat_console_notify(b)>0:SetConsoleActiveScreenBuffer(h);
}
BOOL MvdmSelectConsoleTextBuffer(HANDLE h,BOOL replacing){
    (void)h;
    if(!ntvdm_console_video_async(FALSE))return FALSE;
    return replacing || compat_console_publish_video(NULL,NULL,0);
}
BOOL WINAPI MvdmCloseConsoleHandle(HANDLE h){
    compat_console_bitmap *b=compat_console_surface(h);
    if(!b)return CloseHandle(h);
    if(!ntvdm_console_video_async(FALSE))return FALSE;
    compat_console_release(b);return TRUE;
}
