/* A private, never-activated screen buffer supplies Win32 grid semantics.
 * The reader owns the candidate. Only a complete publication replaces page. */
#include <stdlib.h>
C_ASSERT(sizeof(CHAR_INFO)==sizeof(console_io_cell) && sizeof(CHAR_INFO)==sizeof(kvm_text_cell));

static COORD grid_extent(SMALL_RECT r)
{ return (COORD){r.Right-r.Left+1,r.Bottom-r.Top+1}; }
static SMALL_RECT grid_rect(COORD n)
{ return (SMALL_RECT){0,0,n.X-1,n.Y-1}; }

static DWORD grid_copy(HANDLE dst,SMALL_RECT area,HANDLE src,SMALL_RECT view,WORD attr)
{
    COORD n=grid_extent(area),from=grid_extent(view);
    int rows=max(1,4096/n.X);
    CHAR_INFO *strip=malloc(rows*n.X*sizeof(*strip));
    if(!strip)return ERROR_OUTOFMEMORY;
    DWORD error=0;
    for(int y=0;y<n.Y && !error;y+=rows){
        COORD size={n.X,(SHORT)min(n.Y-y,rows)};
        if(n.X>from.X || y+size.Y>from.Y)
            for(int i=0;i<n.X*size.Y;i++)strip[i]=(CHAR_INFO){.Char.UnicodeChar=' ',.Attributes=attr};
        if(y<from.Y){
            SMALL_RECT read={view.Left,(SHORT)(view.Top+y),(SHORT)min(view.Right,view.Left+n.X-1),
                (SHORT)min(view.Bottom,view.Top+y+size.Y-1)},actual=read;
            if(!ReadConsoleOutputW(src,strip,size,(COORD){0},&actual)){error=GetLastError();break;}
            if(memcmp(&read,&actual,sizeof(read))){error=ERROR_READ_FAULT;break;}
        }
        SMALL_RECT write={area.Left,(SHORT)(area.Top+y),area.Right,(SHORT)(area.Top+y+size.Y-1)},actual=write;
        if(!WriteConsoleOutputW(dst,strip,size,(COORD){0},&actual))error=GetLastError();
        else if(memcmp(&write,&actual,sizeof(write)))error=ERROR_WRITE_FAULT;
    }
    free(strip);
    return error;
}

static DWORD grid_page(HANDLE source,const SMALL_RECT *region,COORD size,HANDLE *out)
{
    CONSOLE_SCREEN_BUFFER_INFO b,empty;
    CONSOLE_CURSOR_INFO cursor;
    DWORD mode;
    if(!GetConsoleScreenBufferInfo(source,&b) || !GetConsoleCursorInfo(source,&cursor) ||
       !GetConsoleMode(source,&mode))return GetLastError();
    SMALL_RECT view=region ? *region : grid_rect(b.dwSize);
    COORD pos={b.dwCursorPosition.X-view.Left,b.dwCursorPosition.Y-view.Top};
    BOOL copy=!size.X;
    if(copy)size=grid_extent(view);
    if(pos.X<0 || pos.Y<0 || pos.X>=size.X || pos.Y>=size.Y)pos=(COORD){0};
    HANDLE page=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
    if(page==INVALID_HANDLE_VALUE)return GetLastError();
    DWORD error=0;
    if(!GetConsoleScreenBufferInfo(page,&empty))error=GetLastError();
    else{
        SMALL_RECT fit={0,0,min(size.X-1,empty.srWindow.Right),min(size.Y-1,empty.srWindow.Bottom)};
        if((memcmp(&fit,&empty.srWindow,sizeof(fit)) && !SetConsoleWindowInfo(page,TRUE,&fit)) ||
           !SetConsoleScreenBufferSize(page,size) || !SetConsoleMode(page,mode) ||
           !SetConsoleTextAttribute(page,b.wAttributes) || !SetConsoleCursorInfo(page,&cursor) ||
           !SetConsoleCursorPosition(page,pos))error=GetLastError();
        else if(copy)error=grid_copy(page,grid_rect(size),source,view,b.wAttributes);
    }
    if(error)CloseHandle(page);
    else *out=page;
    return error;
}

