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
DWORD frontend_video_commit_pending(Video *v){
    if(!v || !v->pending_validated)return ERROR_INVALID_STATE;
    if(v->pending_description.kind==CONSOLE_VIDEO_TEXT_CONFIGURATION){
        memcpy(&v->configuration.style,v->pending,sizeof(console_text_style));
        memcpy(v->configuration.palette,v->pending_description.palette,sizeof v->configuration.palette);
        v->configuration_serial=v->pending_serial;
    }else{
        free(v->pixels);v->pixels=v->pending;v->pending=NULL;
        v->published_serial=v->pending_serial;v->description=v->pending_description;
    }
    frontend_video_abort_pending(v);
    return 0;
}

/* A viewport change can crop storage under ConPTY. Preserve only the
 * intersection surviving every step, with the cursor row kept in view. */
BOOL opennt_console_resize_grid(HANDLE h,COORD size,BOOL fit){
    if(size.X<=0 || size.Y<=0){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    CONSOLE_SCREEN_BUFFER_INFO b;
    if(!GetConsoleScreenBufferInfo(h,&b))return FALSE;
    COORD old=b.dwSize,keep=old,cursor=b.dwCursorPosition;
    SMALL_RECT view=b.srWindow;
    size_t count=(size_t)old.X*old.Y;
    CHAR_INFO *snapshot=malloc(count*sizeof *snapshot);
    if(!snapshot){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return FALSE;}
    DWORD error=0;
    SHORT skip=0;
    BOOL changed=FALSE;
    for(SHORT y=0;y<old.Y && !error;y++){
        SMALL_RECT row={0,y,old.X-1,y};
        if(!ReadConsoleOutputW(h,snapshot+y*old.X,(COORD){old.X,1},(COORD){0},&row))error=GetLastError();
    }
    int start=fit || view.Right>=size.X || view.Bottom>=size.Y ? 0:1;
    for(int i=start;!error && i<=(fit?2:1);i++){
        COORD bound=fit?b.dwMaximumWindowSize:(COORD){view.Right-view.Left+1,view.Bottom-view.Top+1};
        SMALL_RECT box={0,0,min(size.X,min(bound.X,b.dwSize.X))-1,min(size.Y,min(bound.Y,b.dwSize.Y))-1};
        if(i==2 && (b.dwSize.X!=size.X || b.dwSize.Y!=size.Y)){error=ERROR_RETRY;break;}
        if(!(i==1?SetConsoleScreenBufferSize(h,size):SetConsoleWindowInfo(h,TRUE,&box)) ||
           !GetConsoleScreenBufferInfo(h,&b)){error=GetLastError();break;}
        changed=TRUE;
        SHORT lost=max(0,cursor.Y-b.dwSize.Y+1);
        cursor.Y-=lost;skip+=lost;
        if(cursor.X>=b.dwSize.X)cursor.X=0;
        keep.X=min(keep.X,b.dwSize.X);
        keep.Y=max(0,min(keep.Y-lost,b.dwSize.Y));
    }
    if(changed){
        CHAR_INFO *line=malloc(b.dwSize.X*sizeof *line);
        if(!line){free(snapshot);SetLastError(error?error:ERROR_NOT_ENOUGH_MEMORY);return FALSE;}
        for(SHORT y=0;y<b.dwSize.Y;y++){
            SMALL_RECT row={0,y,b.dwSize.X-1,y};
            int n=y<keep.Y?keep.X:0;
            if(n)memcpy(line,snapshot+(skip+y)*old.X,n*sizeof *line);
            WORD attr=n?line[n-1].Attributes:b.wAttributes;
            for(int x=n;x<b.dwSize.X;x++)line[x]=(CHAR_INFO){.Char.UnicodeChar=L' ',.Attributes=attr};
            if(!WriteConsoleOutputW(h,line,(COORD){b.dwSize.X,1},(COORD){0},&row)){
                if(!error)error=GetLastError();
                break;
            }
        }
        free(line);
        if(!SetConsoleCursorPosition(h,cursor) && !error)error=GetLastError();
    }
    free(snapshot);SetLastError(error);return !error;
}
