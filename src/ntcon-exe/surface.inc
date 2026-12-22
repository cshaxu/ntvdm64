#include <stddef.h>
/* All borrowed buffers are scoped to the session I/O lock. Only a reader
 * that spans a publication needs its own reference to the old page. */
DWORD frontend_session_borrow(frontend_session *s,HANDLE *input,HANDLE *output)
{
    if(!s || !input || !output || input==output)return ERROR_INVALID_PARAMETER;
    *input=s->console_input;
    *output=s->logical_surface;
    return ERROR_SUCCESS;
}
SMALL_RECT *frontend_session_text_region(frontend_session *s)
{ return s ? &s->logical_window : NULL; }

static DWORD swap_rgb(DWORD c)
{ return RGB(GetBValue(c),GetGValue(c),GetRValue(c)); }
static DWORD console_palette(HANDLE h,uint32_t *palette)
{
    CONSOLE_SCREEN_BUFFER_INFOEX info={sizeof(info)};
    if(!GetConsoleScreenBufferInfoEx(h,&info))return GetLastError();
    for(int i=0;i<16;++i)palette[i]=swap_rgb(info.ColorTable[i]);
    return 0;
}
static DWORD console_set_palette(HANDLE h,const uint32_t *palette)
{
    CONSOLE_SCREEN_BUFFER_INFOEX info={sizeof(info)};
    if(!GetConsoleScreenBufferInfoEx(h,&info))return GetLastError();
    BOOL change=FALSE;
    for(int i=0;i<16;++i) {
        DWORD color=swap_rgb(palette[i]);
        if(info.ColorTable[i]!=color){info.ColorTable[i]=color;change=TRUE;}
    }
    if(!change)return 0;
    /* The setter takes exclusive end coordinates. */
    info.srWindow.Right++;
    info.srWindow.Bottom++;
    return SetConsoleScreenBufferInfoEx(h,&info) ? 0 : GetLastError();
}
static DWORD restore_cursor_shape(frontend_session *s)
{
    return !s->original_cursor_saved || SetConsoleCursorInfo(s->console_output,&s->original_cursor) ? 0 : GetLastError();
}
static DWORD restore_console_palette(frontend_session *s)
{ return s->original_palette_saved ? console_set_palette(s->console_output,s->original_palette) : 0; }
static void retain_first_error(DWORD *status,DWORD next)
{ if(!*status)*status=next; }
static DWORD restore_borrowed_console(frontend_session *s,BOOL clear)
{
    DWORD status=clear ? frontend_window_clear(s->window) : 0;
    retain_first_error(&status,frontend_window_select(s->window,FRONTEND_DISPLAY_CONSOLE));
    if(s->input_mode_saved && !SetConsoleMode(s->console_input,s->original_input_mode))
        retain_first_error(&status,GetLastError());
    retain_first_error(&status,restore_console_palette(s));
    retain_first_error(&status,restore_cursor_shape(s));
    InterlockedExchange(&s->display_request,0);
    return status;
}

static COORD extent(SMALL_RECT r)
{ return (COORD){r.Right-r.Left+1,r.Bottom-r.Top+1}; }
static SMALL_RECT page_rect(COORD size)
{ return (SMALL_RECT){0,0,size.X-1,size.Y-1}; }
static BOOL in_page(COORD p,COORD size)
{ return p.X>=0 && p.Y>=0 && p.X<size.X && p.Y<size.Y; }

/* Stream bounded strips. Only projection may have margins, cleared in the
 * same write as the visible cells so stale rows never belong to the guest. */