static void close_page(HANDLE *page)
{
    if(*page)CloseHandle(*page);
    *page=NULL;
}
static void grid_dispose(frontend_session *s)
{
    close_page(&s->grid.candidate);
    close_page(&s->grid.spare);
    close_page(&s->grid.page);
}
static void grid_swap(frontend_session *s)
{
    frontend_grid *g=&s->grid;
    if(!g->candidate)return;
    close_page(&g->spare);
    g->spare=g->page;
    g->page=g->candidate;g->candidate=NULL;g->view=g->pending;
}
static DWORD grid_init(frontend_session *s,HANDLE original)
{
    frontend_grid *g=&s->grid;
    CONSOLE_SCREEN_BUFFER_INFOEX b={sizeof(b)};
    if(!GetConsoleScreenBufferInfoEx(original,&b) || !GetConsoleMode(s->input_handle,&g->input_mode))return GetLastError();
    DWORD error=grid_page(original,NULL,(COORD){0},&g->candidate);
    if(error)return error;
    g->pending=b.srWindow;grid_swap(s);
    for(int i=0;i<16;i++)g->config.palette[i]=RGB(GetBValue(b.ColorTable[i]),GetGValue(b.ColorTable[i]),GetRValue(b.ColorTable[i]));
    return 0;
}

/* One final transfer to the borrowed cooked buffer, never a presentation path. */
static DWORD grid_restore(frontend_session *s,HANDLE original)
{
    frontend_grid *g=&s->grid;
    CONSOLE_SCREEN_BUFFER_INFO b,h;
    if(!GetConsoleScreenBufferInfo(g->page,&b) || !GetConsoleScreenBufferInfo(original,&h))return GetLastError();
    /* The borrowed viewport may be only a few rows high. Restore the
       logical page into its backing buffer, then let the cursor scroll. */
    SMALL_RECT area=h.srWindow,view=g->view;
    COORD size=grid_extent(view);
    area.Bottom=(SHORT)min(h.dwSize.Y-1,max(area.Bottom,area.Top+size.Y-1));
    area.Right=(SHORT)min(h.dwSize.X-1,max(area.Right,area.Left+size.X-1));
    COORD fit=grid_extent(area);
    if(b.dwCursorPosition.Y<=view.Bottom)
        view.Top=(SHORT)max(view.Top,b.dwCursorPosition.Y-fit.Y+1);
    if(b.dwCursorPosition.X<=view.Right)
        view.Left=(SHORT)max(view.Left,b.dwCursorPosition.X-fit.X+1);
    DWORD error=grid_copy(original,area,g->page,view,b.wAttributes);
    COORD pos={b.dwCursorPosition.X-view.Left+area.Left,b.dwCursorPosition.Y-view.Top+area.Top};
    if(!error && pos.X>=area.Left && pos.X<=area.Right && pos.Y>=area.Top && pos.Y<=area.Bottom &&
       (pos.X!=h.dwCursorPosition.X || pos.Y!=h.dwCursorPosition.Y) && !SetConsoleCursorPosition(original,pos))error=GetLastError();
    return error;
}
/* Two private pages alternate. Only the last committed strip can differ.
 * Full VGA frames overwrite every cell. An aborted edit loses its scratch page. */
