#include "ntvwm-exe/native_console_publication.h"
#include "compat/include/native_console_diagnostics.h"
#include <stdio.h>
void ntvwm_trace_error(const char *stage,DWORD op,DWORD error)
{
    if(error){
        char line[192];DWORD saved=GetLastError();
        snprintf(line,sizeof(line),"NTVWM %s [%lu] error %lu\n",stage,op,error);
        OutputDebugStringA(line);SetLastError(saved);
    }
}
DWORD ntvwm_presentation_exchange(ntvwm_presentation *p,console_io_request *q,console_io_reply *a)
{
    DWORD err=ntcon_worker_exchange(&p->channel,q,a);
    if(err)return err;
    if(a->result && a->error)return ntcon_worker_client_fail(&p->channel,ERROR_INVALID_DATA);
    return a->result?0:a->error?a->error:ERROR_GEN_FAILURE;
}
DWORD ntvwm_presentation_text(ntvwm_presentation *p,const console_video_description *d,const void *data,SIZE_T n)
{
    if(d->kind!=CONSOLE_VIDEO_TEXT_FRAME || n!=d->bytes)return ERROR_INVALID_PARAMETER;
    return ntcon_worker_video(&p->channel,d,data);
}
static DWORD emit_op(ntvwm_presentation *p,DWORD op,console_io_state s,const void *data,DWORD bytes)
{
    console_io_request q={.operation=op,.state=s,.data=(BYTE *)data,.bytes=bytes};
    console_io_reply a;
    return ntvwm_presentation_exchange(p,&q,&a);
}
/* The publisher can replace queued samples. Compare only against the last
   acknowledged viewport, never against the previous capture. */
