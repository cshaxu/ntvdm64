#include "compat/include/mvdm_vm_text.h"
#include "compat/include/console_video_buffer.h"
#include "compat/include/console_geometry.h"
#include <stdlib.h>
typedef ntvdm_vm_text_header Page;
typedef ntvdm_vm_text Screen;
struct ntvdm_vm_text {
    Page *page,*saved;
    unsigned attr,previous,transaction;
    BOOL snapshot,video;
    frontend_video frames;
};
static unsigned bytes(const Page *p){return (unsigned)sizeof(Page)+p->columns*p->rows*2;}
static BOOL dimensions(unsigned x,unsigned y){return x && x<=160 && y && y<=96;}
DWORD ntvdm_vm_text_create(const void *data,uint32_t size,Screen **out){
    if(!out)return ERROR_INVALID_PARAMETER;
    *out=NULL;
    const Page *p=data;
    CPINFO info;
    if(!p || size<sizeof(Page) || !dimensions(p->columns,p->rows) || size!=bytes(p) ||
       (p->mode>3 && p->mode!=7) || p->page>7 || p->shape>0xffff ||
       p->x>=p->columns || p->y>=p->rows || p->font_height-1>=32 ||
       p->codepage<=CP_THREAD_ACP || !GetCPInfo(p->codepage,&info))return ERROR_INVALID_DATA;
    if(info.MaxCharSize>2)return ERROR_NOT_SUPPORTED;
    Screen *s=calloc(1,sizeof *s);
    if(!s)return ERROR_NOT_ENOUGH_MEMORY;
    s->page=malloc(size);
    if(!s->page){free(s);return ERROR_NOT_ENOUGH_MEMORY;}
    memcpy(s->page,data,size);
    s->attr=7;*out=s;
    return 0;
}
void ntvdm_vm_text_destroy(Screen *s){
    if(s){free(s->saved);free(s->page);frontend_video_dispose(&s->frames);free(s);}
}
DWORD ntvdm_vm_text_begin(Screen *s,BOOL automatic){
    if(s->saved || s->snapshot)return ERROR_BUSY;
    unsigned n=bytes(s->page);
    s->saved=malloc(n);
    if(!s->saved)return ERROR_NOT_ENOUGH_MEMORY;
    memcpy(s->saved,s->page,n);
    s->previous=s->attr;s->transaction=automatic?2:1;
    return 0;
}
unsigned ntvdm_vm_text_pending(const Screen *s){return s->transaction;}
BOOL ntvdm_vm_text_ready(const Screen *s){return s->saved && (s->frames.pending_validated || !s->video);}
DWORD ntvdm_vm_text_candidate(Screen *s,ntvdm_vm_text_publication *view){
    if(!ntvdm_vm_text_ready(s))return ERROR_INVALID_STATE;
    frontend_video *f=&s->frames;
    *view=(ntvdm_vm_text_publication){s->page,bytes(s->page),f->pending_serial,
        s->video?&f->pending_description:NULL,f->pending};
    return 0;
}
DWORD ntvdm_vm_text_pack(const ntvdm_vm_text_publication *view,void **dst,uint32_t *size){
    if(!view || !view->text_bytes || !view->text || (view->video && !view->video_bytes))return ERROR_INVALID_DATA;
    uint64_t n=view->text_bytes;
    if(view->video)n+=(uint64_t)view->video->bytes+sizeof(ntvdm_vm_video_application);
    if(n>UINT32_MAX)return ERROR_ARITHMETIC_OVERFLOW;
    BYTE *packet=HeapAlloc(GetProcessHeap(),0,(SIZE_T)n);
    if(!packet)return ERROR_NOT_ENOUGH_MEMORY;
    memcpy(packet,view->text,view->text_bytes);
    if(view->video){
        BYTE *tail=packet+view->text_bytes;
        ntvdm_vm_video_application header={NTVDM_VM_VIDEO_SIGNATURE,NTVDM_VM_VIDEO_VERSION,*view->video};
        memcpy(tail,&header,sizeof header);
        memcpy(tail+sizeof header,view->video_bytes,header.description.bytes);
    }
    *dst=packet;*size=(uint32_t)n;
    return 0;
}
DWORD ntvdm_vm_text_finish(Screen *s,DWORD failure){
    frontend_video *f=&s->frames;
    if(!s->saved || (!failure && !ntvdm_vm_text_ready(s)))return ERROR_INVALID_STATE;
    if(failure){
        free(s->page);s->page=s->saved;s->attr=s->previous;
    }else{
        if(!s->video && f->configuration.style.font_height!=s->page->font_height)f->configuration_serial=0;
        free(s->saved);
        if(s->video){
            f->published_serial=f->pending_serial;
            if(f->pending_description.kind!=CONSOLE_VIDEO_DIB){
                memcpy(&f->configuration.style,f->pending,sizeof(console_text_style));
                memcpy(f->configuration.palette,f->pending_description.palette,sizeof f->configuration.palette);
                f->configuration_serial=max(f->pending_serial,f->configuration_serial+1);
            }
        }
    }
    frontend_video_abort_pending(f);
    s->saved=NULL;s->transaction=0;s->video=FALSE;
    return failure;
}
void ntvdm_vm_text_disconnect(Screen *s){
    ntvdm_vm_text_finish(s,ERROR_OPERATION_ABORTED);
    s->snapshot=FALSE;s->frames.serial=s->frames.published_serial=0;
}
typedef struct {BYTE ch,attr;} Cell;
static Cell *row(Page *p,unsigned y){return (Cell *)(p+1)+y*p->columns;}
static DWORD reshape(Screen *s,unsigned w,unsigned h){
    Page *p=s->page;
    if(!dimensions(w,h))return ERROR_INVALID_PARAMETER;
    if(w==p->columns && h==p->rows)return 0;
    if(!s->saved)return ERROR_INVALID_STATE;
    Page *next=malloc(sizeof(Page)+sizeof(Cell)*w*h);
    if(!next)return ERROR_NOT_ENOUGH_MEMORY;
    *next=*p;next->columns=w;next->rows=h;
    if(w==p->columns)next->font_height=console_row_font_height(p->rows,p->font_height,h);
    next->x=min(w-1,p->x);next->y=min(h-1,p->y);
    for(unsigned y=0;y<h;y++){
        unsigned copy=y<p->rows?min(w,p->columns):0;
        Cell *dest=row(next,y);
        if(copy)memcpy(dest,row(p,y),copy*sizeof(Cell));
        for(unsigned x=copy;x<w;x++)dest[x]=(Cell){' ',(BYTE)s->attr};
    }
    s->page=next;free(p);
    return 0;
}
static DWORD tile(Page *p,const console_io_request *q,console_io_reply *r,BOOL write){
    const console_io_state *a=&q->state;
    unsigned w=a->width,h=a->height,x=a->left,y=a->top;
    BOOL wide=q->operation==CONSOLE_IO_READ_CELLS_W || q->operation==CONSOLE_IO_WRITE_CELLS_W;
    Cell temp[CONSOLE_IO_TILE_BYTES/sizeof(console_io_cell)];
    console_io_cell *wire=(console_io_cell *)(write?q->data:r->data);
    if(!wire || !dimensions(w,h) || x>=p->columns || y>=p->rows || x+w>p->columns || y+h>p->rows ||
       (unsigned)a->right!=x+w-1 || (unsigned)a->bottom!=y+h-1 || w*h>ARRAYSIZE(temp) ||
       (write && q->bytes!=w*h*sizeof(*wire)))return ERROR_INVALID_PARAMETER;
    for(unsigned j=0;j<h;j++,wire+=w){
        Cell *line=row(p,y+j);
        if(write){
            for(unsigned i=0;i<w;){
                BOOL loss=FALSE;
                char pair[2]={(char)wire[i].character};
                unsigned len=wide?WideCharToMultiByte(p->codepage,WC_NO_BEST_FIT_CHARS,&wire[i].character,1,pair,2,NULL,&loss):1;
                if(!len || loss || i+len>w)return ERROR_NO_UNICODE_TRANSLATION;
                for(unsigned b=0;b<len;b++){
                    unsigned mark=len==2?(b?COMMON_LVB_TRAILING_BYTE:COMMON_LVB_LEADING_BYTE):0;
                    console_io_cell c=wire[i+b];
                    if(wide ? c.attribute>0x3ff : c.character>255 || c.attribute>255)return ERROR_NOT_SUPPORTED;
                    if(wide && ((c.attribute&0x300u)!=mark || c.character!=wire[i].character))return ERROR_NO_UNICODE_TRANSLATION;
                    temp[j*w+i+b]=(Cell){(BYTE)pair[b],(BYTE)c.attribute};
                }
                i+=len;
            }
        }else for(unsigned i=0;i<x+w;){
            WCHAR ch=line[i].ch;
            unsigned len=wide && IsDBCSLeadByteEx(p->codepage,(BYTE)ch)?2:1;
            if(i+len>p->columns)return ERROR_NO_UNICODE_TRANSLATION;
            char pair[]={(char)ch,(char)line[i+len-1].ch};
            if(wide && MultiByteToWideChar(p->codepage,MB_ERR_INVALID_CHARS,pair,len,&ch,1)!=1)return ERROR_NO_UNICODE_TRANSLATION;
            for(unsigned b=0;b<len;b++,i++)if(i>=x && i<x+w){
                WORD mark=(WORD)(len==2?(b?COMMON_LVB_TRAILING_BYTE:COMMON_LVB_LEADING_BYTE):0);
                wire[i-x]=(console_io_cell){ch,(WORD)(line[i].attr|mark)};
            }
        }
    }
    if(write)for(unsigned j=0;j<h;j++)memcpy(row(p,y+j)+x,temp+j*w,w*sizeof(Cell));
    r->state=*a;r->bytes=write?0:w*h*(unsigned)sizeof(*wire);
    return 0;
}
static DWORD upload(Screen *s,const console_io_request *q){
    frontend_video *f=&s->frames;
    const console_video_description *d=&f->pending_description;
    DWORD rc=frontend_video_stage_data(f,q->state.mode,q->state.count,q->data,q->bytes);
    if(rc || !f->pending_validated || d->kind!=CONSOLE_VIDEO_TEXT_FRAME)return rc;
    rc=reshape(s,d->width,d->height);
    if(rc){frontend_video_abort_pending(f);return rc;}
    const console_text_style *style=(const console_text_style *)f->pending;
    Page *p=s->page;
    if((unsigned)style->cursor_column<p->columns && (unsigned)style->cursor_row<p->rows){
        p->x=style->cursor_column;p->y=style->cursor_row;
    }
    /* Match MLTITASK video_style. The BIOS rejects unsupported cursor spans. */
    p->shape=style->cursor_visible && style->cursor_height?
        ((unsigned)style->cursor_start<<8)|(unsigned)(style->cursor_start+style->cursor_height-1):0x2000;
    p->font_height=style->font_height;
    Cell *dest=row(p,0);
    const BYTE *src=f->pending+sizeof *style;
    for(unsigned i=0;i<p->columns*p->rows;i++,src+=d->stride/d->width)dest[i]=(Cell){src[0],src[1]};
    return 0;
}
static unsigned cursor_size(const Page *p){
    unsigned first=(p->shape>>8)&31,last=p->shape&31,height=p->font_height;
    unsigned lines=last>=first?last-first+1:height-min(first,height)+last+1;
    return max(1u,min(100u,lines*100/height));
}
static DWORD dispatch(Screen *s,const console_io_request *q,console_io_reply *r,BOOL automatic){
    if(!s || !q || !r)return ERROR_INVALID_PARAMETER;
    Page *p=s->page;
    frontend_video *f=&s->frames;
    const console_io_state *a=&q->state;
    unsigned w=p->columns,h=p->rows,x=a->x,y=a->y,m=a->mode;
    r->state=(console_io_state){0};r->bytes=0;
    switch(q->operation){
    case CONSOLE_IO_BARRIER:
        if(s->saved)return ERROR_BUSY;
        if(!automatic || !a->width || !a->cursor_size)return 0;
        break;
    case CONSOLE_IO_PRESENT_BARRIER:return s->saved?ERROR_BUSY:m && m==f->published_serial?0:ERROR_NOT_FOUND;
    case CONSOLE_IO_PUBLICATION_BEGIN:return ntvdm_vm_text_begin(s,FALSE);
    case CONSOLE_IO_PUBLICATION_ABORT:
        if(!s->saved)return ERROR_INVALID_STATE;
        ntvdm_vm_text_finish(s,ERROR_OPERATION_ABORTED);return 0;
    case CONSOLE_IO_CODE_PAGE:r->state.count=p->codepage;return 0;
    case CONSOLE_IO_DOS_SNAPSHOT:
    case CONSOLE_IO_SNAPSHOT_BEGIN:case CONSOLE_IO_SNAPSHOT_END:case CONSOLE_IO_SCREEN_INFO:
        r->state=(console_io_state){.x=p->x,.y=p->y,.width=w,.height=h,.attribute=s->attr,
            .max_width=w,.max_height=h,.bottom=h-1,.right=w-1};
        if(q->operation==CONSOLE_IO_SCREEN_INFO)return 0;
        if(q->operation==CONSOLE_IO_SNAPSHOT_END){if(!s->snapshot)return ERROR_INVALID_STATE;}
        else if(s->snapshot || s->saved)return ERROR_BUSY;
        s->snapshot=q->operation==CONSOLE_IO_SNAPSHOT_BEGIN;
        r->state.pointer_y=(SHORT)p->font_height;
        if(q->operation==CONSOLE_IO_DOS_SNAPSHOT){
            console_dos_snapshot *page=(void *)r->data;
            if(!page || w!=80 || h>50)return ERROR_INVALID_DATA;
            memset(page,0,offsetof(console_dos_snapshot,cells));
            page->layout_error=ERROR_NOT_SUPPORTED;
            const Cell *src=row(p,0);
            for(unsigned i=0;i<w*h;i++)page->cells[i]=(console_io_cell){src[i].ch,src[i].attr};
            r->bytes=(DWORD)DOS_SNAPSHOT_BYTES(h);
            r->state.mode=r->state.count=p->codepage;
            r->state.pointer_x=1;
        }else r->state.mode=1;
        /* fall through */
    case CONSOLE_IO_GET_CURSOR_INFO:{
        r->state.cursor_visible=!(p->shape&0x2000);
        r->state.cursor_size=cursor_size(p);
        return 0;
    }
    case CONSOLE_IO_READ_CELLS_A:case CONSOLE_IO_READ_CELLS_W:return tile(p,q,r,FALSE);
    case CONSOLE_IO_READ_TEXT_CONFIGURATION:return frontend_video_read_config(f,a,r);
    case CONSOLE_IO_BUFFER_SIZE:
        if(a->width<1 || a->height<1)return ERROR_INVALID_PARAMETER;
        return w==(unsigned)a->width && h==(unsigned)a->height?0:ERROR_NOT_SUPPORTED;
    case CONSOLE_IO_VIDEO_DATA:return s->saved?upload(s,q):ERROR_INVALID_STATE;
    case CONSOLE_IO_VIDEO_BEGIN:case CONSOLE_IO_WRITE_CELLS_A:case CONSOLE_IO_WRITE_CELLS_W:
    case CONSOLE_IO_CURSOR_POSITION:case CONSOLE_IO_FILL_ATTRIBUTE:case CONSOLE_IO_FILL_CHARACTER:
    case CONSOLE_IO_CURSOR_INFO:case CONSOLE_IO_ATTRIBUTE:case CONSOLE_IO_WINDOW_RECT:break;
    default:return s->saved?ERROR_NOT_SUPPORTED:ERROR_INVALID_STATE;
    case CONSOLE_IO_PREPARE_TEXT_REGION:if(!automatic)return reshape(s,a->width,a->height);break;
    }
    if(!s->saved){
        if(!automatic)return ERROR_INVALID_STATE;
        DWORD status=ntvdm_vm_text_begin(s,TRUE);
        if(status)return status;
    }
    switch(q->operation){
    case CONSOLE_IO_PREPARE_TEXT_REGION:return reshape(s,a->width,a->height);
    case CONSOLE_IO_VIDEO_BEGIN:
        if(!q->data || q->bytes!=sizeof(console_video_description))return ERROR_INVALID_PARAMETER;
        if(((const console_video_description *)q->data)->kind>=CONSOLE_VIDEO_NATIVE)return ERROR_INVALID_DATA;
        s->video=TRUE;return frontend_video_begin(f,m,(const console_video_description *)q->data);
    case CONSOLE_IO_WRITE_CELLS_A:case CONSOLE_IO_WRITE_CELLS_W:return tile(p,q,r,TRUE);
    case CONSOLE_IO_CURSOR_POSITION:case CONSOLE_IO_FILL_ATTRIBUTE:case CONSOLE_IO_FILL_CHARACTER:{
        if(x>=w || y>=h)return ERROR_INVALID_PARAMETER;
        if(q->operation==CONSOLE_IO_CURSOR_POSITION){p->x=x;p->y=y;return 0;}
        BOOL attr=q->operation==CONSOLE_IO_FILL_ATTRIBUTE;
        unsigned value=attr?a->attribute:a->character;
        if(value>255)return ERROR_NOT_SUPPORTED;
        r->state.count=min(a->count,(h-y)*w-x);
        BYTE *dest=(BYTE *)(row(p,y)+x)+attr;
        for(unsigned i=0;i<r->state.count;i++)dest[i*2]=(BYTE)value;
        return 0;
    }
    case CONSOLE_IO_BARRIER:
        if(x<w && y<h){p->x=x;p->y=y;}
        /* fall through */
    case CONSOLE_IO_CURSOR_INFO:
        if(a->cursor_size-1>=100 || a->cursor_visible>1)return ERROR_INVALID_PARAMETER;
        /* A percentage cannot describe a split BIOS cursor. Keep its scanlines on round trip. */
        if(a->cursor_size!=cursor_size(p)){
            unsigned lines=(p->font_height*a->cursor_size+99)/100;
            p->shape=((p->font_height-lines)<<8)|(p->font_height-1);
        }
        p->shape=(p->shape&~0x2000u)|(a->cursor_visible?0:0x2000);
        return 0;
    case CONSOLE_IO_ATTRIBUTE:
        if(a->attribute>255)return ERROR_NOT_SUPPORTED;
        s->attr=a->attribute;return 0;
    default: /* CONSOLE_IO_WINDOW_RECT */
        if(m>1)return ERROR_INVALID_PARAMETER;
        return a->left || a->top || (unsigned)a->right!=m*(w-1) || (unsigned)a->bottom!=m*(h-1)?ERROR_NOT_SUPPORTED:0;
    }
}
DWORD ntvdm_vm_text_dispatch(Screen *s,const console_io_request *q,console_io_reply *r){return dispatch(s,q,r,FALSE);}
DWORD mvdm_vm_text_apply(Screen *s,const console_io_request *q,console_io_reply *r){return dispatch(s,q,r,TRUE);}
