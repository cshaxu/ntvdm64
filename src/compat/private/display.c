/* x64 S12 receiver. Use the v32 wire layout, not worker-owned memory. */
#include "compat/include/console_video_buffer.h"
#include "compat/include/console_grid.h"
#include <stdlib.h>
#include <string.h>

void frontend_video_abort_pending(frontend_video *v)
{
    if (!v) return;
    free(v->pending);
    v->pending=NULL;
    v->pending_serial=v->received=0;
    v->pending_validated=FALSE;
    memset(&v->pending_description,0,sizeof(v->pending_description));
}
void frontend_video_dispose(frontend_video *v)
{
    if (!v) return;
    frontend_video_abort_pending(v);
    free(v->pixels);
    memset(v,0,sizeof(*v));
}
DWORD frontend_video_text(frontend_video *v,uint32_t serial)
{
    if (!v) return ERROR_INVALID_PARAMETER;
    if (serial<=v->serial) return ERROR_INVALID_DATA;
    frontend_video_dispose(v);
    v->serial=v->published_serial=serial;
    return ERROR_SUCCESS;
}
DWORD frontend_video_begin(frontend_video *v,uint32_t serial,const console_video_description *d)
{
    BYTE *bytes;
    unsigned i;
    if (!v || !d) return ERROR_INVALID_PARAMETER;
    if (serial<=v->serial || d->width>SHRT_MAX || d->height>SHRT_MAX) return ERROR_INVALID_DATA;
    for (i=0;i<256;++i) if (d->palette[i]>>24) return ERROR_INVALID_DATA;
    switch (d->kind) {
    case CONSOLE_VIDEO_TEXT_CONFIGURATION:
        if (d->width || d->height || d->stride || d->depth ||
                d->bytes!=sizeof(console_text_style)) return ERROR_INVALID_DATA;
        break;
    case CONSOLE_VIDEO_TEXT_FRAME:
        if (!d->width || !d->height || d->width>160 || d->height>96 || d->depth ||
                (d->stride!=d->width*2 && d->stride!=d->width*3) ||
                d->bytes!=sizeof(console_text_style)+d->stride*d->height) return ERROR_INVALID_DATA;
        break;
    case CONSOLE_VIDEO_DIB:
        if (!d->width || !d->height || (d->depth!=1 && d->depth!=8) ||
                d->stride!=(((uint64_t)d->width*d->depth+31)/32)*4 ||
                d->bytes!=(uint64_t)d->height*d->stride) return ERROR_INVALID_DATA;
        break;
    default: return ERROR_INVALID_DATA;
    }
    bytes=malloc(d->bytes);
    if (!bytes) return ERROR_NOT_ENOUGH_MEMORY;
    frontend_video_abort_pending(v);
    v->pending=bytes;
    v->serial=v->pending_serial=serial;
    v->pending_description=*d;
    return ERROR_SUCCESS;
}
DWORD frontend_video_stage_data(frontend_video *v,uint32_t serial,uint32_t offset,
    const void *data,uint32_t size)
{
    const console_video_description *d=&v->pending_description;
    if (!v->pending || serial!=v->pending_serial || offset!=v->received ||
            !size || !data || size>d->bytes-offset) goto invalid;
    memcpy(v->pending+offset,data,size);
    v->received+=size;
    if (v->received<d->bytes) return ERROR_SUCCESS;
    if (d->kind!=CONSOLE_VIDEO_DIB) {
        const console_text_style *s=(const console_text_style *)v->pending;
        if (!s->font_height || s->font_height>32 || s->attribute_font_select>1 ||
                s->cursor_visible>1 || s->cursor_height<0 || s->cursor_height>32 ||
                s->cursor_height1<0 || s->cursor_height1>32 || s->cursor_start< -32 ||
                s->cursor_start>31 || s->cursor_start1< -32 || s->cursor_start1>31) goto invalid;
        if (d->width && d->stride==d->width*3)
            for (size_t i=sizeof(*s)+2;i<d->bytes;i+=3)
                if (v->pending[i]&~CONSOLE_TEXT_STYLE_MASK) goto invalid;
    }
    v->pending_validated=TRUE;
    return ERROR_SUCCESS;
invalid:
    frontend_video_abort_pending(v);
    return ERROR_INVALID_DATA;
}
static void apply_pending(frontend_video *v)
{
    if (v->pending_description.kind==CONSOLE_VIDEO_TEXT_CONFIGURATION) {
        memcpy(&v->configuration.style,v->pending,sizeof(v->configuration.style));
        memcpy(v->configuration.palette,v->pending_description.palette,sizeof(v->configuration.palette));
        v->configuration_serial=v->pending_serial;
    } else {
        v->pixels=v->pending;
        v->description=v->pending_description;
        v->published_serial=v->pending_serial;
    }
    v->pending=NULL;
}
BOOL frontend_video_preview(const frontend_video *v,frontend_video *view)
{
    *view=*v;
    if (!v->pending_validated) return FALSE;
    apply_pending(view);
    view->pending_validated=FALSE;
    return TRUE;
}
DWORD frontend_video_commit_pending(frontend_video *v)
{
    if (!v || !v->pending_validated) return ERROR_INVALID_STATE;
    BYTE *discard=v->pending_description.kind==CONSOLE_VIDEO_TEXT_CONFIGURATION ? v->pending : v->pixels;
    apply_pending(v);
    free(discard);
    frontend_video_abort_pending(v);
    return ERROR_SUCCESS;
}
DWORD frontend_video_data(frontend_video *v,uint32_t serial,uint32_t offset,const void *data,uint32_t size)
{
    DWORD status=frontend_video_stage_data(v,serial,offset,data,size);
    return status || !v->pending_validated ? status : frontend_video_commit_pending(v);
}