static DWORD visible_frame(ntvwm_presentation *p,const NativeSample *v,console_io_state state)
{
    SMALL_RECT r=v->info.srWindow;
    DWORD w=r.Right-r.Left+1,h=r.Bottom-r.Top+1,stride=w*sizeof(CHAR_INFO);
    BOOL full=!p->visible || memcmp(&r,&p->committed,sizeof r);
    if(full){
        if(p->visible)HeapFree(GetProcessHeap(),0,p->visible);
        p->visible=HeapAlloc(GetProcessHeap(),0,2*h*stride+sizeof(console_native_frame));
        if(!p->visible)return ERROR_OUTOFMEMORY;
    }
    const CHAR_INFO *cells=(const void *)(v+1);
    console_native_frame *f=(void *)(p->visible+w*h);
    *f=(console_native_frame){.state=state};
    console_video_description d={.kind=CONSOLE_VIDEO_NATIVE,.depth=32,.width=w,.height=h,.stride=stride,.bytes=sizeof *f};
    ntvwm_palette(d.palette,v->info.ColorTable);
    for(DWORD y=0;y<h;y++){
        if(!full && !memcmp(cells+y*w,p->visible+y*w,stride))continue;
        f->rows[y/32]|=1u<<(y%32);
        memcpy((BYTE *)f+d.bytes,cells+y*w,stride);
        d.bytes+=stride;
    }
    DWORD e=ntcon_worker_video(&p->channel,&d,f);
    if(!e){
        if(d.bytes!=sizeof *f)memcpy(p->visible,cells,h*stride);
        p->committed=r;
    }else p->committed=(SMALL_RECT){0,0,-1,-1};
    return e;
}
static DWORD grid(ntvwm_presentation *p,const NativeSample *v,console_io_state *commit,console_native_palette *palette)
{
    const CONSOLE_SCREEN_BUFFER_INFOEX *b=&v->info;
    SMALL_RECT r=b->srWindow;
    BOOL local=p->cells_only;
    DWORD cp=0,w=local?r.Right-r.Left+1:b->dwSize.X,h=local?r.Bottom-r.Top+1:b->dwSize.Y;
    DWORD e=0;
    if(local){
        console_io_request q={.operation=CONSOLE_IO_CODE_PAGE};
        console_io_reply a;
        e=ntvwm_presentation_exchange(p,&q,&a);
        if(e)return e;
        cp=a.state.count;
        e=emit_op(p,CONSOLE_IO_PREPARE_TEXT_REGION,(console_io_state){.width=w,.height=h},NULL,0);
    }
    console_io_cell encoded[160];
    DWORD capacity=local?ARRAYSIZE(encoded):CONSOLE_IO_TILE_BYTES/sizeof(CHAR_INFO);
    for(DWORD y=0,rows;!e && y<h;y+=rows){
        const CHAR_INFO *row=(const CHAR_INFO *)(v+1)+(local?(y+r.Top)*b->dwSize.X+r.Left:y*w);
        rows=1;
        if(!local && w<=capacity)rows=min(h-y,capacity/w);
        for(DWORD x=0,len;!e && x<w;x+=len){
            len=min(capacity,w-x);
            console_io_state tile={.left=x,.right=x+len-1,.top=y,.bottom=y+rows-1,.width=len,.height=rows};
            if(local)for(DWORD i=0;i<len;++i){
                char bytes[4];
                int n=WideCharToMultiByte(cp,0,&row[x+i].Char.UnicodeChar,1,bytes,sizeof(bytes),NULL,NULL);
                encoded[i]=(console_io_cell){n==1?(BYTE)bytes[0]:'?',row[x+i].Attributes};
            }
            e=emit_op(p,local?CONSOLE_IO_WRITE_CELLS_A:CONSOLE_IO_WRITE_CELLS_W,tile,
                local?(const void *)encoded:(const void *)(row+x),len*rows*sizeof(*row));
        }
    }
    if(e)return e;
    if(!local){
        if(p->channel.video_serial==MAXDWORD)return ERROR_ARITHMETIC_OVERFLOW;
        commit->mode=p->channel.video_serial+1;
        ntvwm_palette(palette->rgb,b->ColorTable);
        return 0;
    }
    console_io_state s=*commit;
    *commit=(console_io_state){0};
    s.x-=r.Left;s.y-=r.Top;
    BOOL inside=(DWORD)s.x<w && (DWORD)s.y<h;
    if(!inside)s.cursor_visible=FALSE;
    e=emit_op(p,CONSOLE_IO_ATTRIBUTE,s,NULL,0);
    if(!e && inside)e=emit_op(p,CONSOLE_IO_CURSOR_POSITION,s,NULL,0);
    return e?e:emit_op(p,CONSOLE_IO_CURSOR_INFO,s,NULL,0);
}
DWORD ntvwm_commit_page(ntvwm_presentation *p,const NativeSample *v,const console_video_description *d,BYTE *data)
{
    console_io_state empty={0};
    DWORD e=0;
    EnterCriticalSection(&p->lock);
    if(v->titled && (!p->title_valid || strcmp(v->title,p->title))){
        e=emit_op(p,CONSOLE_IO_PUBLISH_TITLE_A,empty,v->title,(DWORD)strlen(v->title)+1);
        if(!e){p->title_valid=TRUE;memcpy(p->title,v->title,sizeof(p->title));}
    }
    const CONSOLE_SCREEN_BUFFER_INFOEX *b=&v->info;
    SMALL_RECT r=b->srWindow;
    console_io_state commit={.attribute=b->wAttributes,.x=b->dwCursorPosition.X,.y=b->dwCursorPosition.Y,
        .cursor_size=v->cursor.dwSize,.cursor_visible=!!v->cursor.bVisible,.width=b->dwSize.X,.height=b->dwSize.Y,
        .left=r.Left,.top=r.Top,.right=r.Right,.bottom=r.Bottom,.pointer_x=v->pointer.X,.pointer_y=v->pointer.Y};
    console_io_state begin={.mode=1,.width=b->dwSize.X,.height=b->dwSize.Y};
    if(!e && !p->cells_only && !v->snapshot)e=visible_frame(p,v,commit);
    else if(!e && !(e=emit_op(p,CONSOLE_IO_PUBLICATION_BEGIN,p->cells_only?empty:begin,NULL,0))){
        console_native_palette palette;
        e=grid(p,v,&commit,&palette);
        if(!e && data)e=ntvwm_presentation_text(p,d,data,d->bytes);
        if(e)emit_op(p,CONSOLE_IO_PUBLICATION_ABORT,empty,NULL,0);
        else e=emit_op(p,CONSOLE_IO_PUBLICATION_END,commit,commit.mode?&palette:NULL,commit.mode?sizeof(palette):0);
        if(!e && commit.mode)p->channel.video_serial=commit.mode;
    }
    LeaveCriticalSection(&p->lock);
    return e;
}
