#include "compat/include/console_video_buffer.h"
#include "compat/include/console_grid.h"
#include <stdlib.h>
typedef frontend_video Video;
typedef console_video_description Format;
void frontend_video_abort_pending(Video *v){
    if(!v)return;
    free(v->pending);v->pending=NULL;
    v->pending_validated=FALSE;v->received=v->pending_serial=0;
    v->pending_description=(Format){0};
}
void frontend_video_dispose(Video *v){
    if(v){free(v->pixels);free(v->pending);ZeroMemory(v,sizeof *v);}
}
DWORD frontend_video_text(Video *v,uint32_t id){
    if(!v)return ERROR_INVALID_PARAMETER;
    if(id<=v->serial)return ERROR_INVALID_DATA;
    frontend_video_dispose(v);
    v->published_serial=v->serial=id;
    return 0;
}
static BOOL supported(const Format *d){
    unsigned w=d->width,h=d->height;
    if(w>SHRT_MAX || h>SHRT_MAX)return FALSE;
    for(unsigned i=0;i<256;i++)if(d->palette[i]>0xffffff)return FALSE;
    if(d->kind==CONSOLE_VIDEO_TEXT_CONFIGURATION)
        return !(w || h || d->stride || d->depth) && d->bytes==sizeof(console_text_style);
    if(!w || !h)return FALSE;
    if(d->kind==CONSOLE_VIDEO_TEXT_FRAME)
        return !d->depth && w<=160 && h<=96 && (w*2==d->stride || w*3==d->stride) &&
               d->bytes==sizeof(console_text_style)+h*d->stride;
    return d->kind==CONSOLE_VIDEO_DIB && (d->depth==1 || d->depth==8) &&
        d->stride==4*((d->depth*w+31)/32) && d->bytes==d->stride*h;
}
DWORD frontend_video_begin(Video *v,uint32_t id,const Format *d){
    if(!v || !d)return ERROR_INVALID_PARAMETER;
    if(v->serial>=id || !supported(d))return ERROR_INVALID_DATA;
    BYTE *block=malloc(d->bytes);
    if(!block)return ERROR_NOT_ENOUGH_MEMORY;
    frontend_video_abort_pending(v);
    v->pending_description=*d;v->pending=block;v->pending_serial=v->serial=id;
    return 0;
}
static BOOL valid_style(const Video *v){
    const Format *d=&v->pending_description;
    if(d->kind==CONSOLE_VIDEO_DIB)return TRUE;
    const console_text_style *s=(const console_text_style *)v->pending;
    if(s->font_height-1>=32 || s->attribute_font_select>1 || s->cursor_visible>1 ||
       (unsigned)s->cursor_height>32 || (unsigned)s->cursor_height1>32 ||
       (unsigned)s->cursor_start+32>=64 || (unsigned)s->cursor_start1+32>=64)return FALSE;
    if(d->stride==3*d->width)for(unsigned i=sizeof(*s)+2;i<d->bytes;i+=3)
        if(v->pending[i]&~CONSOLE_TEXT_STYLE_MASK)return FALSE;
    return TRUE;
}
DWORD frontend_video_stage_data(Video *v,uint32_t id,uint32_t at,const void *src,uint32_t n){
    DWORD size=v->pending_description.bytes;
    if(v->pending && id==v->pending_serial && at==v->received && src && n && n<=size-at){
        memcpy(v->pending+at,src,n);v->received+=n;
        if(v->received<size)return 0;
        if(valid_style(v)){v->pending_validated=TRUE;return 0;}
    }
    frontend_video_abort_pending(v);
    return ERROR_INVALID_DATA;
}
static BYTE *promote(Video *v){
    BYTE *unused=v->pending;
    if(v->pending_description.kind==CONSOLE_VIDEO_TEXT_CONFIGURATION){
        memcpy(&v->configuration.style,v->pending,sizeof(console_text_style));
        memcpy(v->configuration.palette,v->pending_description.palette,sizeof v->configuration.palette);
        v->configuration_serial=v->pending_serial;
    }else{
        unused=v->pixels;v->pixels=v->pending;
        v->published_serial=v->pending_serial;v->description=v->pending_description;
    }
    v->pending=NULL;v->pending_validated=FALSE;
    return unused;
}
BOOL frontend_video_preview(const Video *v,Video *out){
    *out=*v;
    if(out->pending_validated)promote(out);
    return v->pending_validated;
}
DWORD frontend_video_commit_pending(Video *v){
    if(!v || !v->pending_validated)return ERROR_INVALID_STATE;
    free(promote(v));frontend_video_abort_pending(v);
    return 0;
}
DWORD frontend_video_data(Video *v,uint32_t id,uint32_t at,const void *src,uint32_t n){
    DWORD rc=frontend_video_stage_data(v,id,at,src,n);
    return v->pending_validated?frontend_video_commit_pending(v):rc;
}

