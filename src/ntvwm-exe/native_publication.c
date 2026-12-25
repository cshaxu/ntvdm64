#include "ntvwm-exe/native_console_publication.h"
#include "compat/console/native_console_diagnostics_interface.h"
#include "console_state.h"
#include "common/codec/oem_row_interface.h"
#include <stdio.h>
void compat_console_ntvwm_trace_error(const char *stage,DWORD op,DWORD error)
{
    if(error){
        char line[192];DWORD saved=GetLastError();
        snprintf(line,sizeof(line),"NTVWM %s [%lu] error %lu\n",stage,op,error);
        OutputDebugStringA(line);SetLastError(saved);
    }
}
DWORD ntvwm_presentation_exchange(ntvwm_presentation *p,compat_console_io_request *q,compat_console_io_reply *a)
{
    DWORD err=compat_console_ntcon_worker_exchange(&p->channel,q,a);
    if(err)return err;
    if(a->result && a->error)return compat_console_ntcon_worker_client_fail(&p->channel,ERROR_INVALID_DATA);
    return a->result?0:a->error?a->error:ERROR_GEN_FAILURE;
}
DWORD ntvwm_presentation_text(ntvwm_presentation *p,const compat_console_video_description *d,const void *data,SIZE_T n)
{
    if(d->kind!=COMPAT_CONSOLE_VIDEO_TEXT_FRAME || n!=d->bytes)return ERROR_INVALID_PARAMETER;
    return compat_console_ntcon_worker_video(&p->channel,d,data,NULL);
}
static DWORD emit_op(ntvwm_presentation *p,DWORD op,compat_console_io_state s,const void *data,DWORD bytes)
{
    compat_console_io_request q={.operation=op,.state=s,.data=(BYTE *)data,.bytes=bytes};
    compat_console_io_reply a;
    return ntvwm_presentation_exchange(p,&q,&a);
}
/* The publisher can replace queued samples. Compare only against the last
   acknowledged viewport, never against the previous capture. */
