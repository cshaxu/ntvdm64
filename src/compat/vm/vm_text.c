#include "compat/vm/mvdm_vm_text_interface.h"
#include "compat/console/console_video_buffer_interface.h"
#include "compat/console/console_geometry_interface.h"
#include <stdlib.h>
typedef compat_vm_text_header compat_vm_page;
typedef compat_vm_text compat_vm_screen;
struct compat_vm_text {
    compat_vm_page *page,*saved;
    unsigned attr,previous,transaction;
    BOOL snapshot,video;
    compat_console_frontend_video frames;
};
static unsigned compat_vm_bytes(const compat_vm_page *p){return (unsigned)sizeof(compat_vm_page)+p->columns*p->rows*2;}
static BOOL compat_vm_dimensions(unsigned x,unsigned y){return x && x<=160 && y && y<=96;}
DWORD compat_vm_text_create(const void *data,uint32_t size,compat_vm_screen **out){
    if(!out)return ERROR_INVALID_PARAMETER;
    *out=NULL;
    const compat_vm_page *p=data;
    CPINFO info;
    if(!p || size<sizeof(compat_vm_page) || !compat_vm_dimensions(p->columns,p->rows) || size!=compat_vm_bytes(p) ||
       (p->mode>3 && p->mode!=7) || p->page>7 || p->shape>0xffff ||
       p->x>=p->columns || p->y>=p->rows || p->font_height-1>=32 ||
       p->codepage<=CP_THREAD_ACP || !GetCPInfo(p->codepage,&info))return ERROR_INVALID_DATA;
    if(info.MaxCharSize>2)return ERROR_NOT_SUPPORTED;
    compat_vm_screen *s=calloc(1,sizeof *s);
    if(!s)return ERROR_NOT_ENOUGH_MEMORY;
    s->page=malloc(size);
    if(!s->page){free(s);return ERROR_NOT_ENOUGH_MEMORY;}
    memcpy(s->page,data,size);
    s->attr=7;*out=s;
    return 0;
}
void compat_vm_text_destroy(compat_vm_screen *s){
    if(s){free(s->saved);free(s->page);compat_console_frontend_video_dispose(&s->frames);free(s);}
}
DWORD compat_vm_text_begin(compat_vm_screen *s,BOOL automatic){
    if(s->saved || s->snapshot)return ERROR_BUSY;
    unsigned n=compat_vm_bytes(s->page);
    s->saved=malloc(n);
    if(!s->saved)return ERROR_NOT_ENOUGH_MEMORY;
    memcpy(s->saved,s->page,n);
    s->previous=s->attr;s->transaction=automatic?2:1;
    return 0;
}
unsigned compat_vm_text_pending(const compat_vm_screen *s){return s->transaction;}
BOOL compat_vm_text_ready(const compat_vm_screen *s){return s->saved && (s->frames.pending_validated || !s->video);}
DWORD compat_vm_text_candidate(compat_vm_screen *s,compat_vm_text_publication *view){
    if(!compat_vm_text_ready(s))return ERROR_INVALID_STATE;
    compat_console_frontend_video *f=&s->frames;
    *view=(compat_vm_text_publication){s->page,compat_vm_bytes(s->page),f->pending_serial,
        s->video?&f->pending_description:NULL,f->pending};
    return 0;
}
DWORD compat_vm_text_pack(const compat_vm_text_publication *view,void **dst,uint32_t *size){
    if(!view || !view->text_bytes || !view->text || (view->video && !view->video_bytes))return ERROR_INVALID_DATA;
    uint64_t n=view->text_bytes;
    if(view->video)n+=(uint64_t)view->video->bytes+sizeof(compat_vm_video_application);
    if(n>UINT32_MAX)return ERROR_ARITHMETIC_OVERFLOW;
    BYTE *packet=HeapAlloc(GetProcessHeap(),0,(SIZE_T)n);
    if(!packet)return ERROR_NOT_ENOUGH_MEMORY;
    memcpy(packet,view->text,view->text_bytes);
    if(view->video){
        BYTE *tail=packet+view->text_bytes;
        compat_vm_video_application header={COMPAT_VM_VIDEO_SIGNATURE,COMPAT_VM_VIDEO_VERSION,*view->video};
        memcpy(tail,&header,sizeof header);
        memcpy(tail+sizeof header,view->video_bytes,header.description.bytes);
    }
    *dst=packet;*size=(uint32_t)n;
    return 0;
}
DWORD compat_vm_text_finish(compat_vm_screen *s,DWORD failure){
    compat_console_frontend_video *f=&s->frames;
    if(!s->saved || (!failure && !compat_vm_text_ready(s)))return ERROR_INVALID_STATE;
    if(failure){
        free(s->page);s->page=s->saved;s->attr=s->previous;
    }else{
        if(!s->video && f->configuration.style.font_height!=s->page->font_height)f->configuration_serial=0;
        free(s->saved);
        if(s->video){
            f->published_serial=f->pending_serial;
            if(f->pending_description.kind!=COMPAT_CONSOLE_VIDEO_DIB){
                memcpy(&f->configuration.style,f->pending,sizeof(compat_console_text_style));
                memcpy(f->configuration.palette,f->pending_description.palette,sizeof f->configuration.palette);
                f->configuration_serial=max(f->pending_serial,f->configuration_serial+1);
            }
        }
    }
    compat_console_frontend_video_abort_pending(f);
    s->saved=NULL;s->transaction=0;s->video=FALSE;
    return failure;
}
void compat_vm_text_disconnect(compat_vm_screen *s){
    compat_vm_text_finish(s,ERROR_OPERATION_ABORTED);
    s->snapshot=FALSE;s->frames.serial=s->frames.published_serial=0;
}
typedef struct {BYTE ch,attr;} compat_vm_cell;
static compat_vm_cell *compat_vm_row(compat_vm_page *p,unsigned y){return (compat_vm_cell *)(p+1)+y*p->columns;}
static DWORD compat_vm_reshape(compat_vm_screen *s,unsigned w,unsigned h){
    compat_vm_page *p=s->page;
    if(!compat_vm_dimensions(w,h))return ERROR_INVALID_PARAMETER;
    if(w==p->columns && h==p->rows)return 0;
    if(!s->saved)return ERROR_INVALID_STATE;
    compat_vm_page *next=malloc(sizeof(compat_vm_page)+sizeof(compat_vm_cell)*w*h);
    if(!next)return ERROR_NOT_ENOUGH_MEMORY;
    *next=*p;next->columns=w;next->rows=h;
    if(w==p->columns)next->font_height=compat_console_row_font_height(p->rows,p->font_height,h);
    next->x=min(w-1,p->x);next->y=min(h-1,p->y);
    for(unsigned y=0;y<h;y++){
        unsigned copy=y<p->rows?min(w,p->columns):0;
        compat_vm_cell *dest=compat_vm_row(next,y);
        if(copy)memcpy(dest,compat_vm_row(p,y),copy*sizeof(compat_vm_cell));
        for(unsigned x=copy;x<w;x++)dest[x]=(compat_vm_cell){' ',(BYTE)s->attr};
    }
    s->page=next;free(p);
    return 0;
}
static DWORD compat_vm_tile(compat_vm_page *p,const compat_console_io_request *q,compat_console_io_reply *r,BOOL write){
    const compat_console_io_state *a=&q->state;
    unsigned w=a->width,h=a->height,x=a->left,y=a->top;
    BOOL wide=q->operation==COMPAT_CONSOLE_IO_READ_CELLS_W || q->operation==COMPAT_CONSOLE_IO_WRITE_CELLS_W;
    compat_vm_cell temp[COMPAT_CONSOLE_IO_TILE_BYTES/sizeof(compat_console_io_cell)];
    compat_console_io_cell *wire=(compat_console_io_cell *)(write?q->data:r->data);
    if(!wire || !compat_vm_dimensions(w,h) || x>=p->columns || y>=p->rows || x+w>p->columns || y+h>p->rows ||
       (unsigned)a->right!=x+w-1 || (unsigned)a->bottom!=y+h-1 || w*h>ARRAYSIZE(temp) ||
       (write && q->bytes!=w*h*sizeof(*wire)))return ERROR_INVALID_PARAMETER;
    for(unsigned j=0;j<h;j++,wire+=w){
        compat_vm_cell *line=compat_vm_row(p,y+j);
        if(write){
            for(unsigned i=0;i<w;){
                BOOL loss=FALSE;
                char pair[2]={(char)wire[i].character};
                unsigned len=wide?WideCharToMultiByte(p->codepage,WC_NO_BEST_FIT_CHARS,&wire[i].character,1,pair,2,NULL,&loss):1;
                if(!len || loss || i+len>w)return ERROR_NO_UNICODE_TRANSLATION;
                for(unsigned b=0;b<len;b++){
                    unsigned mark=len==2?(b?COMMON_LVB_TRAILING_BYTE:COMMON_LVB_LEADING_BYTE):0;
                    compat_console_io_cell c=wire[i+b];
                    if(wide ? c.attribute>0x3ff : c.character>255 || c.attribute>255)return ERROR_NOT_SUPPORTED;
                    if(wide && ((c.attribute&0x300u)!=mark || c.character!=wire[i].character))return ERROR_NO_UNICODE_TRANSLATION;
                    temp[j*w+i+b]=(compat_vm_cell){(BYTE)pair[b],(BYTE)c.attribute};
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
                wire[i-x]=(compat_console_io_cell){ch,(WORD)(line[i].attr|mark)};
            }
        }
    }
    if(write)for(unsigned j=0;j<h;j++)memcpy(compat_vm_row(p,y+j)+x,temp+j*w,w*sizeof(compat_vm_cell));
    r->state=*a;r->bytes=write?0:w*h*(unsigned)sizeof(*wire);
    return 0;
}
static DWORD compat_vm_upload(compat_vm_screen *s,const compat_console_io_request *q){
    compat_console_frontend_video *f=&s->frames;
    const compat_console_video_description *d=&f->pending_description;
    DWORD rc=compat_console_frontend_video_stage_data(f,q->state.mode,q->state.count,q->data,q->bytes);
    if(rc || !f->pending_validated || d->kind!=COMPAT_CONSOLE_VIDEO_TEXT_FRAME)return rc;
    rc=compat_vm_reshape(s,d->width,d->height);
    if(rc){compat_console_frontend_video_abort_pending(f);return rc;}
    const compat_console_text_style *style=(const compat_console_text_style *)f->pending;
    compat_vm_page *p=s->page;
    if((unsigned)style->cursor_column<p->columns && (unsigned)style->cursor_row<p->rows){
        p->x=style->cursor_column;p->y=style->cursor_row;
    }
    /* Match MLTITASK video_style. The BIOS rejects unsupported cursor spans. */
    p->shape=style->cursor_visible && style->cursor_height?
        ((unsigned)style->cursor_start<<8)|(unsigned)(style->cursor_start+style->cursor_height-1):0x2000;
    p->font_height=style->font_height;
    compat_vm_cell *dest=compat_vm_row(p,0);
    const BYTE *src=f->pending+sizeof *style;
    for(unsigned i=0;i<p->columns*p->rows;i++,src+=d->stride/d->width)dest[i]=(compat_vm_cell){src[0],src[1]};
    return 0;
}
static unsigned compat_vm_cursor_size(const compat_vm_page *p){
    unsigned first=(p->shape>>8)&31,last=p->shape&31,height=p->font_height;
    unsigned lines=last>=first?last-first+1:height-min(first,height)+last+1;
    return max(1u,min(100u,lines*100/height));
}
static DWORD compat_vm_dispatch(compat_vm_screen *s,const compat_console_io_request *q,compat_console_io_reply *r,BOOL automatic){
    if(!s || !q || !r)return ERROR_INVALID_PARAMETER;
    compat_vm_page *p=s->page;
    compat_console_frontend_video *f=&s->frames;
    const compat_console_io_state *a=&q->state;
    unsigned w=p->columns,h=p->rows,x=a->x,y=a->y,m=a->mode;
    r->state=(compat_console_io_state){0};r->bytes=0;
    switch(q->operation){
    case COMPAT_CONSOLE_IO_BARRIER:
        if(s->saved)return ERROR_BUSY;
        if(!automatic || !a->width || !a->cursor_size)return 0;
        break;
    case COMPAT_CONSOLE_IO_PRESENT_BARRIER:return s->saved?ERROR_BUSY:m && m==f->published_serial?0:ERROR_NOT_FOUND;
    case COMPAT_CONSOLE_IO_PUBLICATION_BEGIN:return compat_vm_text_begin(s,FALSE);
    case COMPAT_CONSOLE_IO_PUBLICATION_ABORT:
        if(!s->saved)return ERROR_INVALID_STATE;
        compat_vm_text_finish(s,ERROR_OPERATION_ABORTED);return 0;
    case COMPAT_CONSOLE_IO_CODE_PAGE:r->state.count=p->codepage;return 0;
    case COMPAT_CONSOLE_IO_DOS_SNAPSHOT:
    case COMPAT_CONSOLE_IO_SNAPSHOT_BEGIN:case COMPAT_CONSOLE_IO_SNAPSHOT_END:case COMPAT_CONSOLE_IO_SCREEN_INFO:
        r->state=(compat_console_io_state){.x=p->x,.y=p->y,.width=w,.height=h,.attribute=s->attr,
            .max_width=w,.max_height=h,.bottom=h-1,.right=w-1};
        if(q->operation==COMPAT_CONSOLE_IO_SCREEN_INFO)return 0;
        if(q->operation==COMPAT_CONSOLE_IO_SNAPSHOT_END){if(!s->snapshot)return ERROR_INVALID_STATE;}
        else if(s->snapshot || s->saved)return ERROR_BUSY;
        s->snapshot=q->operation==COMPAT_CONSOLE_IO_SNAPSHOT_BEGIN;
        r->state.pointer_y=(SHORT)p->font_height;
        if(q->operation==COMPAT_CONSOLE_IO_DOS_SNAPSHOT){
            compat_console_dos_snapshot *page=(void *)r->data;
            if(!page || w!=80 || h>50)return ERROR_INVALID_DATA;
            memset(page,0,offsetof(compat_console_dos_snapshot,cells));
            page->layout_error=ERROR_NOT_SUPPORTED;
            const compat_vm_cell *src=compat_vm_row(p,0);
            for(unsigned i=0;i<w*h;i++)page->cells[i]=(compat_console_io_cell){src[i].ch,src[i].attr};
            r->bytes=(DWORD)COMPAT_CONSOLE_DOS_SNAPSHOT_BYTES(h);
            r->state.mode=r->state.count=p->codepage;
            r->state.pointer_x=1;
        }else r->state.mode=1;
        /* fall through */
    case COMPAT_CONSOLE_IO_GET_CURSOR_INFO:{
        r->state.cursor_visible=!(p->shape&0x2000);
        r->state.cursor_size=compat_vm_cursor_size(p);
        return 0;
    }
    case COMPAT_CONSOLE_IO_READ_CELLS_A:case COMPAT_CONSOLE_IO_READ_CELLS_W:return compat_vm_tile(p,q,r,FALSE);
    case COMPAT_CONSOLE_IO_READ_TEXT_CONFIGURATION:return compat_console_frontend_video_read_config(f,a,r);
    case COMPAT_CONSOLE_IO_BUFFER_SIZE:
        if(a->width<1 || a->height<1)return ERROR_INVALID_PARAMETER;
        return w==(unsigned)a->width && h==(unsigned)a->height?0:ERROR_NOT_SUPPORTED;
    case COMPAT_CONSOLE_IO_VIDEO_DATA:return s->saved?compat_vm_upload(s,q):ERROR_INVALID_STATE;
    case COMPAT_CONSOLE_IO_VIDEO_BEGIN:case COMPAT_CONSOLE_IO_WRITE_CELLS_A:case COMPAT_CONSOLE_IO_WRITE_CELLS_W:
    case COMPAT_CONSOLE_IO_CURSOR_POSITION:case COMPAT_CONSOLE_IO_FILL_ATTRIBUTE:case COMPAT_CONSOLE_IO_FILL_CHARACTER:
    case COMPAT_CONSOLE_IO_CURSOR_INFO:case COMPAT_CONSOLE_IO_ATTRIBUTE:case COMPAT_CONSOLE_IO_WINDOW_RECT:break;
    default:return s->saved?ERROR_NOT_SUPPORTED:ERROR_INVALID_STATE;
    case COMPAT_CONSOLE_IO_PREPARE_TEXT_REGION:if(!automatic)return compat_vm_reshape(s,a->width,a->height);break;
    }
    if(!s->saved){
        if(!automatic)return ERROR_INVALID_STATE;
        DWORD status=compat_vm_text_begin(s,TRUE);
        if(status)return status;
    }
    switch(q->operation){
    case COMPAT_CONSOLE_IO_PREPARE_TEXT_REGION:return compat_vm_reshape(s,a->width,a->height);
    case COMPAT_CONSOLE_IO_VIDEO_BEGIN:
        if(!q->data || q->bytes!=sizeof(compat_console_video_description))return ERROR_INVALID_PARAMETER;
        if(((const compat_console_video_description *)q->data)->kind>=COMPAT_CONSOLE_VIDEO_NATIVE)return ERROR_INVALID_DATA;
        s->video=TRUE;return compat_console_frontend_video_begin(f,m,(const compat_console_video_description *)q->data);
    case COMPAT_CONSOLE_IO_WRITE_CELLS_A:case COMPAT_CONSOLE_IO_WRITE_CELLS_W:return compat_vm_tile(p,q,r,TRUE);
    case COMPAT_CONSOLE_IO_CURSOR_POSITION:case COMPAT_CONSOLE_IO_FILL_ATTRIBUTE:case COMPAT_CONSOLE_IO_FILL_CHARACTER:{
        if(x>=w || y>=h)return ERROR_INVALID_PARAMETER;
        if(q->operation==COMPAT_CONSOLE_IO_CURSOR_POSITION){p->x=x;p->y=y;return 0;}
        BOOL attr=q->operation==COMPAT_CONSOLE_IO_FILL_ATTRIBUTE;
        unsigned value=attr?a->attribute:a->character;
        if(value>255)return ERROR_NOT_SUPPORTED;
        r->state.count=min(a->count,(h-y)*w-x);
        BYTE *dest=(BYTE *)(compat_vm_row(p,y)+x)+attr;
        for(unsigned i=0;i<r->state.count;i++)dest[i*2]=(BYTE)value;
        return 0;
    }
    case COMPAT_CONSOLE_IO_BARRIER:
        if(x<w && y<h){p->x=x;p->y=y;}
        /* fall through */
    case COMPAT_CONSOLE_IO_CURSOR_INFO:
        if(a->cursor_size-1>=100 || a->cursor_visible>1)return ERROR_INVALID_PARAMETER;
        /* A percentage cannot describe a split BIOS cursor. Keep its scanlines on round trip. */
        if(a->cursor_size!=compat_vm_cursor_size(p)){
            unsigned lines=(p->font_height*a->cursor_size+99)/100;
            p->shape=((p->font_height-lines)<<8)|(p->font_height-1);
        }
        p->shape=(p->shape&~0x2000u)|(a->cursor_visible?0:0x2000);
        return 0;
    case COMPAT_CONSOLE_IO_ATTRIBUTE:
        if(a->attribute>255)return ERROR_NOT_SUPPORTED;
        s->attr=a->attribute;return 0;
    default: /* COMPAT_CONSOLE_IO_WINDOW_RECT */
        if(m>1)return ERROR_INVALID_PARAMETER;
        return a->left || a->top || (unsigned)a->right!=m*(w-1) || (unsigned)a->bottom!=m*(h-1)?ERROR_NOT_SUPPORTED:0;
    }
}
DWORD compat_vm_text_dispatch(compat_vm_screen *s,const compat_console_io_request *q,compat_console_io_reply *r){return compat_vm_dispatch(s,q,r,FALSE);}
DWORD compat_vm_text_apply(compat_vm_screen *s,const compat_console_io_request *q,compat_console_io_reply *r){return compat_vm_dispatch(s,q,r,TRUE);}