static DWORD transfer_page(HANDLE src,SMALL_RECT view,HANDLE dst,SMALL_RECT area,WORD attribute)
{
    COORD size=extent(area),source=extent(view),zero={0};
    if(size.X<1 || size.Y<1 || source.X<1 || source.Y<1)return ERROR_INVALID_DATA;
    int rows=max(1,4096/size.X);
    CHAR_INFO *cells=HeapAlloc(GetProcessHeap(),0,rows*size.X*sizeof(*cells));
    if(!cells)return ERROR_NOT_ENOUGH_MEMORY;
    DWORD status=0;
    for(int y=0;y<size.Y;y+=rows) {
        COORD strip={size.X,(SHORT)min(rows,size.Y-y)};
        SMALL_RECT dest={area.Left,(SHORT)(area.Top+y),area.Right,(SHORT)(area.Top+y+strip.Y-1)},actual=dest;
        if(size.X>source.X || y+strip.Y>source.Y)
            for(int i=0;i<strip.X*strip.Y;++i)cells[i]=(CHAR_INFO){.Char.UnicodeChar=L' ',.Attributes=attribute};
        if(y<source.Y) {
            SMALL_RECT read={view.Left,(SHORT)(view.Top+y),(SHORT)min(view.Right,view.Left+size.X-1),
                (SHORT)min(view.Bottom,view.Top+y+strip.Y-1)},got=read;
            if(!ReadConsoleOutputW(src,cells,strip,zero,&got)){status=GetLastError();break;}
            if(memcmp(&read,&got,sizeof(read))){status=ERROR_READ_FAULT;break;}
        }
        if(!WriteConsoleOutputW(dst,cells,strip,zero,&actual)){status=GetLastError();break;}
        if(memcmp(&dest,&actual,sizeof(dest))){status=ERROR_WRITE_FAULT;break;}
    }
    HeapFree(GetProcessHeap(),0,cells);
    return status;
}

/* Construct an inactive buffer at its final size. A complete video frame
 * supplies its own cells, cursor and palette and needs no scrollback copy. */
static DWORD new_page(HANDLE source,const SMALL_RECT *view,const frontend_video *frame,
    const uint32_t *palette,HANDLE *out)
{
    CONSOLE_SCREEN_BUFFER_INFO info,blank;
    CONSOLE_CURSOR_INFO cursor;
    uint32_t colors[16];
    *out=NULL;
    if(!GetConsoleScreenBufferInfo(source,&info) || !GetConsoleCursorInfo(source,&cursor))return GetLastError();
    SMALL_RECT region=view ? *view : page_rect(info.dwSize);
    COORD size=extent(region),pos={info.dwCursorPosition.X-region.Left,info.dwCursorPosition.Y-region.Top};
    if(frame)size=(COORD){(SHORT)frame->description.width,(SHORT)frame->description.height};
    if(!in_page(pos,size))pos=(COORD){0};
    HANDLE h=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
        NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
    if(h==INVALID_HANDLE_VALUE)return GetLastError();
    DWORD status=0;
    if(!GetConsoleScreenBufferInfo(h,&blank))status=GetLastError();
    else if(blank.srWindow.Right>=size.X || blank.srWindow.Bottom>=size.Y) {
        COORD old=extent(blank.srWindow);
        SMALL_RECT fit={0,0,min(size.X,old.X)-1,min(size.Y,old.Y)-1};
        if(!SetConsoleWindowInfo(h,TRUE,&fit))status=GetLastError();
    }
    if(!status && !SetConsoleScreenBufferSize(h,size))status=GetLastError();
    if(!status && !frame) {
        status=transfer_page(source,region,h,page_rect(size),info.wAttributes);
        if(!status)status=console_palette(source,colors);
        palette=colors;
    } else if(!status) {
        const console_text_style *style=(const console_text_style *)frame->pixels;
        const BYTE *cell=frame->pixels+sizeof(*style);
        UINT cp=GetConsoleOutputCP(),stride=frame->description.stride/size.X;
        int count=size.X*size.Y;
        CHAR_INFO *data=HeapAlloc(GetProcessHeap(),0,count*sizeof(*data));
        if(!data)status=ERROR_NOT_ENOUGH_MEMORY;
        else {
            for(int i=0;i<count;++i,cell+=stride) {
                if(!MultiByteToWideChar(cp,0,(LPCSTR)cell,1,&data[i].Char.UnicodeChar,1)){status=GetLastError();break;}
                data[i].Attributes=cell[1];
                if(stride==3 && (cell[2]&CONSOLE_TEXT_UNDERLINE))data[i].Attributes|=COMMON_LVB_UNDERSCORE;
            }
            SMALL_RECT rect=page_rect(size),actual=rect;
            if(!status && !WriteConsoleOutputW(h,data,size,(COORD){0},&actual))status=GetLastError();
            if(!status && memcmp(&actual,&rect,sizeof(rect)))status=ERROR_WRITE_FAULT;
            HeapFree(GetProcessHeap(),0,data);
        }
        cursor.dwSize=max(1,min(100,100*style->cursor_height/(int)style->font_height));
        cursor.bVisible=style->cursor_visible && style->cursor_column>=0 && style->cursor_column<size.X &&
            style->cursor_row>=0 && style->cursor_row<size.Y;
        if(cursor.bVisible)pos=(COORD){(SHORT)style->cursor_column,(SHORT)style->cursor_row};
    }
    if(!status && (!SetConsoleTextAttribute(h,info.wAttributes) || !SetConsoleCursorInfo(h,&cursor) ||
        !SetConsoleCursorPosition(h,pos)))status=GetLastError();
    if(!status)status=console_set_palette(h,palette);
    if(status)CloseHandle(h);
    else *out=h;
    return status;
}
static DWORD clone_grid(HANDLE source,HANDLE *out)
{ return new_page(source,NULL,NULL,NULL,out); }
static DWORD prepare_text_frame(frontend_session *s,const frontend_video *frame,const uint32_t *palette,HANDLE *out)
{ return new_page(s->logical_surface,NULL,frame,palette,out); }
DWORD frontend_session_clone_text(frontend_session *s,HANDLE *out,SMALL_RECT *view)
{
    if(!s || !out || !view)return ERROR_INVALID_PARAMETER;
    *view=s->logical_window;
    return clone_grid(s->logical_surface,out);
}

