#include "compat/console/console_video_buffer_interface.h"
#include <stdlib.h>
typedef compat_console_frontend_video compat_console_video;
typedef compat_console_video_description compat_console_format;
void compat_console_frontend_video_abort_pending(compat_console_video *v){
    if(!v)return;
    free(v->pending);v->pending=NULL;
    v->pending_validated=FALSE;v->received=v->pending_serial=0;
    v->pending_description=(compat_console_format){0};
}
/* The text configuration belongs to the Console lease across worker changes. */
void compat_console_frontend_video_reset(compat_console_video *v){
    free(v->pixels);free(v->pending);
    ZeroMemory(v,offsetof(compat_console_video,configuration));
}
void compat_console_frontend_video_dispose(compat_console_video *v){
    if(v){compat_console_frontend_video_reset(v);v->configuration_serial=0;v->configuration=(compat_console_text_configuration){0};}
}
DWORD compat_console_frontend_video_read_config(const compat_console_video *v,const compat_console_io_state *a,compat_console_io_reply *r){
    if(!v->configuration_serial)return ERROR_NOT_FOUND;
    if(!r->data || a->count>=sizeof v->configuration || (!a->mode && a->count))return ERROR_INVALID_PARAMETER;
    if(a->mode && a->mode!=v->configuration_serial)return ERROR_RETRY;
    r->state.count=sizeof v->configuration;r->state.mode=v->configuration_serial;
    r->bytes=min(COMPAT_CONSOLE_IO_TILE_BYTES,r->state.count-a->count);
    memcpy(r->data,(const BYTE *)&v->configuration+a->count,r->bytes);return 0;
}
DWORD compat_console_frontend_video_text(compat_console_video *v,uint32_t id){
    if(!v)return ERROR_INVALID_PARAMETER;
    if(id<=v->serial)return ERROR_INVALID_DATA;
    compat_console_frontend_video_reset(v);
    v->published_serial=v->serial=id;
    return 0;
}
static BOOL compat_console_supported(const compat_console_format *d){
    unsigned w=d->width,h=d->height;
    if(w>SHRT_MAX || h>SHRT_MAX)return FALSE;
    for(unsigned i=0;i<256;i++)if(d->palette[i]>0xffffff)return FALSE;
    if(d->kind==COMPAT_CONSOLE_VIDEO_TEXT_CONFIGURATION)
        return !(w || h || d->stride || d->depth) && d->bytes==sizeof(compat_console_text_style);
    if(!w || !h)return FALSE;
    if(d->kind==COMPAT_CONSOLE_VIDEO_SNAPSHOT)return d->depth==32 && d->stride==4*w && d->bytes==h*d->stride;
    if(d->kind==COMPAT_CONSOLE_VIDEO_NATIVE)
        return w<=160 && h<=96 && d->depth==32 && d->stride==4*w && d->bytes>=sizeof(compat_console_native_frame) &&
            d->bytes<=sizeof(compat_console_native_frame)+h*d->stride;
    if(d->kind==COMPAT_CONSOLE_VIDEO_TEXT_FRAME)
        return !d->depth && w<=160 && h<=96 && (w*2==d->stride || w*3==d->stride) &&
               d->bytes==sizeof(compat_console_text_style)+h*d->stride;
    return d->kind==COMPAT_CONSOLE_VIDEO_DIB && (d->depth==1 || d->depth==8) &&
        d->stride==4*((d->depth*w+31)/32) && d->bytes==d->stride*h;
}
DWORD compat_console_frontend_video_begin(compat_console_video *v,uint32_t id,const compat_console_format *d){
    if(!v || !d)return ERROR_INVALID_PARAMETER;
    if(v->serial>=id || !compat_console_supported(d))return ERROR_INVALID_DATA;
    BYTE *block=malloc(d->kind==COMPAT_CONSOLE_VIDEO_NATIVE?sizeof(compat_console_native_frame)+d->height*d->stride:d->bytes);
    if(!block)return ERROR_NOT_ENOUGH_MEMORY;
    compat_console_frontend_video_abort_pending(v);
    v->pending_description=*d;v->pending=block;v->pending_serial=v->serial=id;
    return 0;
}
static BOOL compat_console_valid_style(const compat_console_video *v){
    const compat_console_format *d=&v->pending_description;
    if(d->kind==COMPAT_CONSOLE_VIDEO_DIB || d->kind==COMPAT_CONSOLE_VIDEO_NATIVE || d->kind==COMPAT_CONSOLE_VIDEO_SNAPSHOT)return TRUE;
    const compat_console_text_style *s=(const compat_console_text_style *)v->pending;
    if(s->font_height-1>=32 || s->attribute_font_select>1 || s->cursor_visible>1 ||
       (unsigned)s->cursor_height>32 || (unsigned)s->cursor_height1>32 ||
       (unsigned)s->cursor_start+32>=64 || (unsigned)s->cursor_start1+32>=64)return FALSE;
    if(d->stride==3*d->width)for(unsigned i=sizeof(*s)+2;i<d->bytes;i+=3)
        if(v->pending[i]&~COMPAT_CONSOLE_TEXT_STYLE_MASK)return FALSE;
    return TRUE;
}
DWORD compat_console_frontend_video_stage_data(compat_console_video *v,uint32_t id,uint32_t at,const void *src,uint32_t n){
    DWORD size=v->pending_description.bytes;
    if(v->pending && id==v->pending_serial && at==v->received && src && n && n<=size-at){
        memcpy(v->pending+at,src,n);v->received+=n;
        if(v->received<size)return 0;
        if(compat_console_valid_style(v)){v->pending_validated=TRUE;return 0;}
    }
    compat_console_frontend_video_abort_pending(v);
    return ERROR_INVALID_DATA;
}
DWORD compat_console_frontend_video_commit_pending(compat_console_video *v){
    if(!v || !v->pending_validated)return ERROR_INVALID_STATE;
    if(v->pending_description.kind==COMPAT_CONSOLE_VIDEO_TEXT_CONFIGURATION){
        if(v->configuration_serial==MAXDWORD){compat_console_frontend_video_abort_pending(v);return ERROR_ARITHMETIC_OVERFLOW;}
        memcpy(&v->configuration.style,v->pending,sizeof(compat_console_text_style));
        memcpy(v->configuration.palette,v->pending_description.palette,sizeof v->configuration.palette);
        v->configuration_serial=max(v->pending_serial,v->configuration_serial+1);
    }else{
        free(v->pixels);v->pixels=v->pending;v->pending=NULL;
        v->published_serial=v->pending_serial;v->description=v->pending_description;
    }
    compat_console_frontend_video_abort_pending(v);
    return 0;
}
