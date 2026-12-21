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

/* Both viewport changes and buffer changes can reflow ConPTY storage.
 * Preserve cells. Crop only as much as necessary to retain the cursor row. */
BOOL opennt_console_resize_grid(HANDLE h,const COORD *size,BOOL absolute,const SMALL_RECT *window)
{
    CONSOLE_SCREEN_BUFFER_INFO before, after;
    const COORD origin={0,0};
    COORD cursor, row;
    CHAR_INFO *cells, *line;
    SHORT y, top, width;
    DWORD error;
    BOOL result=FALSE;
    if ((!size)==(!window) || (size && (size->X<1 || size->Y<1))) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    if (!GetConsoleScreenBufferInfo(h,&before)) return FALSE;
    row=(COORD){before.dwSize.X,1};
    cells=malloc(sizeof(*cells)*(size_t)before.dwSize.X*before.dwSize.Y);
    if (!cells) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return FALSE; }
    for (y=0;y<before.dwSize.Y;++y) {
        SMALL_RECT rect={0,y,row.X-1,y};
        if (!ReadConsoleOutputW(h,cells+y*row.X,row,origin,&rect)) goto done;
    }
    if (!(size ? SetConsoleScreenBufferSize(h,*size) : SetConsoleWindowInfo(h,absolute,window)) ||
            !GetConsoleScreenBufferInfo(h,&after)) goto done;
    cursor=before.dwCursorPosition;
    top=(SHORT)max(0,cursor.Y+1-after.dwSize.Y);
    cursor.Y-=top;
    if (cursor.X>=after.dwSize.X) cursor.X=0;
    row.X=after.dwSize.X;
    width=min(row.X,before.dwSize.X);
    line=malloc(sizeof(*line)*row.X);
    if (!line) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); goto done; }
    for (y=0;y<after.dwSize.Y;++y) {
        SMALL_RECT rect={0,y,row.X-1,y};
        SHORT n=top+y<before.dwSize.Y ? width : 0;
        WORD color=before.wAttributes;
        if (n) {
            memcpy(line,cells+(top+y)*before.dwSize.X,n*sizeof(*line));
            color=line[n-1].Attributes;
        }
        for (;n<row.X;++n) line[n]=(CHAR_INFO){.Char.UnicodeChar=L' ',.Attributes=color};
        if (!WriteConsoleOutputW(h,line,row,origin,&rect)) break;
    }
    free(line);
    if (y==after.dwSize.Y) result=SetConsoleCursorPosition(h,cursor);
done:
    error=GetLastError();
    free(cells);
    SetLastError(error);
    return result;
}