DWORD frontend_session_project_text(frontend_session *s)
{
    if(!s || !s->logical_surface)return ERROR_INVALID_STATE;
    HANDLE src=s->logical_surface,dst=s->console_output;
    CONSOLE_SCREEN_BUFFER_INFO info,host;
    CONSOLE_CURSOR_INFO cursor;
    if(!GetConsoleScreenBufferInfo(src,&info) || !GetConsoleScreenBufferInfo(dst,&host) ||
        !GetConsoleCursorInfo(src,&cursor))return GetLastError();
    SMALL_RECT view=s->logical_window;
    COORD want=extent(view);
    if(memcmp(&want,&s->attempted_canvas,sizeof(want))) {
        /* The terminal may decline growth. Never shrink the borrowed page. */
        s->attempted_canvas=want;
        SMALL_RECT fit=host.srWindow;
        fit.Right=max(fit.Right,min(host.dwSize.X,fit.Left+min(want.X,host.dwMaximumWindowSize.X))-1);
        fit.Bottom=max(fit.Bottom,min(host.dwSize.Y,fit.Top+min(want.Y,host.dwMaximumWindowSize.Y))-1);
        if(memcmp(&fit,&host.srWindow,sizeof(fit))) {
            (void)SetConsoleWindowInfo(dst,TRUE,&fit);
            if(!GetConsoleScreenBufferInfo(dst,&host))return GetLastError();
        }
    }
    uint32_t colors[16];
    DWORD status=console_palette(src,colors);
    if(!status)status=console_set_palette(dst,colors);
    if(!status)status=transfer_page(src,view,dst,host.srWindow,info.wAttributes);
    if(status)return status;
    COORD pos={info.dwCursorPosition.X-view.Left,info.dwCursorPosition.Y-view.Top};
    if(!in_page(pos,want) || !in_page(pos,extent(host.srWindow)))cursor.bVisible=FALSE;
    else {
        pos.X+=host.srWindow.Left;
        pos.Y+=host.srWindow.Top;
        if(!SetConsoleCursorPosition(dst,pos))return GetLastError();
    }
    return SetConsoleCursorInfo(dst,&cursor) ? 0 : GetLastError();
}
static void replace_page(frontend_session *s,HANDLE page,SMALL_RECT view)
{
    CloseHandle(s->logical_surface);
    s->logical_surface=page;
    s->logical_window=view;
}
DWORD frontend_session_commit_text(frontend_session *s,HANDLE page,SMALL_RECT view)
{
    replace_page(s,page,view);
    s->committed_video=s->video=NULL;
    s->committed_video_serial=s->video_serial=0;
    return frontend_session_project_text(s);
}
static DWORD prepare_logical_surface(frontend_session *s,COORD size,BOOL *committed)
{
    HANDLE page;
    SMALL_RECT view=page_rect(extent(s->logical_window));
    DWORD status=new_page(s->logical_surface,&s->logical_window,NULL,NULL,&page);
    if(status)return status;
    status=frontend_console_prepare_text(page,&view,size);
    if(status){CloseHandle(page);return status;}
    if(committed)*committed=TRUE;
    return frontend_session_commit_text(s,page,view);
}
DWORD frontend_session_prepare_text(frontend_session *s,const void *owner,COORD size,BOOL *committed)
{
    if(committed)*committed=FALSE;
    if(size.X<1 || size.Y<1)return ERROR_INVALID_PARAMETER;
    DWORD status=frontend_session_enter(s,owner);
    if(status)return status;
    status=prepare_logical_surface(s,size,committed);
    frontend_session_leave(s);
    return status;
}

