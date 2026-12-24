#include <stdlib.h>
#include <wchar.h>

C_ASSERT(sizeof(CHAR_INFO)==sizeof(kvm_text_cell) && sizeof(CHAR_INFO)==sizeof(console_io_cell));
static COORD grid_extent(SMALL_RECT r){return (COORD){r.Right-r.Left+1,r.Bottom-r.Top+1};}
static SMALL_RECT grid_rect(COORD n){return (SMALL_RECT){0,0,n.X-1,n.Y-1};}
static void close_page(HANDLE *h){if(*h)CloseHandle(*h);*h=NULL;}
static void grid_dispose(frontend_session *s)
{
    close_page(&s->grid.spare);
    close_page(&s->grid.candidate);
    if(s->grid.page!=s->original)close_page(&s->grid.page);
}
static void grid_swap(frontend_session *s)
{
    frontend_grid *g=&s->grid;
    if(!g->candidate)return;
    close_page(&g->spare);
    if(g->page!=s->original)g->spare=g->page;
    g->page=g->candidate;
    g->candidate=NULL;
    g->view=g->pending;
}

/* Win32 reports a clipped transfer as success. Private copies must be exact. */
static DWORD grid_cells(HANDLE h,SMALL_RECT box,CHAR_INFO *cells,COORD stride,BOOL write)
{
    SMALL_RECT actual=box;
    if(!(write?WriteConsoleOutputW(h,cells,stride,(COORD){0},&actual):
               ReadConsoleOutputW(h,cells,stride,(COORD){0},&actual)))return GetLastError();
    if(!memcmp(&box,&actual,sizeof box))return 0;
    return write?ERROR_WRITE_FAULT:ERROR_READ_FAULT;
}
static DWORD grid_copy(HANDLE src,SMALL_RECT from,HANDLE dst,SMALL_RECT to,WORD attr)
{
    CHAR_INFO local[CONSOLE_IO_TILE_BYTES/sizeof(CHAR_INFO)];
    COORD n=grid_extent(to);
    int rows=max(1,(int)ARRAYSIZE(local)/n.X);
    CHAR_INFO *cells=rows==1 && n.X>(int)ARRAYSIZE(local)?malloc(n.X*sizeof *cells):local;
    if(!cells)return ERROR_OUTOFMEMORY;
    DWORD error=0;
    from.Right=min(from.Right,from.Left+n.X-1);
    for(int y=0;y<n.Y && !error;y+=rows){
        COORD size={n.X,min(rows,n.Y-y)};
        SMALL_RECT read={from.Left,from.Top+y,from.Right,min(from.Bottom,from.Top+y+size.Y-1)};
        SMALL_RECT write={to.Left,to.Top+y,to.Right,to.Top+y+size.Y-1};
        if(read.Right-read.Left+1<n.X || from.Top+y+size.Y>from.Bottom+1)
            for(int i=0;i<size.X*size.Y;i++)cells[i]=(CHAR_INFO){.Char.UnicodeChar=L' ',.Attributes=attr};
        if(from.Top+y<=from.Bottom)error=grid_cells(src,read,cells,size,FALSE);
        if(!error)error=grid_cells(dst,write,cells,size,TRUE);
    }
    if(cells!=local)free(cells);
    return error;
}

