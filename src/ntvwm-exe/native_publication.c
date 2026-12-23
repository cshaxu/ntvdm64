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
void ntvwm_publication_set_cells(ntvwm_presentation *p,CHAR_INFO *page,COORD size)
{
    if(p->committed)HeapFree(GetProcessHeap(),0,p->committed);
    p->committed=page;p->size=size;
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
static DWORD grid(ntvwm_presentation *p,const NativeSample *v)
{
    const CONSOLE_SCREEN_BUFFER_INFOEX *b=&v->info;
    SMALL_RECT r=b->srWindow;
    BOOL local=p->cells_only;
    DWORD cp=0,w=local?r.Right-r.Left+1:b->dwSize.X,h=local?r.Bottom-r.Top+1:b->dwSize.Y;
    console_io_state area={.width=w,.height=h};
    console_io_request q={.operation=local?CONSOLE_IO_CODE_PAGE:CONSOLE_IO_SCREEN_INFO};
    console_io_reply a;
    DWORD e=ntvwm_presentation_exchange(p,&q,&a);
    if(e)return e;
    if(local){
        cp=a.state.count;
        e=emit_op(p,CONSOLE_IO_PREPARE_TEXT_REGION,area,NULL,0);
    }else if(a.state.width!=(LONG)w || a.state.height!=(LONG)h){
        if(a.state.right>=(LONG)w || a.state.bottom>=(LONG)h){
            console_io_state fit={.mode=1,.right=min((LONG)w,a.state.width)-1,.bottom=min((LONG)h,a.state.height)-1};
            e=emit_op(p,CONSOLE_IO_WINDOW_RECT,fit,NULL,0);
        }
        if(!e)e=emit_op(p,CONSOLE_IO_BUFFER_SIZE,area,NULL,0);
    }
    BOOL diff=!local && p->committed && p->size.X==b->dwSize.X && p->size.Y==b->dwSize.Y;
    console_io_cell encoded[160];
    DWORD capacity=local?ARRAYSIZE(encoded):CONSOLE_IO_TILE_BYTES/sizeof(CHAR_INFO);
    for(DWORD y=0,rows;!e && y<h;y+=rows){
        const CHAR_INFO *row=(const CHAR_INFO *)(v+1)+(local?(y+r.Top)*b->dwSize.X+r.Left:y*w);
        rows=1;
        if(diff && !memcmp(row,p->committed+y*w,w*sizeof(*row)))continue;
        while(!local && rows+y<h && (rows+1)*w<=capacity &&
            (!diff || memcmp(row+rows*w,p->committed+(y+rows)*w,w*sizeof(*row))))++rows;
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
    console_io_state s={.attribute=b->wAttributes,.x=b->dwCursorPosition.X-(local?r.Left:0),
        .y=b->dwCursorPosition.Y-(local?r.Top:0),.cursor_size=v->cursor.dwSize};
    BOOL inside=(DWORD)s.x<w && (DWORD)s.y<h;
    s.cursor_visible=inside && v->cursor.bVisible;
    if(!e)e=emit_op(p,CONSOLE_IO_ATTRIBUTE,s,NULL,0);
    if(!e && inside)e=emit_op(p,CONSOLE_IO_CURSOR_POSITION,s,NULL,0);
    if(!e)e=emit_op(p,CONSOLE_IO_CURSOR_INFO,s,NULL,0);
    console_io_state window={.mode=1,.left=r.Left,.top=r.Top,.right=r.Right,.bottom=r.Bottom};
    return e || local ? e : emit_op(p,CONSOLE_IO_WINDOW_RECT,window,NULL,0);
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
    if(!e)e=emit_op(p,CONSOLE_IO_PUBLICATION_BEGIN,empty,NULL,0);
    if(!e){
        e=grid(p,v);
        if(!e && data)e=ntvwm_presentation_text(p,d,data,d->bytes);
        console_native_palette palette;
        console_io_state commit={0};
        if(!e && !p->cells_only){
            if(p->channel.video_serial==MAXDWORD)e=ERROR_ARITHMETIC_OVERFLOW;
            else{
                commit.mode=p->channel.video_serial+1;
                commit.x=v->pointer.X;commit.y=v->pointer.Y;
                for(int i=0;i<16;i++){
                    COLORREF color=v->info.ColorTable[i];
                    palette.rgb[i]=RGB(GetBValue(color),GetGValue(color),GetRValue(color));
                }
            }
        }
        DWORD end=emit_op(p,e?CONSOLE_IO_PUBLICATION_ABORT:CONSOLE_IO_PUBLICATION_END,
            commit,commit.mode?&palette:NULL,commit.mode?sizeof(palette):0);
        if(!e)e=end;
        if(!e && commit.mode)p->channel.video_serial=commit.mode;
    }
    if(!e && !p->cells_only){
        COORD size=v->info.dwSize;
        SIZE_T n=(SIZE_T)size.X*size.Y*sizeof(CHAR_INFO);
        if(!p->committed || memcmp(&size,&p->size,sizeof(size)))
            ntvwm_publication_set_cells(p,HeapAlloc(GetProcessHeap(),0,n),size);
        if(p->committed)memcpy(p->committed,v+1,n);
    }
    LeaveCriticalSection(&p->lock);
    return e;
}