/* The preview borrows the producer's storage until commit. A batch owns
 * its private page until the same point. Wake while the reader is locked. */
static DWORD publish_locked(frontend_session *s,frontend_video *video,BOOL import,
    HANDLE batch,SMALL_RECT view,BOOL *committed)
{
    frontend_video next;
    BOOL staged=frontend_video_preview(video,&next);
    BOOL config=next.configuration_serial>next.published_serial;
    BOOL text=next.pixels && next.description.kind==CONSOLE_VIDEO_TEXT_FRAME;
    BOOL revised=FALSE;
    console_text_configuration copy;
    const uint32_t *palette=config ? next.configuration.palette : next.description.palette;
    if(!next.pending && (config || text)) {
        copy.style=config ? next.configuration.style : *(const console_text_style *)next.pixels;
        memcpy(copy.palette,palette,sizeof(copy.palette));
        /* Cursor geometry is frame-local and does not advance the font revision. */
        memset(&copy.style.cursor_column,0,offsetof(console_text_style,fonts)-offsetof(console_text_style,cursor_column));
        revised=!s->text_revision || memcmp(&copy,&s->text_configuration,sizeof(copy));
        if(revised && s->text_revision==UINT32_MAX)return ERROR_ARITHMETIC_OVERFLOW;
    }
    DWORD status=0;
    HANDLE page=batch,rollback=NULL;
    uint32_t prior[16];
    if(import && text && !next.pending && !(staged && video->pending_description.kind==CONSOLE_VIDEO_TEXT_CONFIGURATION)) {
        status=prepare_text_frame(s,&next,palette,&page);
        view=page_rect((COORD){(SHORT)next.description.width,(SHORT)next.description.height});
    } else if(config || (batch && text)) {
        HANDLE target=batch ? batch : s->logical_surface;
        status=console_palette(target,prior);
        if(!status) {
            rollback=target;
            status=console_set_palette(target,palette);
        }
    }
    if(!status && !SetEvent(s->changed))status=GetLastError();
    if(!status && staged)status=frontend_video_commit_pending(video);
    if(status) {
        if(rollback)(void)console_set_palette(rollback,prior);
        if(page && !batch)CloseHandle(page);
        return status;
    }
    if(page)replace_page(s,page,view);
    if(revised){s->text_configuration=copy;++s->text_revision;}
    s->video=video;
    if(committed)*committed=TRUE;
    return page || config ? frontend_session_project_text(s) : 0;
}
DWORD frontend_session_video(frontend_session *s,const void *owner,frontend_video *video,BOOL import)
{
    if(!video)return ERROR_INVALID_PARAMETER;
    DWORD status=frontend_session_enter(s,owner);
    if(status)return status;
    status=publish_locked(s,video,import,NULL,(SMALL_RECT){0},NULL);
    frontend_session_leave(s);
    return status;
}
DWORD frontend_session_publish_text(frontend_session *s,const void *owner,frontend_video *video,
    HANDLE page,SMALL_RECT view,BOOL *committed)
{
    if(committed)*committed=FALSE;
    if(!video || !page || page==INVALID_HANDLE_VALUE || !committed)return ERROR_INVALID_PARAMETER;
    DWORD status=frontend_session_enter(s,owner);
    if(status)return status;
    status=publish_locked(s,video,FALSE,page,view,committed);
    frontend_session_leave(s);
    return status;
}
DWORD frontend_session_read_text_configuration(frontend_session *s,DWORD start,DWORD version,console_io_reply *out)
{
    DWORD size=sizeof(s->text_configuration);
    if(start>=size || (start && !version))return ERROR_INVALID_PARAMETER;
    if(!s->text_revision)return ERROR_NOT_FOUND;
    if(version && version!=s->text_revision)return ERROR_RETRY;
    out->state.mode=s->text_revision;
    out->state.count=size;
    out->bytes=min(size-start,CONSOLE_IO_TILE_BYTES);
    memcpy(out->data,(const BYTE *)&s->text_configuration+start,out->bytes);
    return 0;
}