static DWORD grid_begin(frontend_grid *g,COORD n,BOOL full)
{
    CONSOLE_SCREEN_BUFFER_INFO b;
    if(!GetConsoleScreenBufferInfo(g->page,&b))return GetLastError();
    BOOL same=b.dwSize.X==n.X && b.dwSize.Y==n.Y;
    SMALL_RECT dirty=g->damage;
    g->pending=grid_rect(n);
    g->damage=full?g->pending:(SMALL_RECT){0,n.Y,n.X-1,-1};
    CONSOLE_SCREEN_BUFFER_INFO old;
    if(g->spare && same && GetConsoleScreenBufferInfo(g->spare,&old) && old.dwSize.X==n.X && old.dwSize.Y==n.Y){
        if(full && (!SetConsoleTextAttribute(g->spare,b.wAttributes) ||
           !SetConsoleCursorPosition(g->spare,b.dwCursorPosition)))return GetLastError();
        if(!full && dirty.Top<=dirty.Bottom){
            DWORD e=grid_copy(g->spare,dirty,g->page,dirty,b.wAttributes);
            if(e){close_page(&g->spare);return e;}
        }
        g->candidate=g->spare;g->spare=NULL;
        return 0;
    }
    close_page(&g->spare);
    return grid_page(g->page,NULL,full || !same?n:(COORD){0},&g->candidate);
}
static DWORD grid_import(frontend_grid *g,const console_video_description *d,const console_text_style *f,const kvm_console_character_map *map)
{
    COORD n={(SHORT)d->width,(SHORT)d->height};
    DWORD error=grid_begin(g,n,TRUE);
    HANDLE page=g->candidate;
    if(error)return error;
    const BYTE *p=(const BYTE *)(f+1);
    unsigned step=d->stride/d->width;
    CHAR_INFO cells[160*96]; /* Validated VGA frame limit. */
    for(int i=0;i<n.X*n.Y;i++,p+=step){
        cells[i].Char.UnicodeChar=map->primary[*p];
        cells[i].Attributes=p[1]|(step==3 && p[2]?COMMON_LVB_UNDERSCORE:0);
    }
    SMALL_RECT span=grid_rect(n),actual=span;
    if(!WriteConsoleOutputW(page,cells,n,(COORD){0},&actual))error=GetLastError();
    else if(memcmp(&span,&actual,sizeof(span)))error=ERROR_WRITE_FAULT;
    CONSOLE_CURSOR_INFO c={max(1,min(100,100*f->cursor_height/(int)f->font_height)),
        f->cursor_visible && (DWORD)f->cursor_column<d->width && (DWORD)f->cursor_row<d->height};
    if(!error && (!SetConsoleCursorInfo(page,&c) || (c.bVisible &&
       !SetConsoleCursorPosition(page,(COORD){(SHORT)f->cursor_column,(SHORT)f->cursor_row}))))error=GetLastError();
    if(error)close_page(&g->candidate);
    return error;
}

static DWORD grid_stage(frontend_session *s,const console_video_description *d,const BYTE *data)
{
    frontend_grid *g=&s->grid;
    const console_text_style *f=(const void *)data;
    if(d->kind==CONSOLE_VIDEO_DIB)return 0;
    console_text_configuration cfg={.style=*f};
    memset(&cfg.style.cursor_column,0,offsetof(console_text_style,fonts)-offsetof(console_text_style,cursor_column));
    memcpy(cfg.palette,d->palette,sizeof(cfg.palette));
    BOOL changed=!g->revision || memcmp(&g->config,&cfg,sizeof(cfg));
    if(changed && g->revision==MAXDWORD)return ERROR_ARITHMETIC_OVERFLOW;
    if(d->kind==CONSOLE_VIDEO_TEXT_FRAME){
        UINT cp=GetConsoleOutputCP();
        if(!cp)return GetLastError();
        kvm_console_character_map map;
        if(cp!=g->code_page)for(int i=0;i<256;i++){
            char ch=(char)i;
            WCHAR wc;
            if(!MultiByteToWideChar(cp,0,&ch,1,&wc,1))return GetLastError();
            map.primary[i]=map.secondary[i]=wc;
        }
        DWORD error=grid_import(g,d,f,cp==g->code_page?&g->map:&map);
        if(error)return error;
        if(cp!=g->code_page){g->map=map;g->code_page=cp;}
    }
    if(changed){g->config=cfg;g->revision++;}
    return 0;
}