/* A zero extent clones the requested region, an explicit extent starts empty. */
static DWORD grid_page(HANDLE src,const SMALL_RECT *region,COORD extent,HANDLE *out)
{
    CONSOLE_SCREEN_BUFFER_INFO b,fresh;
    CONSOLE_CURSOR_INFO cursor;
    DWORD mode;
    if(!GetConsoleMode(src,&mode) || !GetConsoleCursorInfo(src,&cursor) ||
       !GetConsoleScreenBufferInfo(src,&b))return GetLastError();
    SMALL_RECT from=region?*region:grid_rect(b.dwSize);
    COORD n=extent.X?extent:grid_extent(from);
    COORD pos={b.dwCursorPosition.X-from.Left,b.dwCursorPosition.Y-from.Top};
    if((USHORT)pos.X>=n.X || (USHORT)pos.Y>=n.Y)pos=(COORD){0};
    HANDLE h=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
    if(h==INVALID_HANDLE_VALUE)return GetLastError();
    DWORD error=0;
    if(!GetConsoleScreenBufferInfo(h,&fresh))error=GetLastError();
    else{
        SMALL_RECT fit={0,0,min(fresh.srWindow.Right,n.X-1),min(fresh.srWindow.Bottom,n.Y-1)};
        if((memcmp(&fit,&fresh.srWindow,sizeof fit) && !SetConsoleWindowInfo(h,TRUE,&fit)) ||
           !SetConsoleScreenBufferSize(h,n) || !SetConsoleMode(h,mode) ||
           !SetConsoleCursorInfo(h,&cursor) || !SetConsoleCursorPosition(h,pos) ||
           !SetConsoleTextAttribute(h,b.wAttributes))error=GetLastError();
        else if(!extent.X)error=grid_copy(src,from,h,grid_rect(n),b.wAttributes);
    }
    if(error)CloseHandle(h);
    else *out=h;
    return error;
}
static DWORD grid_init(frontend_session *s,HANDLE root)
{
    frontend_grid *g=&s->grid;
    CONSOLE_SCREEN_BUFFER_INFOEX info={sizeof info};
    if(!GetConsoleMode(s->input_handle,&g->input_mode) || !GetConsoleScreenBufferInfoEx(root,&info))return GetLastError();
    g->view=info.srWindow;
    for(int i=0;i<16;i++){
        COLORREF color=info.ColorTable[i];
        g->config.palette[i]=RGB(GetBValue(color),GetGValue(color),GetRValue(color));
    }
    /* Borrow read-only until PREPARE or the first native transaction.
       A DOS viewport import need not clone the entire scrollback. */
    g->page=root;
    return 0;
}
static DWORD grid_restore(frontend_session *s,HANDLE root)
{
    frontend_grid *g=&s->grid;
    if(g->page==root)return 0;
    CONSOLE_SCREEN_BUFFER_INFO src,dst;
    if(!GetConsoleScreenBufferInfo(root,&dst) || !GetConsoleScreenBufferInfo(g->page,&src))return GetLastError();
    SMALL_RECT to=dst.srWindow,from=g->view;
    COORD n=grid_extent(from),pos=src.dwCursorPosition;
    to.Right=min(dst.dwSize.X-1,max(to.Right,to.Left+n.X-1));
    to.Bottom=min(dst.dwSize.Y-1,max(to.Bottom,to.Top+n.Y-1));
    if(pos.X<=from.Right)from.Left=max(from.Left,pos.X-(to.Right-to.Left));
    if(pos.Y<=from.Bottom)from.Top=max(from.Top,pos.Y-(to.Bottom-to.Top));
    DWORD error=grid_copy(g->page,from,root,to,src.wAttributes);
    if(error || pos.X<from.Left || pos.Y<from.Top || pos.X>from.Right || pos.Y>from.Bottom)return error;
    pos.X+=to.Left-from.Left;
    pos.Y+=to.Top-from.Top;
    if(pos.X==dst.dwCursorPosition.X && pos.Y==dst.dwCursorPosition.Y)return 0;
    return SetConsoleCursorPosition(root,pos)?0:GetLastError();
}

/* The spare trails by one publication. Replay its missing rows before edits. */
static DWORD grid_begin(frontend_grid *g,COORD n,BOOL full)
{
    CONSOLE_SCREEN_BUFFER_INFO b,old;
    if(!GetConsoleScreenBufferInfo(g->page,&b))return GetLastError();
    BOOL same=b.dwSize.X==n.X && b.dwSize.Y==n.Y;
    SMALL_RECT dirty={0,g->first,n.X-1,g->last};
    g->pending=grid_rect(n);
    if(!same || (g->spare && (!GetConsoleScreenBufferInfo(g->spare,&old) ||
       old.dwSize.X!=n.X || old.dwSize.Y!=n.Y)))close_page(&g->spare);
    g->first=full?0:n.Y;
    g->last=full?n.Y-1:-1;
    if(!g->spare)return grid_page(g->page,NULL,same && !full?(COORD){0}:n,&g->candidate);
    g->candidate=g->spare;
    g->spare=NULL;
    DWORD error=0;
    if(full){
        if(!SetConsoleTextAttribute(g->candidate,b.wAttributes) ||
           !SetConsoleCursorPosition(g->candidate,b.dwCursorPosition))error=GetLastError();
    }else if(dirty.Top<=dirty.Bottom)error=grid_copy(g->page,dirty,g->candidate,dirty,0);
    if(error)close_page(&g->candidate);
    return error;
}
/* Only Console reads, edits and ownership boundaries need a Unicode page.
   Normal KVM captures use the committed glyphs directly. */