/* ConPTY can resize storage at every viewport change. Track the surviving
 * rectangle after each step so a later grow cannot resurrect lost cells. */
typedef struct {
    CONSOLE_SCREEN_BUFFER_INFO info;
    COORD cursor, retained;
    SHORT top;
    BOOL changed;
} grid_crop;
static BOOL crop_grid(HANDLE h,grid_crop *crop)
{
    if(!GetConsoleScreenBufferInfo(h,&crop->info))return FALSE;
    crop->changed=TRUE;
    COORD size=crop->info.dwSize;
    SHORT skip=(SHORT)max(0,crop->cursor.Y+1-size.Y);
    crop->top+=skip;
    crop->cursor.Y-=skip;
    if(crop->cursor.X>=size.X)crop->cursor.X=0;
    crop->retained.X=min(crop->retained.X,size.X);
    crop->retained.Y=min(crop->retained.Y-skip,size.Y);
    return TRUE;
}
static BOOL apply_grid(HANDLE h,grid_crop *crop,const COORD *size,console_grid_mode mode,const SMALL_RECT *window)
{
    SMALL_RECT old=crop->info.srWindow, fit={0};
    if(window)return SetConsoleWindowInfo(h,mode!=GRID_RELATIVE,window) && crop_grid(h,crop);
    if(mode==GRID_SHRINK && old.Right<size->X && old.Bottom<size->Y)mode=GRID_ABSOLUTE;
    if(mode!=GRID_ABSOLUTE) {
        COORD limit=mode==GRID_SHRINK ? *size : crop->info.dwMaximumWindowSize;
        COORD current=mode==GRID_FIT ? crop->info.dwSize : (COORD){old.Right-old.Left+1,old.Bottom-old.Top+1};
        fit=(SMALL_RECT){0,0,min(size->X,min(current.X,limit.X))-1,
            min(size->Y,min(current.Y,limit.Y))-1};
        if(!SetConsoleWindowInfo(h,TRUE,&fit) || !crop_grid(h,crop))return FALSE;
    }
    if(!SetConsoleScreenBufferSize(h,*size) || !crop_grid(h,crop))return FALSE;
    if(mode!=GRID_FIT)return TRUE;
    if(crop->info.dwSize.X!=size->X || crop->info.dwSize.Y!=size->Y) {
        SetLastError(ERROR_RETRY);return FALSE;
    }
    fit.Right=min(size->X,crop->info.dwMaximumWindowSize.X)-1;
    fit.Bottom=min(size->Y,crop->info.dwMaximumWindowSize.Y)-1;
    return SetConsoleWindowInfo(h,TRUE,&fit) && crop_grid(h,crop);
}
static BOOL restore_grid(HANDLE h,const grid_crop *crop,const CHAR_INFO *cells,SHORT stride)
{
    COORD row={crop->info.dwSize.X,1};
    CHAR_INFO *line=malloc(sizeof(*line)*row.X);
    SHORT y;
    if(!line){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return FALSE;}
    for(y=0;y<crop->info.dwSize.Y;++y) {
        SMALL_RECT rect={0,y,row.X-1,y};
        SHORT n=y<crop->retained.Y ? crop->retained.X : 0;
        WORD color=crop->info.wAttributes;
        if(n) {
            memcpy(line,cells+(crop->top+y)*stride,n*sizeof(*line));
            color=line[n-1].Attributes;
        }
        for(;n<row.X;++n)line[n]=(CHAR_INFO){.Char.UnicodeChar=L' ',.Attributes=color};
        if(!WriteConsoleOutputW(h,line,row,(COORD){0,0},&rect))break;
    }
    free(line);
    return y==crop->info.dwSize.Y && SetConsoleCursorPosition(h,crop->cursor);
}
BOOL opennt_console_resize_grid(HANDLE h,const COORD *size,console_grid_mode mode,const SMALL_RECT *window)
{
    grid_crop crop={0};
    BOOL ok=FALSE;
    DWORD error;
    if((!size)==(!window) || (size && (size->X<1 || size->Y<1))) {
        SetLastError(ERROR_INVALID_PARAMETER);return FALSE;
    }
    if(!GetConsoleScreenBufferInfo(h,&crop.info))return FALSE;
    crop.cursor=crop.info.dwCursorPosition;
    COORD source=crop.retained=crop.info.dwSize;
    CHAR_INFO *cells=malloc(sizeof(*cells)*(size_t)source.X*source.Y);
    if(!cells){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return FALSE;}
    for(SHORT y=0;y<source.Y;++y) {
        SMALL_RECT rect={0,y,source.X-1,y};
        if(!ReadConsoleOutputW(h,cells+y*source.X,(COORD){source.X,1},(COORD){0,0},&rect))goto done;
    }
    ok=apply_grid(h,&crop,size,mode,window);
    error=GetLastError();
    if(crop.changed) {
        BOOL restored=restore_grid(h,&crop,cells,source.X);
        if(ok)ok=restored;
        else SetLastError(error);
    }
done:
    error=GetLastError();
    free(cells);
    SetLastError(error);
    return ok;
}
