#include "page.inc"
#include "compat/include/console_geometry.h"
C_ASSERT(sizeof(CHAR_INFO)==sizeof(kvm_text_cell) && sizeof(CHAR_INFO)==sizeof(console_io_cell));

static void grid_dispose(frontend_session *s){free(s->grid.cells);free(s->grid.candidate);s->grid=(frontend_grid){0};}
static DWORD grid_init(frontend_session *s,HANDLE root)
{
    frontend_grid *g=&s->grid;
    CONSOLE_SCREEN_BUFFER_INFOEX b={sizeof b};
    CONSOLE_CURSOR_INFO c;
    if(!GetConsoleMode(s->input_handle,&g->input_mode) || !GetConsoleScreenBufferInfoEx(root,&b) || !GetConsoleCursorInfo(root,&c))return GetLastError();
    g->view=b.srWindow;
    g->state=(console_io_state){.width=b.dwSize.X,.height=b.dwSize.Y,.x=b.dwCursorPosition.X,.y=b.dwCursorPosition.Y,
        .attribute=b.wAttributes,.cursor_size=c.dwSize,.cursor_visible=!!c.bVisible};
    for(int i=0;i<16;i++){
        COLORREF color=b.ColorTable[i];
        s->video.configuration.palette[i]=RGB(GetBValue(color),GetGValue(color),GetRValue(color));
    }
    return 0;
}
static DWORD grid_materialize(frontend_session *s)
{
    frontend_grid *g=&s->grid;
    if(!g->deferred)return 0;
    const console_video_description *d=&s->video.description;
    const BYTE *p=s->video.pixels;
    CHAR_INFO *cells=malloc(d->width*d->height*sizeof *cells);
    if(!cells)return ERROR_OUTOFMEMORY;
    console_io_state b=g->state;
    if(d->kind==CONSOLE_VIDEO_NATIVE){
        b=((const console_native_frame *)p)->state;
        b.x-=b.left;b.y-=b.top;
        memcpy(cells,p+sizeof(console_native_frame),d->height*d->stride);
    }else{
        const console_text_style *style=(const void *)p;
        unsigned step=d->stride/d->width;
        p+=sizeof *style;
        for(unsigned i=0;i<d->width*d->height;i++,p+=step){
            cells[i].Char.UnicodeChar=g->map.primary[*p];
            cells[i].Attributes=p[1]|(step==3 && p[2]?COMMON_LVB_UNDERSCORE:0);
        }
        b.x=style->cursor_column;b.y=style->cursor_row;b.cursor_visible=style->cursor_visible;
        b.cursor_size=max(1,min(100,style->cursor_height*100/(int)style->font_height));
    }
    if((unsigned)b.x>=d->width || (unsigned)b.y>=d->height)b.x=b.y=b.cursor_visible=0;
    b.width=d->width;b.height=d->height;
    free(g->cells);g->cells=cells;g->state=b;g->deferred=FALSE;
    g->view=grid_rect((COORD){b.width,b.height});
    return 0;
}
static DWORD grid_restore(frontend_session *s,HANDLE root)
{
    frontend_grid *g=&s->grid;
    DWORD error=grid_materialize(s);
    if(error || !g->cells)return error;
    CONSOLE_SCREEN_BUFFER_INFO dst;
    if(!GetConsoleScreenBufferInfo(root,&dst))return GetLastError();
    SMALL_RECT to=dst.srWindow,from=g->view;
    COORD n=grid_extent(from),pos={g->state.x,g->state.y};
    to.Right=min(dst.dwSize.X-1,max(to.Right,to.Left+n.X-1));
    to.Bottom=min(dst.dwSize.Y-1,max(to.Bottom,to.Top+n.Y-1));
    if(pos.X<=from.Right)from.Left=max(from.Left,pos.X-(to.Right-to.Left));
    if(pos.Y<=from.Bottom)from.Top=max(from.Top,pos.Y-(to.Bottom-to.Top));
    n=grid_extent(to);
    CHAR_INFO *cells=malloc((size_t)n.X*n.Y*sizeof *cells);
    if(!cells)return ERROR_OUTOFMEMORY;
    snapshot_copy(NULL,g->cells,g->state.width,from,cells,n,(WORD)g->state.attribute,FALSE);
    error=grid_cells(root,to,cells,n,TRUE);
    free(cells);
    if(error || pos.X<from.Left || pos.Y<from.Top || pos.X>from.Right || pos.Y>from.Bottom)return error;
    pos.X+=to.Left-from.Left;pos.Y+=to.Top-from.Top;
    if(pos.X==dst.dwCursorPosition.X && pos.Y==dst.dwCursorPosition.Y)return 0;
    return SetConsoleCursorPosition(root,pos)?0:GetLastError();
}
static BOOL valid_view(const console_io_state *a)
{
    return a->left>=0 && a->top>=0 && a->right>=a->left && a->right<a->width && a->width<=SHRT_MAX &&
        a->bottom>=a->top && a->bottom<a->height && a->height<=SHRT_MAX &&
        a->right-a->left<160 && a->bottom-a->top<96 && a->attribute<=USHRT_MAX &&
        a->cursor_size && a->cursor_size<=100 && a->cursor_visible<=1 &&
        (unsigned)a->x<(unsigned)a->width && (unsigned)a->y<(unsigned)a->height &&
        ((a->pointer_x==-1 && a->pointer_y==-1) || (a->pointer_x>=0 && a->pointer_y>=0 &&
          a->pointer_x<=a->right-a->left && a->pointer_y<=a->bottom-a->top));
}
static DWORD stage_rows(frontend_session *s,const console_video_description *d,BYTE *data)
{
    console_native_frame *f=(void *)data;
    console_io_state *a=&f->state;
    frontend_video *v=&s->video;
    BOOL same=v->pixels && v->description.kind==d->kind && v->description.width==d->width && v->description.height==d->height;
    if(!valid_view(a) || a->right-a->left+1!=(int)d->width || a->bottom-a->top+1!=(int)d->height)return ERROR_INVALID_DATA;
    /* Expand backwards into the unpublished slot. Skipped rows come from the last commit. */
    unsigned bytes=d->bytes-sizeof *f;
    BYTE *rows=(BYTE *)(f+1);
    for(int y=95;y>=0;--y){
        BOOL changed=!!(f->rows[y/32]&(1u<<(y%32)));
        if(y>=(int)d->height){if(changed)return ERROR_INVALID_DATA;continue;}
        if(changed){
            if(bytes<d->stride)return ERROR_INVALID_DATA;
            bytes-=d->stride;
            memmove(rows+y*d->stride,rows+bytes,d->stride);
        }else if(!same)return ERROR_INVALID_DATA;
        else memcpy(rows+y*d->stride,v->pixels+sizeof *f+y*d->stride,d->stride);
    }
    if(bytes)return ERROR_INVALID_DATA;
    s->grid.view=(SMALL_RECT){a->left,a->top,a->right,a->bottom};
    s->grid.deferred=TRUE;
    return 0;
}
static DWORD grid_stage(frontend_session *s,const console_video_description *d,BYTE *data)
{
    if(d->kind==CONSOLE_VIDEO_NATIVE)return stage_rows(s,d,data);
    if(d->kind!=CONSOLE_VIDEO_TEXT_FRAME)return d->kind==CONSOLE_VIDEO_DIB?grid_materialize(s):0;
    frontend_grid *g=&s->grid;
    const console_text_style *style=(const void *)data;
    frontend_video *v=&s->video;
    console_text_configuration *c=&v->configuration;
    BOOL update=!v->configuration_serial || c->style.font_height!=style->font_height ||
        c->style.attribute_font_select!=style->attribute_font_select ||
        memcmp(c->palette,d->palette,sizeof c->palette) || memcmp(c->style.fonts,style->fonts,sizeof c->style.fonts);
    if(update && v->configuration_serial==MAXDWORD)return ERROR_ARITHMETIC_OVERFLOW;
    UINT cp=GetConsoleOutputCP();
    if(!cp)return GetLastError();
    if(cp!=g->code_page){
        kvm_console_character_map map={0};
        for(int i=0;i<256;i++){
            char byte=(char)i;
            if(!MultiByteToWideChar(cp,0,&byte,1,&map.primary[i],1))return GetLastError();
        }
        memcpy(map.secondary,map.primary,sizeof map.primary);
        g->code_page=cp;g->map=map;
    }
    if(update){
        c->style.font_height=style->font_height;
        c->style.attribute_font_select=style->attribute_font_select;
        memcpy(c->style.fonts,style->fonts,sizeof style->fonts);
        memcpy(c->palette,d->palette,sizeof c->palette);
        ++v->configuration_serial;
    }
    g->view=grid_rect((COORD){(SHORT)d->width,(SHORT)d->height});
    g->deferred=TRUE;
    return 0;
}