static DWORD grid_materialize(frontend_session *s)
{
    frontend_grid *g=&s->grid;
    if(!g->deferred)return 0;
    const console_video_description *d=&s->video.description;
    const console_text_style *style=(const void *)s->video.pixels;
    COORD n=grid_extent(g->view);
    DWORD error=grid_begin(g,n,TRUE);
    if(error)return error;
    CHAR_INFO cells[160*96];
    unsigned step=d->stride/d->width;
    const BYTE *p=s->video.pixels+sizeof *style;
    for(int i=0;i<n.X*n.Y;i++,p+=step){
        cells[i].Char.UnicodeChar=g->map.primary[*p];
        cells[i].Attributes=p[1]|(step==3 && p[2]?COMMON_LVB_UNDERSCORE:0);
    }
    error=grid_cells(g->candidate,g->pending,cells,n,TRUE);
    COORD pos={(SHORT)style->cursor_column,(SHORT)style->cursor_row};
    BOOL inside=(DWORD)style->cursor_column<d->width && (DWORD)style->cursor_row<d->height;
    CONSOLE_CURSOR_INFO cursor={max(1,min(100,style->cursor_height*100/(int)style->font_height)),
        style->cursor_visible && inside};
    if(!error && (!SetConsoleCursorInfo(g->candidate,&cursor) ||
       (inside && !SetConsoleCursorPosition(g->candidate,pos))))error=GetLastError();
    if(error){close_page(&g->candidate);return error;}
    grid_swap(s);
    g->deferred=FALSE;
    return 0;
}
static DWORD grid_stage(frontend_session *s,const console_video_description *d,const BYTE *data)
{
    if(d->kind==CONSOLE_VIDEO_DIB)return grid_materialize(s);
    frontend_grid *g=&s->grid;
    const console_text_style *style=(const void *)data;
    console_text_configuration next={.style={.font_height=style->font_height,.attribute_font_select=style->attribute_font_select}};
    memcpy(next.style.fonts,style->fonts,sizeof next.style.fonts);
    memcpy(next.palette,d->palette,sizeof next.palette);
    BOOL update=!g->revision || memcmp(&next,&g->config,sizeof next);
    if(update && g->revision==MAXDWORD)return ERROR_ARITHMETIC_OVERFLOW;
    if(d->kind==CONSOLE_VIDEO_TEXT_FRAME){
        UINT cp=GetConsoleOutputCP();
        if(!cp)return GetLastError();
        kvm_console_character_map map;
        if(cp!=g->code_page){
            for(int i=0;i<256;i++){
                char byte=(char)i;
                if(!MultiByteToWideChar(cp,0,&byte,1,&map.primary[i],1))return GetLastError();
            }
            memcpy(map.secondary,map.primary,sizeof map.primary);
            g->code_page=cp;g->map=map;
        }
        g->view=grid_rect((COORD){(SHORT)d->width,(SHORT)d->height});
        g->deferred=TRUE;
    }
    if(update){g->config=next;++g->revision;}
    return 0;
}