static DWORD grid_op(frontend_session *s,const console_io_request *q,console_io_reply *r)
{
    frontend_grid *g=&s->grid;
    HANDLE h=g->candidate ? g->candidate : g->page;
    SMALL_RECT *view=g->candidate ? &g->pending : &g->view;
    const console_io_state *a=&q->state;
    console_io_state *b=&r->state;
    CONSOLE_SCREEN_BUFFER_INFO info;
    CONSOLE_CURSOR_INFO cur={a->cursor_size,a->cursor_visible};
    CONSOLE_FONT_INFO font;
    COORD at={(SHORT)a->x,(SHORT)a->y},n={(SHORT)a->width,(SHORT)a->height},zero={0};
    SMALL_RECT box={(SHORT)a->left,(SHORT)a->top,(SHORT)a->right,(SHORT)a->bottom};
    DWORD count=0;
    BOOL ok;
    SetLastError(0);
    switch(q->operation){
    case CONSOLE_IO_GET_MODE:
        if(a->input)b->mode=g->input_mode;
        else {if(!GetConsoleMode(h,&count))return GetLastError();b->mode=count;}
        return 0;
    case CONSOLE_IO_SET_MODE:
        if(a->input)g->input_mode=a->mode;
        else {close_page(&g->spare);if(!SetConsoleMode(h,a->mode))return GetLastError();}
        return 0;
    case CONSOLE_IO_CODE_PAGE:b->count=a->input?GetConsoleCP():GetConsoleOutputCP();return b->count?0:GetLastError();
    case CONSOLE_IO_CURRENT_FONT:
        if(!GetCurrentConsoleFont(h,a->mode,&font))return GetLastError();
        b->count=font.nFont;b->x=font.dwFontSize.X;b->y=font.dwFontSize.Y;return 0;
    case CONSOLE_IO_FONT_SIZE:
        n=GetConsoleFontSize(h,a->count);b->x=n.X;b->y=n.Y;return n.X || n.Y ? 0 : GetLastError();
    case CONSOLE_IO_GET_CURSOR_INFO:
        if(!GetConsoleCursorInfo(h,&cur))return GetLastError();
        b->cursor_size=cur.dwSize;b->cursor_visible=!!cur.bVisible;return 0;
    case CONSOLE_IO_SCREEN_INFO:
        if(!GetConsoleScreenBufferInfo(h,&info))return GetLastError();
        b->width=info.dwSize.X;b->height=info.dwSize.Y;b->x=info.dwCursorPosition.X;b->y=info.dwCursorPosition.Y;
        b->attribute=info.wAttributes;b->max_width=160;b->max_height=96;
        b->left=view->Left;b->right=view->Right;b->top=view->Top;b->bottom=view->Bottom;return 0;
    case CONSOLE_IO_WRITE:ok=WriteConsoleA(h,q->data,q->bytes,&count,NULL);break;
    case CONSOLE_IO_CURSOR_POSITION:ok=SetConsoleCursorPosition(h,at);break;
    case CONSOLE_IO_CURSOR_INFO:ok=SetConsoleCursorInfo(h,&cur);break;
    case CONSOLE_IO_ATTRIBUTE:ok=SetConsoleTextAttribute(h,(WORD)a->attribute);break;
    case CONSOLE_IO_FILL_CHARACTER:ok=FillConsoleOutputCharacterA(h,(CHAR)a->character,a->count,at,&count);break;
    case CONSOLE_IO_FILL_ATTRIBUTE:ok=FillConsoleOutputAttribute(h,(WORD)a->attribute,a->count,at,&count);break;
    case CONSOLE_IO_SCROLL:{
        CHAR_INFO fill={.Char.AsciiChar=(CHAR)a->character,.Attributes=(WORD)a->attribute};
        SMALL_RECT clip={(SHORT)a->clip_left,(SHORT)a->clip_top,(SHORT)a->clip_right,(SHORT)a->clip_bottom};
        ok=ScrollConsoleScreenBufferA(h,&box,a->has_clip?&clip:NULL,at,&fill);break;
    }
    case CONSOLE_IO_READ_CELLS_A:case CONSOLE_IO_READ_CELLS_W:
    case CONSOLE_IO_WRITE_CELLS_A:case CONSOLE_IO_WRITE_CELLS_W:{
        CHAR_INFO *cells=(CHAR_INFO *)(q->bytes?q->data:r->data);
        if(q->bytes){
            ok=(q->operation==CONSOLE_IO_WRITE_CELLS_A?WriteConsoleOutputA:WriteConsoleOutputW)(h,cells,n,zero,&box);
        }else{
            DWORD bytes=n.X*n.Y*sizeof(*cells);
            memset(cells,0,bytes);
            ok=(q->operation==CONSOLE_IO_READ_CELLS_A?ReadConsoleOutputA:ReadConsoleOutputW)(h,cells,n,zero,&box);
            if(ok)r->bytes=bytes;
        }
        b->left=box.Left;b->top=box.Top;b->right=box.Right;b->bottom=box.Bottom;
        if(!q->bytes)return ok?0:GetLastError();
        if(g->candidate && ok && q->operation==CONSOLE_IO_WRITE_CELLS_W){
            if(box.Left!=a->left || box.Right!=a->right || box.Top!=a->top || box.Bottom!=a->bottom)
                return ERROR_WRITE_FAULT;
            g->damage.Top=min(g->damage.Top,box.Top);
            g->damage.Bottom=max(g->damage.Bottom,box.Bottom);
        }
        break;
    }
    case CONSOLE_IO_PREPARE_TEXT_REGION:{
        DWORD error=grid_page(h,view,zero,&g->candidate);
        if(error)return error;
        if(!opennt_console_resize_grid(g->candidate,n,TRUE)){
            error=GetLastError();close_page(&s->grid.candidate);return error;
        }
        g->pending=grid_rect(n);grid_swap(s);ok=TRUE;break;
    }
    case CONSOLE_IO_BUFFER_SIZE:
        ok=opennt_console_resize_grid(h,n,FALSE);
        if(ok){
            view->Right=min(view->Right,n.X-1);view->Left=min(view->Left,view->Right);
            view->Bottom=min(view->Bottom,n.Y-1);view->Top=min(view->Top,view->Bottom);
        }
        break;
    case CONSOLE_IO_WINDOW_RECT:{
        SMALL_RECT base=a->mode?(SMALL_RECT){0}:*view;
        int x=base.Left+a->left,y=base.Top+a->top,u=base.Right+a->right,v=base.Bottom+a->bottom;
        if(!GetConsoleScreenBufferInfo(h,&info))return GetLastError();
        if(x<0 || y<0 || x>u || y>v || u>=info.dwSize.X || v>=info.dwSize.Y || u-x>=160 || v-y>=96)return ERROR_INVALID_PARAMETER;
        *view=(SMALL_RECT){(SHORT)x,(SHORT)y,(SHORT)u,(SHORT)v};ok=TRUE;break;
    }
    default:return ERROR_INVALID_FUNCTION;
    }
    b->count=count;
    if(!ok){DWORD e=GetLastError();return e?e:ERROR_GEN_FAILURE;}
    if(g->candidate)return 0;
    close_page(&g->spare);
    free(s->video.pixels);s->video.pixels=NULL;g->pointer=0;
    return publish(s);
}