static DWORD visible_frame(ntvwm_presentation *p,const NativeSample *v,compat_console_io_state state)
{
    SMALL_RECT r=v->info.srWindow;
    DWORD w=r.Right-r.Left+1,h=r.Bottom-r.Top+1,stride=w*sizeof(CHAR_INFO);
    BOOL full=!p->visible || memcmp(&r,&p->committed,sizeof r);
    if(full){
        if(p->visible)HeapFree(GetProcessHeap(),0,p->visible);
        p->visible=HeapAlloc(GetProcessHeap(),0,2*h*stride+sizeof(compat_console_native_frame));
        if(!p->visible)return ERROR_OUTOFMEMORY;
    }
    const CHAR_INFO *cells=(const void *)(v+1);
    compat_console_native_frame *f=(void *)(p->visible+w*h);
    *f=(compat_console_native_frame){.state=state};
    compat_console_video_description d={.kind=COMPAT_CONSOLE_VIDEO_NATIVE,.depth=32,.width=w,.height=h,.stride=stride,.bytes=sizeof *f};
    compat_console_encode_palette(d.palette,v->info.ColorTable);
    for(DWORD y=0;y<h;y++){
        if(!full && !memcmp(cells+y*w,p->visible+y*w,stride))continue;
        f->rows[y/32]|=1u<<(y%32);
        memcpy((BYTE *)f+d.bytes,cells+y*w,stride);
        d.bytes+=stride;
    }
    DWORD e=compat_console_ntcon_worker_video(&p->channel,&d,f,NULL);
    if(!e){
        if(d.bytes!=sizeof *f)memcpy(p->visible,cells,h*stride);
        p->committed=r;
    }else p->committed=(SMALL_RECT){0,0,-1,-1};
    return e;
}
/* A release is a full native frame, including cells outside the viewport. */
static DWORD snapshot(ntvwm_presentation *p,const NativeSample *v,compat_console_io_state state)
{
    DWORD stride=state.width*sizeof(CHAR_INFO);
    compat_console_video_description d={.kind=COMPAT_CONSOLE_VIDEO_SNAPSHOT,.depth=32,.width=state.width,
        .height=state.height,.stride=stride,.bytes=stride*state.height};
    compat_console_encode_palette(d.palette,v->info.ColorTable);
    return compat_console_ntcon_worker_video(&p->channel,&d,v+1,&state);
}
static DWORD embedded(ntvwm_presentation *p,const NativeSample *v,compat_console_io_state s,
    const compat_console_video_description *d,BYTE *data)
{
    SMALL_RECT r=v->info.srWindow;
    DWORD w=r.Right-r.Left+1,h=r.Bottom-r.Top+1;
    compat_console_io_request q={.operation=COMPAT_CONSOLE_IO_CODE_PAGE};
    compat_console_io_reply a;
    DWORD e=ntvwm_presentation_exchange(p,&q,&a);
    if(e)return e;
    e=emit_op(p,COMPAT_CONSOLE_IO_PREPARE_TEXT_REGION,(compat_console_io_state){.width=w,.height=h},NULL,0);
    for(DWORD y=0;!e && y<h;y++){
        compat_console_io_cell row[160];
        const CHAR_INFO *src=(const CHAR_INFO *)(v+1)+(r.Top+y)*s.width+r.Left;
        common_codec_console_encode_oem_row(a.state.count,src,w,row);
        /* VM video overwrites the page. Replace only marked DBCS glyphs,
           preserving VGA symbols, attributes and the mouse overlay. */
        if(data)for(DWORD i=0;i<w;i++)
            if(src[i].Attributes&(COMMON_LVB_LEADING_BYTE|COMMON_LVB_TRAILING_BYTE))
                data[sizeof(compat_console_text_style)+y*d->stride+i*(d->stride/w)]=(BYTE)row[i].character;
        compat_console_io_state tile={.right=w-1,.top=y,.bottom=y,.width=w,.height=1};
        e=emit_op(p,COMPAT_CONSOLE_IO_WRITE_CELLS_A,tile,row,w*sizeof *row);
    }
    if(e)return e;
    s.x-=r.Left;s.y-=r.Top;
    BOOL inside=(DWORD)s.x<w && (DWORD)s.y<h;
    if(!inside)s.cursor_visible=FALSE;
    s.attribute=(BYTE)s.attribute;
    e=emit_op(p,COMPAT_CONSOLE_IO_ATTRIBUTE,s,NULL,0);
    if(!e && inside)e=emit_op(p,COMPAT_CONSOLE_IO_CURSOR_POSITION,s,NULL,0);
    return e?e:emit_op(p,COMPAT_CONSOLE_IO_CURSOR_INFO,s,NULL,0);
}
DWORD ntvwm_commit_page(ntvwm_presentation *p,const NativeSample *v,const compat_console_video_description *d,BYTE *data)
{
    compat_console_io_state empty={0};
    DWORD e=0;
    EnterCriticalSection(&p->lock);
    if(v->titled && (!p->title_valid || strcmp(v->title,p->title))){
        e=emit_op(p,COMPAT_CONSOLE_IO_PUBLISH_TITLE_A,empty,v->title,(DWORD)strlen(v->title)+1);
        if(!e){p->title_valid=TRUE;memcpy(p->title,v->title,sizeof(p->title));}
    }
    const CONSOLE_SCREEN_BUFFER_INFOEX *b=&v->info;
    SMALL_RECT r=b->srWindow;
    compat_console_io_state commit={.attribute=b->wAttributes,.x=b->dwCursorPosition.X,.y=b->dwCursorPosition.Y,
        .cursor_size=v->cursor.dwSize,.cursor_visible=!!v->cursor.bVisible,.width=b->dwSize.X,.height=b->dwSize.Y,
        .left=r.Left,.top=r.Top,.right=r.Right,.bottom=r.Bottom,.pointer_x=v->pointer.X,.pointer_y=v->pointer.Y};
    if(!e && !p->cells_only)e=v->snapshot?snapshot(p,v,commit):visible_frame(p,v,commit);
    else if(!e && !(e=emit_op(p,COMPAT_CONSOLE_IO_PUBLICATION_BEGIN,empty,NULL,0))){
        e=embedded(p,v,commit,d,data);
        if(!e && data)e=ntvwm_presentation_text(p,d,data,d->bytes);
        if(e)emit_op(p,COMPAT_CONSOLE_IO_PUBLICATION_ABORT,empty,NULL,0);
        else e=emit_op(p,COMPAT_CONSOLE_IO_PUBLICATION_END,empty,NULL,0);
    }
    LeaveCriticalSection(&p->lock);
    return e;
}