static DWORD grid_op(frontend_session *s,const console_io_request *q,console_io_reply *r,BOOL *changed)
{
    *changed=FALSE;
    frontend_grid *g=&s->grid;
    const console_io_state *a=&q->state;
    console_io_state *out=&r->state;
    if(g->deferred && q->operation!=CONSOLE_IO_CODE_PAGE && q->operation!=CONSOLE_IO_GET_MODE &&
       q->operation!=CONSOLE_IO_CURRENT_FONT && q->operation!=CONSOLE_IO_FONT_SIZE){
        DWORD error=grid_materialize(s);
        if(error)return error;
    }
    HANDLE h=g->candidate?g->candidate:g->page;
    COORD pos={a->x,a->y},n={a->width,a->height};
    SMALL_RECT box={a->left,a->top,a->right,a->bottom},v=g->view;
    CONSOLE_SCREEN_BUFFER_INFO b;
    CONSOLE_CURSOR_INFO cursor={a->cursor_size,a->cursor_visible};
    CONSOLE_FONT_INFO font;
    DWORD count=0;
    BOOL ok;
    SetLastError(0);
    switch(q->operation){
    case CONSOLE_IO_GET_MODE:
        if(!a->input && !GetConsoleMode(h,&count))return GetLastError();
        out->mode=a->input?g->input_mode:count;return 0;
    case CONSOLE_IO_CODE_PAGE:
        out->count=a->input?GetConsoleCP():GetConsoleOutputCP();return out->count?0:GetLastError();
    case CONSOLE_IO_CURRENT_FONT:
        if(!GetCurrentConsoleFont(h,a->mode,&font))return GetLastError();
        out->count=font.nFont;out->x=font.dwFontSize.X;out->y=font.dwFontSize.Y;return 0;
    case CONSOLE_IO_FONT_SIZE:
        n=GetConsoleFontSize(h,a->count);out->x=n.X;out->y=n.Y;return n.X || n.Y?0:GetLastError();
    case CONSOLE_IO_SNAPSHOT_BEGIN:case CONSOLE_IO_SNAPSHOT_END:case CONSOLE_IO_GET_CURSOR_INFO:
        if(!GetConsoleCursorInfo(h,&cursor))return GetLastError();
        out->cursor_size=cursor.dwSize;out->cursor_visible=!!cursor.bVisible;
        if(q->operation==CONSOLE_IO_GET_CURSOR_INFO)return 0;
        /* fall through */
    case CONSOLE_IO_SCREEN_INFO:
        if(!GetConsoleScreenBufferInfo(h,&b))return GetLastError();
        out->width=b.dwSize.X;out->height=b.dwSize.Y;out->attribute=b.wAttributes;
        out->x=b.dwCursorPosition.X;out->y=b.dwCursorPosition.Y;out->max_width=160;out->max_height=96;
        out->left=v.Left;out->top=v.Top;out->right=v.Right;out->bottom=v.Bottom;return 0;
    case CONSOLE_IO_SET_MODE:
        if(a->input){g->input_mode=a->mode;return 0;}
        break;
    }
    DWORD op=q->operation;
    if(h==s->original && op!=CONSOLE_IO_PREPARE_TEXT_REGION &&
       op!=CONSOLE_IO_READ_CELLS_A && op!=CONSOLE_IO_READ_CELLS_W){
        DWORD error=grid_page(h,NULL,(COORD){0},&g->page);
        if(error)return error;
        h=g->page;
    }
    switch(op){
    case CONSOLE_IO_SET_MODE:
        close_page(&g->spare);
        return SetConsoleMode(h,a->mode)?0:GetLastError();
    case CONSOLE_IO_WRITE:ok=WriteConsoleA(h,q->data,q->bytes,&count,NULL);break;
    case CONSOLE_IO_ATTRIBUTE:ok=SetConsoleTextAttribute(h,(WORD)a->attribute);break;
    case CONSOLE_IO_CURSOR_INFO:ok=SetConsoleCursorInfo(h,&cursor);break;
    case CONSOLE_IO_CURSOR_POSITION:ok=SetConsoleCursorPosition(h,pos);break;
    case CONSOLE_IO_FILL_ATTRIBUTE:ok=FillConsoleOutputAttribute(h,(WORD)a->attribute,a->count,pos,&count);break;
    case CONSOLE_IO_FILL_CHARACTER:ok=FillConsoleOutputCharacterA(h,(CHAR)a->character,a->count,pos,&count);break;
    case CONSOLE_IO_SCROLL:{
        SMALL_RECT clip={a->clip_left,a->clip_top,a->clip_right,a->clip_bottom};
        CHAR_INFO fill={.Char.AsciiChar=(CHAR)a->character,.Attributes=(WORD)a->attribute};
        ok=ScrollConsoleScreenBufferA(h,&box,a->has_clip?&clip:NULL,pos,&fill);break;
    }
    case CONSOLE_IO_READ_CELLS_W:case CONSOLE_IO_READ_CELLS_A:
    case CONSOLE_IO_WRITE_CELLS_W:case CONSOLE_IO_WRITE_CELLS_A:{
        CHAR_INFO *cells=(void *)(q->bytes?q->data:r->data);
        if(g->candidate){
            DWORD error=grid_cells(h,box,cells,n,TRUE);
            if(error)return error;
            g->first=min(g->first,box.Top);
            g->last=max(g->last,box.Bottom);ok=TRUE;
        }else if(q->bytes){
            ok=(q->operation==CONSOLE_IO_WRITE_CELLS_W?WriteConsoleOutputW:WriteConsoleOutputA)(h,cells,n,(COORD){0},&box);
        }else{
            DWORD bytes=n.X*n.Y*sizeof *cells;
            memset(cells,0,bytes);
            ok=(q->operation==CONSOLE_IO_READ_CELLS_W?ReadConsoleOutputW:ReadConsoleOutputA)(h,cells,n,(COORD){0},&box);
            if(ok)r->bytes=bytes;
        }
        out->left=box.Left;out->top=box.Top;out->right=box.Right;out->bottom=box.Bottom;
        if(!ok)return GetLastError();
        if(!q->bytes || g->candidate)return 0;
        break;
    }
    case CONSOLE_IO_PREPARE_TEXT_REGION:{
        DWORD error=grid_page(h,&v,(COORD){0},&g->candidate);
        if(error)return error;
        if(!opennt_console_resize_grid(g->candidate,n,TRUE)){
            error=GetLastError();close_page(&g->candidate);return error;
        }
        g->pending=grid_rect(n);grid_swap(s);ok=TRUE;break;
    }
    case CONSOLE_IO_WINDOW_RECT:{
        if(a->mode)v=(SMALL_RECT){0};
        int l=v.Left+a->left,t=v.Top+a->top,x=v.Right+a->right,y=v.Bottom+a->bottom;
        if(!GetConsoleScreenBufferInfo(h,&b))return GetLastError();
        if(l<0 || t<0 || x<l || y<t || x>=b.dwSize.X || y>=b.dwSize.Y || x-l>=160 || y-t>=96)return ERROR_INVALID_PARAMETER;
        g->view=(SMALL_RECT){l,t,x,y};ok=TRUE;break;
    }
    case CONSOLE_IO_BUFFER_SIZE:
        ok=opennt_console_resize_grid(h,n,FALSE);
        if(ok)g->view=(SMALL_RECT){min(v.Left,n.X-1),min(v.Top,n.Y-1),min(v.Right,n.X-1),min(v.Bottom,n.Y-1)};
        break;
    default:return ERROR_INVALID_FUNCTION;
    }
    if(!ok){DWORD error=GetLastError();return error?error:ERROR_GEN_FAILURE;}
    out->count=count;
    close_page(&g->spare);
    free(s->video.pixels);s->video.pixels=NULL;g->pointer=0;
    *changed=TRUE;
    return 0;
}