static DWORD grid_op(frontend_session *s,const console_io_request *q,console_io_reply *r)
{
    frontend_grid *g=&s->grid;
    const console_io_state *a=&q->state;
    console_io_state *b=&g->state;
    DWORD op=q->operation,error;
    if(op==CONSOLE_IO_BARRIER){
        if(!a->width)return 0;
        if((error=grid_materialize(s)))return error;
        if((unsigned)a->x<(unsigned)b->width && (unsigned)a->y<(unsigned)b->height){b->x=a->x;b->y=a->y;}
        if(a->cursor_size && a->cursor_size<=100){b->cursor_size=a->cursor_size;b->cursor_visible=a->cursor_visible;}
        return 0;
    }
    if(op==CONSOLE_IO_SNAPSHOT_BEGIN || op==CONSOLE_IO_SNAPSHOT_END){
        if(op==CONSOLE_IO_SNAPSHOT_BEGIN){
            if((error=grid_materialize(s)))return error;
            g->dos=a->width==80;
            if(g->dos){
                COORD n={80,ntvdm_console_return_height(grid_extent(g->view).Y)};
                if((error=snapshot_fit(s->original,&g->cells,b,g->view,n)))return error;
                g->view=grid_rect(n);
            }
        }
        console_io_state *out=&r->state;
        *out=*b;out->mode=0;out->max_width=160;out->max_height=96;
        out->left=g->view.Left;out->top=g->view.Top;out->right=g->view.Right;out->bottom=g->view.Bottom;
        if(g->dos){
            DWORD output;
            CONSOLE_FONT_INFO f;
            if(!GetConsoleMode(s->original,&output))return GetLastError();
            out->input=g->input_mode;out->character=output;out->count=GetConsoleCP();out->mode=GetConsoleOutputCP();
            out->pointer_x=!!s->window;
            out->pointer_y=GetCurrentConsoleFont(s->original,TRUE,&f)?GetConsoleFontSize(s->original,f.nFont).Y:16;
        }
        return 0;
    }
    if(op!=CONSOLE_IO_READ_CELLS_W && op!=CONSOLE_IO_READ_CELLS_A)return ERROR_INVALID_FUNCTION;
    SMALL_RECT from={a->left,a->top,a->right,a->bottom};
    COORD n=grid_extent(from);
    if(!s->snapshot || n.X!=a->width || n.Y!=a->height || from.Left<0 || from.Top<0 ||
       from.Right>=b->width || from.Bottom>=b->height || !r->data)return ERROR_INVALID_DATA;
    CHAR_INFO *dest=(void *)r->data;
    error=snapshot_copy(s->original,g->cells,b->width,from,dest,n,0,FALSE);
    if(error)return error;
    if(op==CONSOLE_IO_READ_CELLS_A){
        UINT cp=GetConsoleOutputCP();
        for(int i=0;i<n.X*n.Y;i++){
            char bytes[4];
            int len=WideCharToMultiByte(cp,0,&dest[i].Char.UnicodeChar,1,bytes,sizeof bytes,NULL,NULL);
            dest[i].Char.UnicodeChar=len==1?(BYTE)bytes[0]:'?';
        }
    }
    r->state=*a;r->bytes=n.X*n.Y*sizeof *dest;return 0;
}
static lib_status grid_native(frontend_session *s,kvm_text_frame *t,COORD n,BOOL alternate)
{
    frontend_grid *g=&s->grid;
    const console_native_frame *f=(const void *)s->video.pixels;
    const console_io_state *b=f?&f->state:&g->state;
    int pointer=f && b->pointer_x>=0?1+b->pointer_x+b->pointer_y*n.X:0;
    if(f)memcpy(t->cells,f+1,n.X*n.Y*sizeof *t->cells);
    else if(snapshot_copy(s->original,g->cells,b->width,g->view,(CHAR_INFO *)t->cells,n,0,FALSE))return LIB_STATUS_IO_ERROR;
    t->cursor_mode=b->cursor_visible?KVM_CURSOR_HOST:KVM_CURSOR_DISABLED;
    t->cursor_column=b->x-g->view.Left;t->cursor_row=b->y-g->view.Top;
    DWORD height=(b->cursor_size*t->font_height+99)/100;
    t->cursor[0]=(kvm_text_cursor_span){t->font_height-height,height};
    t->cursor[1]=(kvm_text_cursor_span){0};
    for(int end=n.X;end<=n.X*n.Y;end+=n.X)for(int i=end-n.X;i<end;i++){
        CHAR_INFO pair[2]={{0}};
        memcpy(pair,t->cells+i,(i+1<end?2:1)*sizeof *pair);
        WORD flags=pair[0].Attributes;
        unsigned ch=pair[0].Char.UnicodeChar,tail=pair[1].Char.UnicodeChar;
        unsigned color=flags&255;
        if(flags&COMMON_LVB_REVERSE_VIDEO)color=((color&15)<<4)|(color>>4);
        if(flags&COMMON_LVB_UNDERSCORE)color|=256;
        BOOL scalar=IS_HIGH_SURROGATE(ch) && IS_LOW_SURROGATE(tail);
        BOOL wide=scalar || ((flags&COMMON_LVB_LEADING_BYTE) && (pair[1].Attributes&COMMON_LVB_TRAILING_BYTE) &&
                            ch-0xd800u>=0x800u);
        if(pointer==i+1 || (wide && pointer==i+2))color^=0x77;
        if(wide){
            if(scalar)ch=0x10000+((ch-0xd800)<<10)+(tail-0xdc00);
            t->cells[i]=kvm_text_character(ch,color,KVM_TEXT_WIDE);
            t->cells[++i]=kvm_text_character(0,0,KVM_TEXT_TAIL);
            continue;
        }
        if((flags&(COMMON_LVB_LEADING_BYTE|COMMON_LVB_TRAILING_BYTE)) || ch-0xd800u<0x800u)ch=0xfffd;
        if(t->font && ch!=0xfffd){
            const WCHAR *map=g->map.primary;
            const WCHAR *found=ch<256 && map[ch]==ch?map+ch:wmemchr(map,(WCHAR)ch,256);
            if(found)ch=KVM_TEXT_GLYPH_BASE+(unsigned)(found-map)+(alternate && (flags&8)?256:0);
        }
        t->cells[i]=kvm_text_character(ch,color,KVM_TEXT_NARROW);
    }
    return LIB_STATUS_OK;
}
static kvm_text_cursor_span grid_span(int start,int height)
{
    return (kvm_text_cursor_span){max(start,0),max(0,height+min(start,0))};
}
static lib_status grid_capture(void *context,kvm_window_frame_storage *slot,lib_bool *produced)
{
    frontend_session *s=context;
    frontend_grid *g=&s->grid;
    const console_video_description *d=&s->video.description;
    const BYTE *p=s->video.pixels;
    *produced=LIB_FALSE;
    if(p && d->kind==CONSOLE_VIDEO_DIB){
        lib_status status=kvm_window_frame_prepare_graphics(slot,d->width,d->height,d->width);
        if(status)return status;
        lib_u32 *out=slot->data.graphics->pixels;
        for(unsigned y=0;y<d->height;y++,p+=d->stride)
            for(unsigned x=0;x<d->width;x++)*out++=d->palette[d->depth==8?p[x]:(p[x/8]>>(7-x%8))&1];
    }else{
        COORD n=grid_extent(g->view);
        const console_text_style *font=&s->video.configuration.style;
        lib_status status=kvm_window_frame_prepare_text(slot,n.X,n.Y,n.X,s->video.configuration_serial && g->code_page);
        if(status)return status;
        kvm_text_frame *t=slot->data.text;
        memcpy(t->text_palette,p && d->kind==CONSOLE_VIDEO_NATIVE?d->palette:s->video.configuration.palette,sizeof t->text_palette);
        t->font_height=s->video.configuration_serial?font->font_height:KVM_TEXT_FONT_DEFAULT_HEIGHT;
        t->underline_row=t->font_height-1;
        t->cursor_phase=LIB_TRUE;
        if(t->font){
            t->font->characters=g->map;
            memcpy(t->font->primary,font->fonts[0],sizeof t->font->primary);
            memcpy(t->font->secondary,font->fonts[1],sizeof t->font->secondary);
        }
        if(p && d->kind==CONSOLE_VIDEO_TEXT_FRAME){
            const console_text_style *style=(const void *)p;
            t->cursor_column=style->cursor_column;t->cursor_row=style->cursor_row;
            t->cursor_mode=style->cursor_visible?KVM_CURSOR_HOST:KVM_CURSOR_DISABLED;
            t->cursor[0]=grid_span(style->cursor_start,style->cursor_height);
            t->cursor[1]=grid_span(style->cursor_start1,style->cursor_height1);
            unsigned step=d->stride/d->width;
            p+=sizeof *style;
            for(int i=0;i<n.X*n.Y;i++,p+=step){
                unsigned glyph=*p+(font->attribute_font_select && (p[1]&8)?256:0);
                t->cells[i]=kvm_text_glyph(glyph,p[1]|(step==3 && p[2]?256:0));
            }
        }else if((status=grid_native(s,t,n,font->attribute_font_select))!=LIB_STATUS_OK)return status;
    }
    *produced=LIB_TRUE;
    return LIB_STATUS_OK;
}