typedef struct {
    CONSOLE_SCREEN_BUFFER_INFO info;
    COORD cursor,kept;
    SHORT skipped;
    BOOL restore;
} Grid;
/* Each viewport change can also crop the buffer under ConPTY. */
static BOOL resize(HANDLE h,Grid *g,COORD size,console_grid_mode mode,const SMALL_RECT *window){
    SMALL_RECT fit={0},old=g->info.srWindow;
    BOOL before=mode!=GRID_ABSOLUTE && !(mode==GRID_SHRINK && old.Right<size.X && old.Bottom<size.Y);
    for(int step=window?0:before?0:1;step<=(window?0:mode==GRID_FIT?2:1);step++){
        if(step==1){
            if(!SetConsoleScreenBufferSize(h,size))return FALSE;
        }else{
            if(!window){
                COORD limit=mode==GRID_SHRINK?size:g->info.dwMaximumWindowSize;
                COORD current=mode==GRID_FIT?g->info.dwSize:(COORD){old.Right-old.Left+1,old.Bottom-old.Top+1};
                if(step==2 && (current.X!=size.X || current.Y!=size.Y)){SetLastError(ERROR_RETRY);return FALSE;}
                fit.Right=min(size.X,min(limit.X,current.X))-1;
                fit.Bottom=min(size.Y,min(limit.Y,current.Y))-1;
            }
            if(!SetConsoleWindowInfo(h,!window || mode!=GRID_RELATIVE,window?window:&fit))return FALSE;
        }
        if(!GetConsoleScreenBufferInfo(h,&g->info))return FALSE;
        g->restore=TRUE;
        COORD actual=g->info.dwSize;
        SHORT lost=(SHORT)max(0,g->cursor.Y-actual.Y+1);
        g->cursor.Y-=lost;g->skipped+=lost;
        if(g->cursor.X>=actual.X)g->cursor.X=0;
        g->kept.X=min(g->kept.X,actual.X);
        g->kept.Y=(SHORT)max(0,min(g->kept.Y-lost,actual.Y));
    }
    return TRUE;
}
static BOOL redraw(HANDLE h,const Grid *g,const CHAR_INFO *source,SHORT pitch){
    COORD width={g->info.dwSize.X,1};
    CHAR_INFO *cells=malloc(width.X*sizeof *cells);
    if(!cells){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return FALSE;}
    SHORT y=0;
    for(;y<g->info.dwSize.Y;y++){
        SMALL_RECT area={0,y,width.X-1,y};
        SHORT extent=y<g->kept.Y?g->kept.X:0;
        if(extent)memcpy(cells,source+pitch*(g->skipped+y),extent*sizeof *cells);
        WORD attr=extent?cells[extent-1].Attributes:g->info.wAttributes;
        for(int i=extent;i<width.X;i++)cells[i]=(CHAR_INFO){.Attributes=attr,.Char.UnicodeChar=L' '};
        if(!WriteConsoleOutputW(h,cells,width,(COORD){0},&area))break;
    }
    free(cells);
    return y==g->info.dwSize.Y && SetConsoleCursorPosition(h,g->cursor);
}
BOOL opennt_console_resize_grid(HANDLE h,const COORD *target,console_grid_mode mode,const SMALL_RECT *window){
    if(target?window!=NULL || target->X<=0 || target->Y<=0:!window){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    Grid g={0};
    if(!GetConsoleScreenBufferInfo(h,&g.info))return FALSE;
    g.cursor=g.info.dwCursorPosition;
    COORD size=g.kept=g.info.dwSize;
    CHAR_INFO *snapshot=malloc((size_t)size.X*size.Y*sizeof *snapshot);
    if(!snapshot){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return FALSE;}
    SHORT y=0;
    for(;y<size.Y;y++){
        SMALL_RECT line={0,y,size.X-1,y};
        if(!ReadConsoleOutputW(h,snapshot+y*size.X,(COORD){size.X,1},(COORD){0},&line))break;
    }
    BOOL success=y==size.Y && resize(h,&g,target?*target:size,mode,window);
    DWORD status=GetLastError();
    if(g.restore){
        BOOL restored=redraw(h,&g,snapshot,size.X);
        if(success){success=restored;status=GetLastError();}
    }
    free(snapshot);SetLastError(status);
    return success;
}
