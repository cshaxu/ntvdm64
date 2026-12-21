#include "compat/include/native_console_publication.h"
#include "compat/include/native_console_diagnostics.h"
#include <stdio.h>
void ntvwm_trace_error(const char *stage,DWORD op,DWORD error)
{
    if(!error)return;
    DWORD old=GetLastError();char text[192];
    snprintf(text,sizeof(text),"NTVWM %s operation %lu error %lu\n",stage,op,error);
    OutputDebugStringA(text);SetLastError(old);
}
void ntvwm_publication_set_cells(ntvwm_presentation *c,CHAR_INFO *cells,DWORD total,DWORD width)
{
    if(c->cells)HeapFree(GetProcessHeap(),0,c->cells);
    c->cells=cells;c->total=total;c->width=width;
}
DWORD ntvwm_presentation_exchange(ntvwm_presentation *c,console_io_request *q,console_io_reply *r)
{
    DWORD e=ntcon_worker_exchange(&c->channel,q,r);
    return e?e:r->result?0:r->error?r->error:ERROR_GEN_FAILURE;
}
DWORD ntvwm_presentation_text(ntvwm_presentation *c,const console_video_description *d,const void *data,SIZE_T n)
{
    if(!c || !d || d->kind!=CONSOLE_VIDEO_TEXT_FRAME || n!=d->bytes)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&c->lock);
    DWORD e=ntcon_worker_video(&c->channel,d,data);
    LeaveCriticalSection(&c->lock);return e;
}
static DWORD send_state(ntvwm_presentation *c,DWORD op,console_io_state state,const void *data,DWORD bytes)
{
    console_io_request q={.operation=op,.state=state,.data=(BYTE *)data,.bytes=bytes};
    console_io_reply r;
    return ntvwm_presentation_exchange(c,&q,&r);
}
static DWORD cells(ntvwm_presentation *c,const native_publication *s,BOOL physical)
{
    const CONSOLE_SCREEN_BUFFER_INFOEX *info=&s->info;
    SMALL_RECT r=info->srWindow;
    DWORD width=info->dwSize.X,height=info->dwSize.Y;
    console_io_request q={.operation=CONSOLE_IO_SCREEN_INFO};console_io_reply reply;
    console_io_state st={0};DWORD e;
    DWORD cp=0;
    if(physical){
        st.width=r.Right-r.Left+1;st.height=r.Bottom-r.Top+1;
        e=send_state(c,CONSOLE_IO_PREPARE_TEXT_REGION,st,NULL,0);if(e)return e;
        q.operation=CONSOLE_IO_CODE_PAGE;
        e=ntvwm_presentation_exchange(c,&q,&reply);if(e)return e;cp=reply.state.count;
    }else{
        e=ntvwm_presentation_exchange(c,&q,&reply);if(e)return e;
        if(reply.state.width!=width || reply.state.height!=height){
            if(reply.state.right>=width || reply.state.bottom>=height){
                st.mode=1;st.right=min((LONG)width,reply.state.width)-1;st.bottom=min((LONG)height,reply.state.height)-1;
                e=send_state(c,CONSOLE_IO_WINDOW_RECT,st,NULL,0);if(e)return e;
            }
            st.width=width;st.height=height;
            e=send_state(c,CONSOLE_IO_BUFFER_SIZE,st,NULL,0);if(e)return e;
        }
    }
    const CHAR_INFO *page=(const CHAR_INFO *)(s+1);
    DWORD cols=physical?s->description.width:width,rows=physical?s->description.height:height;
    BOOL compare=!physical && c->cells && c->width==width && c->total==s->total;
    for(DWORD y=0;y<rows;y++){
        const CHAR_INFO *row=page+(physical?((y+r.Top)*width+r.Left):y*width);
        if(compare && !memcmp(row,c->cells+y*width,cols*sizeof(*row)))continue;
        for(DWORD x=0;x<cols;){
            console_io_cell tile[CONSOLE_IO_TILE_BYTES/sizeof(console_io_cell)];
            DWORD n=min(cols-x,ARRAYSIZE(tile));
            if(physical){
                for(DWORD i=0;i<n;i++){
                    char b[4];WCHAR ch=row[x+i].Char.UnicodeChar;
                    int len=WideCharToMultiByte(cp,0,&ch,1,b,sizeof(b),NULL,NULL);
                    tile[i]=(console_io_cell){len==1?(BYTE)b[0]:'?',row[x+i].Attributes};
                }
            }
            st=(console_io_state){.left=x,.right=x+n-1,.top=y,.bottom=y,.width=n,.height=1};
            e=send_state(c,physical?CONSOLE_IO_WRITE_CELLS_A:CONSOLE_IO_WRITE_CELLS_W,st,
                physical?(const void *)tile:(const void *)(row+x),n*sizeof(*tile));
            if(e)return e;
            x+=n;
        }
    }
    st=(console_io_state){.attribute=info->wAttributes};
    e=send_state(c,CONSOLE_IO_ATTRIBUTE,st,NULL,0);if(e)return e;
    LONG x=info->dwCursorPosition.X-(physical?r.Left:0),y=info->dwCursorPosition.Y-(physical?r.Top:0);
    BOOL inside=x>=0&&x<(LONG)cols&&y>=0&&y<(LONG)rows;
    if(inside){
        st.x=x;st.y=y;
        e=send_state(c,CONSOLE_IO_CURSOR_POSITION,st,NULL,0);if(e)return e;
    }
    st.cursor_visible=inside && s->cursor.bVisible;st.cursor_size=s->cursor.dwSize;
    e=send_state(c,CONSOLE_IO_CURSOR_INFO,st,NULL,0);if(e)return e;
    if(physical)return 0;
    st=(console_io_state){.mode=1,.left=r.Left,.top=r.Top,.right=r.Right,.bottom=r.Bottom};
    e=send_state(c,CONSOLE_IO_WINDOW_RECT,st,NULL,0);if(e)return e;
    return ntvwm_presentation_text(c,&s->description,page+s->total,s->description.bytes);
}
DWORD ntvwm_publish_copy(void *ctx,const void *data,SIZE_T n)
{
    ntvwm_presentation *c=ctx;const native_publication *s=data;
    if(!s || n<sizeof(*s) || n!=sizeof(*s)+s->total*sizeof(CHAR_INFO)+s->description.bytes)return ERROR_INVALID_DATA;
    console_io_request q={.operation=CONSOLE_IO_WINDOW_QUERY,.state.mode=CONSOLE_WINDOW_PRESENTATION_ONLY};
    console_io_reply r;console_io_state empty={0};
    EnterCriticalSection(&c->lock);
    DWORD e=ntvwm_presentation_exchange(c,&q,&r);
    BOOL physical=!e && r.state.left;
    if(!e && s->title_read && (!c->title_valid || strcmp(c->title,s->title))){
        e=send_state(c,CONSOLE_IO_PUBLISH_TITLE_A,empty,s->title,(DWORD)strlen(s->title)+1);
        if(!e){memcpy(c->title,s->title,sizeof(c->title));c->title_valid=TRUE;}
    }
    if(!e)e=send_state(c,CONSOLE_IO_PUBLICATION_BEGIN,empty,NULL,0);
    if(!e){
        e=cells(c,s,physical);
        if(!e)e=send_state(c,CONSOLE_IO_PUBLICATION_END,empty,NULL,0);
        else send_state(c,CONSOLE_IO_PUBLICATION_ABORT,empty,NULL,0);
    }
    if(!e){
        SIZE_T size=s->total*sizeof(CHAR_INFO);
        CHAR_INFO *copy=physical?NULL:HeapAlloc(GetProcessHeap(),0,size);
        if(copy)memcpy(copy,s+1,size);
        ntvwm_publication_set_cells(c,copy,s->total,s->info.dwSize.X);
    }
    LeaveCriticalSection(&c->lock);return e;
}