/* Decode native rows in the publisher's storage. Never pair across a row edge. */
static lib_status grid_native(frontend_grid *g,kvm_text_frame *t,COORD n)
{
    CONSOLE_SCREEN_BUFFER_INFO b;
    CONSOLE_CURSOR_INFO cursor;
    if(!GetConsoleScreenBufferInfo(g->page,&b) || !GetConsoleCursorInfo(g->page,&cursor) ||
       grid_cells(g->page,g->view,(CHAR_INFO *)t->cells,n,FALSE))return LIB_STATUS_IO_ERROR;
    t->cursor_mode=cursor.bVisible?KVM_CURSOR_HOST:KVM_CURSOR_DISABLED;
    t->cursor_column=b.dwCursorPosition.X-g->view.Left;
    t->cursor_row=b.dwCursorPosition.Y-g->view.Top;
    DWORD height=(cursor.dwSize*t->font_height+99)/100;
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
        if(g->pointer==i+1 || (wide && g->pointer==i+2))color^=0x77;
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
            if(found)ch=KVM_TEXT_GLYPH_BASE+(unsigned)(found-map)+(g->config.style.attribute_font_select && (flags&8)?256:0);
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
        const console_text_style *font=&g->config.style;
        lib_status status=kvm_window_frame_prepare_text(slot,n.X,n.Y,n.X,g->revision && g->code_page);
        if(status)return status;
        kvm_text_frame *t=slot->data.text;
        memcpy(t->text_palette,g->config.palette,sizeof t->text_palette);
        t->font_height=g->revision?font->font_height:KVM_TEXT_FONT_DEFAULT_HEIGHT;
        t->underline_row=t->font_height-1;
        t->cursor_phase=LIB_TRUE;
        if(t->font){
            t->font->characters=g->map;
            memcpy(t->font->primary,font->fonts[0],sizeof t->font->primary);
            memcpy(t->font->secondary,font->fonts[1],sizeof t->font->secondary);
        }
        if(p){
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
        }else if((status=grid_native(g,t,n))!=LIB_STATUS_OK)return status;
    }
    *produced=LIB_TRUE;
    return LIB_STATUS_OK;
}
