#include "compat/include/mvdm_vm_text.h"
#include "compat/include/console_video_buffer.h"
#include <stdlib.h>
typedef ntvdm_vm_text_header Header;
typedef ntvdm_vm_text Text;
struct ntvdm_vm_text {
    Header *applied,*edit;
    unsigned attr,edit_attr,pending,revision,last;
    BOOL snapshot,video;
    frontend_video frame;
};
static DWORD extent(const Header *h){return sizeof(*h)+2*h->rows*h->columns;}
static int valid(unsigned w,unsigned h){return w && h && w<=160 && h<=96;}
DWORD ntvdm_vm_text_create(const void *p,uint32_t n,Text **out)
{
    CPINFO page;
    const Header *h=p;
    if(!out)return ERROR_INVALID_PARAMETER;
    *out=NULL;
    if(!p || n<sizeof(*h) || !valid(h->columns,h->rows) || n!=extent(h) ||
       h->x>=h->columns || h->y>=h->rows || !h->font_height || h->font_height>32 ||
       h->codepage<=CP_THREAD_ACP || !GetCPInfo(h->codepage,&page))return ERROR_INVALID_DATA;
    if(page.MaxCharSize>2)return ERROR_NOT_SUPPORTED;
    Text *t=calloc(1,sizeof(*t));
    if(!t)return ERROR_NOT_ENOUGH_MEMORY;
    t->applied=malloc(n);
    if(!t->applied){free(t);return ERROR_NOT_ENOUGH_MEMORY;}
    memcpy(t->applied,p,n);t->attr=7;*out=t;
    return 0;
}
static void discard(Text *t)
{
    free(t->edit);t->edit=NULL;t->pending=0;t->video=FALSE;
    frontend_video_abort_pending(&t->frame);
}
void ntvdm_vm_text_disconnect(Text *t)
{
    discard(t);
    t->last=t->frame.serial=0;t->snapshot=FALSE;
}
void ntvdm_vm_text_destroy(Text *t)
{
    if(!t)return;
    frontend_video_dispose(&t->frame);
    free(t->edit);free(t->applied);free(t);
}
DWORD ntvdm_vm_text_begin(Text *t,BOOL implicit)
{
    if(t->snapshot || t->pending)return ERROR_BUSY;
    DWORD n=extent(t->applied);
    t->edit=malloc(n);
    if(!t->edit)return ERROR_NOT_ENOUGH_MEMORY;
    memcpy(t->edit,t->applied,n);
    t->edit_attr=t->attr;t->pending=implicit?2:1;
    return 0;
}
unsigned ntvdm_vm_text_pending(const Text *t){return t->pending;}
BOOL ntvdm_vm_text_ready(const Text *t)
{
    return t->pending && (!t->video || t->frame.pending_validated);
}
DWORD ntvdm_vm_text_candidate(Text *t,ntvdm_vm_text_publication *v)
{
    if(!ntvdm_vm_text_ready(t))return ERROR_INVALID_STATE;
    *v=(ntvdm_vm_text_publication){t->edit,extent(t->edit)};
    if(t->video){
        v->video=&t->frame.pending_description;
        v->video_serial=t->frame.pending_serial;
        v->video_bytes=t->frame.pending;
    }
    return 0;
}
DWORD ntvdm_vm_text_pack(const ntvdm_vm_text_publication *v,void **data,uint32_t *bytes)
{
    if(!v || !v->text || !v->text_bytes || (v->video && !v->video_bytes))return ERROR_INVALID_DATA;
    uint64_t size=v->text_bytes;
    if(v->video)size+=sizeof(ntvdm_vm_video_application)+(uint64_t)v->video->bytes;
    if(size>UINT32_MAX)return ERROR_ARITHMETIC_OVERFLOW;
    BYTE *buffer=HeapAlloc(GetProcessHeap(),0,(SIZE_T)size);
    if(!buffer)return ERROR_NOT_ENOUGH_MEMORY;
    *data=buffer;*bytes=(uint32_t)size;
    memcpy(buffer,v->text,v->text_bytes);
    if(v->video){
        ntvdm_vm_video_application trailer={NTVDM_VM_VIDEO_SIGNATURE,NTVDM_VM_VIDEO_VERSION,*v->video};
        buffer+=v->text_bytes;memcpy(buffer,&trailer,sizeof(trailer));
        memcpy(buffer+sizeof(trailer),v->video_bytes,v->video->bytes);
    }
    return 0;
}
DWORD ntvdm_vm_text_finish(Text *t,DWORD error)
{
    if(!t->pending || (!error && !ntvdm_vm_text_ready(t)))return ERROR_INVALID_STATE;
    if(!error){
        if(t->video){
            frontend_video *v=&t->frame;
            t->last=v->pending_serial;
            if(v->pending_description.kind!=CONSOLE_VIDEO_DIB){
                memcpy(&v->configuration.style,v->pending,sizeof(console_text_style));
                memcpy(v->configuration.palette,v->pending_description.palette,sizeof(v->configuration.palette));
                t->revision=max(t->revision+1,t->last);
            }
        }
        free(t->applied);t->applied=t->edit;t->edit=NULL;t->attr=t->edit_attr;
    }
    discard(t);
    return error;
}
static DWORD resize(Text *t,unsigned w,unsigned h)
{
    Header *old=t->edit?t->edit:t->applied;
    if(!valid(w,h))return ERROR_INVALID_PARAMETER;
    if(old->columns==w && old->rows==h)return 0;
    if(!t->pending)return ERROR_INVALID_STATE;
    Header *next=malloc(sizeof(*old)+2*w*h);
    if(!next)return ERROR_NOT_ENOUGH_MEMORY;
    *next=*old;next->columns=w;next->rows=h;
    next->x=min(old->x,w-1);next->y=min(old->y,h-1);
    BYTE *cells=(BYTE *)(next+1);
    for(unsigned i=0;i<w*h;i++){cells[2*i]=' ';cells[2*i+1]=(BYTE)t->edit_attr;}
    for(unsigned y=0;y<min(h,old->rows);y++)
        memcpy(cells+2*w*y,(BYTE *)(old+1)+2*old->columns*y,2*min(w,old->columns));
    free(old);t->edit=next;
    return 0;
}
static DWORD rect(Header *h,const console_io_request *q,console_io_reply *r)
{
    const console_io_state *s=&q->state;
    BOOL write=q->operation>=CONSOLE_IO_WRITE_CELLS_A;
    BOOL wide=q->operation==CONSOLE_IO_READ_CELLS_W || q->operation==CONSOLE_IO_WRITE_CELLS_W;
    int w=s->width,rows=s->height;
    if(!valid(w,rows) || s->left<0 || s->top<0 || (unsigned)s->left>h->columns-w ||
        (unsigned)s->top>h->rows-rows || w>(int)h->columns || rows>(int)h->rows ||
        w*rows>CONSOLE_IO_TILE_BYTES/sizeof(console_io_cell) ||
        s->right!=s->left+w-1 || s->bottom!=s->top+rows-1)return ERROR_INVALID_PARAMETER;
    DWORD size=w*rows*sizeof(console_io_cell);
    if(write && (!q->data || q->bytes!=size))return ERROR_INVALID_PARAMETER;
    console_io_cell *cells=(console_io_cell *)(write?q->data:r->data);
    if(!cells)return ERROR_INVALID_PARAMETER;
    BYTE scratch[CONSOLE_IO_TILE_BYTES/2];
    for(int y=0;y<rows;y++){
        BYTE *row=(BYTE *)(h+1)+2*h->columns*(s->top+y);
        if(write){
            for(int x=0;x<w;){
                console_io_cell c=cells[y*w+x];
                BYTE b[2]={(BYTE)c.character};BOOL loss=FALSE;
                int n=wide?WideCharToMultiByte(h->codepage,WC_NO_BEST_FIT_CHARS,&c.character,1,(char *)b,2,NULL,&loss):1;
                if(!n || loss || x+n>w || (wide && n==1 && (c.attribute&0x300)))return ERROR_NO_UNICODE_TRANSLATION;
                if(n==2 && ((c.attribute&0x300)!=COMMON_LVB_LEADING_BYTE ||
                    (cells[y*w+x+1].attribute&0x300)!=COMMON_LVB_TRAILING_BYTE ||
                    cells[y*w+x+1].character!=c.character))return ERROR_NO_UNICODE_TRANSLATION;
                for(int i=0;i<n;i++,x++){
                    scratch[2*(y*w+x)]=b[i];
                    scratch[2*(y*w+x)+1]=(BYTE)cells[y*w+x].attribute;
                }
            }
        }else for(int x=0;x<=s->right;){
            BYTE b[2]={row[2*x]};
            int n=wide && IsDBCSLeadByteEx(h->codepage,b[0])?2:1;
            if(x+n>(int)h->columns)return ERROR_NO_UNICODE_TRANSLATION;
            if(n==2)b[1]=row[2*x+2];
            WCHAR ch=b[0];
            if(wide && MultiByteToWideChar(h->codepage,MB_ERR_INVALID_CHARS,(char *)b,n,&ch,1)!=1)
                return ERROR_NO_UNICODE_TRANSLATION;
            for(int i=0;i<n;i++,x++)if(x>=s->left && x<=s->right)
                cells[y*w+x-s->left]=(console_io_cell){ch,row[2*x+1]|(n==2?(i?512:256):0)};
        }
    }
    if(write)for(int y=0;y<rows;y++)
        memcpy((BYTE *)(h+1)+2*((s->top+y)*h->columns+s->left),scratch+2*y*w,2*w);
    r->state=*s;r->bytes=write?0:size;
    return 0;
}
DWORD ntvdm_vm_text_dispatch(Text *t,const console_io_request *q,console_io_reply *r)
{
    if(!t || !q || !r)return ERROR_INVALID_PARAMETER;
    Header *h=t->edit?t->edit:t->applied;
    const console_io_state *s=&q->state;
    frontend_video *v=&t->frame;
    unsigned w=h->columns,n=h->rows;
    r->bytes=0;r->state=(console_io_state){0};
    switch(q->operation){
    case CONSOLE_IO_SCREEN_INFO:
        r->state=(console_io_state){.width=w,.height=n,.x=h->x,.y=h->y,.right=w-1,.bottom=n-1,
          .max_width=w,.max_height=n,.attribute=t->edit?t->edit_attr:t->attr};
        return 0;
    case CONSOLE_IO_CODE_PAGE:r->state.count=h->codepage;return 0;
    case CONSOLE_IO_BARRIER:return t->pending?ERROR_BUSY:0;
    case CONSOLE_IO_PRESENT_BARRIER:
        if(t->pending)return ERROR_BUSY;
        return s->mode && s->mode==t->last?0:ERROR_NOT_FOUND;
    case CONSOLE_IO_WINDOW_QUERY:
        if(s->mode!=CONSOLE_WINDOW_PRESENTATION_ONLY && s->mode!=CONSOLE_WINDOW_TEXT_FRAME_REQUIRED)
            return ERROR_NOT_SUPPORTED;
        r->state.left=1;return 0;
    case CONSOLE_IO_PUBLICATION_BEGIN:return ntvdm_vm_text_begin(t,FALSE);
    case CONSOLE_IO_PUBLICATION_ABORT:discard(t);return 0;
    case CONSOLE_IO_SNAPSHOT_BEGIN:
        if(t->pending || t->snapshot)return ERROR_BUSY;
        t->snapshot=TRUE;r->state.mode=1;return 0;
    case CONSOLE_IO_SNAPSHOT_END:t->snapshot=FALSE;return 0;
    case CONSOLE_IO_BUFFER_SIZE:
        if(s->width<=0 || s->height<=0)return ERROR_INVALID_PARAMETER;
        return (unsigned)s->width==w && (unsigned)s->height==n?0:ERROR_NOT_SUPPORTED;
    case CONSOLE_IO_PREPARE_TEXT_REGION:return resize(t,s->width,s->height);
    case CONSOLE_IO_READ_CELLS_A:case CONSOLE_IO_READ_CELLS_W:return rect(h,q,r);
    case CONSOLE_IO_READ_TEXT_CONFIGURATION:
        if(!t->revision)return ERROR_NOT_FOUND;
        if(s->count>=sizeof(v->configuration) || (s->count && !s->mode) || !r->data)return ERROR_INVALID_PARAMETER;
        if(s->mode && s->mode!=t->revision)return ERROR_RETRY;
        r->state.mode=t->revision;r->state.count=sizeof(v->configuration);
        r->bytes=min(sizeof(v->configuration)-s->count,CONSOLE_IO_TILE_BYTES);
        memcpy(r->data,(BYTE *)&v->configuration+s->count,r->bytes);return 0;
    }
    if(!t->pending)return ERROR_INVALID_STATE;
    switch(q->operation){
    case CONSOLE_IO_VIDEO_BEGIN:
        if(!q->data || q->bytes!=sizeof(console_video_description))return ERROR_INVALID_PARAMETER;
        t->video=TRUE;
        return frontend_video_begin(v,s->mode,(const console_video_description *)q->data);
    case CONSOLE_IO_VIDEO_DATA:{
        DWORD err=frontend_video_stage_data(v,s->mode,s->count,q->data,q->bytes);
        if(err || !v->pending_validated || v->pending_description.kind!=CONSOLE_VIDEO_TEXT_FRAME)return err;
        const console_video_description *d=&v->pending_description;
        err=resize(t,d->width,d->height);
        if(err){frontend_video_abort_pending(v);return err;}
        const console_text_style *style=(const console_text_style *)v->pending;
        if((unsigned)style->cursor_column<d->width && (unsigned)style->cursor_row<d->height){
            t->edit->x=style->cursor_column;t->edit->y=style->cursor_row;
        }
        t->edit->font_height=style->font_height;
        BYTE *cells=(BYTE *)(t->edit+1);
        unsigned step=d->stride/d->width;
        for(unsigned i=0;i<d->width*d->height;i++)
            memcpy(cells+i*2,v->pending+sizeof(console_text_style)+i*step,2);
        return 0;
    }
    case CONSOLE_IO_WRITE_CELLS_A:case CONSOLE_IO_WRITE_CELLS_W:return rect(h,q,r);
    case CONSOLE_IO_FILL_CHARACTER:case CONSOLE_IO_FILL_ATTRIBUTE:{
        if((unsigned)s->x>=w || (unsigned)s->y>=n)return ERROR_INVALID_PARAMETER;
        unsigned index=w*s->y+s->x,attr=q->operation==CONSOLE_IO_FILL_ATTRIBUTE;
        DWORD value=attr?s->attribute:s->character;
        if(value>255)return ERROR_NOT_SUPPORTED;
        r->state.count=min(s->count,w*n-index);
        for(unsigned i=0;i<r->state.count;i++)((BYTE *)(h+1))[(index+i)*2+attr]=(BYTE)value;
        return 0;
    }
    case CONSOLE_IO_CURSOR_POSITION:
        if((unsigned)s->x>=w || (unsigned)s->y>=n)return ERROR_INVALID_PARAMETER;
        h->x=s->x;h->y=s->y;return 0;
    case CONSOLE_IO_CURSOR_INFO:
        if(!s->cursor_size || s->cursor_size>100)return ERROR_INVALID_PARAMETER;
        h->shape=((h->font_height-MulDiv(h->font_height,s->cursor_size,100))<<8) |
            (h->font_height-1) | (s->cursor_visible?0:0x2000);
        return 0;
    case CONSOLE_IO_ATTRIBUTE:
        if(s->attribute>255)return ERROR_NOT_SUPPORTED;
        t->edit_attr=s->attribute;return 0;
    case CONSOLE_IO_WINDOW_RECT:
        if(s->mode>1)return ERROR_INVALID_PARAMETER;
        return !s->left && !s->top && (unsigned)s->right==(s->mode?w-1:0) && (unsigned)s->bottom==(s->mode?n-1:0)?0:ERROR_NOT_SUPPORTED;
    default:return ERROR_NOT_SUPPORTED;
    }
}