/* VGA supplies glyphs. Native text stays Unicode; the pointer is display-only. */
static lib_status grid_capture(void *context,kvm_window_frame_storage *slot,lib_bool *produced)
{
    frontend_session *s=context;
    frontend_grid *g=&s->grid;
    const console_video_description *d=&s->video.description;
    const BYTE *pixels=s->video.pixels;
    *produced=LIB_FALSE;
    if(pixels && d->kind==CONSOLE_VIDEO_DIB){
        lib_status error=kvm_window_frame_prepare_graphics(slot,d->width,d->height,d->width);
        if(error)return error;
        lib_u32 *dest=slot->data.graphics->pixels;
        for(unsigned y=0;y<d->height;y++){
            const BYTE *row=pixels+(size_t)y*d->stride;
            for(unsigned x=0;x<d->width;x++)
                *dest++=d->palette[d->depth==8 ? row[x] : !!(row[x/8]&(128>>(x%8)))];
        }
        *produced=LIB_TRUE;
        return LIB_STATUS_OK;
    }
    COORD n=grid_extent(g->view);
    lib_bool guest_font=g->revision && g->code_page;
    lib_status status=kvm_window_frame_prepare_text(slot,n.X,n.Y,n.X,guest_font);
    if(status)return status;
    kvm_text_frame *t=slot->data.text;
    const console_text_style *style=(const void *)pixels;
    memcpy(t->text_palette,g->config.palette,sizeof(t->text_palette));
    t->font_height=g->revision?g->config.style.font_height:KVM_TEXT_FONT_DEFAULT_HEIGHT;
    t->underline_row=t->font_height-1;
    if(guest_font){
        memcpy(t->font->primary,g->config.style.fonts[0],sizeof(t->font->primary));
        memcpy(t->font->secondary,g->config.style.fonts[1],sizeof(t->font->secondary));
        t->font->characters=g->map;
    }
    if(style){
        t->cursor_column=style->cursor_column;t->cursor_row=style->cursor_row;
        t->cursor_mode=style->cursor_visible?KVM_CURSOR_HOST:KVM_CURSOR_DISABLED;
        t->cursor[0]=(kvm_text_cursor_span){max(0,style->cursor_start),max(0,style->cursor_height+min(0,style->cursor_start))};
        t->cursor[1]=(kvm_text_cursor_span){max(0,style->cursor_start1),max(0,style->cursor_height1+min(0,style->cursor_start1))};
    }else{
        CONSOLE_SCREEN_BUFFER_INFO b;
        CONSOLE_CURSOR_INFO c;
        if(!GetConsoleScreenBufferInfo(g->page,&b) || !GetConsoleCursorInfo(g->page,&c))return LIB_STATUS_IO_ERROR;
        t->cursor_column=b.dwCursorPosition.X-g->view.Left;t->cursor_row=b.dwCursorPosition.Y-g->view.Top;
        t->cursor_mode=c.bVisible?KVM_CURSOR_HOST:KVM_CURSOR_DISABLED;
        DWORD height=(c.dwSize*t->font_height+99)/100;
        t->cursor[0]=(kvm_text_cursor_span){t->font_height-height,height};
        t->cursor[1]=(kvm_text_cursor_span){0};
        SMALL_RECT r=g->view;
        if(!ReadConsoleOutputW(g->page,(CHAR_INFO *)t->cells,n,(COORD){0},&r) ||
           memcmp(&r,&g->view,sizeof(r)))return LIB_STATUS_IO_ERROR;
    }
    t->cursor_phase=LIB_TRUE;
    unsigned step=style?d->stride/d->width:0;
    for(int i=0;i<n.X*n.Y;i++){
        if(style){
            const BYTE *p=pixels+sizeof(*style)+i*step;
            unsigned attr=p[1]|(step==3 && p[2]?256:0);
            unsigned bank=g->config.style.attribute_font_select && (attr&8);
            t->cells[i]=kvm_text_glyph(*p+bank*256,attr);
            continue;
        }
        CHAR_INFO cell,next;
        memcpy(&cell,t->cells+i,sizeof(cell));
        unsigned attr=(cell.Attributes&255)|((cell.Attributes&COMMON_LVB_UNDERSCORE)?256:0);
        if(cell.Attributes&COMMON_LVB_REVERSE_VIDEO)attr=(attr&256)|((attr&15)<<4)|((attr>>4)&15);
        if(i+1==g->pointer)attr^=0x77;
        unsigned ch=cell.Char.UnicodeChar;
        if((i+1)%n.X){
            memcpy(&next,t->cells+i+1,sizeof(next));
            BOOL pair=IS_HIGH_SURROGATE(ch) && IS_LOW_SURROGATE(next.Char.UnicodeChar);
            if(pair || (ch-0xd800u>=0x800u && (cell.Attributes&COMMON_LVB_LEADING_BYTE) &&
                        (next.Attributes&COMMON_LVB_TRAILING_BYTE))){
                if(pair)ch=0x10000+((ch-0xd800)<<10)+next.Char.UnicodeChar-0xdc00;
                if(i+2==g->pointer)attr^=0x77;
                t->cells[i]=kvm_text_character(ch,attr,KVM_TEXT_WIDE);
                t->cells[++i]=kvm_text_character(0,0,KVM_TEXT_TAIL);
                continue;
            }
        }
        if(ch-0xd800u<0x800u || cell.Attributes&(COMMON_LVB_LEADING_BYTE|COMMON_LVB_TRAILING_BYTE))ch=0xfffd;
        /* Retain inherited VGA glyphs only for exact single-cell matches. */
        if(guest_font && ch!=0xfffd){
            const WCHAR *map=g->map.primary;
            const WCHAR *match=ch<256 && map[ch]==ch ? map+ch : wmemchr(map,(WCHAR)ch,256);
            if(match){
                unsigned bank=g->config.style.attribute_font_select && (cell.Attributes&8);
                t->cells[i]=kvm_text_glyph((unsigned)(match-map)+bank*256,attr);
                continue;
            }
        }
        t->cells[i]=kvm_text_character(ch,attr,KVM_TEXT_NARROW);
    }
    *produced=LIB_TRUE;
    return LIB_STATUS_OK;
}
